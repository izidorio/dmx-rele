Com base em docs/PRD-ilumina.md, proponha uma change chamada "scaffold-firmware-ilumina" que crie a estrutura de diretórios e o código inicial do firmware, sem ainda implementar o produto inteiro.

Objetivo da change:
Deixar um projeto PlatformIO que compila para ESP32-WROOM. Ele deve ter os módulos da seção 8 do PRD separados, com interfaces definidas. A lógica pura vem implementada e testada. Hardware e rede ficam como esqueletos que compilam.

Decisões a registrar no design.md:
- PlatformIO, board esp32dev, framework Arduino (justificar diante de ESP-IDF puro).
- Recepção DMX: avaliar a biblioteca esp_dmx (detecção de break em hardware na UART2, RX no GPIO16) contra uma implementação própria. Escolher uma e justificar.
- Separar a lógica pura (sem Arduino.h) do código que toca hardware, para testar a lógica no ambiente native.
- Prioridade e núcleo das tarefas FreeRTOS: DMX acima do servidor web (seção 7).

Estrutura esperada (ajuste se justificar):
- platformio.ini com os ambientes esp32dev e native (testes).
- include/ ou src/ com estes módulos, cada um com .h e .cpp:
  - PinMap: tabela compilada de até 8 saídas (GPIO 13, 14, 17, 18, 19, 21, 22, 23), cada uma com a polaridade (padrão: ativo em nível baixo, módulo relé 5 V da seção 9.1).
  - DmxReceiver: quadro válido, start code 0x00, prazo de 1 s, slots recebidos. Neste passo pode ser só um esqueleto.
  - RelayBank: limiar, confirmação de dois quadros, abertura forçada imediata, polaridade. Na inicialização, escreve o nível de desligado antes do pinMode.
  - ConfigStore: endereço A, N, limiar L e senha do Wi-Fi na NVS, padrão de fábrica (A=1, N=4, L=128, senha "ilumina123"), validação 1 ≤ A ≤ 512 − N + 1 e N ≤ 8.
  - WebConfig: ponto de acesso "Ilumina-XXXX" em 192.168.4.1. A página fica como esqueleto.
  - App: liga os módulos conforme o fluxo da seção 8.
  - main.cpp mínimo, que só instancia o App.
- lib/ ou src/core/ para a lógica pura: decisão de limiar, a máquina de dois quadros, validação de configuração e o mapeamento canal i → slot A + i − 1.
- test/ com testes Unity no ambiente native, cobrindo:
  - limiar L−1 abre e L fecha, só depois de dois quadros;
  - oscilação L−1/L não alterna o relé;
  - abertura forçada é imediata;
  - A=509 aceito e A=510 recusado com N=4;
  - slot ausente abre o canal;
  - reduzir N abre os canais que saíram do mapa.
- README.md curto: como compilar, gravar, rodar os testes e o esquema de ligação dos módulos relé (IN, VCC, GND, COM+NA).

Fora desta change:
- Página web completa, botão de restore no GPIO33 e recepção DMX funcional ponta a ponta. Ficam para changes seguintes, que tasks.md deve listar como próximos passos.
- Qualquer coisa fora do escopo da seção 5 do PRD.

Critério de pronto da change:
- `pio run -e esp32dev` compila sem erros.
- `pio test -e native` passa.
- Nenhum pino do mapa é configurado como saída antes de receber o nível de desligado.