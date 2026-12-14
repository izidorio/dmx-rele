# Interface DMX do Ilumina

> **Opcional.** A montagem padrão da v1 usa o módulo pronto "Conversor RS485 para TTL" no lugar desta placa (PRD, seção 9.2, e [README do projeto](../../README.md#dmx)). Esta placa continua aqui como alternativa: faz o mesmo papel com um MAX485 só em recepção, divisor para 3,3 V e terminação por jumper.

Placa de face simples (48 × 36 mm, cobre só embaixo, componentes PTH) que recebe o **chicote do módulo XLR de entrada e saída DMX** e entrega o sinal ao ESP32 por um MAX485 que só escuta.

![Montagem](montagem.svg)

## Conectores: módulo XLR IN/OUT com chicote

O projeto usa o módulo vendido como "Entrada e Saída DMX XLR com Placa e Chicote":

- um par de XLR de painel, com flange quadrada: **macho = DMX IN** e **fêmea = DMX OUT**;
- montado numa plaquinha que liga os dois conectores em paralelo;
- um chicote de 3 fios com conector na ponta.

O que ele resolve:

- **Passagem (THRU) pronta.** IN e OUT já estão ligados pino a pino na plaquinha do módulo. A placa do Ilumina só "pendura" o receptor no barramento e nunca transmite (PRD, seção 6.1, item 5, e critério de pronto 8).
- **Montagem de palco.** O esforço de plugar e puxar o cabo fica na caixa, e não chega à solda.
- **Ligação curta.** Os fios internos têm poucos centímetros, e a impedância deles não importa.

O que conferir **quando o módulo chegar**, antes de ligar qualquer coisa:

1. **Qual fio do chicote vai em cada pino do XLR.** Com o multímetro em continuidade, encoste uma ponta no pino 1 do XLR macho e procure o fio do chicote; repita para os pinos 2 e 3. Não confie na cor dos fios.
2. **Se IN e OUT estão mesmo em paralelo.** O pino 1 do macho deve ter continuidade com o pino 1 da fêmea, e assim também os pinos 2 e 3.
3. **Se o módulo já tem terminação.** Meça a resistência entre os pinos 2 e 3 do XLR com nada ligado. Se der cerca de 120 Ω, o módulo já termina a linha: deixe **JP1 sempre aberto** nesta placa e só use o módulo como último aparelho. Se der circuito aberto ou alguns kΩ, a terminação fica por conta do JP1.
4. **Qual é o conector do chicote.** Se for JST XH (passo 2,5 mm), solde em J1 uma barra macho JST XH de 3 vias (B3B-XH-A), que entra na furação de 2,54 mm. Se for outro modelo, corte o conector e solde os 3 fios direto em J1.

Na caixa, cada XLR pede um recorte para o corpo e dois furos de parafuso na flange. Meça na peça que chegar antes de furar.

## Esquema

```text
  Módulo XLR (IN macho ∥ OUT fêmea)
  chicote ─► J1
            1 comum ──── W1 (fio) ──── GND
            2 D− ──┬─────────────────── B (7) ┐
                   R3 120 Ω                   │
                   JP1 (terminação)           │ U1 MAX485
            3 D+ ──┴─────────────────── A (6) ┘

            ┌───────────────┐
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
  J3: 5V → 5V/VIN do kit ESP32 · RX → GPIO16 · GND → GND
```

- **`/RE` e `DE` em GND:** o receptor fica sempre ligado e o driver sempre desligado. A placa nunca põe sinal na linha.
- **Divisor R1/R2:** o MAX485 trabalha com 5 V, e o RO sai com até 5 V. O divisor leva esse nível a cerca de 3,0 V, porque o GPIO do ESP32 não aceita 5 V.
- **Terminação 120 Ω (R3 + JP1):** coloque o jumper só se o Ilumina for o último aparelho da linha e o OUT ficar vazio. Veja antes o item 3 da conferência do módulo.
- **W1, fio do comum (pino 1) ao GND:** coloque por padrão. Se aparecer ruído por laço de terra, por exemplo com a mesa e o Ilumina em tomadas diferentes, teste sem ele. Esta placa não tem isolação galvânica.
- **Flange metálica do XLR:** não ligue a flange nem uma caixa metálica ao pino 1 ou ao GND da placa.

## Lista de material

| Ref. | Peça | Qtd. |
| --- | --- | --- |
| — | Módulo "Entrada e Saída DMX XLR com Placa e Chicote" | 1 |
| U1 | MAX485 DIP-8 (serve SN75176 ou MAX487; **não** use MAX3485 sem trocar R1/R2) | 1 |
| — | Soquete DIP-8 | 1 |
| R1 | Resistor 2,2 kΩ 1/4 W | 1 |
| R2 | Resistor 3,3 kΩ 1/4 W | 1 |
| R3 | Resistor 120 Ω 1/4 W | 1 |
| C1 | Capacitor cerâmico 100 nF, passo 2,54 mm | 1 |
| J1 | Barra JST XH 3 vias (se o chicote for XH) ou os fios soldados direto | 1 |
| J3 | Barra de pinos 1×3 ou 3 fios soldados direto | 1 |
| JP1 | Barra de pinos 1×2 + jumper | 1 |
| W1 | Fio isolado fino, uns 20 mm | 1 |
| — | Parafusos/espaçadores M3 | 4 |

## Fazer a placa

### Em casa (transferência térmica ou fotossensível)

1. Imprima `cobre-bottom-1x1.svg` em impressora laser, em escala **100%** ("tamanho real", sem "ajustar à página"). **Não espelhe:** a arte já é o lado de baixo visto de cima, que é o certo para transferir no cobre de baixo. Confira com régua: a placa tem 48 × 36 mm.
2. Transfira, corroa (percloreto) e limpe.
3. Fure:
   - 0,8 mm: CI, resistores, C1 e W1;
   - 1,0 mm: J1, J3 e JP1;
   - 3,2 mm: furos de fixação.

   O ponto branco no centro de cada pad marca onde a broca entra.

### Em fábrica (JLCPCB, PCBWay etc.)

Envie `ilumina-dmx-gerber.zip` como placa de **1 camada**, 48 × 36 mm. O zip tem:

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

1. **Componentes baixos primeiro:** R1, R2, R3, C1 e o soquete do U1. O chanfro do soquete fica para cima, e o pino 1 é o pad quadrado.
2. **Depois as barras J1, J3 e JP1, e o fio W1.** W1 vai por cima da placa, do pad ao lado do J1 até o pad entre as colunas do U1.
3. **Ligar o chicote no J1, na ordem medida na conferência do módulo:** pino 1 do XLR no pad quadrado, depois 2 e 3.
4. Encaixe o MAX485 no soquete, com o pino 1 no pad quadrado.

## Ligar ao ESP32

| J3 | Kit ESP32 |
| --- | --- |
| 5V | 5V / VIN |
| RX | GPIO16 |
| GND | GND |

O resto da ligação (relés, fonte) está no [README do projeto](../../README.md).

## Testar antes de ligar na mesa

1. **Sem o CI e sem energia, com multímetro:**
   - continuidade do pino 2 do XLR ao pino 7 do soquete, e do pino 3 do XLR ao pino 6;
   - sem curto entre 2 e 3, entre 5V e GND, nem entre RX e GND (R2 deve medir cerca de 3,3 kΩ).
2. **Com JP1:** entre os pinos 2 e 3 do XLR deve aparecer cerca de 120 Ω, ou cerca de 60 Ω se o módulo também tiver terminação. 60 Ω é terminação dupla: tire o JP1.
3. **Com o CI e 5 V, sem mesa:** RX deve ficar entre 0 e 3,3 V, **nunca acima de 3,3 V**. Sem sinal, o nível pode ficar indefinido. O firmware trata isso como ausência de quadro válido, e os relés ficam abertos.
4. **Com a mesa transmitindo:** com osciloscópio, ou com um analisador lógico em 250 kbaud, o RX mostra os quadros DMX. Quando a recepção DMX do firmware estiver pronta, a página do Ilumina passa a mostrar "Sinal DMX: presente".
5. **Passagem:** um segundo aparelho DMX ligado no OUT continua recebendo a mesa com o Ilumina ligado e com ele desligado.

## Limites desta placa

- **Sem isolação galvânica.** O GND do ESP32, o da fonte dos relés e o comum DMX ficam juntos via W1. Para uma versão mais robusta, use transceptor isolado (ADM2483, ISO3082 ou módulo RS485 isolado).
- **Sem proteção contra surto na linha.** Um TVS bidirecional entre D+/D− e GND, como o SM712, é a melhoria seguinte se a placa for usada em montagens com cabos longos.
- **Sem polarização da linha (fail-safe bias).** Não é exigida pela norma no receptor, e o firmware já ignora ruído sem quadro válido.
