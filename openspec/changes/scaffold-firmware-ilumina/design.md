# Design

## Context

O repositório tem só o PRD (`docs/PRD-ilumina.md`) e a configuração do OpenSpec. Ainda não há código, `platformio.ini` nem testes. O PlatformIO Core não está instalado nesta máquina. O alvo é um kit ESP32-WROOM sem PSRAM, com transceptor RS485 em recepção na UART2 (RX no GPIO16) e até 8 módulos relé 5 V de 1 canal, ativos em nível baixo (PRD, seções 9 e 9.1). A motivação está em `proposal.md`; os comportamentos exigidos estão em `specs/relay-control` e `specs/device-config`.

## Goals / Non-Goals

**Goals:**

- Todo comportamento de `relay-control` e `device-config` mora em código que compila sem `Arduino.h` e é testado no ambiente `native`.
- O código de hardware é uma camada fina: adapta GPIO, NVS, UART e Wi-Fi para interfaces que a lógica pura consome.
- O firmware compila para `esp32dev` e, ao rodar, mantém todos os relés abertos. Sem DMX funcional, o comportamento correto é "sinal ausente".

**Non-Goals:**

- Detectar o prazo de 1 s, validar o break e o start code no fio. Isso fica para a change de recepção DMX.
- Formulário da página, gravação pela web, restore por página ou botão.
- Teste automatizado na placa (`pio test -e esp32dev`). Fica para quando houver bancada.

## Decisions

### D1. PlatformIO com framework Arduino, não ESP-IDF puro

O core Arduino para ESP32 já traz `WiFi.softAP`, `WebServer` e `Preferences` (NVS). Também deixa usar FreeRTOS direto (`xTaskCreatePinnedToCore`), que é o que a seção 7 do PRD pede. Com ESP-IDF puro, o ponto de acesso, o servidor HTTP e a NVS exigiriam bem mais código de inicialização, sem ganho para um aparelho de 8 saídas liga/desliga.

Alternativa descartada: ESP-IDF puro, com mais controle sobre o sistema e o boot. O controle que importa aqui, a prioridade e o núcleo das tarefas, já está disponível no Arduino. O custo dele não se paga na v1.

A plataforma `espressif32` e a versão do core ficam fixadas no `platformio.ini`, para o build ser reproduzível.

### D2. Recepção DMX com a biblioteca `esp_dmx`, atrás de uma interface própria

A `esp_dmx` usa a UART do ESP32 com detecção de break por interrupção. Ela entrega o pacote com o start code e o número de slots recebidos, e já lida com o tempo de break e de mark-after-break. Escrever isso do zero significaria tratar os eventos de erro e de break da UART no core Arduino, que mudaram entre versões. É a parte mais arriscada do firmware.

Alternativa descartada: implementação própria sobre `HardwareSerial` e o evento de break. Ela não traria dependência, mas traria o risco maior no componente mais sensível a tempo.

A escolha fica isolada. O resto do firmware só vê `DmxReceiver`, que publica "quadro válido com slots" ou "nenhum quadro". Trocar de biblioteca não toca na lógica pura. A versão da `esp_dmx` é fixada em `lib_deps` do ambiente `esp32dev`. A compatibilidade com o core Arduino escolhido é verificada na primeira compilação (tarefa 1.3). Se não compilar, a versão é ajustada antes de seguir.

Resultado da tarefa 1.3: com `platformio/espressif32@9.0.0` (core Arduino 3.x, ESP-IDF 5), a `esp_dmx` 4.1.0 não compila (`soc/uart_periph.h` ausente). A plataforma ficou fixada em `platformio/espressif32@6.9.0` (core Arduino 2.0.17, ESP-IDF 4.4), com que a `esp_dmx` 4.1.0 compila.

Nesta change, o `DmxReceiver` só instala o driver na UART2 com RX no GPIO16 e o driver RS485 desligado. Ele ainda informa sempre "nenhum quadro". Ler e validar quadros é a próxima change.

### D3. Lógica pura em `lib/ilumina_core/`, hardware em `src/`

```text
platformio.ini
lib/ilumina_core/
  include/ilumina/
    Config.h          // struct Config, limites, padrão de fábrica, validate()
    ChannelMap.h      // canal i -> slot A + i - 1
    RelayLogic.h      // limiar, dois quadros, abertura forçada
    Polarity.h        // estado lógico -> nível elétrico
    Ports.h           // interfaces IGpio e IKeyValueStore
    RelayBank.h       // RelayLogic + PinMap + IGpio; partida segura
    ConfigStore.h     // load/save sobre IKeyValueStore, queda para padrão
  src/*.cpp
src/
  PinMap.h / .cpp           // tabela das 8 saídas (GPIO, polaridade)
  ArduinoGpio.h / .cpp      // IGpio sobre digitalWrite/pinMode
  NvsKeyValueStore.h / .cpp // IKeyValueStore sobre Preferences
  DmxReceiver.h / .cpp      // esqueleto sobre esp_dmx
  WebConfig.h / .cpp        // softAP + página-esqueleto
  App.h / .cpp              // liga os módulos, cria as tarefas
  main.cpp                  // instancia App
test/
  test_relay_logic/
  test_relay_bank/
  test_config/
  test_channel_map/
README.md
```

