# PRD — Ilumina

Receptor DMX512 em ESP32 que liga e desliga relés de contato seco para luz de apresentações teatrais pequenas.

Data: 14 de dezembro de 2026  
Estado: decisões de produto fechadas; pronto para revisão antes do plano de implementação.

## 1. Resumo

O Ilumina é um aparelho de luz (fixture) no universo DMX512. Uma controladora DMX manda os níveis. A placa ESP32 lê os slots a partir de um endereço base e fecha ou abre cada relé. Não dimeriza. Não repete o sinal para outros aparelhos. Não escolhe a lâmpada: o relé é contato seco, e a carga fica fora do firmware.

O operador define endereço, quantidade de canais e limiar numa página web servida pela própria placa, sem regravar o firmware no meio da montagem.

## 2. Problema

Quem ilumina uma apresentação pequena precisa acender e apagar pontos de luz a partir da mesa que já controla o resto do espetáculo. Uma mesa DMX512 fala um protocolo de 512 slots por universo. Um módulo de relé comum não entende esse protocolo. O buraco é um firmware que receba DMX, guarde o endereço do aparelho e traduza cada slot em ligado ou desligado.

## 3. Quem usa e em que momento

Operador de luz ou técnico da montagem, em sala pequena, escola, grupo amador ou apresentação de bolso. A mesa DMX já existe. A pessoa pluga o cabo no Ilumina, abre o Wi-Fi da placa, grava o endereço combinado com o mapa de luz e volta para a mesa.

Sucesso para essa pessoa: o fader do canal certo acende o ponto certo, o fader em zero apaga, e um cabo solto não deixa relé fechado.

## 4. Decisões fechadas

| Tema | Decisão |
| --- | --- |
| Papel no DMX | Receptor (fixture). Lê o universo e aciona relés. |
| Saídas | Quantidade de canais configurável, limitada pelo mapa de pinos compilado na versão. |
| Endereço | Página web no Wi-Fi do ESP32. Valor gravado na própria placa. |
| Nível do canal | Liga se o valor do slot for maior ou igual ao limiar. Desliga se for menor. |
| Limiar | Padrão 128. Ajustável de 1 a 255 na mesma página. |
| Carga | Fora do firmware. O produto entrega contato seco. |
| Módulo de relé | Módulo pronto de 1 canal, 5 V, entrada `IN` ativa em nível baixo, terminais NA/COM/NF (Loxen “Módulo Relé 5v”, relé FL-3FF-S-Z ou equivalente). Um módulo por canal. Ver seção 9.1. |
| Contato usado | COM + NA. Relé desligado = circuito da carga aberto. NF não é usado na v1. |
| Sinal DMX ausente | Abre todos os relés. |
| Modo Wi-Fi da v1 | A placa cria a rede (ponto de acesso). Não depende do Wi-Fi do teatro. |
| Projeto de software | PlatformIO, módulos separados (DMX, relés, configuração, página). Ver seção 8. |

## 5. Escopo da primeira versão

Entra:

- Recepção DMX512-A apenas, um universo, só escuta.
- Start code `0x00` (dados de dimmer). Outros start codes são ignorados.
- Endereço base persistente, canais consecutivos a partir dele.
- Página web para endereço, quantidade de canais, limiar e senha do Wi-Fi.
- Persistência dessas configurações.
- Relés desligados na partida e quando o sinal some.
- Mapa de pinos no firmware, com nível ativo de cada saída. O padrão da v1 é ativo em nível baixo, que é o caso do módulo de relé escolhido (seção 9.1).

Não entra:

- Dimerização, PWM, TRIAC ou LED driver.
- RDM, Art-Net, sACN ou outro protocolo além de DMX512 no fio.
- Repetidor, splitter ou transmissão no barramento DMX.
- Escolha, dimerização ou proteção da carga (LED, 127 V ou 220 V).
- Aplicativo de celular nativo.
- Vários universos ou várias placas gerenciadas por uma única página.

## 6. Requisitos funcionais

### 6.1 Recepção

1. A UART do ESP32 recebe DMX512: 250 kbaud, 8 bits, sem paridade, 2 stop bits, com detecção de break em hardware. Sem bit-bang.
2. Um quadro vale quando o break e o mark-after-break são reconhecidos e o start code é `0x00`.
3. O quadro pode trazer de 1 a 512 slots. Slot 1 é o primeiro byte depois do start code.
4. Start code diferente de `0x00` não atualiza relé e não renova o prazo de sinal presente.
5. O transceptor RS485 fica travado em recepção (driver desligado). A placa não dirige a linha DMX.

