#pragma once
#include "Arduino.h"
#include <cassert>
#include <cstring>

enum { RF24_PA_MIN = 0, RF24_PA_MAX = 3, RF24_1MBPS = 0, RF24_250KBPS = 2,
       RF24_CRC_16 = 2, RF24_TX_DS = 0x20, RF24_TX_DF = 0x10 };
namespace sim {
enum Resultado { ACK, SEM_ACK, NAO_INICIOU, TIMEOUT };
Resultado resultado = ACK;
int tentativas = 0, potencia = -1;
uint32_t ultima = 0;
bool escuta = false, pendente = false;
uint8_t pacote[32];
}

class RF24 {
  int taxa = -1;
public:
  RF24(int, int, int) {}
  bool begin(void*) { return true; }
  bool isChipConnected() { return true; }
  void setChannel(int) {}
  void setPALevel(int nivel) { sim::potencia = nivel; }
  int getPALevel() { return sim::potencia; }
  bool setDataRate(int valor) { taxa = valor; return true; }
  int getDataRate() { return taxa; }
  void setCRCLength(int) {}
  void setAutoAck(bool) {}
  void setRetries(int, int) {}
  void setPayloadSize(int) {}
  void closeReadingPipe(int) {}
  void openReadingPipe(int, const uint8_t*) {}
  void startListening() { sim::escuta = true; }
  void stopListening(const uint8_t* = nullptr) { sim::escuta = false; }
  void clearStatusFlags() {}
  void flush_tx() {}
  int getARC() { return 0; }
  bool startWrite(const void* dados, size_t tamanho, bool) {
    assert(!sim::escuta && tamanho <= sizeof(sim::pacote));
    assert(!sim::tentativas || millis() - sim::ultima >= 1000);
    ++sim::tentativas;
    sim::ultima = millis();
    std::memcpy(sim::pacote, dados, tamanho);
    return sim::resultado != sim::NAO_INICIOU;
  }
  int update() {
    if (sim::resultado == sim::TIMEOUT) return 0;
    return sim::resultado == sim::ACK ? RF24_TX_DS : RF24_TX_DF;
  }
  bool available() { return sim::escuta && sim::pendente; }
  void read(void* dados, size_t tamanho) {
    assert(available() && tamanho <= sizeof(sim::pacote));
    std::memcpy(dados, sim::pacote, tamanho);
    sim::pendente = false;
  }
};
