# Interface DMX IN / OUT do Ilumina

Placa de face simples (70 × 46 mm, cobre só embaixo, componentes PTH) que liga a linha DMX ao ESP32:

- **DMX IN:** rabicho com XLR macho, vindo da mesa.
- **DMX OUT:** rabicho com XLR fêmea, para o próximo aparelho.
- **Receptor:** um MAX485 só escuta a linha e entrega o sinal ao GPIO16 já reduzido a 3,0 V.

O OUT é uma **passagem direta** (THRU): os pinos 1, 2 e 3 do IN estão ligados aos do OUT por trilha. A placa não regenera nem transmite o sinal, como pede o PRD (seção 6.1, item 5, e critério de pronto 8).

![Montagem](montagem.svg)

## O cabo serve?

**Sim, para esta interface.** O cabo XLR macho–fêmea de 1 m, cortado ao meio, rende exatamente os dois rabichos:

| Pedaço | Plugue | Vira | Por quê |
| --- | --- | --- | --- |
| Metade com o **macho** | XLR macho | **DMX IN** | A saída da mesa e a ponta dos cabos DMX são fêmea. O macho encaixa nelas. |
| Metade com a **fêmea** | XLR fêmea | **DMX OUT** | O próximo cabo chega com a ponta macho. |

Ressalvas:

1. **XLR de 3 pinos.** A norma DMX512 pede XLR de 5 pinos, mas mesas e aparelhos pequenos costumam usar 3 pinos, com a mesma pinagem: 1 malha, 2 Data−, 3 Data+. Se a sua mesa tiver saída de 5 pinos, use um adaptador 5→3.
2. **Cabo de microfone não é cabo DMX.** A impedância dele fica em torno de 40–70 Ω, e a do DMX é 120 Ω. Nos rabichos de 50 cm isso não importa. No lance longo, da mesa até o Ilumina, prefira cabo DMX/RS485 de 120 Ω. Cabo de microfone costuma funcionar em lances curtos (alguns metros) com poucos aparelhos, mas não é garantido.
3. **As cores dos fios não seguem padrão.** Depois de cortar, descubra com o multímetro (continuidade) qual fio vai em cada pino do plugue. Não confie na cor.
4. **Malha.** A malha (blindagem) vai no pino 1. Ela é solta, trançada ou espiral, e precisa ser torcida e estanhada antes de soldar.

## Esquema

```text
 J1 DMX IN (macho)                                   J2 DMX OUT (fêmea)
  1 malha ●──────────────────┬───────────────────────● 1 malha
                             W1 (fio)
                             └── GND
  2 D−    ●────────┬──────────────────────┬──────────● 2 D−
                   │                      │
  3 D+    ●──────┬─┼───────────────┬──────┼──────────● 3 D+
                 │ │               │      │
                 │ │              JP1   R3 120 Ω      (terminação)
                 │ │               └──────┘
               A(6) B(7)
          ┌──────┴─┴──────┐
    5V ──8┤VCC         GND├5── GND
   GND ──2┤/RE            │
   GND ──3┤DE    U1       │
   GND ──4┤DI   MAX485    │
          │             RO├1── R1 2k2 ──┬── J3.RX ──► ESP32 GPIO16
          └───────────────┘             │
                                     R2 3k3
                                        │
                                       GND

  C1 100 nF entre 5V e GND, junto do pino 8.
  J3: RX → GPIO16 · GND → GND · 5V → 5V/VIN do kit ESP32
```

- `/RE` e `DE` em GND: o receptor fica sempre ligado e o driver sempre desligado. A placa nunca põe sinal na linha.
- O MAX485 trabalha com 5 V, e o RO sai com até 5 V. O divisor R1/R2 leva esse nível a cerca de 3,0 V, porque o GPIO do ESP32 não aceita 5 V.
- **Terminação 120 Ω (R3 + JP1):** coloque o jumper só se o Ilumina for o último aparelho da linha e o OUT ficar sem nada. Com outro aparelho depois, tire o jumper.
- **W1, malha–GND:** fio que liga a malha ao GND da placa. Coloque por padrão. Se aparecer ruído ou zumbido por laço de terra, por exemplo com a mesa e o Ilumina em tomadas diferentes, teste sem ele. Esta placa não tem isolação galvânica.

## Lista de material

| Ref. | Peça | Qtd. |
| --- | --- | --- |
| U1 | MAX485 DIP-8 (serve SN75176 ou MAX487; **não** use MAX3485 sem trocar R1/R2) | 1 |
| — | Soquete DIP-8 | 1 |
| R1 | Resistor 2,2 kΩ 1/4 W | 1 |
| R2 | Resistor 3,3 kΩ 1/4 W | 1 |
| R3 | Resistor 120 Ω 1/4 W | 1 |
| C1 | Capacitor cerâmico 100 nF, passo 2,54 mm | 1 |
| JP1 | Barra de pinos 1×2 + jumper | 1 |
| J3 | Barra de pinos 1×3 ou 3 fios soldados direto | 1 |
| W1 | Pedaço de fio rígido (sobra de terminal de resistor) | 1 |
| — | Cabo XLR macho–fêmea 1 m (este do anúncio) | 1 |
| — | Abraçadeiras de nylon 2,5 mm | 2 |
| — | Parafusos/espaçadores M3 | 4 |

