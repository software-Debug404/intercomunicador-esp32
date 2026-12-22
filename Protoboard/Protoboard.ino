// Intercomunicador de avisos para exatamente duas unidades ESP32 WROOM-32.
// Variante para a montagem ilustrada na protoboard. Arduino-ESP32 3.3.13 e RF24 1.6.2.
// YL-105 com regulador: entrada 5 V. O nRF24L01+ recebe 3,3 V no soquete.
// GND comum. Conecte a antena antes de energizar. IRQ fica livre.
#include <Arduino.h>
#include <SPI.h>
#include <RF24.h>

constexpr uint8_t PINO_CE = 27, PINO_CSN = 26;
constexpr uint8_t PINO_SCK = 25, PINO_MISO = 32, PINO_MOSI = 33;
constexpr uint8_t BOOT_PLACA = 0;    // Pressione somente depois da inicialização.
constexpr uint8_t BOTAO_EXTRA = 14;  // Opcional. Contato momentâneo entre GPIO14 e GND.
constexpr uint8_t LED_AVISO = 2;     // LED integrado ativo em HIGH em parte das placas DOIT.
// Se não houver LED integrado, o Monitor Serial funciona por si só.
// Para um LED externo, troque LED_AVISO para 13 e use resistor em série.

RF24 radio(PINO_CE, PINO_CSN, 4000000);
constexpr uint8_t ENDERECO[5] = {0xC7, 0x96, 0x2D, 0x5B, 0x3A};
constexpr uint32_t ASSINATURA = 0x53494E31;
constexpr uint32_t INTERVALO_MS = 1000, LIMITE_TX_MS = 80;
struct Aviso {
  uint32_t tipo;
  uint32_t numero;
};
uint32_t contador = 0;
uint32_t ultimaMudanca = 0;
bool leituraAnterior = false, estavel = false;
uint32_t inicioLed = 0;
bool ledAceso = false;

bool apertou() {
  const bool leitura = digitalRead(BOOT_PLACA) == LOW || digitalRead(BOTAO_EXTRA) == LOW;
  const uint32_t agora = millis();
  if (leitura != leituraAnterior) {
    leituraAnterior = leitura;
    ultimaMudanca = agora;
  }
  if (leitura != estavel && agora - ultimaMudanca >= 35) {
    estavel = leitura;
    return estavel;
  }
  return false;
}

void enviar() {
  // Descarte pedidos repetidos sem atrasar a recepção, mesmo após uma falha.
  static uint32_t ultimoEnvio = 0;
  static bool jaEnviou = false, informouLimite = false;
  if (jaEnviou && (uint32_t)(millis() - ultimoEnvio) < INTERVALO_MS) {
    if (!informouLimite) {
      Serial.println("Pedido descartado. Aguarde 1 s entre envios.");
      informouLimite = true;
    }
    return;
  }

  Aviso sinal{ASSINATURA, ++contador};
  radio.stopListening(ENDERECO);
  // Limite a espera para voltar ao loop mesmo se CE ou a alimentação falharem.
  radio.clearStatusFlags();
  const bool iniciou = radio.startWrite(&sinal, sizeof(sinal), false);
  ultimoEnvio = millis();
  jaEnviou = true;
  informouLimite = false;
  uint8_t resultado = 0;
  while (iniciou && (uint32_t)(millis() - ultimoEnvio) < LIMITE_TX_MS) {
    resultado = radio.update() & (RF24_TX_DS | RF24_TX_DF);
    if (resultado) break;
    delay(1);
  }
  if (resultado != RF24_TX_DS) radio.flush_tx();
  radio.startListening();
  const char* mensagem = "falha local - confira CE, SPI e alimentacao";
  if (resultado == RF24_TX_DS) mensagem = "ACK recebido";
  if (resultado == RF24_TX_DF) mensagem = "sem confirmacao";
  Serial.printf("TX #%lu - %s\n", (unsigned long)sinal.numero, mensagem);
}

void setup() {
  Serial.begin(115200);
  pinMode(BOOT_PLACA, INPUT_PULLUP);
  pinMode(BOTAO_EXTRA, INPUT_PULLUP);
  pinMode(LED_AVISO, OUTPUT);
  digitalWrite(LED_AVISO, LOW);
  delay(250);
  // A ordem da SPI é SCK, MISO, MOSI e SS (CSN), respectivamente.
  SPI.begin(PINO_SCK, PINO_MISO, PINO_MOSI, PINO_CSN);
  if (!radio.begin(&SPI) || !radio.isChipConnected()) {
    for (;;) {
      Serial.println("ERRO SPI - desligue e confira alimentacao, GND, CSN, SCK, MOSI e MISO.");
      delay(2500);
    }
  }
  radio.setChannel(76);
  radio.setPALevel(RF24_PA_MIN);
  radio.setDataRate(RF24_1MBPS);
  radio.setCRCLength(RF24_CRC_16);
  radio.setAutoAck(true);
  radio.setRetries(5, 10);
  radio.setPayloadSize(sizeof(Aviso));
  radio.closeReadingPipe(1);
  // Uma frequência e um endereço para o par. Um lado transmite de cada vez.
  radio.openReadingPipe(0, ENDERECO);
  radio.startListening();
  Serial.println("Radio local OK. Envie S ou toque em BOOT para mandar um aviso.");
}

void loop() {
  for (int i = 0; i < 3 && radio.available(); ++i) {
    Aviso sinal{};
    radio.read(&sinal, sizeof(sinal));
    if (sinal.tipo != ASSINATURA) continue;
    digitalWrite(LED_AVISO, HIGH);
    inicioLed = millis();
    ledAceso = true;
    Serial.printf("RX #%lu - aviso recebido\n", (unsigned long)sinal.numero);
  }
  if (ledAceso && millis() - inicioLed >= 1000) {
    digitalWrite(LED_AVISO, LOW);
    ledAceso = false;
  }
  bool pedido = apertou();
  if (Serial.available()) {
    const int c = Serial.read();
    if (c == 'S' || c == 's') pedido = true;
  }
  if (pedido) enviar();
  delay(1);
}