`RelayBank` e `ConfigStore` ficam na biblioteca pura e dependem de interfaces (`IGpio`, `IKeyValueStore`), não de Arduino. Os testes usam implementações falsas dessas interfaces. A fake de GPIO grava a ordem das chamadas. É assim que a ordem "escreve o nível de desligado antes do `pinMode`" vira teste automatizado, e não só revisão de código.

Alternativa descartada: pôr `RelayBank` em `src/` chamando `digitalWrite` direto, como o prompt sugeria. Ficaria mais simples, mas a partida segura e a polaridade não seriam testáveis no `native`.

O `PinMap` fica em `src/` porque é a tabela física desta compilação. A biblioteca recebe a tabela como parâmetro (`span` de `{gpio, activeLow}`) e não conhece números de GPIO.

### D4. Ambientes do `platformio.ini`

- `[env:esp32dev]`: `platform = espressif32` (versão fixada), `board = esp32dev`, `framework = arduino`, `lib_deps` com a `esp_dmx`, `monitor_speed = 115200`.
- `[env:native]`: `platform = native`, `test_framework = unity`, `build_flags = -std=gnu++17`. Usa só `lib/ilumina_core`, e `src/` não entra (`test_build_src = no`, o padrão).

A biblioteca pura usa C++17 sem alocação dinâmica depois da partida. Ela também não usa exceções nem RTTI, para compilar igual nos dois ambientes.

### D5. Modelo de `RelayLogic`

Por canal, o estado é `{atual, pendente, contagem}`. As operações são:

- `onFrame(slots, count)`: para cada canal `i < N`, pega o slot `A + i − 1`. Se o slot não existe, faz abertura forçada. Se existe, compara com `L` e alimenta a confirmação. Um pedido igual ao pendente conclui a troca; um pedido igual ao atual zera o pendente.
- `forceOpenAll()`: perda de sinal, partida e restore. Abre tudo e zera os pendentes.
- `applyConfig(config)`: canais com índice `≥ N` abrem e zeram o pendente. Mudar `A` zera os pendentes, porque o slot de origem mudou.

A saída é um vetor de estados lógicos. `RelayBank` compara esse vetor com o último aplicado e só escreve nos GPIO que mudaram, convertendo pela polaridade.

### D6. Tarefas FreeRTOS

- Tarefa `dmx`, fixada no núcleo 1, com prioridade acima do `loop()` do Arduino (5 contra 1). Ela lê o `DmxReceiver`, chama `RelayLogic` e `RelayBank`, e publica um retrato do estado.
- Tarefa `web`, fixada no núcleo 0, com prioridade 1. Ela chama `WebServer::handleClient()`. A pilha Wi-Fi do ESP32 roda no núcleo 0 com prioridade própria mais alta; o servidor web nunca disputa o núcleo da tarefa `dmx`.
- O retrato (sinal, `A`, `N`, `L`, valores dos slots usados, estados) é copiado sob um `portMUX`/mutex curto. Configuração nova entra por uma fila de 1 posição, consumida pela tarefa `dmx` antes do próximo quadro. Isso atende ao "aplica no próximo quadro" do PRD.
- `loop()` fica vazio, com `vTaskDelete(NULL)`.

### D7. `ConfigStore` e validação

`Config::validate()` é a única fonte das faixas: `1 ≤ N ≤ tamanho do mapa`, `1 ≤ A ≤ 512 − N + 1`, `1 ≤ L ≤ 255`, senha com 8 a 63 caracteres. `ConfigStore::load()` lê as chaves pelo `IKeyValueStore`. Se faltar chave, a leitura falhar ou `validate()` recusar, devolve o padrão de fábrica. `save()` valida antes de gravar; se recusar, não toca no que está gravado.

Namespace da NVS: `ilumina`. Chaves curtas: `addr`, `n`, `thr`, `pass`.

### D8. `WebConfig` nesta change

O SSID é `Ilumina-` + os 4 últimos dígitos hexadecimais do MAC do softAP. A senha vem do `ConfigStore`, e o IP é `192.168.4.1`. `GET /` devolve uma página HTML estática, em português, com o retrato atual em texto: sinal, `A`, `N`, `L` e o estado de cada canal. Ainda não há formulário.

## Risks / Trade-offs

- [PlatformIO não está instalado] → A tarefa 1.1 instala o PlatformIO Core e confirma `pio --version` antes de qualquer build.
- [Incompatibilidade entre a versão da `esp_dmx` e o core Arduino] → Versões fixadas. A primeira compilação do `esp32dev` (tarefa 1.3) é o portão; se falhar, ajusta-se a versão da biblioteca ou da plataforma, e a escolha fica registrada no `README.md`.
- [Testes `native` não provam o comportamento elétrico do boot] → Antes do aplicativo rodar, os pinos ficam em alta impedância, e o PRD (seção 9.1) trata isso em bancada, critérios 9 e 10. Esta change só garante a ordem dentro do aplicativo.
- [Módulo relé pode não desligar com 3,3 V] → Fora desta change. A polaridade por saída já deixa trocar para ativo em nível alto se um driver inversor entrar.
- [Abstrações de porta para um firmware pequeno] → Duas interfaces finas (`IGpio`, `IKeyValueStore`) são o mínimo para testar partida segura e queda para o padrão sem placa. Nenhuma outra camada é criada.
