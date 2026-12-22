// Mesmo arquivo nas DUAS unidades. ESP32 DOIT DevKit V1, RF24 1.6.2.
// A distância alcançada depende dos rádios, da alimentação e do trajeto.
// YL-105: entrada de 5 V, soquete do nRF24L01+ de 3,3 V. Antena conectada.
// Só um par por endereço e canal. Use o modo de campo conforme as condições
// de operação permitidas para o módulo e a antena em uso.
#include <Arduino.h>
#include <SPI.h>
#include <RF24.h>
#include <ctype.h>
#include <esp_random.h>

constexpr uint8_t PINO_CE = 27, PINO_CSN = 26;
constexpr uint8_t PINO_SCK = 25, PINO_MISO = 32, PINO_MOSI = 33;
constexpr uint8_t BOOT_PLACA = 0, BOTAO_EXTRA = 14;
constexpr uint8_t LED_AVISO = 2;    // LED integrado, se disponível. Veja as opções em Montagem.md.
constexpr bool CAMPO_AO_LIGAR = false;
constexpr uint8_t CANAL = 76;        // 2476 MHz. Usar o mesmo canal nas duas pontas.
constexpr uint8_t ENDERECO[5] = {0xC7, 0x96, 0x2D, 0x5B, 0x3A};
constexpr uint32_t AVISO = 0x53494E32, TESTE = 0x54455332;
constexpr uint8_t AMOSTRAS = 20;
constexpr uint32_t INTERVALO_MS = 1000, LIMITE_TX_MS = 80;
RF24 radio(PINO_CE, PINO_CSN, 4000000);  // SPI de 4 MHz.

struct Pacote {
  uint32_t tipo, sessao, numero;
};
static_assert(sizeof(Pacote) == 12, "O tamanho deve ser igual nas duas placas.");
static_assert(AMOSTRAS > 0 && AMOSTRAS <= 32, "A mascara usa 32 bits.");

uint32_t contador = 0, sessaoTx = 0, sessaoRx = 0, vistos = 0;
uint32_t ultimaMudanca = 0, inicioLed = 0;
uint16_t duracaoLed = 0;
bool anterior = false, estavel = false, emTeste = false;
uint8_t enviados = 0, confirmados = 0, falhasLocais = 0, recebidos = 0;

void erro(const char* msg) {
  for (;;) {
    Serial.println(msg);
    delay(2500);
  }
}

bool apertou() {
  const bool leitura = digitalRead(BOOT_PLACA) == LOW || digitalRead(BOTAO_EXTRA) == LOW;
  const uint32_t agora = millis();
  if (leitura != anterior) {
    anterior = leitura;
    ultimaMudanca = agora;
  }
  if (leitura != estavel && agora - ultimaMudanca >= 35) {
    estavel = leitura;
    return estavel;
  }
  return false;
}

void potencia(bool campo) {
  radio.stopListening();
  const uint8_t nivel = campo ? RF24_PA_MAX : RF24_PA_MIN;
  radio.setPALevel(nivel);
  if (radio.getPALevel() != nivel) erro("ERRO PA - confira o radio e a alimentacao.");
  radio.startListening();
  Serial.println(campo ? "CAMPO | PA_MAX" : "BANCADA | PA_MIN");
}

void iniciarTeste() {
  enviados = confirmados = falhasLocais = 0;
  sessaoTx = esp_random();
  emTeste = true;
  Serial.printf("TESTE %08lX | %u amostras\n", (unsigned long)sessaoTx, (unsigned)AMOSTRAS);
}

void terminarTeste(bool cancelado) {
  emTeste = false;
  Serial.printf("%s %08lX | ACK=%u/%u | sem ACK=%u | falhas locais=%u\n",
                cancelado ? "CANCELADO" : "FIM", (unsigned long)sessaoTx,
                (unsigned)confirmados, (unsigned)enviados,
                (unsigned)(enviados - confirmados - falhasLocais), (unsigned)falhasLocais);
}

