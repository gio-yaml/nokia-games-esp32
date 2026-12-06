#pragma once

#ifndef GAME_IDLE
#define GAME_IDLE()
#endif
#ifndef SCREEN_LOCK
#define SCREEN_LOCK()
#define SCREEN_UNLOCK()
#endif
#ifndef PLAY_TEXT
#define PLAY_TEXT "PRESS A"
#endif

namespace bouncy {

#include "bouncy_levels.h"

// The world is built from 16 px tiles; on screen each tile takes PX pixels.
const int T = 16;
const int ROWS = 18;
const int MAX_WIDTH = 72;
const int TS = SCREEN_W >= 200 ? 2 : 1;
const int PX = (SCREEN_H - (TS == 2 ? 32 : 18)) / ROWS;
const int GAME_H = ROWS * PX;
const int HUD_Y = GAME_H, HUD_H = SCREEN_H - GAME_H;
const int VIEW_W = SCREEN_W * T / PX;
const float R = 6;

char tiles[ROWS][MAX_WIDTH + 1];
int width;
int level, lives, ringsLeft;
long score, best;
float bx, by, vx, vy;
bool onGround;
float spawnX, spawnY;
int camX;

struct Hedgehog { bool alive; float x, y, vx, vy; };
const int MAX_HEDGEHOGS = 8;
Hedgehog hedgehogs[MAX_HEDGEHOGS];

uint16_t C_SKY, C_BRICK, C_BRICK_LIGHT, C_MORTAR, C_SPIKE, C_SPIKE_DARK, C_GOLD, C_GOLD_DARK, C_RING_USED,
         C_GEM, C_WHITE, C_BALL, C_BALL_LIGHT, C_BALL_SHADE, C_BALL_EDGE, C_POLE, C_FLAG, C_FLAG_ON,
         C_DOOR, C_DOOR_INSIDE, C_DOOR_BARS, C_DOOR_OPEN, C_HEDGEHOG, C_HEDGEHOG_DARK, C_HUD;

// ---------------------------------------------------------------- drawing

char tileAt(int c, int r) {
  if (c < 0 || r < 0 || c >= width || r >= ROWS) return '#';
  return tiles[r][c];
}

const char HEDGEHOG[] =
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

uint16_t tileColor(char t, int lx, int ly) {
  switch (t) {
    case '#': {
      int fy = ly & 7;
      int jx = ly < 8 ? lx : (lx + 8) & 15;
      if (fy == 7 || jx == 15) return C_MORTAR;
      if (fy == 0 || jx == 0) return C_BRICK_LIGHT;
      return C_BRICK;
    }
    case '^': {
      int k = lx & 7, h = 8 - abs(2 * k - 7) / 2 * 2;
      if (ly >= T - h) return k < 4 ? C_SPIKE : C_SPIKE_DARK;
      return C_SKY;
    }
    case 'O': case 'o': {
      float dx = (lx - 7.5f) / 4.5f, dy = (ly - 7.5f) / 7.8f, d = dx * dx + dy * dy;
      if (d <= 1.0f && d > 0.42f) return t == 'o' ? C_RING_USED : dx < 0 ? C_GOLD : C_GOLD_DARK;
      return C_SKY;
    }
    case '*': {
      int d = abs(lx - 8) + abs(ly - 9);
      if (d <= 5) return (lx < 8 && ly < 9) ? C_WHITE : C_GEM;
      return C_SKY;
    }
    case 'C': case 'c':
      if (lx == 4 && ly >= 2) return C_POLE;
      if (lx >= 5 && ly >= 2 && ly <= 8 && lx - 5 <= 6 - abs(ly - 5)) return t == 'c' ? C_FLAG_ON : C_FLAG;
      return C_SKY;
    case 'E':
      if (lx <= 1 || lx >= 14 || ly <= 1) return C_DOOR;
      if (ringsLeft > 0) return lx % 3 == 0 ? C_DOOR_BARS : C_DOOR_INSIDE;
      return C_DOOR_OPEN;
    default:
      return C_SKY;
  }
}

uint16_t worldColor(int wx, int wy) {
  float dx = wx + 0.5f - bx, dy = wy + 0.5f - by, d2 = dx * dx + dy * dy;
  if (lives > 0 && d2 <= R * R) {
    if (d2 > (R - 1.2f) * (R - 1.2f)) return C_BALL_EDGE;
    if (dx > -3.5f && dx < -1 && dy > -3.5f && dy < -1) return C_BALL_LIGHT;
    if (dx + dy > 3) return C_BALL_SHADE;
    return C_BALL;
  }
  for (auto &h : hedgehogs) {
    if (!h.alive) continue;
    int lx = wx - (int)h.x, ly = wy - (int)h.y;
    if (lx >= 0 && ly >= 0 && lx < 12 && ly < 12) {
      char p = HEDGEHOG[ly * 12 + lx];
      if (p == 'X') return C_HEDGEHOG_DARK;
      if (p == 'Y') return C_HEDGEHOG;
    }
  }
  return tileColor(tileAt(wx / T, wy / T), wx % T, wy % T);
}

int floorDiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
int ceilDiv(int a, int b) { return -floorDiv(-a, b); }

uint16_t strip[SCREEN_W * 16];

// Redraws the part of a world rectangle that is on screen.
void drawWorld(int wx, int wy, int w, int h) {
  int x0 = max(0, floorDiv((wx - camX) * PX, T)), x1 = min(SCREEN_W, ceilDiv((wx + w - camX) * PX, T));
  int y0 = max(0, floorDiv(wy * PX, T)), y1 = min(GAME_H, ceilDiv((wy + h) * PX, T));
  if (x0 >= x1 || y0 >= y1) return;
  int lw = x1 - x0;
  for (int y = y0; y < y1; y += 16) {
    int n = min(16, y1 - y);
    uint16_t *p = strip;
    for (int j = 0; j < n; j++)
      for (int x = x0; x < x1; x++) *p++ = worldColor(camX + x * T / PX, (y + j) * T / PX);
    SCREEN_LOCK();
    tft.startWrite();
    tft.setAddrWindow(x0, y, lw, n);
    tft.writePixels(strip, lw * n);
    tft.endWrite();
    SCREEN_UNLOCK();
  }
}

void drawAll() { drawWorld(camX, 0, VIEW_W + T, ROWS * T); }
void drawTile(int c, int r) { drawWorld(c * T, r * T, T, T); }

void drawHud() {
  SCREEN_LOCK();
  tft.fillRect(0, HUD_Y, SCREEN_W, HUD_H, C_HUD);
  int cy = HUD_Y + HUD_H / 2;
  for (int i = 0; i < lives && i < 5; i++) {
    int x = 6 * TS + i * (7 * TS + 1);
    tft.fillCircle(x, cy, 2 * TS + 1, C_BALL);
    tft.drawPixel(x - TS, cy - TS, C_BALL_LIGHT);
  }
  int ax = SCREEN_W * 2 / 5;
  if (TS == 2) {
    tft.drawRoundRect(ax - 4, cy - 8, 9, 17, 4, C_GOLD);
    tft.drawRoundRect(ax - 3, cy - 7, 7, 15, 3, C_GOLD);
  } else {
    tft.drawRoundRect(ax - 2, cy - 4, 5, 9, 2, C_GOLD);
  }
  tft.setTextSize(TS);
  tft.setTextColor(C_WHITE);
  tft.setCursor(ax + 4 * TS + 1, cy - 4 * TS + 1);
  tft.printf("%d", ringsLeft);
  char s[12];
  snprintf(s, sizeof(s), "%06ld", score);
  tft.setCursor(SCREEN_W - 3 * TS - 36 * TS, cy - 4 * TS + 1);
  tft.print(s);
  SCREEN_UNLOCK();
}

// ---------------------------------------------------------------- physics

bool solid(int wx, int wy) { return tileAt(floorDiv(wx, T), floorDiv(wy, T)) == '#'; }

bool ballHits(float cx, float cy) {
  int x0 = (int)floorf(cx - R + 0.5f), x1 = (int)floorf(cx + R - 0.5f);
  int y0 = (int)floorf(cy - R + 0.5f), y1 = (int)floorf(cy + R - 0.5f);
  return solid(x0, y0) || solid(x1, y0) || solid(x0, y1) || solid(x1, y1) ||
         solid((x0 + x1) / 2, y0) || solid((x0 + x1) / 2, y1);
}

void moveBall() {
  const float ACCEL = 0.32f, MAX_VX = 2.4f, GRAVITY = 0.32f, JUMP = 6.6f;
  if (btnHeld(BTN_LEFT))       vx -= ACCEL;
  else if (btnHeld(BTN_RIGHT)) vx += ACCEL;
  else                         vx *= 0.84f;
  vx = constrain(vx, -MAX_VX, MAX_VX);
  if (fabsf(vx) < 0.05f) vx = 0;

  if (onGround && (btnHeld(BTN_A) || btnHeld(BTN_UP))) { vy = -JUMP; onGround = false; sound(700, 30); }
  vy = min(vy + GRAVITY, 7.0f);

  float nx = bx + vx;
  if (ballHits(nx, by)) {
    int step = vx > 0 ? 1 : -1;
    while (!ballHits(bx + step * 0.5f, by) && fabsf(nx - bx) > 0.5f) bx += step * 0.5f;
    vx = 0;
  } else bx = nx;

  float ny = by + vy;
  onGround = false;
  if (ballHits(bx, ny)) {
    int step = vy > 0 ? 1 : -1;
    while (!ballHits(bx, by + step * 0.5f)) by += step * 0.5f;
    if (vy > 0) {
      vy = vy > 3.0f ? -vy * 0.35f : 0;   // small bounce after a long fall
      onGround = vy == 0;
    } else vy = 0;
  } else by = ny;
}

void moveHedgehogs() {
  for (auto &h : hedgehogs) {
    if (!h.alive) continue;
    float nx = h.x + h.vx, ny = h.y + h.vy;
    if (solid(nx, ny) || solid(nx + 11, ny) || solid(nx, ny + 11) || solid(nx + 11, ny + 11)) { h.vx = -h.vx; h.vy = -h.vy; }
    else { h.x = nx; h.y = ny; }
  }
}

// ---------------------------------------------------------------- level

void loadLevel() {
  const Level &lv = LEVELS[level];
  width = lv.width;
  ringsLeft = 0;
  memset(hedgehogs, 0, sizeof(hedgehogs));
  int n = 0;
  for (int r = 0; r < ROWS; r++) {
    for (int c = 0; c < width; c++) {
      char t = lv.rows[r][c];
      if (t == 'S') { spawnX = c * T + 8; spawnY = r * T + 8; t = '.'; }
      if ((t == 'H' || t == 'V') && n < MAX_HEDGEHOGS) {
        hedgehogs[n++] = {true, (float)(c * T + 2), (float)(r * T + 2), t == 'H' ? 1.0f : 0.0f, t == 'V' ? 1.0f : 0.0f};
        t = '.';
      }
      if (t == 'O') ringsLeft++;
      tiles[r][c] = t;
    }
    tiles[r][width] = 0;
  }
}

// The view jumps in one go near the edges: redrawing the whole screen is too slow to scroll smoothly.
void followBall(bool force) {
  const int MARGIN = VIEW_W * 7 / 24;
  int sx = (int)bx - camX, cam = camX;
  if (force) cam = (int)bx - VIEW_W / 2;
  else if (sx > VIEW_W - MARGIN) cam = (int)bx - MARGIN;
  else if (sx < MARGIN) cam = (int)bx - (VIEW_W - MARGIN);
  cam = constrain(cam, 0, max(0, width * T - VIEW_W));
  if (cam != camX || force) { camX = cam; drawAll(); }
}

void respawn() {
  bx = spawnX; by = spawnY; vx = vy = 0; onGround = false;
  followBall(true);
}

void redrawTiles(char t) {
  for (int r = 0; r < ROWS; r++)
    for (int c = 0; c < width; c++)
      if (tiles[r][c] == t) drawTile(c, r);
}

// 1 = lost a life, 2 = reached the open exit
int checkTouches() {
  int c0 = (int)(bx - R) / T, c1 = (int)(bx + R - 1) / T;
  int r0 = (int)(by - R) / T, r1 = (int)(by + R - 1) / T;
  for (int r = r0; r <= r1; r++)
    for (int c = c0; c <= c1; c++) {
      char t = tileAt(c, r);
      int tx = c * T, ty = r * T;
      if (t == '^' && by + R > ty + 8 && bx + R > tx + 2 && bx - R < tx + 14) return 1;
      if (t == 'O' && fabsf(bx - (tx + 8)) < 6) {
        tiles[r][c] = 'o'; ringsLeft--; score += 100;
        sound(1500, 60);
        drawTile(c, r); drawHud();
        if (!ringsLeft) redrawTiles('E');
      }
      if (t == '*') { tiles[r][c] = '.'; score += 50; sound(2000, 40); drawTile(c, r); drawHud(); }
      if (t == 'C') {
        for (int rr = 0; rr < ROWS; rr++)
          for (int cc = 0; cc < width; cc++)
            if (tiles[rr][cc] == 'c') { tiles[rr][cc] = 'C'; drawTile(cc, rr); }
        tiles[r][c] = 'c'; spawnX = tx + 8; spawnY = ty + 8;
        sound(1000, 80); drawTile(c, r);
      }
      if (t == 'E' && !ringsLeft && fabsf(bx - (tx + 8)) < 6) return 2;
    }
  for (auto &h : hedgehogs)
    if (h.alive && bx + R - 2 > h.x + 1 && bx - R + 2 < h.x + 11 && by + R - 2 > h.y + 1 && by - R + 2 < h.y + 11) return 1;
  return 0;
}

// ---------------------------------------------------------------- screens

int sy(int y) { return y * SCREEN_H / 320; }

void waitMs(int ms) {
  uint32_t until = millis() + ms;
  while ((int32_t)(until - millis()) > 0) { GAME_IDLE(); delay(10); }
}

void centerText(int y, const char *s, int size, uint16_t color) {
  tft.setTextSize(size);
  tft.setTextColor(color);
  tft.setCursor((SCREEN_W - (int)strlen(s) * 6 * size) / 2, y);
  tft.print(s);
}

void messageBox(const char *line1, const char *line2) {
  int w = SCREEN_W - (TS == 2 ? 40 : 12), h = TS == 2 ? 70 : 40;
  int x = (SCREEN_W - w) / 2, y = (GAME_H - h) / 2;
  SCREEN_LOCK();
  tft.fillRoundRect(x, y, w, h, 4 * TS, C_HUD);
  tft.drawRoundRect(x, y, w, h, 4 * TS, C_GOLD);
  centerText(y + 7 * TS, line1, TS, C_WHITE);
  if (line2) centerText(y + 21 * TS, line2, TS, C_GOLD);
  SCREEN_UNLOCK();
}

void blinkBall() {
  for (int i = 0; i < 6; i++) {
    int keep = lives;
    lives = (i & 1) ? keep : 0;
    drawWorld((int)bx - 8, (int)by - 8, 16, 16);
    lives = keep;
    waitMs(90);
  }
}

void pauseGame() {
  messageBox("PAUSE", nullptr);
  btnClear();
  while (!btnPressed(BTN_START)) { GAME_IDLE(); delay(15); }
  btnClear();
  drawAll();
}

// true when the level is cleared, false when out of lives
bool playLevel() {
  loadLevel();
  SCREEN_LOCK();
  tft.fillScreen(C_SKY);
  char t[12];
  snprintf(t, sizeof(t), "LEVEL %d", level + 1);
  centerText(SCREEN_H / 2 - 12, t, TS + 1, C_BRICK);
  SCREEN_UNLOCK();
  waitMs(1200);
  camX = 0;
  respawn();
  drawHud();
  btnClear();
  const int TICK_MS = 25;
  uint32_t next = millis();

  for (;;) {
    if (btnPressed(BTN_START)) { pauseGame(); next = millis(); }
    float ox = bx, oy = by;
    Hedgehog before[MAX_HEDGEHOGS];
    memcpy(before, hedgehogs, sizeof(hedgehogs));

    moveBall();
    moveHedgehogs();

    int x0 = (int)min(ox, bx) - 7, y0 = (int)min(oy, by) - 7;
    int x1 = (int)max(ox, bx) + 8, y1 = (int)max(oy, by) + 8;
    drawWorld(x0, y0, x1 - x0, y1 - y0);
    for (int i = 0; i < MAX_HEDGEHOGS; i++) {
      if (!hedgehogs[i].alive) continue;
      int hx0 = (int)min(before[i].x, hedgehogs[i].x), hy0 = (int)min(before[i].y, hedgehogs[i].y);
      int hx1 = (int)max(before[i].x, hedgehogs[i].x) + 13, hy1 = (int)max(before[i].y, hedgehogs[i].y) + 13;
      drawWorld(hx0, hy0, hx1 - hx0, hy1 - hy0);
    }
    followBall(false);

    int hit = checkTouches();
    if (hit == 2) { sound(1200, 120); return true; }
    if (hit == 1) {
      sound(150, 300);
      blinkBall();
      lives--;
      drawHud();
      if (lives <= 0) return false;
      int dx = (int)bx - 8, dy = (int)by - 8;
      respawn();
      drawWorld(dx, dy, 16, 16);
    }

    GAME_IDLE();
    int32_t left = (int32_t)(next + TICK_MS - millis());
    if (left > 0) delay(left);
    next = max<uint32_t>(next + TICK_MS, (uint32_t)millis() - TICK_MS);
  }
}

void titleScreen() {
  int big = SCREEN_W >= 200 ? 5 : 3;
  SCREEN_LOCK();
  tft.fillScreen(C_SKY);
  uint16_t line[16];
  for (int y = sy(256); y < SCREEN_H; y++)
    for (int x = 0; x < SCREEN_W; x += 16) {
      for (int k = 0; k < 16; k++) line[k] = tileColor('#', k, y % 16);
      tft.startWrite(); tft.setAddrWindow(x, y, min(16, SCREEN_W - x), 1); tft.writePixels(line, min(16, SCREEN_W - x)); tft.endWrite();
    }
  centerText(sy(40) + 3, "BOUNCY", big, C_BALL_EDGE);
  centerText(sy(40), "BOUNCY", big, C_BALL);
  centerText(sy(95) + 3, "BALL", big, C_BALL_EDGE);
  centerText(sy(95), "BALL", big, C_BALL);
  char s[20];
  snprintf(s, sizeof(s), "BEST %06ld", best);
  centerText(sy(186), s, 1, C_BRICK);
  SCREEN_UNLOCK();

  btnClear();
  const float k = SCREEN_H / 320.0f;
  const int r = 4 * TS;
  float y = sy(200), v = 0;
  int x = 30, dx = 2, lastX = x, lastY = (int)y;
  for (uint32_t t = 0;; t++) {
    v += 0.5f * k; y += v;
    if (y > sy(256) - r) { y = sy(256) - r; v = -6.0f * k; }
    x += dx;
    if (x < 20 || x > SCREEN_W - 20) dx = -dx;
    SCREEN_LOCK();
    tft.fillCircle(lastX, lastY, r + 1, C_SKY);
    tft.fillCircle(x, (int)y, r, C_BALL);
    tft.fillCircle(x - r / 3, (int)y - r / 3, max(1, r / 4), C_BALL_LIGHT);
    if ((t / 15) & 1) centerText(sy(168), PLAY_TEXT, 1, C_HUD);
    else tft.fillRect(0, sy(168), SCREEN_W, 8, C_SKY);
    SCREEN_UNLOCK();
    lastX = x; lastY = (int)y;
    if (btnPressed(BTN_A)) { sound(900, 60); return; }
    GAME_IDLE();
    delay(30);
  }
}

void gameOver() {
  bool record = score > best;
  if (record) { best = score; prefs.putLong("best", best); }
  char s[20];
  snprintf(s, sizeof(s), "%06ld", score);
  messageBox("GAME OVER", record ? "NEW RECORD!" : s);
  waitMs(800);
  btnClear();
  while (!btnPressed(BTN_A) && !btnPressed(BTN_START)) { GAME_IDLE(); delay(15); }
}

void initColors() {
  C_SKY           = tft.color565(186, 222, 240);
  C_BRICK         = tft.color565(184, 52, 44);
  C_BRICK_LIGHT   = tft.color565(226, 98, 80);
  C_MORTAR        = tft.color565(110, 28, 24);
  C_SPIKE         = tft.color565(176, 180, 190);
  C_SPIKE_DARK    = tft.color565(96, 100, 112);
  C_GOLD          = tft.color565(250, 204, 60);
  C_GOLD_DARK     = tft.color565(200, 140, 20);
  C_RING_USED     = tft.color565(150, 172, 184);
  C_GEM           = tft.color565(60, 196, 220);
  C_WHITE         = tft.color565(255, 255, 255);
  C_BALL          = tft.color565(222, 34, 34);
  C_BALL_LIGHT    = tft.color565(255, 196, 186);
  C_BALL_SHADE    = tft.color565(168, 20, 20);
  C_BALL_EDGE     = tft.color565(92, 8, 8);
  C_POLE          = tft.color565(80, 80, 90);
  C_FLAG          = tft.color565(170, 170, 170);
  C_FLAG_ON       = tft.color565(50, 190, 70);
  C_DOOR          = tft.color565(70, 46, 30);
  C_DOOR_INSIDE   = tft.color565(34, 22, 18);
  C_DOOR_BARS     = tft.color565(120, 90, 60);
  C_DOOR_OPEN     = tft.color565(255, 240, 150);
  C_HEDGEHOG      = tft.color565(250, 210, 40);
  C_HEDGEHOG_DARK = tft.color565(40, 30, 20);
  C_HUD           = tft.color565(26, 44, 96);
}

void play() {
  initColors();
  best = prefs.getLong("best", 0);
  for (;;) {
    titleScreen();
    score = 0; lives = 3; level = 0;
    for (;;) {
      if (!playLevel()) break;
      score += 1000;
      drawHud();
      messageBox("LEVEL CLEAR", "+1000");
      waitMs(1800);
      if (++level >= N_LEVELS) {
        messageBox("YOU WIN!", "WELL DONE");
        waitMs(2500);
        break;
      }
    }
    gameOver();
  }
}

}  // namespace bouncy
