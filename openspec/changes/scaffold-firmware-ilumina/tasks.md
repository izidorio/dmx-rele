# Tasks

## 1. Projeto PlatformIO

- [x] 1.1 Instalar o PlatformIO Core e verificar que `pio --version` responde
- [x] 1.2 Criar `platformio.ini` com `[env:esp32dev]` (espressif32 fixada, board esp32dev, framework arduino, `esp_dmx` fixada em `lib_deps`, `monitor_speed = 115200`) e `[env:native]` (platform native, `test_framework = unity`, `-std=gnu++17`); verificar que `pio project config` lista os dois ambientes
- [x] 1.3 Criar `src/main.cpp` mínimo com `setup()` e `loop()` vazios e `lib/ilumina_core/` com `library.json`; verificar que `pio run -e esp32dev` compila (portão de compatibilidade entre `esp_dmx` e o core; ajustar versões se falhar)
- [x] 1.4 Adicionar `.gitignore` para `.pio/` e `.vscode/`; verificar com `git status` que os artefatos de build não aparecem

## 2. Configuração (lógica pura)

- [x] 2.1 Implementar `Config.h`/`.cpp` com a struct, os limites (`kMaxOutputs = 8`), o padrão de fábrica (A=1, N=4, L=128, senha `ilumina123`) e `validate()`; verificar com testes em `test/test_config/` cobrindo A=509 aceito e A=510 recusado com N=4, A=0, N=0, N=9, L=0, L=255 e senha de 7 caracteres
- [x] 2.2 Implementar `ChannelMap` (canal `i` → slot `A + i − 1`, slot 1-based); verificar com testes em `test/test_channel_map/` para A=100, N=4 (slots 100–103, slot 99 fora) e A=509, N=4 (último slot 512)
- [x] 2.3 Definir `IKeyValueStore` em `Ports.h` e implementar `ConfigStore` (load com queda para padrão, save que valida antes de gravar); verificar com fake de storage em `test/test_config/`: sem chaves → padrão; `addr = 600` gravado → padrão; save inválido não altera o storage; save válido seguido de load devolve os mesmos valores

## 3. Decisão dos relés (lógica pura)

- [x] 3.1 Implementar `Polarity` (estado lógico → nível elétrico por `activeLow`); verificar com teste que desligado em saída ativa em baixo escreve alto e em saída ativa em alto escreve baixo
- [x] 3.2 Implementar `RelayLogic` com `onFrame`, `forceOpenAll` e `applyConfig` conforme o D5 do design; verificar com testes em `test/test_relay_logic/`: L−1 abre e L fecha só no segundo quadro; oscilação L/L−1 nunca liga; pedido isolado é descartado; `forceOpenAll` abre na hora e zera pendentes; universo curto abre os canais sem slot e mantém os outros; reduzir N de 4 para 2 abre 3 e 4 e mantém 1 e 2; estado inicial todo aberto
- [x] 3.3 Definir `IGpio` em `Ports.h` e implementar `RelayBank` (recebe a tabela `{gpio, activeLow}`, `begin()` escreve o nível de desligado e só então configura como saída, `apply()` escreve só os pinos que mudaram); verificar com fake de GPIO em `test/test_relay_bank/` que, para cada pino, `write(off)` precede `setOutput`, que após `begin()` todos estão no nível de desligado e que `apply()` sem mudança não escreve nada
- [x] 3.4 Rodar a suíte inteira e verificar que `pio test -e native` passa sem falhas

## 4. Camada de hardware

- [x] 4.1 Criar `src/PinMap.h`/`.cpp` com as 8 saídas (GPIO 13, 14, 17, 18, 19, 21, 22, 23, todas `activeLow = true`) e um `static_assert` de tamanho igual a `kMaxOutputs`; verificar que `pio run -e esp32dev` compila
- [x] 4.2 Criar `ArduinoGpio` (IGpio sobre `digitalWrite`/`pinMode`) e `NvsKeyValueStore` (IKeyValueStore sobre `Preferences`, namespace `ilumina`, chaves `addr`, `n`, `thr`, `pass`); verificar que `pio run -e esp32dev` compila
- [x] 4.3 Criar o esqueleto de `DmxReceiver` (instala `esp_dmx` na UART2, RX no GPIO16, sem TX/DE; `poll()` devolve sempre "nenhum quadro" nesta change, com comentário apontando a próxima change); verificar que `pio run -e esp32dev` compila
- [x] 4.4 Criar `WebConfig` (softAP `Ilumina-XXXX` com os 4 últimos dígitos hex do MAC, senha do `ConfigStore`, IP 192.168.4.1, `GET /` com página estática em português mostrando sinal, A, N, L e estado de cada canal); verificar que `pio run -e esp32dev` compila

## 5. Integração

- [x] 5.1 Criar `App` conforme o D6 do design: carrega o `ConfigStore`, chama `RelayBank::begin()` antes de qualquer outra inicialização de periférico, cria a tarefa `dmx` (núcleo 1, prioridade 5) e a tarefa `web` (núcleo 0, prioridade 1), com retrato protegido e fila de configuração de 1 posição; `main.cpp` só instancia o `App`; verificar que `pio run -e esp32dev` compila sem warnings novos
- [x] 5.2 Revisar `App::begin()` e `RelayBank::begin()` e verificar por leitura que nenhum pino do mapa é configurado como saída antes de receber o nível de desligado e que a ausência de quadro mantém `forceOpenAll()` ativo
- [x] 5.3 Escrever `README.md` com pré-requisitos, `pio run -e esp32dev`, `pio run -e esp32dev -t upload`, `pio test -e native`, versões fixadas, tabela de ligação de cada módulo relé (`IN` → GPIO do canal, `VCC` → 5 V da fonte de relés, `GND` → GND comum, carga em `COM` + `NA`, `NF` sem uso) e o aviso de 3,3 V da seção 9.1 do PRD; verificar que os comandos do README rodam como escritos
- [x] 5.4 Rodar `pio run -e esp32dev` e `pio test -e native` do zero (após `pio run -t clean`) e verificar que ambos passam

## 6. Próximas changes (não fazer nesta)

- [x] 6.1 Registrar em `README.md` a lista de próximas changes e verificar que ela aparece: recepção DMX ponta a ponta (break, start code `0x00`, prazo de 1 s, testes com fonte DMX real), página web completa (formulário de A, N, L e senha, restore de fábrica), botão de restore no GPIO33 (5 s), validação em bancada do módulo relé com 3,3 V (critérios 9 e 10 do PRD)
