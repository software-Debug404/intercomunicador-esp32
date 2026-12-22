# Montagem na protoboard de 830 pontos

[Início](README.md) · [Mapa em tamanho grande](docs/protoboard.png) · [Guia com bateria](docs/ESP32_com_bateria.pdf) · [Guia por USB](docs/ESP32_por_USB.pdf) · [Firmware](docs/firmware.md)

Monte e confira uma unidade por vez. Para trocar avisos, monte duas e grave [Alcance.ino](Alcance/Alcance.ino) nas duas.

## Peças por unidade

| Quantidade | Componente | Função |
| --- | --- | --- |
| 1 | DOIT ESP32 DevKit V1, WROOM-32 de 30 pinos | Controla o rádio, lê BOOT e sinaliza a recepção. |
| 1 | HW-237, nRF24L01+ PA/LNA | Envia e recebe os pacotes de 2,4 GHz. |
| 1 | Antena de 2 dBi compatível | Rosqueie antes de energizar o rádio. |
| 1 | Adaptador YL-105 com regulador | Recebe 5 V e fornece 3,3 V no soquete de oito contatos. |
| 1 | Protoboard de 830 pontos | Distribui os sinais e a alimentação. |
| 2 + 7 | Dupont macho–macho e macho–fêmea | Fios 1 a 9. Os fêmea–fêmea ficam de reserva. |
| 1 + 1 | Eletrolítico de 100 µF / 25 V e cerâmico de 100 nF (104) | Filtram a entrada de 5 V do adaptador. |
| 1 | Bateria Li-ion 1S de 3,7 V, 2.200 mAh, com proteção | Alimenta a unidade portátil. |
| 1 | B-68 do tipo TP4056, com B± e OUT± separados | Carrega a célula e protege a saída para o conversor. |
| 1 | MT3608 ajustável | Eleva a tensão da bateria para 5,00 V. |
| 3 pares | Cabos de alimentação com conectores isolados | Ligam bateria, carregador, conversor e protoboard. |

Separe também um multímetro, um cabo micro-USB de dados e uma fonte USB de 5 V adequada para o carregador.

## 1. Identificar os furos

Posicione o ESP32 com a USB à esquerda, atravessando a canaleta, com tudo desligado. De cima para baixo, o mapa identifica as fileiras como **J I H G F** e **E D C B A**. Comece em 1 no primeiro furo físico da esquerda. Desconsidere o zero impresso e os trilhos laterais.

- Confira olhando de cima se **VIN está em I1** e **3V3 em A1**. O encaixe vai de I1 a I15 e de A1 a A15. Reserve J para os jumpers.
- A cada coluna, os furos A a E estão interligados. Os furos F a J formam outro grupo. A canaleta separa os dois grupos.
- Se a largura da placa impedir o acesso, encaixe primeiro os jumpers na fileira J e depois assente a placa sem forçar. Se o seu modelo for diferente, confira os pinos pela serigrafia e adapte as coordenadas.

## 2. Alimentação e capacitores

| Fio | Uma ponta | Outra ponta | Cabo |
| --- | --- | --- | --- |
| 1 | J1 (VIN) | A22 | Macho–macho |
| 2 | J2 (GND) | A24 | Macho–macho |
| 3 | E22 | VCC de entrada do YL-105 | Macho–fêmea |
| 4 | E24 | GND de entrada do YL-105 | Macho–fêmea |

Deixe o soquete do rádio vazio. Encaixe o positivo do eletrolítico em **B22** e a perna da faixa negativa em **B24**. O cerâmico vai em **D22 e D24** em qualquer sentido. Deixe a coluna 23 livre e evite contato entre as pernas.

