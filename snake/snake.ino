// SNAKE: o jogo da cobrinha, no clima dos celulares antigos.
// Fundo verde de tela LCD e pixels escuros. Desenhos e codigo proprios.
//
// Botoes: setas = direcao, START = pausa, A = confirma nas telas.
// Pinos da tela e dos botoes: config.h. Montagem: README.md.
//
// Bibliotecas (Gerenciador de Bibliotecas da Arduino IDE): Adafruit ILI9341 e Adafruit GFX.

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <Preferences.h>
#include "config.h"

const int TELA_W = 240, TELA_H = 320;   // tela em pe

Adafruit_ILI9341 tft(&SPI, TELA_DC, TELA_CS, TELA_RST);
Preferences prefs;

// ======================================================================
// Botoes: lidos numa tarefa separada, com debounce
// ======================================================================

enum Botao { BT_CIMA, BT_BAIXO, BT_ESQUERDA, BT_DIREITA, BT_A, BT_START, BT_TOTAL };
const uint8_t PINOS_BOTOES[BT_TOTAL] = {BOTAO_CIMA, BOTAO_BAIXO, BOTAO_ESQUERDA, BOTAO_DIREITA, BOTAO_A, BOTAO_START};
const int CONFIRMA = 3;                  // leituras iguais seguidas (a cada 5 ms) pra aceitar

volatile uint32_t contaApertos[BT_TOTAL];   // sobe 1 a cada aperto confirmado
uint32_t vistos[BT_TOTAL];

