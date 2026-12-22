// ./tests/testar.sh compila cada sketch separadamente, com o hardware simulado.
#include <cassert>
#include SKETCH

void passo(char comando = 0) {
  sim::tecla = comando;
  const auto inicio = millis();
  loop();
  assert(!sim::tecla && sim::escuta);
  assert(millis() - inicio <= 81);  // Até 80 ms de espera pelo rádio e 1 ms de loop.
  if (millis() == inicio) delay(1);
}

void aguardar(uint32_t ms) {
  const auto inicio = millis();
  while (millis() - inicio < ms) passo();
}

void avisos() {
  const auto inicio = millis();
  passo('S');
  assert(sim::tentativas == 1 && sim::ultima == inicio);
  sim::pendente = true;  // O par devolve um aviso igual ao primeiro.
  passo('s');
  assert(!sim::pendente && sim::led);
  for (int i = 0; i < 100; ++i) passo('S');
  sim::boot = true;  // Toque dentro do intervalo também é descartado.
  aguardar(60);
  sim::boot = false;
  aguardar(1100);
  assert(sim::tentativas == 1 && !sim::led);
  assert(sim::avisosDescarte == 1);  // Só uma mensagem, mesmo com vários pedidos.
  sim::boot = true;
  aguardar(2200);
  sim::boot = false;
  aguardar(60);
  assert(sim::tentativas == 2);
}

void intervaloApos(sim::Resultado resultado) {
  aguardar(1000);
  const int antes = sim::tentativas;
  const auto inicio = millis();
  sim::resultado = resultado;
  passo('S');
  assert(sim::tentativas == antes + 1);
  sim::resultado = sim::ACK;
  passo('S');
  while (millis() - inicio < 999) passo();
  passo('s');
  assert(sim::tentativas == antes + 1);
  passo('s');
  assert(sim::tentativas == antes + 2 && sim::ultima == inicio + 1000);
}

#ifdef PROGRAMA_Alcance
void series() {
  const int antes = sim::tentativas;
  passo('c');
  assert(sim::potencia == RF24_PA_MAX);
  passo('T');  // Logo após o último aviso, sem deixar teste agendado.
  passo('B');
  assert(sim::potencia == RF24_PA_MIN);
  aguardar(1200);
  assert(sim::tentativas == antes);

  const auto inicio = millis();
  const int descartes = sim::avisosDescarte;
  passo('t');
  for (int i = 0; i < 20; ++i) {
    assert(sim::tentativas == antes + i + 1);
    assert(sim::ultima == inicio + i * 1000);
    aguardar(1000);
  }
  assert(sim::tentativas == antes + 20);
  assert(sim::avisosDescarte == descartes);  // A espera entre amostras é silenciosa.

  passo('T');
  passo('C');
  assert(sim::potencia == RF24_PA_MIN);
  passo('x');
  passo('T');  // X não libera o rádio antecipadamente.
  aguardar(1200);
  assert(sim::tentativas == antes + 21);
  passo('T');
  passo('S');  // Cancela a série mesmo se o aviso for cedo demais.
  aguardar(1200);
  assert(sim::tentativas == antes + 22);

  passo('T');
  aguardar(999);
  passo('S');  // No limite, o aviso tem prioridade sobre a próxima amostra.
  sim::pendente = true;
  passo();
  assert(sim::led);
  aguardar(1200);
  assert(sim::tentativas == antes + 24);
}
#endif

int main() {
  setup();
  assert(sim::potencia == RF24_PA_MIN && sim::escuta);
  avisos();
  intervaloApos(sim::SEM_ACK);
  intervaloApos(sim::NAO_INICIOU);
  intervaloApos(sim::TIMEOUT);
  sim::tempo = UINT32_MAX - 1499;  // Próximo par de envios cruza a virada de millis().
  intervaloApos(sim::ACK);
#ifdef PROGRAMA_Alcance
  series();
#endif
}