### 6.2 Endereço e canais

6. O endereço base `A` é um inteiro persistente. Na configuração de fábrica, `A = 1`.
7. A quantidade de canais `N` é um inteiro persistente. De fábrica, `N = 4`. O máximo é o tamanho do mapa de pinos desta compilação. Na v1 esse máximo é 8.
8. O canal local `i` (de 1 a `N`) lê o slot `A + i - 1`.
9. `A` só é aceito se todos os `N` slots couberem no universo: `1 ≤ A ≤ 512 − N + 1`. Valor fora dessa faixa é recusado, e a configuração anterior permanece.
10. Se o quadro válido não trouxer o slot de um canal, aquele relé abre.
11. Ao reduzir `N` ou mover `A`, todo relé que deixe de ter slot atribuído abre na hora.

### 6.3 Limiar

12. Limiar `L` persistente, de 1 a 255. De fábrica, `L = 128`.
13. Com sinal presente e slot presente: valor `≥ L` pede relé ligado; valor `< L` pede relé desligado.
14. O relé só muda de estado quando dois quadros válidos consecutivos pedem o mesmo estado novo. Isso evita que um valor oscilando em cima do limiar fique batendo o contato. Não é um modo extra de pisca: continua sendo liga/desliga por limiar.

### 6.4 Perda de sinal e partida

15. Cada quadro válido com start code `0x00` renova o prazo de sinal presente.
16. Se passar 1 segundo sem quadro válido, o sinal é dado como ausente e todos os relés abrem nesse instante. O prazo é 1 segundo porque o DMX512-A permite que a controladora repita o universo só uma vez por segundo; uma janela menor apagaria o palco com mesa lenta, porém dentro da norma.
17. Enquanto o sinal estiver ausente, nenhum relé fecha, mesmo que o último valor recebido esteja acima do limiar.
18. Na partida, antes do primeiro quadro válido, todos os relés ficam abertos.
19. A volta do sinal não restaura um estado antigo: os relés seguem os slots do quadro novo, com a regra dos dois quadros para mudar.

### 6.5 Configuração web

20. A placa sobe um ponto de acesso WPA2.
    - SSID: `Ilumina-` + os quatro últimos dígitos hexadecimais do MAC (exemplo: `Ilumina-A1B2`).
    - Senha de fábrica: `ilumina123`.
    - IP fixo: `192.168.4.1`. Página em `http://192.168.4.1/`.
21. A página, em português, mostra:
    - sinal DMX presente ou ausente;
    - endereço, `N` e limiar atuais;
    - valor atual de cada slot usado e o estado pedido de cada relé.
22. A página permite gravar endereço, `N`, limiar e uma senha nova do Wi-Fi (mínimo 8 caracteres).
23. Gravar endereço, `N` ou limiar aplica no próximo quadro, sem reboot. A senha nova do Wi-Fi vale na conexão seguinte; a página avisa que o cliente atual cai ao trocar a senha. Reiniciar o ponto de acesso não conta como perda de DMX. A recepção DMX não espera a página.
24. A página tem a ação "Restaurar padrão de fábrica": endereço 1, 4 canais, limiar 128, senha `ilumina123`. Os relés abrem até o próximo quadro que mande fechar.
25. Um botão físico em GPIO33 (para GND, pull-up interno), segurado por 5 segundos com o firmware já rodando, faz o mesmo restore. Segurar esse pino durante o reset elétrico não é o procedimento: GPIO33 não é pino de strap, e o restore só conta depois que o aplicativo subiu.
26. Esquecer a senha se resolve pelo botão. Não há conta de usuário além da senha do Wi-Fi.

### 6.6 Persistência

27. Endereço, `N`, limiar e senha do Wi-Fi ficam na NVS do ESP32 e sobrevivem a queda de energia.
28. Falha ao ler a NVS cai no padrão de fábrica e abre os relés. A placa continua recebendo DMX no endereço 1.

## 7. Requisitos não funcionais