## Fazer a placa

### Em casa (transferência térmica ou fotossensível)

1. Imprima `cobre-bottom-1x1.svg` em impressora laser, em escala **100%** ("tamanho real", sem "ajustar à página"). **Não espelhe:** a arte já é o lado de baixo visto de cima, que é o certo para transferir no cobre de baixo. Confira com régua: a placa tem 70 × 46 mm.
2. Transfira, corroa (percloreto) e limpe.
3. Fure:
   - 0,8 mm: CI, resistores, C1 e W1;
   - 1,0 mm: JP1 e J3;
   - 1,3 mm: pads dos fios do XLR;
   - 3 mm: furos de abraçadeira e de fixação.

   O ponto branco no centro de cada pad marca onde a broca entra.

### Em fábrica (JLCPCB, PCBWay etc.)

Envie `ilumina-dmx-gerber.zip` como placa de **1 camada**, 70 × 46 mm. O zip tem:

- cobre de baixo, máscara de baixo, serigrafia de cima e contorno;
- furação PTH e NPTH, em Excellon métrico.

A serigrafia só tem contornos: use `montagem.svg` como guia.

### Regenerar os arquivos

Tudo sai de `gerar_placa.py`, só com a biblioteca padrão do Python:

```bash
python3 hardware/interface-dmx/gerar_placa.py
```

Antes de escrever os arquivos, o script confere duas coisas: folga mínima de 0,5 mm entre redes diferentes e que cada rede seja um bloco único de cobre. Se alguma falhar, ele não grava nada.

## Montar

1. **Componentes baixos primeiro:** W1, R1, R2, R3, C1, o soquete do U1 e as barras JP1/J3. O chanfro do soquete fica para cima, do lado do J3, e o pino 1 é o pad quadrado.
2. **Cortar o cabo ao meio.** Em cada metade:
   - descasque uns 3 cm da capa;
   - separe os dois condutores e torça a malha;
   - descasque 4 mm de cada fio e estanhe.
3. **Identificar os fios com o multímetro.** Em cada metade, ache qual fio vai ao pino 1 (malha), ao 2 e ao 3 do plugue. Os números estão gravados no plugue.
4. **Soldar a metade macho no J1** e a **fêmea no J2**, pino com pino: 1 malha no pad quadrado, depois 2 e 3. Os fios entram por cima e são soldados embaixo.
5. **Prender cada cabo com abraçadeira** pelos dois furos ao lado. A abraçadeira segura o cabo pela capa, e o puxão não chega à solda.
6. Encaixe o MAX485 no soquete, com o pino 1 no pad quadrado.

## Ligar ao ESP32

| J3 | Kit ESP32 |
| --- | --- |
| RX | GPIO16 |
| GND | GND |
| 5V | 5V / VIN |

O resto da ligação (relés, fonte) está no [README do projeto](../../README.md).

## Testar antes de ligar na mesa

1. **Sem o CI e sem energia, com multímetro:**
   - continuidade J1.1–J2.1, J1.2–J2.2 e J1.3–J2.3, cada pino do plugue IN chegando ao mesmo pino do plugue OUT;
   - sem curto entre 2 e 3, entre 5V e GND, nem entre RX e GND (R2 deve medir cerca de 3,3 kΩ).
2. **Com JP1:** entre os pinos 2 e 3 do XLR deve aparecer cerca de 120 Ω. Sem JP1, a leitura fica alta.
3. **Com o CI e 5 V, sem mesa:** RX deve ficar entre 0 e 3,3 V, **nunca acima de 3,3 V**. Sem sinal, o nível pode ficar indefinido. O firmware trata isso como ausência de quadro válido, e os relés ficam abertos.
4. **Com a mesa transmitindo:** com osciloscópio, ou com um analisador lógico em 250 kbaud, o RX mostra os quadros DMX. Quando a recepção DMX do firmware estiver pronta, a página do Ilumina passa a mostrar "Sinal DMX: presente".
5. **Passagem:** um segundo aparelho DMX ligado no OUT continua recebendo a mesa com o Ilumina ligado e com ele desligado.

## Limites desta placa

- **Sem isolação galvânica.** O GND do ESP32, da fonte dos relés e a malha DMX ficam juntos via W1. Para uma versão mais robusta, use transceptor isolado (ADM2483, ISO3082 ou módulo RS485 isolado).
- **Sem proteção contra surto na linha.** Um TVS bidirecional entre D+/D− e GND, como o SM712, é a melhoria seguinte se a placa for usada em montagens com cabos longos.
- **Sem polarização da linha (fail-safe bias).** Não é exigida pela norma no receptor, e o firmware já ignora ruído sem quadro válido.
