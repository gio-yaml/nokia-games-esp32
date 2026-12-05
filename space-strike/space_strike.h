// SPACE STRIKE: jogo de nave com a tela correndo pro lado, no clima dos celulares antigos.
// Tela logica de 80 pixels de largura (altura em STRIKE_LH), ampliada 3x numa ILI9341 em pe.
// Nave, inimigos, chefes, cenarios e fases sao todos proprios.
//
// Quem inclui este arquivo (ver space-strike.ino) precisa ter, antes do #include:
//   Adafruit_ILI9341 tft;  Preferences prefs;
//   bool strikeApertado(int b);  bool strikeApertou(int b);  void strikeEsquecer();
//   void strikeTick();           // chamado o tempo todo (pra sair, desligar etc.; pode ser vazio)
//   void strikeSom(int freq, int ms);
//   STRIKE_TRAVA() / STRIKE_SOLTA()   // em volta de cada envio pra tela (podem ser vazios)
//   STRIKE_TXT_JOGAR                 // texto da tela de titulo, ex.: "A: JOGAR"
//   STRIKE_LH                        // altura da tela logica (106 = tela cheia em pe, 3x = 318 px)
// Botoes: ver o enum abaixo.

#pragma once

namespace strike {

enum { B_CIMA, B_BAIXO, B_ESQ, B_DIR, B_TIRO, B_ESPECIAL, B_PAUSA };

// ======================================================================
// Tela: 80 x LH pixels logicos, cada um vira um quadradinho 3x3 com a grade do LCD
// ======================================================================

const int LW = 80, LH = STRIKE_LH, ESC = 3;
const int OX = 0, OY = (320 - LH * ESC) / 2;
const int MEIO = (LH - 48) / 2;   // desloca as telas de texto pro meio
uint8_t fb[LH][LW], fbAnt[LH][LW];
uint16_t blocoLinha[LW * ESC * ESC];
uint16_t C_FUNDO, C_GRADE, C_PIXEL, C_PIXEL_GRADE;

void limpar() { memset(fb, 0, sizeof(fb)); }
inline void px(int x, int y, uint8_t v = 1) { if (x >= 0 && y >= 0 && x < LW && y < LH) fb[y][x] = v; }

void enviarTela() {
  for (int y = 0; y < LH; y++) {
    if (!memcmp(fb[y], fbAnt[y], LW)) continue;   // so manda as linhas que mudaram
    uint16_t *d = blocoLinha;
    for (int r = 0; r < ESC; r++)
      for (int x = 0; x < LW; x++) {
        bool on = fb[y][x];
        uint16_t c = on ? C_PIXEL : C_FUNDO, g = on ? C_PIXEL_GRADE : C_GRADE;
        bool borda = r == ESC - 1;
        *d++ = borda ? g : c;
        *d++ = borda ? g : c;
        *d++ = g;
      }
    STRIKE_TRAVA();
    tft.startWrite();
    tft.setAddrWindow(OX, OY + y * ESC, LW * ESC, ESC);
    tft.writePixels(blocoLinha, LW * ESC * ESC);
    tft.endWrite();
    STRIKE_SOLTA();
    memcpy(fbAnt[y], fb[y], LW);
  }
}

// ---------------------------------------------------------------- fonte 3x5 propria

const char FONTE_CHARS[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ:-!<>.";
const uint8_t FONTE[][5] = {
  {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},{7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7},
  {2,5,7,5,5},{6,5,6,5,6},{3,4,4,4,3},{6,5,5,5,6},{7,4,6,4,7},{7,4,6,4,4},{3,4,5,5,3},{5,5,7,5,5},{7,2,2,2,7},{1,1,1,5,2},
  {5,5,6,5,5},{4,4,4,4,7},{5,7,7,5,5},{6,5,5,5,5},{2,5,5,5,2},{6,5,6,4,4},{2,5,5,6,3},{6,5,6,5,5},{3,4,2,1,6},{7,2,2,2,2},
  {5,5,5,5,7},{5,5,5,5,2},{5,5,7,7,5},{5,5,2,5,5},{5,5,2,2,2},{7,1,2,4,7},{0,2,0,2,0},{0,0,7,0,0},{2,2,2,0,2},{1,2,4,2,1},
  {4,2,1,2,4},{0,0,0,0,2},
};

void letra(int x, int y, char c, int e = 1, uint8_t v = 1) {
  if (!c) return;
  const char *p = strchr(FONTE_CHARS, c);
  if (!p) return;
  const uint8_t *g = FONTE[p - FONTE_CHARS];
  for (int r = 0; r < 5; r++)
    for (int b = 0; b < 3; b++)
      if (g[r] & (4 >> b))
        for (int i = 0; i < e; i++) for (int j = 0; j < e; j++) px(x + b * e + i, y + r * e + j, v);
}

int largura(const char *s, int e = 1) { return strlen(s) * 4 * e - e; }
void texto(int x, int y, const char *s, int e = 1, uint8_t v = 1) { for (; *s; s++, x += 4 * e) letra(x, y, *s, e, v); }
void textoCentro(int y, const char *s, int e = 1, uint8_t v = 1) { texto((LW - largura(s, e)) / 2, y, s, e, v); }

void numero(int x, int y, long n, int digitos) {
  char b[12];
  snprintf(b, sizeof(b), "%0*ld", digitos, n);
  texto(x, y, b);
}

// ---------------------------------------------------------------- sprites ('X' = pixel aceso)

struct Spr { uint8_t w, h; const char *d; };

void desenhar(const Spr &s, int x, int y, uint8_t v = 1) {
  for (int r = 0; r < s.h; r++)
    for (int c = 0; c < s.w; c++)
      if (s.d[r * s.w + c] == 'X') px(x + c, y + r, v);
}

const Spr NAVE = {7, 5,
  "XXX...."
  ".XXXXX."
  "XX.XXXX"
  ".XXXXX."
  "XXX...."};

const Spr VIDA = {5, 4,
  "XX.XX"
  "XXXXX"
  ".XXX."
  "..X.."};

// inimigos: navezinhas viradas pra esquerda
const Spr CACA = {6, 5,
  "...XX."
  ".XXXXX"
  "XXX.XX"
  ".XXXXX"
  "...XX."};

const Spr ASA1 = {8, 5,
  "....XXX."
  "..XXX..."
  "XXXXXXX."
  "..XXX..."
  "....XXX."};
const Spr ASA2 = {8, 5,
  "....XXX."
  "..XXX..."
  "XXXXXXXX"
  "..XXX..."
  "....XXX."};

const Spr CARGUEIRO = {7, 5,
  "..XXXXX"
  ".X...XX"
  "XXXXXXX"
  ".X...XX"
  "..XXXXX"};

const Spr INTERCEPTADOR = {6, 3,
  "..XXXX"
  "XXXXX."
  "..XXXX"};

const Spr PESADA = {8, 6,
  "...XXXXX"
  ".XX.X..X"
  "XXXXXXXX"
  "XXXXXXXX"
  ".XX.X..X"
  "...XXXXX"};

const Spr EXPLOSAO1 = {5, 5,
  "....."
  ".X.X."
  "..X.."
  ".X.X."
  "....."};
const Spr EXPLOSAO2 = {5, 5,
  "X...X"
  "..X.."
  ".X.X."
  "..X.."
  "X...X"};

// itens: caixinha com o simbolo da arma especial
const Spr ITENS[3] = {
  {5, 5, "XXXXX" "X...X" "XXXXX" "X...X" "XXXXX"},   // missil
  {5, 5, "XXXXX" "X...X" "X.X.X" "X...X" "XXXXX"},   // laser
  {5, 5, "XXXXX" "X.X.X" "X.X.X" "X.X.X" "XXXXX"},   // barreira
};

// icones da arma no placar
const Spr ICONE_ARMA[3] = {
  {4, 3, "XXX." ".XXX" "XXX."},
  {4, 3, "...." "XXXX" "...."},
  {4, 3, "X.X." "X.X." "X.X."},
};

// chefes: polvos, com a cabeca a direita e os tentaculos esticados pra nave
const Spr CHEFE1 = {16, 12,
  "..........XXXX.."
  "........XX....X."
  ".......X..XX...X"
  ".......X..XX...X"
  ".......X.......X"
  "..XXXXXXX.....X."
  ".X....XX.XXXXX.."
  "X..XXX..X..X...."
  ".XX...XX.XX.X..."
  "X...XX..X..X.X.."
  ".XXX..XX..X...X."
  "X....X...X......"};

const Spr CHEFE2 = {15, 13,
  ".........XXXX.."
  ".......XX....X."
  "......X.X..X..X"
  "......X.......X"
  "......X..XX...X"
  ".......X.....X."
  "XXXXX...XXXXX.."
  ".....XXXX.X...."
  "XXX.X...X..X..."
  "...X..XX....X.."
  "XX..XX..X....X."
  "..X......X....."
  "X.........X...."};

const Spr CHEFE3 = {16, 14,
  "..........X.X.X."
  ".........XXXXXXX"
  "........X......X"
  ".......X..XX...X"
  ".......X..XX...X"
  ".......X.......X"
  "........X.....X."
  "XXXX.....XXXXX.."
  "....XXXXXX.X.X.."
  "XXX.X..X..X..X.."
  "...X..X..X....X."
  "XX...X...X.....X"
  "..XXX...X......."
  ".......X........"};

const Spr *CHEFES[3] = {&CHEFE1, &CHEFE2, &CHEFE3};
const int CHEFE_ESC = 2;   // os polvos aparecem em dobro

void desenharDobro(const Spr &s, int x, int y) {
  for (int r = 0; r < s.h; r++)
    for (int c = 0; c < s.w; c++)
      if (s.d[r * s.w + c] == 'X') { px(x + c * 2, y + r * 2); px(x + c * 2 + 1, y + r * 2); px(x + c * 2, y + r * 2 + 1); px(x + c * 2 + 1, y + r * 2 + 1); }
}

// ======================================================================
// Jogo
// ======================================================================

const int TOPO = 8;                 // area de jogo comeca embaixo do placar
const int TICK_MS = 40;             // 25 passos por segundo
#define FX(v) ((int)((v) * 16))     // posicoes em 1/16 de pixel

enum { T_CACA, T_ASA, T_CARGUEIRO, T_INTERCEPTADOR, T_PESADA };
struct TipoInimigo { const Spr *s1, *s2; uint8_t hp; uint16_t pontos; int16_t vel; };
const TipoInimigo TIPOS[] = {
  {&CACA,          &CACA,          1,  5, FX(0.9)},    // caca: vai reto
  {&ASA1,          &ASA2,          1, 10, FX(0.8)},    // asa: anda em ondas
  {&CARGUEIRO,     &CARGUEIRO,     2, 15, FX(0.5)},    // cargueiro: atira reto
  {&INTERCEPTADOR, &INTERCEPTADOR, 1, 10, FX(1.2)},    // interceptador: vai atras da nave
  {&PESADA,        &PESADA,        4, 25, FX(0.35)},   // pesada: aguenta mais e mira
};

struct Inimigo { bool vivo; uint8_t tipo, hp, piscar; int16_t x, y, baseY; uint16_t t; };
struct Tiro { bool vivo; int16_t x, y, vx, vy; };
struct Explosao { bool viva; int8_t x, y; uint8_t t; };

const int MAX_INIM = 14, MAX_TIROS = 4, MAX_TIROS_INIM = 16, MAX_EXPL = 10;
Inimigo inim[MAX_INIM];
Tiro tiros[MAX_TIROS], tirosInim[MAX_TIROS_INIM];
Explosao expl[MAX_EXPL];

// fases: ondas de inimigos (tick, tipo, y, quantidade, espaco entre eles)
struct Onda { uint16_t t; uint8_t tipo, y, qtd, esp; };
const Onda FASE1[] = {{30,0,16,4,10},{150,1,24,4,10},{270,0,34,4,10},{390,1,16,5,9},{520,2,24,1,0},{600,0,12,3,10},
                      {640,0,36,3,10},{760,1,28,5,9},{900,2,16,2,40},{1020,0,24,6,7},{1150,1,20,4,10}};
const Onda FASE2[] = {{30,3,14,3,14},{160,0,30,4,10},{280,1,18,4,10},{400,2,28,2,30},{520,3,12,4,12},{660,0,20,5,8},
                      {780,1,26,5,9},{900,4,20,1,0},{1000,3,16,4,12},{1120,2,30,2,30}};
const Onda FASE3[] = {{30,1,14,5,8},{140,1,32,5,8},{260,2,20,2,25},{360,4,28,1,0},{460,3,12,5,10},{600,0,16,4,8},
                      {620,0,34,4,8},{760,4,20,2,40},{880,1,24,6,8},{1020,2,14,3,20},{1060,2,34,3,20}};
const Onda FASE4[] = {{30,4,18,2,40},{150,3,14,5,10},{290,1,22,6,8},{420,2,28,3,20},{540,0,12,6,6},{680,4,24,2,30},
                      {800,3,18,5,10},{940,1,16,6,8},{1080,2,30,3,20}};
const Onda FASE5[] = {{30,1,16,6,7},{120,0,32,6,7},{220,4,24,2,30},{330,3,14,6,9},{460,2,20,3,18},{480,2,34,3,18},
                      {600,1,26,8,6},{740,4,16,3,25},{860,3,30,6,9},{1000,0,20,8,5},{1100,2,14,3,15},{1120,2,36,3,15}};
struct Fase { const Onda *ondas; uint8_t n; bool terreno; };
const Fase FASES[] = {
  {FASE1, sizeof(FASE1) / sizeof(Onda), false},
  {FASE2, sizeof(FASE2) / sizeof(Onda), true},
  {FASE3, sizeof(FASE3) / sizeof(Onda), false},
  {FASE4, sizeof(FASE4) / sizeof(Onda), true},
  {FASE5, sizeof(FASE5) / sizeof(Onda), false},
};
const int N_FASES = 5;

// estado da partida
int fase, volta;                    // volta: quantas vezes zerou (fica mais dificil)
long pontos, recorde;
int vidas;
int naveX, naveY;
int invencivel, cadencia;
uint32_t tick, scroll;
int mortes;

enum { ARMA_MISSIL, ARMA_LASER, ARMA_BARREIRA };
int arma, municao;
struct { bool ativo; int16_t x, y; uint8_t t; } especial;
struct { bool vivo; int16_t x; int8_t y; uint8_t tipo; } item;

struct {
  bool ativo, entrando;
  int16_t x, y, vy;
  int hp, hpMax;
  uint8_t spr, piscar;
  uint16_t t;
} chefe;

struct Estrela { uint8_t x, y, v; } estrelas[30];

// ---------------------------------------------------------------- utilidades

const Spr &sprInimigo(const Inimigo &e) {
  const TipoInimigo &t = TIPOS[e.tipo];
  return (e.t / 6) & 1 ? *t.s2 : *t.s1;
}

bool sobrepoe(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh) {
  return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah;
}

void explodir(int x, int y) {
  for (auto &e : expl) if (!e.viva) { e = {true, (int8_t)x, (int8_t)y, 0}; break; }
}

const uint8_t TERRENO[32] = {3,3,4,5,6,6,5,4,3,3,3,4,4,5,7,8,8,7,5,4,3,3,3,3,4,6,7,7,6,4,3,3};
int alturaTerreno(int coluna) { return TERRENO[(coluna / 3) % 32]; }

const int8_t ONDA_SENO[32] = {0,1,2,3,4,5,5,6,6,6,5,5,4,3,2,1,0,-1,-2,-3,-4,-5,-5,-6,-6,-6,-5,-5,-4,-3,-2,-1};

int dificuldade() { return fase + volta * N_FASES; }

void tiroInimigo(int x, int y, float vx, float vy) {
  for (auto &t : tirosInim)
    if (!t.vivo) { t = {true, (int16_t)FX(x), (int16_t)FX(y), (int16_t)FX(vx), (int16_t)FX(vy)}; return; }
}

void tiroMirado(int x, int y, float vel) {
  float dx = (naveX + 3) - x, dy = (naveY + 2) - y;
  if (dx > -4) dx = -4;                             // sempre pra esquerda
  float d = sqrtf(dx * dx + dy * dy);
  tiroInimigo(x, y, vel * dx / d, vel * dy / d);
}

void ganharPontos(int p) { pontos += p; if (pontos > 99999) pontos = 99999; }

// ---------------------------------------------------------------- desenho da partida

void desenharPlacar() {
  for (int i = 0; i < vidas && i < 4; i++) desenhar(VIDA, i * 6, 1);
  desenhar(ICONE_ARMA[arma], 34, 2);
  numero(39, 1, municao, 2);
  numero(60, 1, pontos, 5);
  for (int x = 0; x < LW; x += 2) px(x, 7);          // linha pontilhada separando o placar
}

void desenharCenario() {
  for (auto &s : estrelas) px(s.x, s.y);
  if (FASES[fase].terreno)
    for (int x = 0; x < LW; x++) {
      int h = alturaTerreno(scroll + x);
      for (int y = LH - h; y < LH; y++) px(x, y, y == LH - h || ((x + y + scroll) & 1));
    }
}

void desenharTudo() {
  limpar();
  desenharCenario();
  desenharPlacar();
  for (auto &e : inim) if (e.vivo && !(e.piscar & 1)) desenhar(sprInimigo(e), e.x >> 4, e.y >> 4);
  if (chefe.ativo && !(chefe.piscar & 1)) desenharDobro(*CHEFES[chefe.spr], chefe.x >> 4, chefe.y >> 4);
  for (auto &t : tiros) if (t.vivo) { px(t.x >> 4, t.y >> 4); px((t.x >> 4) + 1, t.y >> 4); }
  for (auto &t : tirosInim) if (t.vivo) { px(t.x >> 4, t.y >> 4); px((t.x >> 4) - 1, t.y >> 4); }
  if (especial.ativo) {
    if (arma == ARMA_MISSIL) {
      int x = especial.x >> 4, y = especial.y;
      for (int i = 0; i < 4; i++) { px(x + i, y); px(x + i, y + 1); }
      px(x + 4, y); px(x - 1, y + 1);
    } else if (arma == ARMA_LASER) {
      for (int x = naveX + 7; x < LW; x++) { px(x, naveY + 2); if (especial.t & 1) px(x, naveY + 1); }
    } else {
      int x = especial.x >> 4;
      for (int y = especial.y - 20; y <= especial.y + 20; y++) if (y > TOPO) { px(x, y); if (y & 1) px(x + 1, y); }
    }
  }
  if (item.vivo && ((tick / 4) & 1)) desenhar(ITENS[item.tipo], item.x >> 4, item.y);
  for (auto &e : expl) if (e.viva) desenhar(e.t < 4 ? EXPLOSAO1 : EXPLOSAO2, e.x, e.y);
  if (vidas > 0 && !(invencivel && (tick & 2))) desenhar(NAVE, naveX, naveY);
}

// ---------------------------------------------------------------- partes da partida

void iniciarEstrelas() {
  for (auto &s : estrelas) s = {(uint8_t)random(LW), (uint8_t)random(TOPO + 1, LH), (uint8_t)random(1, 3)};
}

void moverEstrelas() {
  for (auto &s : estrelas)
    if ((tick % (s.v == 1 ? 4 : 2)) == 0) {
      if (s.x == 0) { s.x = LW - 1; s.y = random(TOPO + 1, LH); } else s.x--;
    }
}

void soltarInimigos() {
  const Fase &f = FASES[fase];
  for (int w = 0; w < f.n; w++) {
    const Onda &o = f.ondas[w];
    for (int k = 0; k < o.qtd; k++) {
      if (tick != (uint32_t)(o.t + k * o.esp)) continue;
      for (auto &e : inim) if (!e.vivo) {
        int y = TOPO + (o.y - TOPO) * (LH - TOPO - 10) / (48 - TOPO - 10);
        e = {true, o.tipo, TIPOS[o.tipo].hp, 0, (int16_t)FX(LW), (int16_t)FX(y), (int16_t)FX(y), 0};
        break;
      }
    }
  }
}

uint32_t fimDasOndas() {
  const Fase &f = FASES[fase];
  uint32_t fim = 0;
  for (int w = 0; w < f.n; w++) fim = max<uint32_t>(fim, f.ondas[w].t + f.ondas[w].qtd * f.ondas[w].esp);
  return fim;
}

void moverInimigos() {
  int d = dificuldade();
  for (auto &e : inim) {
    if (!e.vivo) continue;
    e.t++;
    if (e.piscar) e.piscar--;
    e.x -= TIPOS[e.tipo].vel + d * 2;
    switch (e.tipo) {
      case T_ASA: e.y = e.baseY + FX(ONDA_SENO[(e.t * 2) & 31]); break;
      case T_CARGUEIRO:
        if (e.t % max(30, 70 - d * 6) == 20) tiroInimigo((e.x >> 4) - 1, (e.y >> 4) + 2, -1.4f - d * 0.1f, 0);
        break;
      case T_INTERCEPTADOR:
        if ((e.x >> 4) < 64) {
          int alvo = FX(naveY + 1), passo = FX(0.5);
          if (e.y < alvo) e.y += min(passo, alvo - e.y); else e.y -= min(passo, e.y - alvo);
        }
        break;
      case T_PESADA:
        if (e.t % max(28, 55 - d * 4) == 25) tiroMirado((e.x >> 4) - 1, (e.y >> 4) + 3, 1.3f + d * 0.08f);
        break;
    }
    if ((e.x >> 4) < -8) e.vivo = false;
  }
}

void atingirInimigo(Inimigo &e, int dano) {
  if (dano >= e.hp) {
    e.vivo = false;
    explodir(e.x >> 4, e.y >> 4);
    ganharPontos(TIPOS[e.tipo].pontos);
    strikeSom(220, 50);
    if (++mortes % 10 == 0 && !item.vivo) { item.vivo = true; item.x = e.x; item.y = e.y >> 4; item.tipo = (mortes / 10) % 3; }
  } else {
    e.hp -= dano;
    e.piscar = 4;
  }
}

void atingirChefe(int dano) {
  if (!chefe.ativo || chefe.entrando) return;
  chefe.hp -= dano;
  chefe.piscar = 4;
  if (chefe.hp <= 0) {
    chefe.ativo = false;
    const Spr &s = *CHEFES[chefe.spr];
    for (int i = 0; i < 10; i++) explodir((chefe.x >> 4) + random(s.w * CHEFE_ESC - 4), (chefe.y >> 4) + random(s.h * CHEFE_ESC - 4));
    ganharPontos(100 * (fase + 1) * (volta + 1));
    strikeSom(150, 400);
  }
}

int chaoChefe() { return LH - (FASES[fase].terreno ? 9 : 0) - CHEFES[chefe.spr]->h * CHEFE_ESC; }

void iniciarChefe() {
  chefe.ativo = true; chefe.entrando = true;
  chefe.spr = fase % 3;
  chefe.x = FX(LW);
  chefe.y = FX((TOPO + chaoChefe()) / 2);
  chefe.vy = FX(0.4 + dificuldade() * 0.06);
  chefe.hpMax = chefe.hp = 25 + 10 * dificuldade();
  chefe.t = 0; chefe.piscar = 0;
}

void moverChefe() {
  if (!chefe.ativo) return;
  const Spr &s = *CHEFES[chefe.spr];
  if (chefe.piscar) chefe.piscar--;
  if (chefe.entrando) {
    chefe.x -= FX(0.5);
    if ((chefe.x >> 4) <= LW - s.w * CHEFE_ESC - 3) chefe.entrando = false;
    return;
  }
  chefe.t++;
  // a cada terco da vida o chefe muda de ataque e fica mais rapido
  int etapa = chefe.hp * 3 > chefe.hpMax * 2 ? 0 : chefe.hp * 3 > chefe.hpMax ? 1 : 2;
  int vy = etapa == 2 ? chefe.vy * 2 : chefe.vy;
  chefe.y += chefe.vy > 0 ? abs(vy) : -abs(vy);
  if ((chefe.y >> 4) <= TOPO) { chefe.y = FX(TOPO); chefe.vy = abs(chefe.vy); }
  if ((chefe.y >> 4) >= chaoChefe()) { chefe.y = FX(chaoChefe()); chefe.vy = -abs(chefe.vy); }

  int d = dificuldade();
  int bx = (chefe.x >> 4) - 1, by = (chefe.y >> 4) + s.h * CHEFE_ESC / 2;
  float vel = 1.2f + d * 0.12f;
  if (etapa == 0 && chefe.t % max(24, 48 - d * 4) == 0) tiroMirado(bx, by, vel);
  if (etapa == 1 && chefe.t % max(26, 44 - d * 3) == 0) {
    tiroInimigo(bx, by, -vel, -0.5f); tiroInimigo(bx, by, -vel, 0); tiroInimigo(bx, by, -vel, 0.5f);
  }
  if (etapa == 2) {
    int ciclo = chefe.t % max(36, 56 - d * 3);
    if (ciclo == 0 || ciclo == 5 || ciclo == 10) tiroMirado(bx, by, vel + 0.3f);
    if (ciclo == 24) { tiroInimigo(bx, by - 3, -vel, -0.6f); tiroInimigo(bx, by + 3, -vel, 0.6f); }
  }
}

bool bateNoChefe(int x, int y, int w, int h) {
  if (!chefe.ativo) return false;
  const Spr &s = *CHEFES[chefe.spr];
  return sobrepoe(x, y, w, h, chefe.x >> 4, chefe.y >> 4, s.w * CHEFE_ESC, s.h * CHEFE_ESC);
}

void moverTiros() {
  for (auto &t : tiros) {
    if (!t.vivo) continue;
    t.x += t.vx;
    int x = t.x >> 4, y = t.y >> 4;
    if (x >= LW) { t.vivo = false; continue; }
    for (auto &e : inim) {
      if (!e.vivo) continue;
      const Spr &s = sprInimigo(e);
      if (sobrepoe(x, y, 2, 1, e.x >> 4, e.y >> 4, s.w, s.h)) { atingirInimigo(e, 1); t.vivo = false; break; }
    }
    if (t.vivo && bateNoChefe(x, y, 2, 1)) { atingirChefe(1); t.vivo = false; }
  }
  for (auto &t : tirosInim) {
    if (!t.vivo) continue;
    t.x += t.vx; t.y += t.vy;
    int x = t.x >> 4, y = t.y >> 4;
    if (x < -2 || y <= TOPO || y >= LH) t.vivo = false;
  }
}

void usarEspecial() {
  if (especial.ativo || municao <= 0) return;
  municao--;
  especial.ativo = true; especial.t = 0;
  especial.x = FX(naveX + 7); especial.y = naveY + 2;
  strikeSom(arma == ARMA_LASER ? 1200 : 600, 120);
}

void moverEspecial() {
  if (!especial.ativo) return;
  especial.t++;
  if (arma == ARMA_MISSIL) {
    // atravessa os inimigos comuns; no chefe explode
    especial.x += FX(2.5);
    int x = especial.x >> 4, y = especial.y;
    for (auto &e : inim) {
      if (!e.vivo) continue;
      const Spr &s = sprInimigo(e);
      if (sobrepoe(x - 1, y, 6, 2, e.x >> 4, e.y >> 4, s.w, s.h)) atingirInimigo(e, 5);
    }
    if (bateNoChefe(x - 1, y, 6, 2)) { atingirChefe(6); explodir(x, y - 2); especial.ativo = false; }
    if (x >= LW) especial.ativo = false;
  } else if (arma == ARMA_LASER) {
    // raio na linha da nave por 10 passos
    int y = naveY + 1;
    for (auto &e : inim) {
      if (!e.vivo) continue;
      const Spr &s = sprInimigo(e);
      if (sobrepoe(naveX + 7, y, LW, 2, e.x >> 4, e.y >> 4, s.w, s.h)) atingirInimigo(e, 9);
    }
    if (bateNoChefe(naveX + 7, y, LW, 2)) atingirChefe(1);
    if (especial.t >= 10) especial.ativo = false;
  } else {
    // parede que avanca apagando inimigos e tiros
    especial.x += FX(2);
    int x = especial.x >> 4, y0 = especial.y - 20;
    for (auto &e : inim) {
      if (!e.vivo) continue;
      const Spr &s = sprInimigo(e);
      if (sobrepoe(x, y0, 2, 41, e.x >> 4, e.y >> 4, s.w, s.h)) atingirInimigo(e, 9);
    }
    for (auto &t : tirosInim)
      if (t.vivo && sobrepoe(x - 1, y0, 4, 41, t.x >> 4, t.y >> 4, 1, 1)) t.vivo = false;
    if (bateNoChefe(x, y0, 2, 41)) { atingirChefe(8); especial.ativo = false; }
    if (x >= LW) especial.ativo = false;
  }
}

void pegarItem() {
  if (!item.vivo) return;
  item.x -= FX(0.5);
  if ((item.x >> 4) < -5) { item.vivo = false; return; }
  if (sobrepoe(naveX, naveY, 7, 5, item.x >> 4, item.y, 5, 5)) {
    if (item.tipo == arma) municao = min(99, municao + 3);
    else { arma = item.tipo; municao = 3; }
    item.vivo = false;
    ganharPontos(10);
    strikeSom(1500, 80);
  }
}

void perderVida() {
  explodir(naveX + 1, naveY);
  strikeSom(110, 350);
  vidas--;
  invencivel = 50;
  naveX = 4; naveY = (TOPO + LH) / 2 - 4;
}

void verificarNave() {
  if (invencivel) { invencivel--; return; }
  int hx = naveX + 1, hy = naveY + 1, hw = 5, hh = 3;   // hitbox um pouco menor que o desenho
  for (auto &t : tirosInim)
    if (t.vivo && sobrepoe(hx, hy, hw, hh, (t.x >> 4) - 1, t.y >> 4, 2, 1)) { t.vivo = false; perderVida(); return; }
  for (auto &e : inim) {
    if (!e.vivo) continue;
    const Spr &s = sprInimigo(e);
    if (sobrepoe(hx, hy, hw, hh, e.x >> 4, e.y >> 4, s.w, s.h)) { atingirInimigo(e, 99); perderVida(); return; }
  }
  if (bateNoChefe(hx, hy, hw, hh)) { perderVida(); return; }
  if (FASES[fase].terreno)
    for (int x = naveX; x < naveX + 7; x++)
      if (naveY + 4 >= LH - alturaTerreno(scroll + x)) { perderVida(); return; }
}

void moverNave() {
  if (strikeApertado(B_CIMA))  naveY--;
  if (strikeApertado(B_BAIXO)) naveY++;
  if (strikeApertado(B_ESQ))   naveX--;
  if (strikeApertado(B_DIR))   naveX++;
  naveX = constrain(naveX, 0, LW - 7);
  naveY = constrain(naveY, TOPO + 1, LH - 5);

  if (cadencia) cadencia--;
  if (strikeApertado(B_TIRO) && !cadencia) {
    for (auto &t : tiros) if (!t.vivo) {
      t = {true, (int16_t)FX(naveX + 7), (int16_t)FX(naveY + 2), (int16_t)FX(3), 0};
      cadencia = 5;
      strikeSom(2400, 6);
      break;
    }
  }
  if (strikeApertou(B_ESPECIAL)) usarEspecial();
}

void moverExplosoes() { for (auto &e : expl) if (e.viva && ++e.t >= 8) e.viva = false; }

// ---------------------------------------------------------------- telas

void esperarPasso(uint32_t &proximo) {
  strikeTick();
  int32_t falta = (int32_t)(proximo - millis());
  if (falta > 0) delay(falta);
  proximo = max<uint32_t>(proximo + TICK_MS, (uint32_t)millis());
}

void esperarMs(int ms) {
  uint32_t ate = millis() + ms;
  while ((int32_t)(ate - millis()) > 0) { strikeTick(); delay(15); }
}

void caixa(const char *l1, const char *l2) {
  for (int y = MEIO + 17; y < MEIO + 36; y++)
    for (int x = 6; x < LW - 6; x++) px(x, y, y == MEIO + 17 || y == MEIO + 35 || x == 6 || x == LW - 7);
  textoCentro(MEIO + 20, l1);
  if (l2) textoCentro(MEIO + 28, l2);
}

void mostrarFase() {
  char t[12];
  snprintf(t, sizeof(t), "FASE %d", fase + 1);
  uint32_t proximo = millis();
  for (int i = 0; i < 40; i++) {
    tick++; moverEstrelas();
    limpar(); desenharCenario(); desenharPlacar();
    textoCentro(MEIO + 20, t, 2);
    enviarTela();
    esperarPasso(proximo);
  }
}

void pausa() {
  caixa("PAUSA", nullptr);
  enviarTela();
  strikeEsquecer();
  while (!strikeApertou(B_PAUSA)) { strikeTick(); delay(15); }
  strikeEsquecer();
}

// Uma fase inteira, com chefe no fim. Devolve false se acabaram as vidas.
bool jogarFase() {
  memset(inim, 0, sizeof(inim)); memset(tiros, 0, sizeof(tiros));
  memset(tirosInim, 0, sizeof(tirosInim)); memset(expl, 0, sizeof(expl));
  especial.ativo = false; item.vivo = false; chefe.ativo = false;
  naveX = 4; naveY = (TOPO + LH) / 2 - 4; invencivel = 0; cadencia = 0;
  tick = 0; scroll = 0;
  mostrarFase();
  tick = 0;
  uint32_t fim = fimDasOndas();
  bool chefeVeio = false;
  int depoisDoChefe = -1;
  uint32_t proximo = millis();
  strikeEsquecer();

  for (;;) {
    if (strikeApertou(B_PAUSA)) { pausa(); proximo = millis(); }
    tick++;
    if (FASES[fase].terreno && (tick & 1)) scroll++;
    moverEstrelas();
    if (!chefeVeio) soltarInimigos();
    moverNave();
    moverInimigos();
    moverChefe();
    moverTiros();
    moverEspecial();
    pegarItem();
    moverExplosoes();
    if (vidas > 0) verificarNave();

    if (!chefeVeio && tick > fim + 60) {
      bool vazio = true;
      for (auto &e : inim) if (e.vivo) vazio = false;
      if (vazio) { iniciarChefe(); chefeVeio = true; strikeSom(400, 300); }
    }
    if (chefeVeio && !chefe.ativo && depoisDoChefe < 0) depoisDoChefe = 50;
    desenharTudo();
    enviarTela();

    if (vidas <= 0) {
      for (int i = 0; i < 20; i++) { moverExplosoes(); desenharTudo(); enviarTela(); esperarPasso(proximo); }
      return false;
    }
    if (depoisDoChefe > 0 && --depoisDoChefe == 0) return true;
    esperarPasso(proximo);
  }
}

void faseCompleta() {
  int bonus = 50 * (fase + 1);
  ganharPontos(bonus);
  limpar(); desenharPlacar();
  char b[16]; snprintf(b, sizeof(b), "BONUS %d", bonus);
  caixa("FASE COMPLETA", b);
  enviarTela();
  strikeSom(880, 120); esperarMs(150); strikeSom(1320, 200);
  esperarMs(2000);
}

void telaVitoria() {
  limpar(); desenharPlacar();
  caixa("VOCE VENCEU!", "MAIS DIFICIL...");
  enviarTela();
  esperarMs(3000);
}

void fimDeJogo() {
  bool novo = pontos > recorde;
  if (novo) { recorde = pontos; prefs.putLong("strikeRec", recorde); }
  char b[16]; snprintf(b, sizeof(b), "%05ld", pontos);
  limpar(); desenharPlacar();
  caixa("FIM DE JOGO", novo ? "NOVO RECORDE!" : b);
  enviarTela();
  esperarMs(800);
  strikeEsquecer();
  while (!strikeApertou(B_TIRO) && !strikeApertou(B_PAUSA)) { strikeTick(); delay(15); }
}

// ---------------------------------------------------------------- abertura

// Letras grossas do nome (7 de altura), desenhadas em dobro e inclinadas
struct LetraGrande { char c; uint8_t w; const char *d; };
const LetraGrande LETRAS_NOME[] = {
  {'S', 5, ".XXXX" "XX..." "XX..." ".XXX." "...XX" "...XX" "XXXX."},
  {'P', 5, "XXXX." "XX.XX" "XX.XX" "XXXX." "XX..." "XX..." "XX..."},
  {'A', 5, ".XXX." "XX.XX" "XX.XX" "XXXXX" "XX.XX" "XX.XX" "XX.XX"},
  {'C', 5, ".XXXX" "XX..." "XX..." "XX..." "XX..." "XX..." ".XXXX"},
  {'E', 5, "XXXXX" "XX..." "XX..." "XXXX." "XX..." "XX..." "XXXXX"},
  {'T', 6, "XXXXXX" "..XX.." "..XX.." "..XX.." "..XX.." "..XX.." "..XX.."},
  {'R', 5, "XXXX." "XX.XX" "XX.XX" "XXXX." "XX.X." "XX.XX" "XX.XX"},
  {'I', 2, "XX" "XX" "XX" "XX" "XX" "XX" "XX"},
  {'K', 5, "XX.XX" "XX.XX" "XXXX." "XXX.." "XXXX." "XX.XX" "XX.XX"},
};

const LetraGrande *letraGrande(char c) {
  for (auto &l : LETRAS_NOME) if (l.c == c) return &l;
  return nullptr;
}

int larguraNome(const char *s) {
  int w = 0;
  for (; *s; s++) { const LetraGrande *l = letraGrande(*s); if (l) w += l->w * 2 + 2; }
  return w - 2 + 3;   // +3 da inclinacao
}

// Escreve apagando pixels (o fundo da abertura e escuro)
void nomeInclinado(int y, const char *s) {
  int x = (LW - larguraNome(s)) / 2;
  for (; *s; s++) {
    const LetraGrande *l = letraGrande(*s);
    if (!l) continue;
    for (int r = 0; r < 7; r++)
      for (int c = 0; c < l->w; c++)
        if (l->d[r * l->w + c] == 'X')
          for (int j = 0; j < 2; j++) {
            int yy = r * 2 + j, inclina = (13 - yy) / 4;
            px(x + c * 2 + inclina, y + yy, 0);
            px(x + c * 2 + 1 + inclina, y + yy, 0);
          }
    x += l->w * 2 + 2;
  }
}

void telaTitulo() {
  iniciarEstrelas();
  uint32_t proximo = millis();
  int naveTX = -8;
  strikeEsquecer();
  for (tick = 0;; tick++) {
    moverEstrelas();
    memset(fb, 1, sizeof(fb));                       // fundo escuro
    for (auto &s : estrelas) px(s.x, s.y, 0);
    nomeInclinado(MEIO - 10, "SPACE");
    nomeInclinado(MEIO + 7, "STRIKE");
    naveTX = naveTX > LW ? -8 : naveTX + 1;
    desenhar(NAVE, naveTX, MEIO + 30, 0);
    if ((tick / 12) & 1) textoCentro(MEIO + 44, STRIKE_TXT_JOGAR, 1, 0);
    else { char r[16]; snprintf(r, sizeof(r), "REC %05ld", recorde); textoCentro(MEIO + 44, r, 1, 0); }
    enviarTela();
    if (strikeApertou(B_TIRO)) { strikeSom(1000, 80); return; }
    esperarPasso(proximo);
  }
}

// Prepara as cores e a moldura da tela (chamar uma vez antes de jogar)
void iniciarTela() {
  C_FUNDO       = tft.color565(170, 200, 150);
  C_GRADE       = tft.color565(156, 186, 136);
  C_PIXEL       = tft.color565(24, 36, 24);
  C_PIXEL_GRADE = tft.color565(60, 76, 54);
  STRIKE_TRAVA();
  tft.fillScreen(tft.color565(12, 16, 12));
  tft.fillRect(0, max(0, OY - 6), LW * ESC, min(320, LH * ESC + 12), C_FUNDO);
  STRIKE_SOLTA();
  memset(fbAnt, 2, sizeof(fbAnt));   // forca desenhar tudo na primeira vez
}

// Roda o jogo pra sempre (titulo -> partida -> fim de jogo -> titulo...)
void jogar() {
  iniciarTela();
  recorde = prefs.getLong("strikeRec", 0);
  randomSeed(esp_random());
  for (;;) {
    telaTitulo();
    fase = 0; volta = 0; pontos = 0; vidas = 3; mortes = 0;
    arma = ARMA_MISSIL; municao = 3;
    iniciarEstrelas();
    for (;;) {
      if (!jogarFase()) break;
      faseCompleta();
      if (++fase >= N_FASES) { telaVitoria(); fase = 0; volta++; }
    }
    fimDeJogo();
  }
}

}  // namespace strike