void tarefaBotoes(void *) {
  bool ap[BT_TOTAL] = {false};
  uint8_t cont[BT_TOTAL] = {0};
  for (;;) {
    for (int i = 0; i < BT_TOTAL; i++) {
      bool agora = digitalRead(PINOS_BOTOES[i]) == LOW;   // apertado liga no GND
      if (agora != ap[i]) {
        if (++cont[i] >= CONFIRMA) {
          cont[i] = 0;
          ap[i] = agora;
          if (agora) contaApertos[i]++;
        }
      } else {
        cont[i] = 0;
      }
    }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

// true uma vez por aperto
bool apertou(Botao b) {
  uint32_t c = contaApertos[b];
  if (c != vistos[b]) { vistos[b] = c; return true; }
  return false;
}

void esquecerApertos() {
  for (int i = 0; i < BT_TOTAL; i++) vistos[i] = contaApertos[i];
}

// ======================================================================
// Jogo
// ======================================================================

const int CEL = 8;                        // cada quadradinho do campo tem 8x8 pixels
const int COLS = 28, LINS = 32;           // campo de 224x256
const int CX = (TELA_W - COLS * CEL) / 2; // canto do campo na tela
const int CY = 52;
const int MAX_COBRA = COLS * LINS;

uint16_t VERDE, ESCURO, MEIO;             // fundo, pixels e tom do meio (sombra)

uint8_t cx[MAX_COBRA], cy[MAX_COBRA];     // corpo em fila circular: cabeca em [cabeca]
int cabeca, tamanho, crescer;
int dirX, dirY;
int filaX[2], filaY[2], naFila;           // ate 2 curvas guardadas (quem aperta rapido nao perde)
int comidaX, comidaY;
int pontos, nivel, recorde;
bool ocupado[COLS][LINS];

// ---------------------------------------------------------------- desenho

void celulaVazia(int x, int y) { tft.fillRect(CX + x * CEL, CY + y * CEL, CEL, CEL, VERDE); }

// gomo do corpo: quadrado escuro com um furinho no meio
void gomo(int x, int y) {
  int px = CX + x * CEL, py = CY + y * CEL;
  tft.fillRect(px, py, CEL, CEL, VERDE);
  tft.fillRect(px + 1, py + 1, 6, 6, ESCURO);
  tft.fillRect(px + 3, py + 3, 2, 2, MEIO);
}

// cabeca: quadrado cheio com dois olhos virados pra direcao
void cabecaCobra(int x, int y, int dx, int dy) {
  int px = CX + x * CEL, py = CY + y * CEL;
  tft.fillRect(px, py, CEL, CEL, VERDE);
  tft.fillRect(px + 1, py + 1, 6, 6, ESCURO);
  int ex1, ey1, ex2, ey2;
  if (dx) { ex1 = ex2 = px + (dx > 0 ? 5 : 2); ey1 = py + 2; ey2 = py + 5; }
  else    { ey1 = ey2 = py + (dy > 0 ? 5 : 2); ex1 = px + 2; ex2 = px + 5; }
  tft.drawPixel(ex1, ey1, VERDE);
  tft.drawPixel(ex2, ey2, VERDE);
}

// comida: macazinha com cabinho
void comida(int x, int y) {
  int px = CX + x * CEL, py = CY + y * CEL;
  tft.fillRect(px, py, CEL, CEL, VERDE);
  tft.fillRect(px + 2, py + 2, 4, 5, ESCURO);
  tft.fillRect(px + 1, py + 3, 6, 3, ESCURO);
  tft.drawPixel(px + 4, py + 1, ESCURO);
  tft.drawPixel(px + 5, py, ESCURO);
}

void placar() {
  tft.fillRect(0, 10, TELA_W, 28, VERDE);
  tft.setTextSize(2);
  tft.setTextColor(ESCURO);
  tft.setCursor(CX, 16);
  tft.printf("PTS %d", pontos);
  char r[16];
  snprintf(r, sizeof(r), "REC %d", max(pontos, recorde));
  tft.setCursor(CX + COLS * CEL - strlen(r) * 12, 16);
  tft.print(r);
}

void moldura() {
  tft.fillScreen(VERDE);
  // borda fina (1 px) em volta do campo e uma linha separando o placar
  int x0 = CX - 2, y0 = CY - 2, w = COLS * CEL + 4, h = LINS * CEL + 4;
  tft.drawRect(x0, y0, w, h, ESCURO);
  tft.drawFastHLine(x0, 42, w, ESCURO);
  placar();
}

// ---------------------------------------------------------------- tela de titulo

void opcao(int y, const char *t, bool sel) {
  tft.fillRect(30, y - 4, TELA_W - 60, 24, sel ? ESCURO : VERDE);
  tft.setTextSize(2);
  tft.setTextColor(sel ? VERDE : ESCURO);
  tft.setCursor((TELA_W - strlen(t) * 12) / 2, y);
  tft.print(t);
}

void desenharOpcoes(int sel) {
  char n[20], r[24];
  snprintf(n, sizeof(n), "< NIVEL %d >", nivel);
  snprintf(r, sizeof(r), "RECORDE %d", recorde);
  opcao(180, "JOGAR", sel == 0);
  opcao(212, n, sel == 1);
  tft.fillRect(0, 248, TELA_W, 20, VERDE);
  tft.setTextSize(2);
  tft.setTextColor(ESCURO);
  tft.setCursor((TELA_W - strlen(r) * 12) / 2, 250);
  tft.print(r);
}

void desenharTitulo() {
  tft.fillScreen(VERDE);
  // nome grande, com sombra
  tft.setTextSize(6);
  tft.setTextColor(MEIO);
  tft.setCursor((TELA_W - 5 * 36) / 2 + 3, 43);
  tft.print("SNAKE");
  tft.setTextColor(ESCURO);
  tft.setCursor((TELA_W - 5 * 36) / 2, 40);
  tft.print("SNAKE");
  // cobrinha decorativa ondulando embaixo do nome
  const int8_t onda[] = {0, 0, 1, 2, 2, 2, 1, 0, 0, 0, 1, 2, 2, 2, 1, 0, 0, 0, 1, 2};
  for (int i = 0; i < 20; i++) {
    int px = (4 + i) * CEL, py = (9 + onda[i]) * CEL + 40;
    tft.fillRect(px + 1, py + 1, 6, 6, ESCURO);
    if (i < 19) tft.fillRect(px + 3, py + 3, 2, 2, MEIO);
    else { tft.drawPixel(px + 5, py + 2, VERDE); tft.drawPixel(px + 5, py + 5, VERDE); }
  }
  tft.setTextSize(1);
  tft.setTextColor(ESCURO);
  tft.setCursor(14, TELA_H - 30); tft.print("CIMA/BAIXO escolhe  < > nivel");
  tft.setCursor(14, TELA_H - 18); tft.print("A confirma");
}

// Volta quando a pessoa escolhe JOGAR
void telaTitulo() {
  desenharTitulo();
  int sel = 0;
  desenharOpcoes(sel);
  esquecerApertos();
  for (;;) {
    bool muda = false;
    if (apertou(BT_CIMA) | apertou(BT_BAIXO)) { sel ^= 1; muda = true; }
    if (apertou(BT_ESQUERDA) && nivel > 1) { nivel--; sel = 1; muda = true; }
    if (apertou(BT_DIREITA)  && nivel < 9) { nivel++; sel = 1; muda = true; }
    if (apertou(BT_A) | apertou(BT_START)) {
      if (sel == 0) return;
      nivel = nivel % 9 + 1;            // A em cima do nivel tambem troca
      muda = true;
    }
    if (muda) { prefs.putUChar("nivel", nivel); desenharOpcoes(sel); }
    delay(15);
  }
}

// ---------------------------------------------------------------- partida

void novaComida() {
  if (tamanho >= MAX_COBRA) return;
  do { comidaX = random(COLS); comidaY = random(LINS); } while (ocupado[comidaX][comidaY]);
  comida(comidaX, comidaY);
}

void lerDirecao() {
  int nx = 0, ny = 0;
  if (apertou(BT_CIMA))     { nx = 0;  ny = -1; }
  if (apertou(BT_BAIXO))    { nx = 0;  ny = 1; }
  if (apertou(BT_ESQUERDA)) { nx = -1; ny = 0; }
  if (apertou(BT_DIREITA))  { nx = 1;  ny = 0; }
  if (!nx && !ny) return;
  // compara com a ultima direcao que vai valer (a da fila, se tiver)
  int ux = naFila ? filaX[naFila - 1] : dirX, uy = naFila ? filaY[naFila - 1] : dirY;
  if ((nx == ux && ny == uy) || (nx == -ux && ny == -uy)) return;   // igual ou de re
  if (naFila < 2) { filaX[naFila] = nx; filaY[naFila] = ny; naFila++; }
}

void pausa() {
  tft.fillRect(CX + 60, CY + 110, 104, 36, ESCURO);
  tft.setTextSize(2); tft.setTextColor(VERDE);
  tft.setCursor(CX + 76, CY + 121); tft.print("PAUSA");
  esquecerApertos();
  while (!apertou(BT_START) && !apertou(BT_A)) delay(15);
  // redesenha o pedaco que a caixa cobriu
  for (int x = 7; x < 21; x++) for (int y = 13; y < 19; y++) celulaVazia(x, y);
  for (int i = 0; i < tamanho; i++) {
    int k = (cabeca - i + MAX_COBRA) % MAX_COBRA;
    if (cx[k] >= 7 && cx[k] < 21 && cy[k] >= 13 && cy[k] < 19) {
      if (i == 0) cabecaCobra(cx[k], cy[k], dirX, dirY); else gomo(cx[k], cy[k]);
    }
  }
  if (comidaX >= 7 && comidaX < 21 && comidaY >= 13 && comidaY < 19) comida(comidaX, comidaY);
  esquecerApertos();
}

void piscarCobra() {
  for (int vez = 0; vez < 3; vez++) {
    for (int fase = 0; fase < 2; fase++) {
      for (int i = 0; i < tamanho; i++) {
        int k = (cabeca - i + MAX_COBRA) % MAX_COBRA;
        if (fase == 0) celulaVazia(cx[k], cy[k]);
        else if (i == 0) cabecaCobra(cx[k], cy[k], dirX, dirY);
        else gomo(cx[k], cy[k]);
      }
      delay(180);
    }
  }
}

// Devolve os pontos feitos
int partida() {
  memset(ocupado, 0, sizeof(ocupado));
  tamanho = 5; crescer = 0; pontos = 0; naFila = 0;
  dirX = 1; dirY = 0;
  cabeca = tamanho - 1;
  for (int i = 0; i < tamanho; i++) { cx[i] = 6 + i; cy[i] = LINS / 2; ocupado[cx[i]][cy[i]] = true; }

  moldura();
  for (int i = 0; i < tamanho - 1; i++) gomo(cx[i], cy[i]);
  cabecaCobra(cx[cabeca], cy[cabeca], dirX, dirY);
  novaComida();

  const uint32_t passoMs = 300 - (nivel - 1) * 30;   // nivel 1 = 300 ms, nivel 9 = 60 ms
  esquecerApertos();
  uint32_t proximo = millis() + 600;                 // respiro antes de comecar
  for (;;) {
    lerDirecao();
    if (apertou(BT_START)) { pausa(); proximo = millis() + passoMs; }
    if ((int32_t)(millis() - proximo) < 0) { delay(5); continue; }
    proximo += passoMs;

    if (naFila) {
      dirX = filaX[0]; dirY = filaY[0];
      filaX[0] = filaX[1]; filaY[0] = filaY[1];
      naFila--;
    }
    int nx = cx[cabeca] + dirX, ny = cy[cabeca] + dirY;
    bool bateu = nx < 0 || ny < 0 || nx >= COLS || ny >= LINS;

    int rabo = (cabeca - tamanho + 1 + MAX_COBRA) % MAX_COBRA;
    bool vaiComer = !bateu && nx == comidaX && ny == comidaY;
    if (!bateu) {
      // o rabo sai do lugar no mesmo passo, entao andar pra onde ele esta nao mata
      bool raboSai = !crescer && !vaiComer;
      if (ocupado[nx][ny] && !(raboSai && nx == cx[rabo] && ny == cy[rabo])) bateu = true;
    }
    if (bateu) { piscarCobra(); return pontos; }

    gomo(cx[cabeca], cy[cabeca]);                    // a cabeca antiga vira corpo
    if (vaiComer) crescer += 1;
    if (crescer) { crescer--; tamanho++; }
    else { ocupado[cx[rabo]][cy[rabo]] = false; celulaVazia(cx[rabo], cy[rabo]); }
    cabeca = (cabeca + 1) % MAX_COBRA;
    cx[cabeca] = nx; cy[cabeca] = ny; ocupado[nx][ny] = true;
    cabecaCobra(nx, ny, dirX, dirY);
    if (vaiComer) { pontos += nivel; placar(); novaComida(); }
    if (tamanho >= MAX_COBRA) { piscarCobra(); return pontos; }   // encheu o campo inteiro
  }
}

void fimDeJogo(int feitos) {
  bool novo = feitos > recorde;
  if (novo) { recorde = feitos; prefs.putUShort("recorde", recorde); }
  tft.fillRect(CX + 20, CY + 80, COLS * CEL - 40, 100, ESCURO);
  tft.setTextColor(VERDE);
  tft.setTextSize(2);
  tft.setCursor((TELA_W - 11 * 12) / 2, CY + 96); tft.print("FIM DE JOGO");
  char t[24];
  snprintf(t, sizeof(t), novo ? "NOVO RECORDE %d" : "PONTOS %d", feitos);
  tft.setCursor((TELA_W - strlen(t) * 12) / 2, CY + 128); tft.print(t);
  tft.setTextSize(1);
  tft.setCursor(CX + 40, CY + 160); tft.print("A: de novo  START: titulo");
  delay(500);
  esquecerApertos();
  for (;;) {
    if (apertou(BT_A)) return;
    if (apertou(BT_START)) { telaTitulo(); return; }
    delay(15);
  }
}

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

  VERDE  = tft.color565(158, 196, 64);
  MEIO   = tft.color565(96, 128, 40);
  ESCURO = tft.color565(28, 40, 20);

  prefs.begin("snake", false);
  nivel = constrain(prefs.getUChar("nivel", 4), 1, 9);
  recorde = prefs.getUShort("recorde", 0);
  randomSeed(esp_random());

  telaTitulo();
}

void loop() {
  fimDeJogo(partida());
}
