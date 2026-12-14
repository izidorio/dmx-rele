# Spec Delta

## Purpose

Define a configuração persistente do Ilumina: endereço base, quantidade de canais, limiar e senha do Wi-Fi. Cobre também as faixas válidas, o padrão de fábrica e como cada canal local encontra seu slot DMX.

## ADDED Requirements

### Requirement: Padrão de fábrica
A configuração de fábrica SHALL ser endereço `A = 1`, `N = 4` canais, limiar `L = 128` e senha do Wi-Fi `ilumina123`.

#### Scenario: Primeira partida
- **WHEN** a placa liga sem configuração gravada
- **THEN** a configuração em uso é `A = 1`, `N = 4`, `L = 128` e senha `ilumina123`

### Requirement: Faixa da quantidade de canais
`N` SHALL estar entre 1 e o tamanho do mapa de pinos da compilação, que na v1 é 8. Valor fora da faixa SHALL ser recusado, e a configuração anterior permanece.

#### Scenario: N acima do mapa
- **WHEN** a gravação pede `N = 9` com mapa de 8 saídas
- **THEN** a gravação é recusada e `N` continua com o valor anterior

#### Scenario: N zero
- **WHEN** a gravação pede `N = 0`
- **THEN** a gravação é recusada

### Requirement: Faixa do endereço
O endereço `A` SHALL ser aceito só se todos os `N` slots couberem no universo: `1 ≤ A ≤ 512 − N + 1`. Valor fora da faixa SHALL ser recusado, e a configuração anterior permanece.

#### Scenario: Último endereço válido
- **WHEN** `N = 4` e a gravação pede `A = 509`
- **THEN** a gravação é aceita

#### Scenario: Endereço que estoura o universo
- **WHEN** `N = 4` e a gravação pede `A = 510`
- **THEN** a gravação é recusada e `A` continua com o valor anterior

#### Scenario: Endereço zero
- **WHEN** a gravação pede `A = 0`
- **THEN** a gravação é recusada

### Requirement: Faixa do limiar
O limiar `L` SHALL estar entre 1 e 255. Valor fora da faixa SHALL ser recusado, e a configuração anterior permanece.

#### Scenario: Limiar zero
- **WHEN** a gravação pede `L = 0`
- **THEN** a gravação é recusada

#### Scenario: Limiar no topo
- **WHEN** a gravação pede `L = 255`
- **THEN** a gravação é aceita

### Requirement: Tamanho da senha do Wi-Fi
A senha do Wi-Fi SHALL ter de 8 a 63 caracteres, a faixa aceita pelo WPA2-PSK. Senha fora da faixa SHALL ser recusada, e a senha anterior permanece.

#### Scenario: Senha curta
- **WHEN** a gravação pede a senha `1234567`
- **THEN** a gravação é recusada

### Requirement: Mapeamento canal para slot
O canal local `i`, de 1 a `N`, SHALL ler o slot DMX `A + i − 1`. Slots fora dessa faixa MUST NOT comandar nenhum relé.

#### Scenario: Endereço 100
- **WHEN** `A = 100` e `N = 4`
- **THEN** os canais 1 a 4 leem os slots 100, 101, 102 e 103, e o slot 99 não comanda nenhum canal

### Requirement: Persistência
Endereço, `N`, limiar e senha SHALL ficar gravados na memória não volátil da placa e sobreviver à queda de energia.

#### Scenario: Religar a placa
- **WHEN** a configuração `A = 100`, `N = 2`, `L = 200` é gravada e a energia é cortada e religada
- **THEN** a configuração em uso depois da partida é `A = 100`, `N = 2`, `L = 200`

### Requirement: Falha de leitura cai no padrão
Se a leitura da configuração gravada falhar ou trouxer valores fora das faixas, o sistema SHALL usar o padrão de fábrica e continuar funcionando.

#### Scenario: Configuração gravada inválida
- **WHEN** a memória não volátil devolve `A = 600`
- **THEN** a configuração em uso é o padrão de fábrica