- A tarefa de DMX tem prioridade sobre o servidor web. Atender a página não pode atrasar a leitura do quadro a ponto de declarar perda de sinal com a mesa transmitindo.
- "Relé desligado" significa bobina sem energia e contato COM–NA aberto. O mapa de pinos guarda se a entrada é ativa em nível baixo (padrão da v1, módulo da seção 9.1) ou alto. O estado lógico desligado sempre desenergiza a bobina.
- O GPIO não alimenta a bobina. Ele aciona a entrada `IN` do módulo de relé, que já tem transistor, diodo de roda-livre e LED indicador.
- Na inicialização, o firmware escreve o nível de desligado (alto, no padrão da v1) no registrador de saída antes de configurar o pino como saída. Nenhum pino do mapa pode passar por nível baixo durante o boot do aplicativo.
- O tempo de comutação do relé (5 a 10 ms) é desprezível diante do quadro DMX e do prazo de 1 s; o firmware não compensa esse atraso.
- A página responde em rede local no ponto de acesso. Não há nuvem.
- Log pela serial de depuração pode existir no desenvolvimento. A versão de uso não precisa de computador ligado.

## 8. Arquitetura

Três caminhos foram considerados:

1. **GPIO direto, sem camada.** Cada pino é uma constante no loop. Entrega rápido e prende a quantidade de canais ao desenho do dia em que o código foi escrito.
2. **Mapa de pinos compilado e quantidade persistida.** O firmware conhece no máximo 8 saídas, cada uma com GPIO e polaridade. `N` gravado na placa escolhe quantas delas entram no universo. DMX, relés, NVS e página são módulos com uma função clara cada. Recomendado, e é o caminho deste PRD.
3. **Expansor I2C ou shift register desde a v1.** Cabe em 16 relés ou mais, e exige um hardware que ainda não foi escolhido. Fica fora até existir placa que precise disso. O mapa de pinos da opção 2 é o lugar onde esse hardware entra depois, sem mudar a regra de endereço e limiar.

Módulos:

| Módulo | Função | Depende de |
| --- | --- | --- |
| `DmxReceiver` | Quadro DMX, start code, prazo de 1 s, lista de slots recebidos | UART e RS485 em recepção |
| `RelayBank` | Aplica limiar, confirmação de dois quadros, força tudo aberto, respeita polaridade | Mapa de pinos e GPIO |
| `ConfigStore` | Lê e grava endereço, `N`, limiar e senha; restaura padrão | NVS |
| `WebConfig` | Ponto de acesso e página | `ConfigStore`; lê estado de DMX e relés |
| `App` | Liga os módulos e, a cada quadro ou a cada perda de sinal, chama o `RelayBank` | Os quatro acima |

Fluxo:

1. RS485 em recepção entrega o fio à UART.
2. `DmxReceiver` publica o último quadro válido ou o evento "sinal ausente".
3. `App` pede ao `RelayBank` o estado de cada canal `i` com o slot `A + i - 1`.
4. Sem sinal, ou sem esse slot no quadro, o pedido é abrir.
5. `RelayBank` só troca o GPIO depois de dois pedidos iguais, exceto na abertura forçada (partida, perda de sinal, restore, canal que saiu do mapa). Abertura forçada é imediata.
6. A página lê esse estado e, ao gravar, atualiza o `ConfigStore`. O próximo quadro já usa o endereço novo.

## 9. Hardware assumido na v1

Ainda não há placa própria. O firmware da v1 assume kit de desenvolvimento ESP32 mais módulos prontos:

- Transceptor RS485 half-duplex (MAX485, SP3485 ou equivalente). Pino RO na UART de recepção. Pinos DE e /RE amarrados de forma que o driver fique desligado o tempo todo.
- ESP32-WROOM (sem PSRAM). UART2, RX no GPIO16. Em módulos WROVER o GPIO16 vai para a PSRAM e este mapa não serve. TX do DMX não é usado.
- Até 8 módulos de relé de 1 canal (seção 9.1), entradas `IN` nos GPIO 13, 14, 17, 18, 19, 21, 22 e 23, nessa ordem de canal. Polaridade padrão: ativo em nível baixo.
- Botão de restore no GPIO33 para GND.
- Pinos de strap (GPIO 0, 2, 5, 12, 15), UART0 (GPIO 1 e 3) e os pinos de flash ficam fora do mapa de relé.

Trocar um GPIO é mudança no mapa de pinos, não na regra DMX.

