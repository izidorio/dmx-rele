# Ilumina

Receptor DMX512 em ESP32 que liga e desliga relés para a luz de apresentações teatrais pequenas. As decisões de produto estão em [docs/PRD-ilumina.md](docs/PRD-ilumina.md).

> **Estado atual:** estrutura inicial. A lógica de relés e de configuração está implementada e testada. A recepção DMX ainda é um esqueleto: o firmware sobe, cria o Wi-Fi e mantém **todos os relés abertos**. Ver [Próximas changes](#próximas-changes).

## Pré-requisitos

- [PlatformIO Core](https://docs.platformio.org/page/core/installation/index.html) (`pio`). No Linux/WSL, o instalador precisa de `python3-venv`, e os testes `native` precisam de `g++`:

  ```bash
  sudo apt-get install -y python3-venv build-essential
  ```

  O instalador oficial coloca o `pio` em `~/.platformio/penv/bin/`. Ponha essa pasta no `PATH` ou chame o caminho completo.

- ESP32 DevKit V1, módulo conversor RS485 para TTL e módulos relé 3,3 V / 10 A de 1 canal. A lista completa está na seção 9.4 do PRD.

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

### Visão geral

Só módulos prontos, ligados por fio:

```text
XLR IN/OUT ──► módulo RS485→TTL ──RXD──► GPIO16  ┐
                                                  ├ ESP32 DevKit V1
módulos relé 3,3 V ◄──IN── GPIO 13…23            ┘

Fonte 5 V ──┬── VIN do DevKit ── 3V3 → ESP32 + módulo RS485
            └── step-down 3,3 V ─────→ VCC dos relés
GND comum a todos
```

### DMX

A linha DMX entra e sai por um módulo pronto com XLR macho (IN) e XLR fêmea (OUT), já ligados em paralelo. O chicote dele vai aos bornes do módulo conversor RS485 para TTL.

| Módulo RS485 | Liga em |
| --- | --- |
| `A+` | Data+ (XLR pino 3) |
| `B−` | Data− (XLR pino 2) |
| Terra / `GND` | comum (XLR pino 1) |
| `VCC` | 3V3 do DevKit |
| `GND` | GND do DevKit |
| `RXD` | GPIO16 (UART2 RX) |
| `TXD` | **3V3 do DevKit** |

> **Atenção:** o módulo troca sozinho entre transmitir e receber, olhando o `TXD`. Com `TXD` preso em 3,3 V ele só recebe. Solto ou em 0 V, ele transmite na linha e estraga o sinal dos outros aparelhos.

Antes de montar, com tudo desligado, meça entre `A+` e `B−`. Perto de 120 Ω significa terminação já instalada, certa só se o Ilumina for o último aparelho da linha. Confira também se o borne de terra tem continuidade com o `GND` do lado TTL; se não tiver, ligue o pino 1 do XLR ao `GND`.

A placa de interface própria em [hardware/interface-dmx/](hardware/interface-dmx/README.md) é uma alternativa opcional ao módulo RS485.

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
| `VCC` | 3,3 V do step-down das bobinas (não o 3V3 do DevKit) |
| `GND` | GND comum |
| `COM` + `NA` | circuito da carga (contato seco) |
| `NF` | sem uso; ele **fecha** na partida e na perda de sinal |

O firmware trata `IN` como ativa em nível baixo e escreve nível alto (desligado) em cada pino antes de configurá-lo como saída. Se o módulo tiver jumper de disparo `H`/`L`, **deixe em `L`**. Se ele só disparar em nível alto, troque `activeLow` para `false` em `src/PinMap.cpp`.

Cada bobina de 3,3 V gasta perto de 100–120 mA. O regulador do DevKit não aguenta várias, por isso os relés usam um step-down de 3,3 V próprio (2 A ou mais). Com 1 ou 2 relés em bancada, o 3V3 do DevKit basta.

### Botão de restore

GPIO33 para GND. Reservado; a função entra numa change própria.

## Wi-Fi

O ponto de acesso se chama `Ilumina-XXXX` (4 últimos dígitos hexadecimais do MAC). A senha de fábrica é `ilumina123`, e a página fica em `http://192.168.4.1/`. Nesta versão, a página só mostra o estado: sinal, endereço, canais, limiar e cada relé.

## Próximas changes

1. **Recepção DMX ponta a ponta:** ler o quadro no `DmxReceiver`, aceitar só start code `0x00` e declarar sinal ausente após 1 s sem quadro válido. Testar com fonte DMX real.
2. **Página web completa:** formulário de endereço, `N`, limiar e senha; restaurar padrão de fábrica.
3. **Botão de restore no GPIO33:** segurar 5 s com o firmware rodando.
4. **Validação em bancada:** polaridade e partida do módulo relé (critérios 9 e 10 do PRD), alimentação com todos os relés ligados.
