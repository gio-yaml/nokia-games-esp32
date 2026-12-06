#pragma once

namespace snake {

const bool SMALL = SCREEN_W < 200;
const int CELL = (SCREEN_W < SCREEN_H ? SCREEN_W : SCREEN_H) >= 160 ? 8 : 4;
const int TS = SMALL ? 1 : 2;
const int CW = 6 * TS;
const int HUD_TOP = SMALL ? 4 : 10;
const int HUD_TEXT_Y = SMALL ? 7 : 16;
const int LINE_Y = SMALL ? 20 : 42;
const int FIELD_Y = LINE_Y + (SMALL ? 5 : 10);
const int COLS = SCREEN_W / CELL - 2;
const int ROWS = (SCREEN_H - FIELD_Y) / CELL - (SMALL ? 2 : 1);
const int FIELD_X = (SCREEN_W - COLS * CELL) / 2;
const int MAX_LEN = COLS * ROWS;

uint16_t BG, MID, DARK;

uint8_t bodyX[MAX_LEN], bodyY[MAX_LEN];
int head, length, grow;
int dirX, dirY;
int queueX[2], queueY[2], queued;   // up to two turns typed ahead
int foodX, foodY;
int score, level, best;
bool taken[COLS][ROWS];

const char SEGMENT_8[] =
  "........"
  ".XXXXXX."
  ".XXXXXX."
  ".XX--XX."
  ".XX--XX."
  ".XXXXXX."
  ".XXXXXX."
  "........";
const char HEAD_8[] =
  "........"
  ".XXXXXX."
  ".XXXX.X."
  ".XXXXXX."
  ".XXXXXX."
  ".XXXX.X."
  ".XXXXXX."
  "........";
const char FOOD_8[] =
  ".....X.."
  "....X..."
  "..XXXX.."
  ".XXXXXX."
  ".XXXXXX."
  ".XXXXXX."
  "..XXXX.."
  "........";
const char SEGMENT_4[] = "XXX." "X-X." "XXX." "....";
const char HEAD_4[]    = "XXX." "XXX." "XXX." "....";
const char FOOD_4[]    = ".X.." "XXX." ".X.." "....";

const char *SEGMENT = CELL == 8 ? SEGMENT_8 : SEGMENT_4;
const char *HEAD    = CELL == 8 ? HEAD_8 : HEAD_4;
const char *FOOD    = CELL == 8 ? FOOD_8 : FOOD_4;

// Sprites face right; dx/dy turn them.
void drawSpriteAt(int px, int py, const char *spr, int dx = 1, int dy = 0) {
  uint16_t buf[CELL * CELL];
  for (int j = 0; j < CELL; j++)
    for (int i = 0; i < CELL; i++) {
      int sx = dy ? j : i, sy = dy ? i : j;
      if (dx < 0 || dy < 0) sx = CELL - 1 - sx;
      char c = spr ? spr[sy * CELL + sx] : '.';
      buf[j * CELL + i] = c == 'X' ? DARK : c == '-' ? MID : BG;
    }
  tft.startWrite();
  tft.setAddrWindow(px, py, CELL, CELL);
  tft.writePixels(buf, CELL * CELL);
  tft.endWrite();
}

void drawCell(int x, int y, const char *spr, int dx = 1, int dy = 0) {
  drawSpriteAt(FIELD_X + x * CELL, FIELD_Y + y * CELL, spr, dx, dy);
}

int bodyIndex(int i) { return (head - i + MAX_LEN) % MAX_LEN; }

void drawSegment(int i) {
  int k = bodyIndex(i);
  if (i == 0) drawCell(bodyX[k], bodyY[k], HEAD, dirX, dirY);
  else drawCell(bodyX[k], bodyY[k], SEGMENT);
}

void centerText(int y, const char *s, int size, uint16_t color) {
  tft.setTextSize(size);
  tft.setTextColor(color);
  tft.setCursor((SCREEN_W - (int)strlen(s) * 6 * size) / 2, y);
  tft.print(s);
}

int sy(int y) { return y * SCREEN_H / 320; }

void drawHud() {
  tft.fillRect(FIELD_X, HUD_TOP, COLS * CELL, LINE_Y - HUD_TOP - 2, BG);
  tft.setTextSize(TS);
  tft.setTextColor(DARK);
  tft.setCursor(FIELD_X, HUD_TEXT_Y);
  tft.printf("SCORE %d", score);
  char s[16];
  snprintf(s, sizeof(s), "BEST %d", score > best ? score : best);
  tft.setCursor(FIELD_X + COLS * CELL - strlen(s) * CW, HUD_TEXT_Y);
  tft.print(s);
}

void drawBoard() {
  tft.fillScreen(BG);
  int x0 = FIELD_X - 2, y0 = FIELD_Y - 2, w = COLS * CELL + 4, h = ROWS * CELL + 4;
  tft.drawRect(x0, y0, w, h, DARK);
  tft.drawFastHLine(x0, LINE_Y, w, DARK);
  drawHud();
}

// ---------------------------------------------------------------- title

void menuItem(int y, const char *s, bool selected) {
  int w = SCREEN_W * 3 / 4;
  tft.fillRect((SCREEN_W - w) / 2, y - 4, w, 8 * TS + 8, selected ? DARK : BG);
  centerText(y, s, TS, selected ? BG : DARK);
}

void drawMenu(int sel) {
  char lv[20], hi[24];
  snprintf(lv, sizeof(lv), "< LEVEL %d >", level);
  snprintf(hi, sizeof(hi), "BEST %d", best);
  menuItem(sy(180), "PLAY", sel == 0);
  menuItem(sy(212), lv, sel == 1);
  tft.fillRect(0, sy(250), SCREEN_W, 8 * TS, BG);
  centerText(sy(250), hi, TS, DARK);
}

void drawTitle() {
  tft.fillScreen(BG);
  int size = SMALL ? 3 : 6;
  int x = (SCREEN_W - 5 * 6 * size) / 2, y = sy(40);
  tft.setTextSize(size);
  tft.setTextColor(MID);
  tft.setCursor(x + size / 2, y + size / 2);
  tft.print("SNAKE");
  tft.setTextColor(DARK);
  tft.setCursor(x, y);
  tft.print("SNAKE");

  const int8_t wave[] = {0, 0, 1, 2, 2, 2, 1, 0, 0, 0, 1, 2, 2, 2, 1, 0, 0, 0, 1, 2};
  int n = SCREEN_W / CELL - 8;
  if (n > 20) n = 20;
  int x0 = (SCREEN_W - n * CELL) / 2;
  for (int i = 0; i < n; i++)
    drawSpriteAt(x0 + i * CELL, sy(112) + wave[i] * CELL, i == n - 1 ? HEAD : SEGMENT);

  centerText(SCREEN_H - 16, "< > LEVEL   A: OK", 1, DARK);
}

void titleScreen() {
  drawTitle();
  int sel = 0;
  drawMenu(sel);
  btnClear();
  for (;;) {
    bool changed = false;
    if (btnPressed(BTN_UP) | btnPressed(BTN_DOWN)) { sel ^= 1; changed = true; }
    if (btnPressed(BTN_LEFT) && level > 1)  { level--; sel = 1; changed = true; }
    if (btnPressed(BTN_RIGHT) && level < 9) { level++; sel = 1; changed = true; }
    if (btnPressed(BTN_A) | btnPressed(BTN_START)) {
      if (sel == 0) return;
      level = level % 9 + 1;
      changed = true;
    }
    if (changed) { prefs.putUChar("level", level); drawMenu(sel); }
    delay(15);
  }
}

// ---------------------------------------------------------------- round

void placeFood() {
  if (length >= MAX_LEN) return;
  do { foodX = random(COLS); foodY = random(ROWS); } while (taken[foodX][foodY]);
  drawCell(foodX, foodY, FOOD);
}

void readDirection() {
  int nx = 0, ny = 0;
  if (btnPressed(BTN_UP))    { nx = 0;  ny = -1; }
  if (btnPressed(BTN_DOWN))  { nx = 0;  ny = 1; }
  if (btnPressed(BTN_LEFT))  { nx = -1; ny = 0; }
  if (btnPressed(BTN_RIGHT)) { nx = 1;  ny = 0; }
  if (!nx && !ny) return;
  int lx = queued ? queueX[queued - 1] : dirX, ly = queued ? queueY[queued - 1] : dirY;
  if ((nx == lx && ny == ly) || (nx == -lx && ny == -ly)) return;
  if (queued < 2) { queueX[queued] = nx; queueY[queued] = ny; queued++; }
}

void redrawArea(int x, int y, int w, int h) {
  int c0 = max(0, (x - FIELD_X) / CELL), c1 = min(COLS - 1, (x + w - 1 - FIELD_X) / CELL);
  int r0 = max(0, (y - FIELD_Y) / CELL), r1 = min(ROWS - 1, (y + h - 1 - FIELD_Y) / CELL);
  for (int c = c0; c <= c1; c++)
    for (int r = r0; r <= r1; r++) drawCell(c, r, nullptr);
  for (int i = 0; i < length; i++) {
    int k = bodyIndex(i);
    if (bodyX[k] >= c0 && bodyX[k] <= c1 && bodyY[k] >= r0 && bodyY[k] <= r1) drawSegment(i);
  }
  if (foodX >= c0 && foodX <= c1 && foodY >= r0 && foodY <= r1) drawCell(foodX, foodY, FOOD);
}

void pauseGame() {
  int w = 10 * CW, h = 8 * TS + 20;
  int x = (SCREEN_W - w) / 2, y = FIELD_Y + (ROWS * CELL - h) / 2;
  tft.fillRect(x, y, w, h, DARK);
  centerText(y + 10, "PAUSED", TS, BG);
  btnClear();
  while (!btnPressed(BTN_START) && !btnPressed(BTN_A)) delay(15);
  redrawArea(x, y, w, h);
  btnClear();
}

void blinkSnake() {
  for (int n = 0; n < 6; n++) {
    for (int i = 0; i < length; i++) {
      int k = bodyIndex(i);
      if (n % 2 == 0) drawCell(bodyX[k], bodyY[k], nullptr);
      else drawSegment(i);
    }
    delay(180);
  }
}

int playRound() {
  memset(taken, 0, sizeof(taken));
  length = 5; grow = 0; score = 0; queued = 0;
  dirX = 1; dirY = 0;
  head = length - 1;
  for (int i = 0; i < length; i++) { bodyX[i] = 6 + i; bodyY[i] = ROWS / 2; taken[bodyX[i]][bodyY[i]] = true; }

  drawBoard();
  for (int i = 0; i < length; i++) drawSegment(i);
  placeFood();

  const uint32_t stepMs = 300 - (level - 1) * 30;
  btnClear();
  uint32_t next = millis() + 600;
  for (;;) {
    readDirection();
    if (btnPressed(BTN_START)) { pauseGame(); next = millis() + stepMs; }
    if ((int32_t)(millis() - next) < 0) { delay(5); continue; }
    next += stepMs;

    if (queued) {
      dirX = queueX[0]; dirY = queueY[0];
      queueX[0] = queueX[1]; queueY[0] = queueY[1];
      queued--;
    }
    int nx = bodyX[head] + dirX, ny = bodyY[head] + dirY;
    bool crash = nx < 0 || ny < 0 || nx >= COLS || ny >= ROWS;
    int tail = bodyIndex(length - 1);
    bool eats = !crash && nx == foodX && ny == foodY;
    if (!crash) {
      // moving into the tail is fine, it leaves on the same step
      bool tailMoves = !grow && !eats;
      if (taken[nx][ny] && !(tailMoves && nx == bodyX[tail] && ny == bodyY[tail])) crash = true;
    }
    if (crash) { sound(150, 300); blinkSnake(); return score; }

    drawCell(bodyX[head], bodyY[head], SEGMENT);
    if (eats) grow++;
    if (grow) { grow--; length++; }
    else { taken[bodyX[tail]][bodyY[tail]] = false; drawCell(bodyX[tail], bodyY[tail], nullptr); }
    head = (head + 1) % MAX_LEN;
    bodyX[head] = nx; bodyY[head] = ny; taken[nx][ny] = true;
    drawSegment(0);
    if (eats) { score += level; sound(1200, 20); drawHud(); placeFood(); }
    if (length >= MAX_LEN) { blinkSnake(); return score; }
  }
}

void gameOver(int result) {
  bool record = result > best;
  if (record) { best = result; prefs.putUShort("best", best); }
  int w = COLS * CELL - (SMALL ? 4 : 40), h = SMALL ? 52 : 100;
  int x = (SCREEN_W - w) / 2, y = FIELD_Y + (ROWS * CELL - h) / 2;
  tft.fillRect(x, y, w, h, DARK);
  centerText(y + (SMALL ? 6 : 16), "GAME OVER", TS, BG);
  char s[24];
  snprintf(s, sizeof(s), record ? "NEW BEST %d" : "SCORE %d", result);
  centerText(y + (SMALL ? 22 : 48), s, TS, BG);
  centerText(y + (SMALL ? 40 : 80), "A:AGAIN  START:MENU", 1, BG);
  delay(500);
  btnClear();
  for (;;) {
    if (btnPressed(BTN_A)) return;
    if (btnPressed(BTN_START)) { titleScreen(); return; }
    delay(15);
  }
}

void play() {
  BG   = tft.color565(158, 196, 64);
  MID  = tft.color565(96, 128, 40);
  DARK = tft.color565(28, 40, 20);
  level = constrain(prefs.getUChar("level", 4), 1, 9);
  best = prefs.getUShort("best", 0);
  randomSeed(esp_random());
  titleScreen();
  for (;;) gameOver(playRound());
}

}  // namespace snake