### 9.1 Módulo de relé

Módulo escolhido: relé 5 V de 1 canal vendido como “Módulo Relé 5v Loxen para Arduino, ESP32 e Raspberry” (relé FL-3FF-S-Z ou equivalente). Características que o PRD usa:

| Item | Valor |
| --- | --- |
| Alimentação (`VCC`) | 5 V DC. A bobina precisa ser de 5 V: conferir a marcação no relé (`05VDC`) na compra, porque o mesmo módulo é vendido com bobina de 12 V. |
| Entrada (`IN`) | Ativa em nível baixo: `LOW` energiza a bobina, `HIGH` desliga. |
| Pinos de controle | `IN`, `GND`, `VCC`. |
| Contatos | `NA` (normalmente aberto), `COM` (comum), `NF` (normalmente fechado). Capacidade nominal impressa: 10 A 250 VAC / 30 VDC. |
| Sinalização | LED no módulo acende com a bobina energizada. |
| Tempo de resposta | 5 a 10 ms. |

Ligação de cada canal:

| Módulo | Liga em |
| --- | --- |
| `VCC` | 5 V da fonte de relés |
| `GND` | GND comum (fonte de relés e ESP32) |
| `IN` | GPIO do canal no mapa de pinos |
| `COM` + `NA` | Circuito da carga (contato seco, fora do firmware) |
| `NF` | Sem uso na v1 |

Consequências para o projeto:

- **Lógica 3,3 V contra módulo de 5 V.** O ESP32 só leva `IN` a 3,3 V no estado alto. Em parte desses módulos (transistor PNP com emissor em 5 V), 3,3 V não basta para cortar a bobina, e o relé fica sempre ligado. Antes de fechar a lista de compras, o critério de pronto 9 (seção 13) precisa passar com o módulo real. Se não passar, cada canal ganha um driver (transistor NPN ou buffer com saída em 5 V, como 74HCT); se esse driver inverter o sinal, a polaridade do canal no mapa de pinos passa a ativo em nível alto. A regra DMX não muda.
- **Sem isolação galvânica.** O módulo não tem optoacoplador. O GND do ESP32 e o da bobina são o mesmo. A isolação entre a carga e a eletrônica é a do próprio relé.
- **Fonte dos relés.** Cada bobina consome perto de 70–90 mA em 5 V; 8 canais ligados somam cerca de 0,7 A. Os relés ficam numa fonte de 5 V de pelo menos 1 A, separada do regulador de 3,3 V do kit ESP32, com GND comum. A porta USB do computador não alimenta os 8 relés.
- **Partida.** Até o firmware configurar os pinos, os GPIO do mapa ficam em entrada (alta impedância). O módulo não pode energizar a bobina com `IN` flutuando; isso é verificado no critério de pronto 10. Se energizar, cada `IN` recebe um resistor de pull-up para o nível de desligado.

Conector e malha do DMX (XLR de 5 ou 3 pinos, pino 1 malha, pino 2 Data−, pino 3 Data+) são instalação elétrica do aparelho. O firmware não configura pino de conector.

## 10. Personalidade DMX

Nome: Ilumina.  
Footprint: `N` canais consecutivos a partir de `A`.  
Cada canal: 0 a `L − 1` desligado, `L` a 255 ligado. Com o padrão de fábrica, 0–127 desligado e 128–255 ligado.

Exemplo de fábrica (`A = 1`, `N = 4`, `L = 128`):

| Canal do aparelho | Slot DMX | Relé |
| --- | --- | --- |
| 1 | 1 | GPIO 13 |
| 2 | 2 | GPIO 14 |
| 3 | 3 | GPIO 17 |
| 4 | 4 | GPIO 18 |

Exemplo de mapa (`A = 100`, `N = 4`): slots 100, 101, 102 e 103.

## 11. Falhas

| Situação | Comportamento |
| --- | --- |
| Energia acaba e volta | Relés abertos até o primeiro par de quadros que peça fechar. Configuração antiga continua valendo. |
| Cabo DMX desconectado | Em até 1 s, todos os relés abrem e ficam abertos. |
| Mesa envia universo curto | Slot faltante abre o relé daquele canal. Os slots presentes seguem o limiar. |
| Endereço inválido na página | Gravação recusada. Página explica a faixa `1 … 512 − N + 1`. |
| NVS corrompida | Padrão de fábrica e relés abertos. |
| Wi-Fi cai ou ninguém conecta | DMX e relés continuam com a última configuração gravada. |

