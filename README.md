# Intercomunicador de avisos com ESP32

Dois ESP32 trocam avisos por rádio nRF24L01+ PA/LNA. Um toque em **BOOT** envia um aviso. A outra unidade informa a chegada pela serial e aciona o GPIO 2 por um segundo. Os dois pontos usam o mesmo programa e podem enviar e receber. O projeto transmite sinais, sem áudio.

O rádio inicia na potência mínima. **Aguarde um segundo entre envios na mesma placa.** Pedidos antecipados são descartados, inclusive se o envio anterior falhou. A placa continua recebendo avisos durante o intervalo.

**[Guia com bateria (PDF)](docs/ESP32_com_bateria.pdf)** · [Somente USB (PDF)](docs/ESP32_por_USB.pdf) · [Peças e ligações](Montagem.md) · [Programação e testes](docs/firmware.md)

[![Mapa fotográfico dos nove jumpers, capacitores e seis fios de alimentação do ESP32 com a bateria, B-68 e MT3608](docs/protoboard.png)](docs/protoboard.png)

> **Antes de ligar**<br>
> O mapa usa uma fonte por vez. Para conectar o computador, desligue o conjunto, desconecte o plugue dos fios 12 e 13 e retire e isole os fios 14 e 15 de C22 e C24. Para usar a bateria, retire os dois USB e confira **5,00 V** na saída do MT3608 sem carga. Nunca aplique 5 V diretamente ao rádio.

## Por onde começar

1. **Uma placa e um cabo USB de dados.** Abra [ESP32.code-workspace](ESP32.code-workspace) no VS Code. Use [TesteUSB.ino](TesteUSB/TesteUSB.ino) com o ESP32 sozinho. A 115200 baud, envie `S` e confira a resposta `S recebido pelo ESP32.`
2. **Uma placa e um rádio.** Siga o [mapa dos nove jumpers](docs/ESP32_por_USB.pdf). Confira a alimentação antes de encaixar o HW-237 no YL-105. Rosqueie a antena. Grave [Alcance.ino](Alcance/Alcance.ino) e procure `Radio local OK`.
3. **Duas unidades.** Grave o mesmo `Alcance.ino` nas duas. Confira `BANCADA | PA_MIN` em cada monitor. Envie `S` de um lado e verifique a confirmação e a recepção. Aguarde um segundo e envie `T` para testar com 20 amostras. Veja [como interpretar o teste](docs/firmware.md).
4. **Uso portátil.** Depois do teste USB, siga as páginas 5 e 6 do [guia da bateria](docs/ESP32_com_bateria.pdf). As placas B-68 e MT3608 precisam de fios ou conectores instalados.

## Ambiente de desenvolvimento

O projeto usa **DOIT ESP32 DEVKIT V1** de 30 pinos, Arduino CLI 1.6.1, núcleo ESP32 3.3.13 e RF24 1.6.2. As tarefas da pasta `.vscode` foram preparadas para macOS com Python 3. O código Arduino também pode ser compilado pela linha de comando.

### Instalação em outro computador

Instale [Git](https://git-scm.com/downloads), [VS Code](https://code.visualstudio.com/), a extensão [C/C++](https://marketplace.visualstudio.com/items?itemName=ms-vscode.cpptools) e [Arduino CLI](https://arduino.github.io/arduino-cli/latest/installation/). Em um terminal compatível com Bash ou Zsh, execute uma vez o procedimento abaixo. A URL é a do [índice estável da Espressif](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html).

```sh
git clone https://github.com/software-Debug404/intercomunicador-esp32.git
cd intercomunicador-esp32
indice=https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index --additional-urls "$indice"
arduino-cli core install esp32:esp32@3.3.13 --additional-urls "$indice"
arduino-cli lib update-index
arduino-cli lib install RF24@1.6.2
```

Para compilar sem conectar a placa, execute estes comandos na raiz do projeto.

```sh
arduino-cli compile --fqbn esp32:esp32:esp32doit-devkit-v1:UploadSpeed=115200 TesteUSB
arduino-cli compile --fqbn esp32:esp32:esp32doit-devkit-v1:UploadSpeed=115200 Alcance
```

Para testar a lógica dos três programas de rádio sem conectar as placas, execute [`./tests/testar.sh`](tests/testar.sh) na raiz do projeto com um compilador C++17. A simulação verifica os intervalos, o botão, a recepção, as falhas e o cancelamento de séries. O alcance e a interferência precisam de medições físicas.

### Atalhos e tarefas no VS Code

Abra o espaço de trabalho e use **Terminal → Executar Tarefa**. Na primeira execução, escolha **ESP32 · Verificar os dois programas** para gerar o arquivo local de autocompletar. A seleção de porta é automática com uma placa USB. Se houver várias, escolha no terminal.

| Tarefa com prefixo ESP32 | Resultado |
| --- | --- |
| Abrir guia com bateria | Mostra no VS Code o PDF de seis páginas com a bateria, o B-68 e o MT3608. |
| Abrir guia por USB | Mostra no VS Code o PDF de quatro páginas para o teste com alimentação USB. |
| Verificar os dois programas | Compila os dois programas e atualiza o IntelliSense, sem gravar. |
| Compilar arquivo aberto | Compila `TesteUSB.ino` ou `Alcance.ino` com **⌘⇧B**. |
| Gravar TesteUSB e abrir monitor | Substitui o programa por um teste da serial e do botão BOOT. |
| Gravar Alcance e abrir monitor | Grava o programa de rádio na placa escolhida. |
| Monitor serial | Mostra as mensagens do programa já instalado a 115200 baud. |
| Listar portas USB | Ajuda a localizar a placa pelo cabo de dados. |

Encerre o monitor com **Ctrl+C** antes de gravar outra vez. Se a gravação travar em `Connecting`, mantenha BOOT pressionado até começar o envio. Depois solte BOOT. Use EN para reiniciar.

## O que foi verificado

O teste físico da USB confirmou mensagens periódicas e respostas ao comando `S`, inclusive após reiniciar. Os programas foram compilados para o perfil DOIT. O circuito da bateria e o enlace entre dois rádios ainda precisam ser validados em bancada. **A distância de 1 km é uma meta de teste.** Use a potência e a frequência permitidas para o módulo e a antena no local.

O endereço do rádio identifica o par. Os pacotes não têm autenticação nem sigilo. Use o protótipo para avisos não críticos.

## Versões anteriores

Os programas abaixo ficam disponíveis para consulta. Para montar o circuito desta página, use **Alcance** nas duas unidades.

| Programa | Taxa | CE / CSN | SCK / MOSI / MISO | Botão opcional |
| --- | --- | --- | --- | --- |
| [Alcance](Alcance/Alcance.ino) | 250 kbps | 27 / 26 | 25 / 33 / 32 | GPIO 14 |
| [Protoboard](Protoboard/Protoboard.ino) | 1 Mbps | 27 / 26 | 25 / 33 / 32 | GPIO 14 |
| [Sinal](Sinal/Sinal.ino) | 1 Mbps | 27 / 26 | 18 / 23 / 19 | GPIO 32 |

As versões antigas usam outra taxa e outro formato de pacote. Misturá-las com `Alcance` impede o teste entre as duas pontas.
