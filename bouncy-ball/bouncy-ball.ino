// BOUNCY BALL: bolinha que pula por fases de tijolos, pegando argolas pra abrir a saida.
// O jogo fica em bouncy_ball.h (e as fases em bouncy_fases.h); aqui ficam a tela, os botoes e o som.
//
// Botoes: esquerda/direita = andar, A ou cima = pular, START = pausa.
// Pinos: config.h. Bibliotecas: Adafruit ILI9341 e Adafruit GFX.

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <Preferences.h>
#include "config.h"

Adafruit_ILI9341 tft(&SPI, TELA_DC, TELA_CS, TELA_RST);
Preferences prefs;

// ======================================================================
// Botoes: lidos numa tarefa separada, com debounce
// ======================================================================

// mesma ordem do jogo: cima, baixo, esquerda, direita, pulo, pausa
const uint8_t PINOS_BOTOES[] = {BOTAO_CIMA, BOTAO_BAIXO, BOTAO_ESQUERDA, BOTAO_DIREITA, BOTAO_A, BOTAO_START};
const int N_BOTOES = sizeof(PINOS_BOTOES);

volatile uint16_t estadoBotoes = 0;
volatile uint32_t contaApertos[N_BOTOES];
uint32_t vistos[N_BOTOES];

void tarefaBotoes(void *) {
  bool ap[N_BOTOES] = {false};
  uint8_t cont[N_BOTOES] = {0};
  for (;;) {
    uint16_t est = 0;
    for (int i = 0; i < N_BOTOES; i++) {
      bool agora = digitalRead(PINOS_BOTOES[i]) == LOW;   // apertado liga no GND
      if (agora != ap[i]) {
        if (++cont[i] >= 3) { cont[i] = 0; ap[i] = agora; if (agora) contaApertos[i]++; }
      } else cont[i] = 0;
      if (ap[i]) est |= 1 << i;
    }
    estadoBotoes = est;
    vTaskDelay(pdMS_TO_TICKS(4));
  }
}

bool bouncyApertado(int b) { return estadoBotoes & (1 << b); }
bool bouncyApertou(int b) {
  uint32_t c = contaApertos[b];
  if (c != vistos[b]) { vistos[b] = c; return true; }
  return false;
}
void bouncyEsquecer() { for (int i = 0; i < N_BOTOES; i++) vistos[i] = contaApertos[i]; }
void bouncyTick() {}

void bouncySom(int freq, int ms) {
#if BUZZER >= 0
  tone(BUZZER, freq, ms);
#endif
}

#define BOUNCY_TRAVA()
#define BOUNCY_SOLTA()
#define BOUNCY_TXT_JOGAR "A: JOGAR"
#include "bouncy_ball.h"

// ======================================================================

void setup() {
  Serial.begin(115200);
  for (uint8_t p : PINOS_BOTOES) pinMode(p, INPUT_PULLUP);
  xTaskCreate(tarefaBotoes, "botoes", 2048, nullptr, 2, nullptr);

  SPI.begin(TELA_SCK, -1, TELA_MOSI, TELA_CS);
  delay(300);                 // algumas telas demoram mais que a ESP32 pra ficar prontas
  tft.begin(TELA_SPI_HZ);
  tft.setRotation(0);
#if TELA_MADCTL >= 0
  uint8_t m = TELA_MADCTL;
  tft.sendCommand(ILI9341_MADCTL, &m, 1);
#endif

  prefs.begin("bouncyball", false);
}

void loop() {
  bouncy::jogar();   // nao volta
}
