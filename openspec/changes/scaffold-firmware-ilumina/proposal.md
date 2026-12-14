# Proposal

## Why

O PRD do Ilumina (`docs/PRD-ilumina.md`) fechou as decisões de produto, mas o repositório ainda não tem código. Antes de implementar a recepção DMX e a página web, é preciso um projeto PlatformIO que compile para ESP32-WROOM, com os módulos da seção 8 do PRD separados. A lógica que decide o estado dos relés precisa vir testada desde o início, porque é ela que garante a segurança: relé aberto na partida, na perda de sinal e no restore.

## What Changes

- Cria o projeto PlatformIO com dois ambientes: `esp32dev` (placa, framework Arduino) e `native` (testes no computador).
- Cria uma biblioteca de lógica pura, sem `Arduino.h`. Ela contém a decisão por limiar, a confirmação de dois quadros, a abertura forçada, o mapeamento canal → slot e a validação da configuração. Essa lógica fica implementada e coberta por testes Unity no ambiente `native`.
- Cria os módulos de hardware com interfaces definidas:
  - `PinMap`: 8 saídas, GPIO 13, 14, 17, 18, 19, 21, 22, 23, todas ativas em nível baixo.
  - `RelayBank`: aplica a lógica pura aos GPIO e inicializa os pinos em nível de desligado.
  - `ConfigStore`: NVS e padrão de fábrica.
  - `DmxReceiver`: esqueleto.
  - `WebConfig`: ponto de acesso com página-esqueleto.
  - `App` e `main.cpp` mínimo.
- Cria `README.md` com compilação, gravação, testes e a ligação dos módulos relé (`IN`, `VCC`, `GND`, `COM` + `NA`).
- Fora desta change, cada um em change própria:
  - recepção DMX funcional ponta a ponta;
  - página web completa;
  - botão de restore no GPIO33;
  - validação em bancada do módulo relé com lógica de 3,3 V.

## Capabilities

### New Capabilities

- `relay-control`: como cada canal decide abrir ou fechar o relé.
  - Limiar e confirmação de dois quadros.
  - Abertura forçada imediata: partida, perda de sinal, restore, slot ausente, canal fora de `N`.
  - Polaridade por saída e partida segura dos pinos.
- `device-config`: a configuração persistente do aparelho.
  - Endereço `A`, quantidade `N`, limiar `L` e senha do Wi-Fi.
  - Faixas válidas e recusa de valor inválido mantendo o anterior.
  - Padrão de fábrica, queda para o padrão quando a leitura falha, e mapeamento do canal `i` para o slot `A + i − 1`.

### Modified Capabilities

Nenhuma. Não há specs anteriores no projeto.

## Impact

- Código novo:
  - `platformio.ini`;
  - `lib/ilumina_core/` (lógica pura);
  - `src/` (módulos de hardware e `main.cpp`);
  - `test/` (testes Unity);
  - `README.md`.
- Dependências novas:
  - plataforma `espressif32` com framework Arduino;
  - biblioteca `esp_dmx`, declarada mas ainda não usada de ponta a ponta;
  - Unity, via PlatformIO.
- Ferramentas: o ambiente precisa do PlatformIO Core (`pio`), que não está instalado nesta máquina, e de um compilador C++ do host para o ambiente `native`.
- Hardware: nenhuma mudança no que o PRD assume. O mapa de pinos e a polaridade seguem as seções 9 e 9.1.