Os capacitores ficam em paralelo na entrada de 5 V. O encaixe direto ocupa o soquete de 3,3 V. Se houver instabilidade, encurte os fios e investigue a alimentação. A [documentação RF24](https://rf24.readthedocs.io/en/latest/md_COMMON__ISSUES.html) recomenda desacoplamento junto ao VCC e GND do rádio. Não force terminais extras no soquete.

Com a bateria e o MT3608 desconectados, ligue somente a USB do ESP32. Meça em tensão contínua, ponta preta em COM e vermelha em V. Verifique cerca de 5 V entre C22 (+) e C24 (−) e cerca de 3,3 V entre VCC e GND do soquete vazio, sem encostar as pontas entre si. Se o VIN não fornecer tensão adequada via USB, interrompa o teste e confira a versão da placa.

## 3. Encaixe do rádio e sinais

Retire o USB. Oriente o [YL-105](https://curtocircuito.com.br/adaptador-para-modulo-nrf24l01.html) com a entrada no canto inferior esquerdo e o soquete à direita. Alinhe o GND quadrado do HW-237 com o GND superior esquerdo do soquete. Os componentes ficam para cima e a antena aponta para a direita. Encaixe os oito pinos e rosqueie a antena antes de religar. **Nunca ligue o VCC do HW-237 diretamente aos 5 V.**

| Fio | Furo e GPIO | Barra central do YL-105 |
| --- | --- | --- |
| 5 | J6 · D27 | CE |
| 6 | J7 · D26 | CSN |
| 7 | J8 · D25 | SCK |
| 8 | J9 · D33 | MO / MOSI |
| 9 | J10 · D32 | MI / MISO |

Use cabos curtos, macho na protoboard e fêmea no adaptador. Deixe IRQ livre. Para o botão opcional, use um contato normalmente aberto entre GPIO 14 e GND. Se não houver LED interno controlável, acompanhe o monitor serial. Para um LED externo, mude `LED_AVISO` para 13 e ligue GPIO 13 → resistor de 470 Ω → ânodo de um LED vermelho, com o cátodo no GND.

## 4. Alimentação por bateria

Antes de passar para a bateria, faça o [teste por USB](docs/firmware.md) e retire o cabo. Mantenha o carregador e o conversor fora da protoboard. Os furos de solda das placas fotografadas não seguram jumpers. Use módulos pré-cabeados ou peça a instalação de fios isolados nas placas. Preserve o conector da bateria e confira a polaridade com multímetro. Nunca solde na célula.

| Fio | Origem | Destino |
| --- | --- | --- |
| 10 | Positivo do conjunto protegido | B+ do B-68 |
| 11 | Negativo do conjunto protegido | B− do B-68 |
| 12 | OUT+ do B-68 | VIN+ do MT3608 |
| 13 | OUT− do B-68 | VIN− do MT3608 |
| 14 | VOUT+ do MT3608 | C22, após medir +5,00 V |
| 15 | VOUT− do MT3608 | C24, GND |

1. Instale um conector bipolar destacável no par 12/13. Mantenha B− separado de OUT−. Use somente a saída protegida do conjunto de bateria.
2. Com ambos os USB fora e 14/15 separados da protoboard e entre si, ligue a bateria ao B-68 e conecte o par 12/13. Meça a saída do MT3608 com o multímetro em tensão contínua. Ajuste o trimpot até obter **+5,00 V estáveis** entre VOUT+ e VOUT−. Sem essa medição, mantenha o conversor fora do circuito.
3. Desconecte o par 12/13. Encaixe 15 em C24 e 14 em C22. Confira os nove jumpers, a polaridade e a antena. Reconecte 12/13 por último. Se houver queda de tensão, aquecimento excessivo ou reinícios, interrompa o uso e procure a causa.
4. Para mudar de modo, desligue a fonte em uso e desconecte 12/13 antes de mover 14/15.

| Modo | Par 12/13 | Par 14/15 | USB do ESP32 | USB do B-68 |
| --- | --- | --- | --- | --- |
| Portátil | Conectado | C22 e C24 | Fora | Fora |
| Programar ou monitorar | Desconectado | Fora e isolado | Cabo de dados | Fora |
| Recarregar | Desconectado | Fora e isolado | Fora | Fonte USB de 5 V |

Antes de carregar, confirme a compatibilidade da célula protegida com a tensão final de **4,2 V** e a corrente de carga configurada no B-68. A capacidade em mAh não define essa corrente. Supervisione a recarga em superfície não inflamável. Não use bateria danificada ou inchada. Mantenha o circuito consumidor desligado durante a recarga.

Consulte os [limites de baterias Li-ion](https://learn.adafruit.com/li-ion-and-lipoly-batteries/protection-circuitry), os [terminais B e OUT](https://www.huinfinito.com.br/modulos/1847-modulo-carregador-de-bateria-litio-tp4056-v2-microusb.html), o [ajuste do MT3608](https://shillehtek.com/blogs/shillehtek-product-manuals/mt3608-dc-dc-step-up-boost-converter-2a-adjustable-power-module-manual) e a [nota da Microchip sobre carga e consumo simultâneos](https://ww1.microchip.com/downloads/aemDocuments/documents/OTH/ApplicationNotes/ApplicationNotes/01149c.pdf#page=5).
