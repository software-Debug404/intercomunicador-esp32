# Programar e testar os dois pontos

[Voltar ao projeto](../README.md)

Use [TesteUSB](../TesteUSB/TesteUSB.ino) para conferir uma placa sozinha. Use [Alcance](../Alcance/Alcance.ino) nas duas unidades para trocar avisos pelo rádio. Os dois pontos enviam e recebem avisos, sem transmissão de voz.

## Antes de conectar ao computador

**Use uma fonte de cada vez.** Com os dois cabos USB fora, desconecte o plugue entre o B-68 e o MT3608 (fios 12 e 13). Retire os fios 14 e 15 de C22 e C24 e isole as pontas separadamente. Só então conecte o cabo USB de dados ao ESP32. Desligue a placa antes de alterar os jumpers.

## Testar a USB no VS Code

1. Abra [ESP32.code-workspace](../ESP32.code-workspace) no macOS. Para o primeiro teste, deixe apenas o ESP32 e o cabo USB.
2. Abra e salve [TesteUSB.ino](../TesteUSB/TesteUSB.ino). Use **⌘⇧B** para compilar sem gravar.
3. Em **Terminal → Executar Tarefa**, escolha **ESP32 · Gravar TesteUSB e abrir monitor**. A gravação substitui o programa atual. Para apenas acompanhar a saída, escolha **ESP32 · Monitor serial**.
4. A **115200 baud**, procure `ESP32 OK` com um contador que avança a cada segundo. Digite `S` e pressione Enter. Confirme que o monitor mostra `S recebido pelo ESP32.` e, após a inicialização, pressione e solte **BOOT** para ver `BOOT pressionado` e `BOOT solto`.
5. Feche o monitor com **Ctrl+C** antes de gravar ou desconectar.

## Testar o rádio em bancada

1. Com tudo desligado, encaixe o HW-237 no YL-105 e rosqueie a antena. Confira os sinais da tabela e deixe IRQ livre.
2. Grave o mesmo [Alcance.ino](../Alcance/Alcance.ino) nas duas placas com **ESP32 · Gravar Alcance e abrir monitor**. Se houver várias portas, escolha a da placa desejada.
3. Em cada monitor, procure `Radio local OK | 250 kbps | canal 76`. Após cada reinício, envie `B` às duas placas e confira `BANCADA | PA_MIN`.
4. Envie `S` no monitor de uma das placas. Procure `ACK recebido` na origem e `aviso recebido` no destino. O GPIO 2 do receptor fica em nível alto por um segundo. Sem LED nesse pino, confira pela serial. Repita no sentido inverso.

| YL-105 | CE | CSN | SCK | MO (MOSI) | MI (MISO) |
| --- | --- | --- | --- | --- | --- |
| ESP32 | D27 | D26 | D25 | D33 | D32 |

Por padrão, `CAMPO_AO_LIGAR = true` inicia o modo de campo. Para iniciar em bancada, altere para `false` e grave novamente. Use a potência permitida para o módulo e a antena no local de operação.

| Comando em Alcance | Efeito |
| --- | --- |
| `B` | Seleciona a potência mínima para a bancada. |
| `C` | Seleciona a potência máxima configurável no rádio. |
| `S` ou toque em **BOOT** | Envia um aviso. Se houver um teste em curso, cancela a série antes do aviso. |
| `T` | Inicia uma série de 20 amostras, com intervalo de um segundo. As amostras não acionam o LED. |
| `X` | Interrompe a série e mostra o resultado parcial. |

Durante uma série, interrompa com `X` antes de usar `B`, `C` ou `T`. O monitor aceita letras minúsculas.

## Medir a comunicação

Inicie `T` **em apenas um ponto por vez**. Compare `FIM` na origem com o último `RX TESTE` do destino para a mesma sessão. Neste exemplo fictício, chegaram 19 amostras e voltaram 18 confirmações.

```text
FIM 8C3D27B1 | ACK=18/20 | sem ACK=1 | falhas locais=1
RX TESTE 8C3D27B1 #20 | unicos=19/20
```

- **ACK** conta as confirmações que voltaram ao transmissor. `reenvios` registra as retransmissões por amostra.
- **sem ACK** conta envios sem confirmação após as tentativas. A resposta pode ter se perdido mesmo com a entrega.
- **falhas locais** conta tentativas em que o envio não iniciou ou não terminou normalmente dentro do limite local de 80 ms.
- **unicos** conta números de amostra distintos recebidos na sessão. Só é possível ler esse contador no receptor.

Repita a série no outro sentido e anote distância, obstáculos, alimentação, modo e resultados. A meta de 1 km precisa de verificação em campo.

## Se o rádio falhar

Desligue antes de rever a montagem e reinicie após corrigir o problema.

- `ERRO SPI` indica que é preciso conferir o encaixe, a alimentação, o GND e os sinais.
- Para `ERRO 250 kbps`, confira se o rádio é a versão **+**.
- Para `ERRO PA`, verifique o módulo e sua alimentação.

Mantenha o mesmo canal e endereço nas duas pontas e use apenas um par por combinação. Para perdas de pacotes, consulte o [guia de diagnóstico do RF24](https://rf24.readthedocs.io/en/latest/md_COMMON__ISSUES.html).
