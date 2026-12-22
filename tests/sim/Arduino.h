#pragma once
#include <cstdint>
#include <cstring>

enum { LOW, HIGH, INPUT_PULLUP, OUTPUT };
namespace sim {
uint32_t tempo = 0;
bool boot = false, led = false;
char tecla = 0;
int avisosDescarte = 0;
}

uint32_t millis() { return sim::tempo; }
void delay(uint32_t ms) { sim::tempo += ms; }
void pinMode(int, int) {}
int digitalRead(int pino) { return pino == 0 && sim::boot ? LOW : HIGH; }
void digitalWrite(int pino, int valor) {
  if (pino == 2) sim::led = valor == HIGH;
}

struct {
  void begin(int) {}
  bool available() { return sim::tecla != 0; }
  int read() {
    const int c = sim::tecla;
    sim::tecla = 0;
    return c;
  }
  void printf(const char*, ...) {}
  void println(const char* texto = "") {
    if (std::strstr(texto, "Pedido descartado")) ++sim::avisosDescarte;
  }
} Serial;
