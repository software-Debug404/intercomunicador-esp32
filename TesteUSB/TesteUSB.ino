// Teste só com o ESP32 no USB. Abra o Monitor Serial em 115200 baud.
// Depois da inicialização, um toque em BOOT muda a mensagem no monitor.
#include <Arduino.h>

constexpr uint8_t PINO_BOOT = 0;
uint32_t ultimaMensagem = 0;
uint32_t mensagens = 0;
bool bootAnterior = false;

void setup() {
  Serial.begin(115200);
  pinMode(PINO_BOOT, INPUT_PULLUP);
  delay(300);
  Serial.println("Teste USB iniciado. Pressione BOOT depois de ligar a placa.");
}

void loop() {
  const uint32_t agora = millis();
  const bool boot = digitalRead(PINO_BOOT) == LOW;
  if (boot != bootAnterior) {
    Serial.println(boot ? "BOOT pressionado" : "BOOT solto");
    bootAnterior = boot;
    delay(30);
  }
  if (agora - ultimaMensagem >= 1000) {
    ultimaMensagem = agora;
    Serial.printf("ESP32 OK | %s | USB serial | mensagem %lu\n",
                  ESP.getChipModel(), (unsigned long)++mensagens);
  }
  if (Serial.available()) {
    const int tecla = Serial.read();
    if (tecla == 's' || tecla == 'S') Serial.println("S recebido pelo ESP32.");
  }
  delay(5);
}