void enviar(uint32_t tipo) {
  // Um intervalo para todos os pedidos, inclusive após falha ou cancelamento.
  static uint32_t ultimoEnvio = 0;
  static bool jaEnviou = false, informouLimite = false;
  if (jaEnviou && (uint32_t)(millis() - ultimoEnvio) < INTERVALO_MS) {
    // A série ativa consulta o relógio a cada volta. Só avise sobre pedidos manuais.
    if (!emTeste && !informouLimite) {
      Serial.println("Pedido descartado. Aguarde 1 s entre envios.");
      informouLimite = true;
    }
    return;
  }

  if (tipo == TESTE && !emTeste) iniciarTeste();
  const uint32_t numero = tipo == TESTE ? ++enviados : ++contador;
  const Pacote p{tipo, tipo == TESTE ? sessaoTx : 0, numero};
  radio.stopListening(ENDERECO);
  radio.clearStatusFlags();
  // Um envio com ACK. Limite local caso a linha CE ou a fonte falhe.
  const bool iniciou = radio.startWrite(&p, sizeof(p), false);
  ultimoEnvio = millis();
  jaEnviou = true;
  informouLimite = false;
  uint8_t flags = 0;
  while (iniciou && (uint32_t)(millis() - ultimoEnvio) < LIMITE_TX_MS) {
    flags = radio.update() & (RF24_TX_DS | RF24_TX_DF);
    if (flags) break;
    delay(1);
  }
  const bool ok = flags == RF24_TX_DS;
  const bool semAck = flags == RF24_TX_DF;
  const uint8_t arc = radio.getARC();
  if (!ok) radio.flush_tx();
  radio.startListening();
  const char* resultado = ok ? "ACK recebido" : (semAck ? "sem confirmacao" : "falha local");
  Serial.printf("TX %s#%lu - %s", tipo == TESTE ? "TESTE " : "", (unsigned long)numero, resultado);
  if (ok || semAck) Serial.printf(" | reenvios=%u", (unsigned)arc);
  Serial.println();
  if (tipo == TESTE) {
    if (ok) ++confirmados;
    if (!ok && !semAck) ++falhasLocais;
    if (enviados == AMOSTRAS) terminarTeste(false);
  }
}

void receber() {
  for (uint8_t i = 0; i < 3 && radio.available(); ++i) {
    Pacote p{};
    radio.read(&p, sizeof(p));
    if (p.tipo == AVISO) {
      Serial.printf("RX #%lu - aviso recebido\n", (unsigned long)p.numero);
      inicioLed = millis();
      duracaoLed = 1000;
      digitalWrite(LED_AVISO, HIGH);
    } else if (p.tipo == TESTE && p.numero >= 1 && p.numero <= AMOSTRAS) {
      if (p.sessao != sessaoRx) {
        sessaoRx = p.sessao;
        vistos = 0;
        recebidos = 0;
      }
      const uint32_t bitAmostra = 1UL << (p.numero - 1);
      if (vistos & bitAmostra) continue;
      vistos |= bitAmostra;
      ++recebidos;
      Serial.printf("RX TESTE %08lX #%lu | unicos=%u/%u\n", (unsigned long)p.sessao,
                    (unsigned long)p.numero, (unsigned)recebidos, (unsigned)AMOSTRAS);
      // Uma amostra de teste não dispara o LED de aviso.
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BOOT_PLACA, INPUT_PULLUP);
  pinMode(BOTAO_EXTRA, INPUT_PULLUP);
  pinMode(LED_AVISO, OUTPUT);
  digitalWrite(LED_AVISO, LOW);
  delay(250);
  SPI.begin(PINO_SCK, PINO_MISO, PINO_MOSI, PINO_CSN);
  if (!radio.begin(&SPI) || !radio.isChipConnected())
    erro("ERRO SPI - desligue e confira alimentacao, GND, CSN, SCK, MOSI e MISO.");
  radio.setChannel(CANAL);
  if (!radio.setDataRate(RF24_250KBPS) || radio.getDataRate() != RF24_250KBPS)
    erro("ERRO 250 kbps - confira a versao + do radio e a alimentacao.");
  radio.setCRCLength(RF24_CRC_16);
  radio.setAutoAck(true);
  radio.setRetries(7, 15); // Espera de 2 ms, até 15 reenvios por pacote.
  radio.setPayloadSize(sizeof(Pacote));
  radio.closeReadingPipe(1);
  radio.openReadingPipe(0, ENDERECO);
  potencia(CAMPO_AO_LIGAR);
  Serial.printf("Radio local OK | 250 kbps | canal %u\n", (unsigned)CANAL);
  Serial.println("B bancada | C campo | S ou BOOT aviso | T 20 testes | X cancelar | intervalo 1 s");
}

void loop() {
  receber();
  if (duracaoLed && (uint32_t)(millis() - inicioLed) >= duracaoLed) {
    digitalWrite(LED_AVISO, LOW);
    duracaoLed = 0;
  }
  const int comando = Serial.available() ? toupper(Serial.read()) : -1;
  if (apertou() || comando == 'S') {
    if (emTeste) terminarTeste(true);
    enviar(AVISO);
  } else if (emTeste && comando == 'X') {
    terminarTeste(true);
  } else if (emTeste) {
    if (comando == 'B' || comando == 'C' || comando == 'T')
      Serial.println("Teste em andamento. Digite X para interromper.");
    enviar(TESTE);
  } else if (comando == 'T') {
    enviar(TESTE);
  } else if (comando == 'B' || comando == 'C') {
    potencia(comando == 'C');
  }
  delay(1);
}
