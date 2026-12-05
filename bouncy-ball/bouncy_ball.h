// BOUNCY BALL: bolinha que quica e pula entre tijolos, no clima dos celulares antigos.
// Passe por todas as argolas pra abrir a saida da fase. Espinhos e ourigos tiram vida.
// Fases, desenhos e telas sao todos proprios.
//
// Quem inclui este arquivo precisa ter, antes do #include:
//   Adafruit_ILI9341 tft (240x320 em pe);  Preferences prefs;
//   bool bouncyApertado(int b);  bool bouncyApertou(int b);  void bouncyEsquecer();
//   void bouncyTick();           // chamado o tempo todo (pra sair, desligar etc.; pode ser vazio)
//   void bouncySom(int freq, int ms);
//   BOUNCY_TRAVA() / BOUNCY_SOLTA()   // em volta de cada envio pra tela (podem ser vazios)
//   BOUNCY_TXT_JOGAR                  // texto da tela de titulo, ex.: "A: JOGAR"

#pragma once

namespace bouncy {

enum { B_CIMA, B_BAIXO, B_ESQ, B_DIR, B_PULO, B_PAUSA };

const int TELA_W = 240, TELA_H = 320;
const int T = 16;                    // tamanho do tijolo
const int LINHAS = 18;               // 18 x 16 = 288 de altura
const int JOGO_H = LINHAS * T;       // area do jogo; embaixo fica o placar
const int PLACAR_Y = JOGO_H;
const int MAX_LARG = 72;

// ======================================================================
// Fases ('#' tijolo, '^' espinho, 'O' argola, '*' cristal, 'C' bandeira de volta,
//        'E' saida, 'S' inicio, 'H' ourico que anda pros lados, 'V' ourico que sobe e desce)
// ======================================================================

#include "bouncy_fases.h"

// ======================================================================
// Estado
// ======================================================================

char mapa[LINHAS][MAX_LARG + 1];
int largura;                          // em tijolos
int fase, vidas, argolasFaltando;
long pontos, recorde;
float bx, by, vx, vy;                 // centro da bolinha, em pixels do mundo
bool noChao;
float voltaX, voltaY;                 // onde volta depois de perder uma vida
int camX;                             // primeira coluna de pixels na tela

struct Ourico { bool vivo; float x, y, vx, vy; };
const int MAX_OURICOS = 8;
Ourico ouricos[MAX_OURICOS];

uint16_t C_CEU, C_TIJOLO, C_TIJOLO_LUZ, C_REJUNTE, C_ESPINHO, C_ESPINHO_ESC, C_OURO, C_OURO_ESC, C_APAGADA,
         C_CRISTAL, C_BRANCO, C_BOLA, C_BOLA_LUZ, C_BOLA_SOMBRA, C_BOLA_BORDA, C_POSTE, C_BANDEIRA,
         C_BANDEIRA_OK, C_PORTA, C_PORTA_DENTRO, C_PORTA_GRADE, C_PORTA_ABERTA, C_OURICO, C_OURICO_ESC,
         C_PLACAR;

const float RAIO = 6;

// ======================================================================
// Desenho pixel a pixel (tudo que aparece e calculado aqui)
// ======================================================================

char tileEm(int c, int l) {
  if (c < 0 || l < 0 || c >= largura || l >= LINHAS) return '#';
  return mapa[l][c];
}

// ourico 12x12: '.' = transparente, 'X' = escuro, 'Y' = amarelo
const char OURICO[] =
  ".....X......"
  "..X..X..X..."
  "...XYYYX...."
  "..XYYYYYX..."
  "XXYYXYXYYXXX"
  "..XYYYYYYX.."
  ".XYYXXXYYX.."
  "..XYYYYYX..."
  "...XYYYX...."
  "..X..X..X..."
  ".....X......"
  "............";

uint16_t corTile(char t, int lx, int ly) {
  switch (t) {
    case '#': {
      // tijolos com rejunte; a fileira de baixo e deslocada meio tijolo
      int fy = ly & 7;
      int jx = ly < 8 ? lx : (lx + 8) & 15;
      if (fy == 7 || jx == 15) return C_REJUNTE;
      if (fy == 0 || jx == 0) return C_TIJOLO_LUZ;
      return C_TIJOLO;
    }
    case '^': {
      // dois espinhos por tijolo
      int k = lx & 7, alt = 8 - abs(2 * k - 7) / 2 * 2;
      if (ly >= T - alt) return k < 4 ? C_ESPINHO : C_ESPINHO_ESC;
      return C_CEU;
    }
    case 'O': case 'o': {
      // argola em pe (elipse vazada)
      float dx = (lx - 7.5f) / 4.5f, dy = (ly - 7.5f) / 7.8f, d = dx * dx + dy * dy;
      if (d <= 1.0f && d > 0.42f) {
        if (t == 'o') return C_APAGADA;
        return dx < 0 ? C_OURO : C_OURO_ESC;
      }
      return C_CEU;
    }
    case '*': {
      int d = abs(lx - 8) + abs(ly - 9);
      if (d <= 5) return (lx < 8 && ly < 9) ? C_BRANCO : C_CRISTAL;
      return C_CEU;
    }
    case 'C': case 'c':
      if (lx == 4 && ly >= 2) return C_POSTE;
      if (lx >= 5 && ly >= 2 && ly <= 8 && lx - 5 <= 6 - abs(ly - 5)) return t == 'c' ? C_BANDEIRA_OK : C_BANDEIRA;
      return C_CEU;
    case 'E': {
      if (lx <= 1 || lx >= 14 || ly <= 1) return C_PORTA;
      if (argolasFaltando > 0) return (lx % 3 == 0) ? C_PORTA_GRADE : C_PORTA_DENTRO;
      return C_PORTA_ABERTA;
    }
    default: return C_CEU;
  }
}

uint16_t corMundo(int wx, int wy) {
  // bolinha
  float dx = wx + 0.5f - bx, dy = wy + 0.5f - by, d2 = dx * dx + dy * dy;
  if (vidas > 0 && d2 <= RAIO * RAIO) {
    if (d2 > (RAIO - 1.2f) * (RAIO - 1.2f)) return C_BOLA_BORDA;
    if (dx > -3.5f && dx < -1 && dy > -3.5f && dy < -1) return C_BOLA_LUZ;
    if (dx + dy > 3) return C_BOLA_SOMBRA;
    return C_BOLA;
  }
  // ouricos
  for (auto &o : ouricos) {
    if (!o.vivo) continue;
    int lx = wx - (int)o.x, ly = wy - (int)o.y;
    if (lx >= 0 && ly >= 0 && lx < 12 && ly < 12) {
      char p = OURICO[ly * 12 + lx];
      if (p == 'X') return C_OURICO_ESC;
      if (p == 'Y') return C_OURICO;
    }
  }
  return corTile(tileEm(wx / T, wy / T), wx % T, wy % T);
}

uint16_t faixa[TELA_W * 16];

// Redesenha um retangulo do mundo (so a parte que esta na tela)
void desenharMundo(int wx, int wy, int w, int h) {
  int x0 = max(wx, camX), x1 = min(wx + w, camX + TELA_W);
  int y0 = max(wy, 0), y1 = min(wy + h, JOGO_H);
  if (x0 >= x1 || y0 >= y1) return;
  int lw = x1 - x0;
  for (int y = y0; y < y1; y += 16) {
    int n = min(16, y1 - y);
    uint16_t *p = faixa;
    for (int j = 0; j < n; j++)
      for (int x = x0; x < x1; x++) *p++ = corMundo(x, y + j);
    BOUNCY_TRAVA();
    tft.startWrite();
    tft.setAddrWindow(x0 - camX, y, lw, n);
    tft.writePixels(faixa, lw * n);
    tft.endWrite();
    BOUNCY_SOLTA();
  }
}

void desenharTudo() { desenharMundo(camX, 0, TELA_W, JOGO_H); }

void desenharTile(int c, int l) { desenharMundo(c * T, l * T, T, T); }

void desenharPlacar() {
  BOUNCY_TRAVA();
  tft.fillRect(0, PLACAR_Y, TELA_W, TELA_H - PLACAR_Y, C_PLACAR);
  for (int i = 0; i < vidas && i < 5; i++) {
    tft.fillCircle(12 + i * 15, PLACAR_Y + 16, 5, C_BOLA);
    tft.drawPixel(10 + i * 15, PLACAR_Y + 14, C_BOLA_LUZ);
  }
  int ax = 96;
  tft.drawRoundRect(ax - 4, PLACAR_Y + 8, 9, 17, 4, C_OURO);
  tft.drawRoundRect(ax - 3, PLACAR_Y + 9, 7, 15, 3, C_OURO);
  tft.setTextSize(2);
  tft.setTextColor(C_BRANCO);
  tft.setCursor(ax + 9, PLACAR_Y + 9);
  tft.printf("%d", argolasFaltando);
  char p[12];
  snprintf(p, sizeof(p), "%06ld", pontos);
  tft.setCursor(TELA_W - 6 - 6 * 12, PLACAR_Y + 9);
  tft.print(p);
  BOUNCY_SOLTA();
}

// ======================================================================
// Fisica
// ======================================================================

bool solido(int wx, int wy) { return tileEm(wx / T, wy / T) == '#'; }

bool caixaBate(float cx, float cy) {
  int x0 = (int)floorf(cx - RAIO + 0.5f), x1 = (int)floorf(cx + RAIO - 0.5f);
  int y0 = (int)floorf(cy - RAIO + 0.5f), y1 = (int)floorf(cy + RAIO - 0.5f);
  return solido(x0, y0) || solido(x1, y0) || solido(x0, y1) || solido(x1, y1) ||
         solido((x0 + x1) / 2, y0) || solido((x0 + x1) / 2, y1);
}

void moverBola() {
  const float ACEL = 0.32f, MAX_VX = 2.4f, GRAV = 0.32f, PULO = 6.6f;
  if (bouncyApertado(B_ESQ))      vx -= ACEL;
  else if (bouncyApertado(B_DIR)) vx += ACEL;
  else                            vx *= 0.84f;
  vx = constrain(vx, -MAX_VX, MAX_VX);
  if (fabsf(vx) < 0.05f) vx = 0;

  if (noChao && (bouncyApertado(B_PULO) || bouncyApertado(B_CIMA))) { vy = -PULO; noChao = false; bouncySom(700, 30); }
  vy = min(vy + GRAV, 7.0f);

  // anda no X e depois no Y, voltando se bater
  float nx = bx + vx;
  if (caixaBate(nx, by)) {
    int passo = vx > 0 ? 1 : -1;
    while (!caixaBate(bx + passo * 0.5f, by) && fabsf(nx - bx) > 0.5f) bx += passo * 0.5f;
    vx = 0;
  } else bx = nx;

  float ny = by + vy;
  noChao = false;
  if (caixaBate(bx, ny)) {
    int passo = vy > 0 ? 1 : -1;
    while (!caixaBate(bx, by + passo * 0.5f)) by += passo * 0.5f;
    if (vy > 0) {
      noChao = true;
      vy = vy > 3.0f ? -vy * 0.35f : 0;   // quica um pouquinho quando cai de alto
      if (vy < 0) noChao = false;
    } else vy = 0;
  } else by = ny;
}

void moverOuricos() {
  for (auto &o : ouricos) {
    if (!o.vivo) continue;
    float nx = o.x + o.vx, ny = o.y + o.vy;
    bool bate = solido(nx, ny) || solido(nx + 11, ny) || solido(nx, ny + 11) || solido(nx + 11, ny + 11);
    if (bate) { o.vx = -o.vx; o.vy = -o.vy; }
    else { o.x = nx; o.y = ny; }
  }
}

// ======================================================================
// Partida
// ======================================================================

void carregarFase() {
  const Fase &f = FASES[fase];
  largura = f.largura;
  argolasFaltando = 0;
  memset(ouricos, 0, sizeof(ouricos));
  int n = 0;
  for (int l = 0; l < LINHAS; l++) {
    for (int c = 0; c < largura; c++) {
      char t = f.linhas[l][c];
      if (t == 'S') { voltaX = c * T + 8; voltaY = l * T + 8; t = '.'; }
      if ((t == 'H' || t == 'V') && n < MAX_OURICOS) {
        ouricos[n++] = {true, (float)(c * T + 2), (float)(l * T + 2), t == 'H' ? 1.0f : 0.0f, t == 'V' ? 1.0f : 0.0f};
        t = '.';
      }
      if (t == 'O') argolasFaltando++;
      mapa[l][c] = t;
    }
    mapa[l][largura] = 0;
  }
}

void centralizarCamera(bool forcar) {
  int sx = (int)bx - camX;
  int novo = camX;
  // a tela pula de uma vez quando a bolinha chega perto da borda (redesenhar custa caro)
  if (forcar) novo = (int)bx - TELA_W / 2;
  else if (sx > TELA_W - 70) novo = (int)bx - 70;
  else if (sx < 70) novo = (int)bx - (TELA_W - 70);
  novo = constrain(novo, 0, largura * T - TELA_W);
  if (novo != camX || forcar) { camX = novo; desenharTudo(); }
}

void reaparecer() {
  bx = voltaX; by = voltaY; vx = vy = 0; noChao = false;
  centralizarCamera(true);
}

// Ve o que a bolinha esta tocando. Devolve 1 se morreu, 2 se terminou a fase.
int verificarToques() {
  int c0 = (int)(bx - RAIO) / T, c1 = (int)(bx + RAIO - 1) / T;
  int l0 = (int)(by - RAIO) / T, l1 = (int)(by + RAIO - 1) / T;
  for (int l = l0; l <= l1; l++)
    for (int c = c0; c <= c1; c++) {
      char t = tileEm(c, l);
      int tx = c * T, ty = l * T;
      if (t == '^' && by + RAIO > ty + 8 && bx + RAIO > tx + 2 && bx - RAIO < tx + 14) return 1;
      if (t == 'O' && fabsf(bx - (tx + 8)) < 6) {
        mapa[l][c] = 'o'; argolasFaltando--; pontos += 100;
        bouncySom(1500, 60);
        desenharTile(c, l); desenharPlacar();
        if (!argolasFaltando)   // abre a saida
          for (int ll = 0; ll < LINHAS; ll++) for (int cc = 0; cc < largura; cc++) if (mapa[ll][cc] == 'E') desenharTile(cc, ll);
      }
      if (t == '*') { mapa[l][c] = '.'; pontos += 50; bouncySom(2000, 40); desenharTile(c, l); desenharPlacar(); }
      if (t == 'C') {
        for (int ll = 0; ll < LINHAS; ll++) for (int cc = 0; cc < largura; cc++)
          if (mapa[ll][cc] == 'c') { mapa[ll][cc] = 'C'; desenharTile(cc, ll); }
        mapa[l][c] = 'c'; voltaX = tx + 8; voltaY = ty + 8;
        bouncySom(1000, 80); desenharTile(c, l);
      }
      if (t == 'E' && !argolasFaltando && fabsf(bx - (tx + 8)) < 6) return 2;
    }
  for (auto &o : ouricos)
    if (o.vivo && bx + RAIO - 2 > o.x + 1 && bx - RAIO + 2 < o.x + 11 && by + RAIO - 2 > o.y + 1 && by - RAIO + 2 < o.y + 11) return 1;
  return 0;
}

void esperarMs(int ms) {
  uint32_t ate = millis() + ms;
  while ((int32_t)(ate - millis()) > 0) { bouncyTick(); delay(10); }
}

void textoCentro(int y, const char *t, int tam, uint16_t cor) {
  tft.setTextSize(tam);
  tft.setTextColor(cor);
  tft.setCursor((TELA_W - (int)strlen(t) * 6 * tam) / 2, y);
  tft.print(t);
}

void caixa(const char *l1, const char *l2) {
  BOUNCY_TRAVA();
  tft.fillRoundRect(20, 110, 200, 70, 8, C_PLACAR);
  tft.drawRoundRect(20, 110, 200, 70, 8, C_OURO);
  textoCentro(124, l1, 2, C_BRANCO);
  if (l2) textoCentro(152, l2, 2, C_OURO);
  BOUNCY_SOLTA();
}

void piscarBola() {
  for (int i = 0; i < 6; i++) {
    int v = vidas; vidas = (i & 1) ? v : 0;
    desenharMundo((int)bx - 8, (int)by - 8, 16, 16);
    vidas = v;
    esperarMs(90);
  }
}

void pausa() {
  caixa("PAUSA", nullptr);
  bouncyEsquecer();
  while (!bouncyApertou(B_PAUSA)) { bouncyTick(); delay(15); }
  bouncyEsquecer();
  desenharTudo();
}

// Devolve true se passou da fase, false se acabaram as vidas
bool jogarFase() {
  carregarFase();
  BOUNCY_TRAVA();
  tft.fillScreen(C_CEU);
  char t[12]; snprintf(t, sizeof(t), "FASE %d", fase + 1);
  textoCentro(130, t, 3, C_TIJOLO);
  BOUNCY_SOLTA();
  esperarMs(1200);
  camX = 0;
  reaparecer();
  desenharPlacar();
  bouncyEsquecer();
  uint32_t proximo = millis();
  const int TICK_MS = 25;

  for (;;) {
    if (bouncyApertou(B_PAUSA)) { pausa(); proximo = millis(); }
    float ax = bx, ay = by;
    Ourico antes[MAX_OURICOS];
    memcpy(antes, ouricos, sizeof(ouricos));

    moverBola();
    moverOuricos();

    // redesenha so onde algo mudou
    int x0 = (int)min(ax, bx) - 7, y0 = (int)min(ay, by) - 7;
    int x1 = (int)max(ax, bx) + 8, y1 = (int)max(ay, by) + 8;
    desenharMundo(x0, y0, x1 - x0, y1 - y0);
    for (int i = 0; i < MAX_OURICOS; i++) {
      if (!ouricos[i].vivo) continue;
      int ox0 = (int)min(antes[i].x, ouricos[i].x), oy0 = (int)min(antes[i].y, ouricos[i].y);
      int ox1 = (int)max(antes[i].x, ouricos[i].x) + 13, oy1 = (int)max(antes[i].y, ouricos[i].y) + 13;
      desenharMundo(ox0, oy0, ox1 - ox0, oy1 - oy0);
    }
    centralizarCamera(false);

    int r = verificarToques();
    if (r == 2) { bouncySom(1200, 120); return true; }
    if (r == 1) {
      bouncySom(150, 300);
      piscarBola();
      vidas--;
      desenharPlacar();
      if (vidas <= 0) return false;
      int vx0 = (int)bx - 8, vy0 = (int)by - 8;
      reaparecer();
      desenharMundo(vx0, vy0, 16, 16);
    }

    bouncyTick();
    int32_t falta = (int32_t)(proximo + TICK_MS - millis());
    if (falta > 0) delay(falta);
    proximo = max<uint32_t>(proximo + TICK_MS, (uint32_t)millis() - TICK_MS);
  }
}

void telaTitulo() {
  BOUNCY_TRAVA();
  tft.fillScreen(C_CEU);
  // chao de tijolos embaixo
  for (int y = 256; y < TELA_H; y++)
    for (int x = 0; x < TELA_W; x += 16) {
      uint16_t linha[16];
      for (int k = 0; k < 16; k++) linha[k] = corTile('#', k, y % 16);
      tft.startWrite(); tft.setAddrWindow(x, y, 16, 1); tft.writePixels(linha, 16); tft.endWrite();
    }
  textoCentro(43, "BOUNCY", 5, C_BOLA_BORDA);
  textoCentro(40, "BOUNCY", 5, C_BOLA);
  textoCentro(98, "BALL", 5, C_BOLA_BORDA);
  textoCentro(95, "BALL", 5, C_BOLA);
  char r[20]; snprintf(r, sizeof(r), "RECORDE %06ld", recorde);
  textoCentro(222, r, 1, C_TIJOLO);
  BOUNCY_SOLTA();

  bouncyEsquecer();
  float y = 160, v = 0;
  int x = 30, dx = 2, ultimoY = 160, ultimoX = 30;
  for (uint32_t t = 0;; t++) {
    v += 0.5f; y += v;
    if (y > 240) { y = 240; v = -7.5f; }
    x += dx; if (x < 20 || x > 220) dx = -dx;
    BOUNCY_TRAVA();
    tft.fillCircle(ultimoX, ultimoY, 9, C_CEU);
    tft.fillCircle(x, (int)y, 8, C_BOLA);
    tft.fillCircle(x - 3, (int)y - 3, 2, C_BOLA_LUZ);
    if ((t / 15) & 1) textoCentro(200, BOUNCY_TXT_JOGAR, 1, C_PLACAR);
    else tft.fillRect(0, 200, TELA_W, 8, C_CEU);
    BOUNCY_SOLTA();
    ultimoX = x; ultimoY = (int)y;
    if (bouncyApertou(B_PULO)) { bouncySom(900, 60); return; }
    bouncyTick();
    delay(30);
  }
}

void fimDeJogo() {
  bool novo = pontos > recorde;
  if (novo) { recorde = pontos; prefs.putLong("bouncyRec", recorde); }
  char b[20]; snprintf(b, sizeof(b), "%06ld", pontos);
  caixa("FIM DE JOGO", novo ? "NOVO RECORDE!" : b);
  esperarMs(800);
  bouncyEsquecer();
  while (!bouncyApertou(B_PULO) && !bouncyApertou(B_PAUSA)) { bouncyTick(); delay(15); }
}

void iniciarCores() {
  C_CEU          = tft.color565(186, 222, 240);
  C_TIJOLO       = tft.color565(184, 52, 44);
  C_TIJOLO_LUZ   = tft.color565(226, 98, 80);
  C_REJUNTE      = tft.color565(110, 28, 24);
  C_ESPINHO      = tft.color565(176, 180, 190);
  C_ESPINHO_ESC  = tft.color565(96, 100, 112);
  C_OURO         = tft.color565(250, 204, 60);
  C_OURO_ESC     = tft.color565(200, 140, 20);
  C_APAGADA      = tft.color565(150, 172, 184);
  C_CRISTAL      = tft.color565(60, 196, 220);
  C_BRANCO       = tft.color565(255, 255, 255);
  C_BOLA         = tft.color565(222, 34, 34);
  C_BOLA_LUZ     = tft.color565(255, 196, 186);
  C_BOLA_SOMBRA  = tft.color565(168, 20, 20);
  C_BOLA_BORDA   = tft.color565(92, 8, 8);
  C_POSTE        = tft.color565(80, 80, 90);
  C_BANDEIRA     = tft.color565(170, 170, 170);
  C_BANDEIRA_OK  = tft.color565(50, 190, 70);
  C_PORTA        = tft.color565(70, 46, 30);
  C_PORTA_DENTRO = tft.color565(34, 22, 18);
  C_PORTA_GRADE  = tft.color565(120, 90, 60);
  C_PORTA_ABERTA = tft.color565(255, 240, 150);
  C_OURICO       = tft.color565(250, 210, 40);
  C_OURICO_ESC   = tft.color565(40, 30, 20);
  C_PLACAR       = tft.color565(26, 44, 96);
}

// Roda o jogo pra sempre (titulo -> fases -> fim de jogo -> titulo...)
void jogar() {
  iniciarCores();
  recorde = prefs.getLong("bouncyRec", 0);
  for (;;) {
    telaTitulo();
    pontos = 0; vidas = 3; fase = 0;
    for (;;) {
      if (!jogarFase()) break;
      pontos += 1000;
      desenharPlacar();
      caixa("FASE COMPLETA", "+1000");
      esperarMs(1800);
      if (++fase >= N_FASES) {
        caixa("VOCE VENCEU!", "PARABENS");
        esperarMs(2500);
        break;
      }
    }
    fimDeJogo();
  }
}

}  // namespace bouncy
