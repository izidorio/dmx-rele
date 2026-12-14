# Ilumina

Receptor DMX512 em ESP32 que liga e desliga relés para a luz de apresentações teatrais pequenas. As decisões de produto estão em [docs/PRD-ilumina.md](docs/PRD-ilumina.md).

> **Estado atual:** estrutura inicial. A lógica de relés e de configuração está implementada e testada. A recepção DMX ainda é um esqueleto: o firmware sobe, cria o Wi-Fi e mantém **todos os relés abertos**. Ver [Próximas changes](#próximas-changes).

## Pré-requisitos

- [PlatformIO Core](https://docs.platformio.org/page/core/installation/index.html) (`pio`). No Linux/WSL, o instalador precisa de `python3-venv`, e os testes `native` precisam de `g++`:

  ```bash
  sudo apt-get install -y python3-venv build-essential
  ```

  O instalador oficial coloca o `pio` em `~/.platformio/penv/bin/`. Ponha essa pasta no `PATH` ou chame o caminho completo.

- Kit ESP32-WROOM (sem PSRAM), transceptor RS485 e módulos relé 5 V de 1 canal (seção 9 do PRD).

## Comandos

Compilar o firmware:

```bash
pio run -e esp32dev
```

Gravar na placa (USB):

```bash
pio run -e esp32dev -t upload
```

Rodar os testes da lógica no computador:

```bash
pio test -e native
```

Ver o log serial:

```bash
pio device monitor -e esp32dev
```

## Versões fixadas

| Item | Versão | Por quê |
| --- | --- | --- |
| `platformio/espressif32` | 6.9.0 (core Arduino 2.0.17, ESP-IDF 4.4) | A 9.0.0 (core 3.x) não compila a `esp_dmx` 4.1.0. |
| `someweisguy/esp_dmx` | 4.1.0 | Recepção DMX com detecção de break na UART. |

## Estrutura

```text
platformio.ini            ambientes esp32dev (placa) e native (testes)
lib/ilumina_core/         lógica pura, sem Arduino: Config, ChannelMap,
                          RelayLogic, RelayBank, ConfigStore, Polarity, Ports
src/                      camada de hardware: PinMap, ArduinoGpio,
                          NvsKeyValueStore, DmxReceiver, WebConfig, App, main
test/                     testes Unity do ambiente native
openspec/                 changes e specs (OpenSpec)
```

## Ligação

### DMX

A placa de interface com DMX IN/OUT (MAX485, divisor para 3,3 V, terminação por jumper) está em [hardware/interface-dmx/](hardware/interface-dmx/README.md).

| RS485 | ESP32 |
| --- | --- |
| `RO` | GPIO16 (UART2 RX) |
| `DE` e `/RE` | amarrados para manter o driver **desligado** (só recepção) |
| `A` / `B` | Data+ (XLR pino 3) / Data− (XLR pino 2); malha no pino 1 |

### Módulos relé

Um módulo de 1 canal por canal do aparelho:

| Canal | GPIO |
| --- | --- |
| 1 | 13 |
| 2 | 14 |
| 3 | 17 |
| 4 | 18 |
| 5 | 19 |
| 6 | 21 |
| 7 | 22 |
| 8 | 23 |

Em cada módulo:

| Pino do módulo | Liga em |
| --- | --- |
| `IN` | GPIO do canal (tabela acima) |
| `VCC` | 5 V da fonte de relés (≥ 1 A para 8 canais) |
| `GND` | GND comum (fonte de relés e ESP32) |
| `COM` + `NA` | circuito da carga (contato seco) |
| `NF` | sem uso; ele **fecha** na partida e na perda de sinal |

A entrada `IN` é ativa em nível baixo. O firmware escreve nível alto (desligado) em cada pino antes de configurá-lo como saída.

> **Atenção (seção 9.1 do PRD):** o ESP32 só leva `IN` a 3,3 V. Alguns desses módulos não desligam a bobina com 3,3 V. Teste com o módulo real antes de montar: com `IN` em 3,3 V, o LED do módulo deve apagar e `COM`–`NA` deve abrir. Se não abrir, cada canal precisa de um driver (transistor NPN ou 74HCT). Se esse driver inverter o sinal, troque `activeLow` para `false` em `src/PinMap.cpp`.

### Botão de restore

GPIO33 para GND. Reservado; a função entra numa change própria.

## Wi-Fi

O ponto de acesso se chama `Ilumina-XXXX` (4 últimos dígitos hexadecimais do MAC). A senha de fábrica é `ilumina123`, e a página fica em `http://192.168.4.1/`. Nesta versão, a página só mostra o estado: sinal, endereço, canais, limiar e cada relé.

## Próximas changes

1. **Recepção DMX ponta a ponta:** ler o quadro no `DmxReceiver`, aceitar só start code `0x00` e declarar sinal ausente após 1 s sem quadro válido. Testar com fonte DMX real.
2. **Página web completa:** formulário de endereço, `N`, limiar e senha; restaurar padrão de fábrica.
3. **Botão de restore no GPIO33:** segurar 5 s com o firmware rodando.
4. **Validação em bancada do módulo relé com 3,3 V:** critérios 9 e 10 do PRD.
