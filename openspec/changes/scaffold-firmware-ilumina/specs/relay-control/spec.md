# Spec Delta

## Purpose

Define como cada canal do Ilumina decide abrir ou fechar seu relé a partir dos slots DMX, do limiar e do estado do sinal, garantindo bobina desenergizada em toda situação de dúvida.

## ADDED Requirements

### Requirement: Pedido de estado por limiar
Com sinal presente e slot presente, o sistema SHALL pedir relé ligado quando o valor do slot for maior ou igual ao limiar `L` e relé desligado quando for menor.

#### Scenario: Valor igual ao limiar pede ligado
- **WHEN** `L = 128` e o slot do canal chega com valor 128
- **THEN** o pedido para o canal é ligado

#### Scenario: Valor logo abaixo do limiar pede desligado
- **WHEN** `L = 128` e o slot do canal chega com valor 127
- **THEN** o pedido para o canal é desligado

### Requirement: Confirmação de dois quadros
O relé SHALL mudar de estado só quando dois quadros válidos consecutivos pedirem o mesmo estado novo. Um pedido isolado diferente do estado atual MUST NOT mudar o relé.

#### Scenario: Ligar depois de dois quadros
- **WHEN** o relé está desligado e dois quadros consecutivos trazem o slot com valor `≥ L`
- **THEN** o relé liga ao processar o segundo quadro, e não antes

#### Scenario: Oscilação em cima do limiar
- **WHEN** o relé está desligado e os quadros alternam valores `L` e `L − 1`
- **THEN** o relé permanece desligado em todos os quadros

#### Scenario: Pedido isolado é descartado
- **WHEN** o relé está desligado, um quadro pede ligado e o seguinte pede desligado
- **THEN** o relé nunca liga, e um novo pedido de ligado precisa de dois quadros outra vez

### Requirement: Abertura forçada imediata
O sistema SHALL abrir o relé no mesmo instante, sem esperar dois quadros, na partida, na perda de sinal, no restore de fábrica e quando o canal deixa de ter slot atribuído.

#### Scenario: Perda de sinal
- **WHEN** um relé está ligado e o sinal é declarado ausente
- **THEN** o relé abre na mesma chamada, e a confirmação pendente é descartada

#### Scenario: Nenhum fechamento sem sinal
- **WHEN** o sinal está ausente e o último valor recebido está acima do limiar
- **THEN** o relé permanece aberto

### Requirement: Slot ausente abre o canal
Quando um quadro válido não trouxer o slot de um canal, o sistema SHALL abrir aquele relé de imediato. Os demais canais SHALL seguir o limiar normalmente.

#### Scenario: Universo curto
- **WHEN** `A = 1`, `N = 4`, os relés 3 e 4 estão ligados e chega um quadro válido com 2 slots
- **THEN** os relés 3 e 4 abrem de imediato e os relés 1 e 2 seguem os slots 1 e 2

### Requirement: Canal fora de N abre o relé
Ao reduzir `N` ou mover `A`, o sistema SHALL abrir de imediato todo relé que deixar de ter slot atribuído.

#### Scenario: Redução de N
- **WHEN** `N = 4` com os quatro relés ligados e `N` passa a 2
- **THEN** os relés 3 e 4 abrem de imediato e os relés 1 e 2 mantêm o estado

### Requirement: Polaridade por saída
Cada saída do mapa de pinos SHALL declarar se é ativa em nível baixo ou alto. O padrão das 8 saídas da v1 é ativo em nível baixo. O estado lógico desligado SHALL sempre produzir o nível que desenergiza a bobina.

#### Scenario: Saída ativa em nível baixo
- **WHEN** uma saída ativa em nível baixo recebe o estado lógico desligado
- **THEN** o nível elétrico escrito no pino é alto

#### Scenario: Saída ativa em nível alto
- **WHEN** uma saída ativa em nível alto recebe o estado lógico desligado
- **THEN** o nível elétrico escrito no pino é baixo

### Requirement: Partida segura dos pinos
Na inicialização, o sistema SHALL escrever o nível de desligado de cada saída antes de configurá-la como saída. Nenhum pino do mapa MUST passar pelo nível de ligado durante o boot do aplicativo.

#### Scenario: Ordem de inicialização
- **WHEN** o firmware inicializa as saídas de relé
- **THEN** para cada pino, a escrita do nível de desligado acontece antes da configuração do pino como saída

#### Scenario: Estado após a partida
- **WHEN** o firmware termina a partida e ainda não chegou nenhum quadro válido
- **THEN** todos os relés do mapa estão desligados