## 12. Segurança do aparelho

O firmware modela contato seco e o estado desenergizado. Não descreve ligação de rede elétrica, não calcula corrente de lâmpada e não autoriza 127 V ou 220 V na placa.

A capacidade impressa no relé (10 A 250 VAC) é a do componente, não uma autorização de uso do módulo em rede. Módulos baratos desse tipo têm trilhas e bornes finos e pouca distância entre o lado de rede e o lado de 5 V. Se alguém usar o contato para comutar rede, isso é instalação elétrica fora deste produto e precisa de componente, caixa fechada, proteção e pessoa habilitados para essa tensão. O comportamento que o firmware garante, e que importa nessa decisão, é: na partida, na perda de DMX e no restore, a bobina fica sem energia e o contato COM–NA fica aberto. A carga não deve ser ligada em NF, que fecha justamente nesses casos.

O ponto de acesso tem senha. Quem está no alcance do rádio consegue tentar entrar na rede da placa; por isso a senha de fábrica deve ser trocada na montagem, e o restore físico existe para recuperar a senha sem abrir o universo DMX para escrita.

## 13. Critérios de pronto

A v1 está pronta quando todos os itens abaixo acontecem num ESP32 real, com transceptor RS485 e pelo menos um módulo de relé, diante de uma controladora ou interface DMX512:

1. Com `A = 1` e `L = 128`, slot 1 em 0 deixa o relé 1 aberto; slot 1 em 128 ou mais, mantido por dois quadros, fecha o relé 1.
2. Com `N = 4` e `A = 100`, os slots 100–103 comandam os quatro primeiros pinos do mapa, e o slot 99 não comanda nenhum deles.
3. A página recusa `A = 510` quando `N = 4` e aceita `A = 509`.
4. Desligar o transmissor DMX abre todos os relés em até 1 segundo, e eles não fecham de novo até voltar quadro válido.
5. Cortar a energia e ligar de novo preserva endereço, `N`, limiar e senha. Os relés nascem abertos.
6. Restaurar pelo botão (5 s) e pela página volta ao padrão de fábrica.
7. Com a mesa transmitindo um universo cheio em ritmo normal (várias vezes por segundo), abrir a página e gravar o endereço não faz o firmware declarar perda de sinal.
8. O barramento DMX, medido ou observado por outro fixture no mesmo cabo, não é dirigido pela placa (recepção apenas).
9. Com o módulo de relé da seção 9.1 ligado direto ao GPIO, o nível alto de 3,3 V desliga a bobina (LED do módulo apagado, COM–NA aberto medido com multímetro) e o nível baixo liga. Se falhar, o driver da seção 9.1 entra e o teste é repetido com ele.
10. Do reset até o primeiro quadro válido, nenhum dos módulos de relé acende o LED nem fecha COM–NA, inclusive no instante em que a energia é ligada.

## 14. Como testar

- Fonte DMX conhecida: mesa, interface USB-DMX ou gerador que permita fixar slot e derrubar o transmissor.
- Caso de borda do endereço: `A = 1` e `A = 512 − N + 1`, mais uma tentativa inválida.
- Universo curto: quadro com menos slots que `A + N − 1`.
- Limiar: `L − 1` abre, `L` fecha, depois de dois quadros.
- Oscilação: valores alternando `L − 1` e `L` a cada quadro não podem deixar o relé batendo.
- Perda de sinal: parar o transmissor e medir o tempo até abrir (teto de 1 s).
- Partida a frio com a mesa já no ar e com a mesa muda.
- Restore pela página e pelo GPIO33.
- Módulo de relé: medir COM–NA com multímetro em cada estado, com `IN` em 3,3 V, em 0 V e flutuando (ESP32 em reset).
- Segundo aparelho DMX no mesmo cabo continua recebendo a mesa enquanto o Ilumina está ligado.

## 15. Evolução que este PRD não compromete

Quando houver placa definida, o mapa de pinos pode crescer ou passar a um expansor. A regra de endereço, limiar, perda de sinal em 1 s e contato seco permanece. RDM e repetidor de linha só entram com um PRD novo: mudam o papel elétrico no barramento (a placa passaria a transmitir).
