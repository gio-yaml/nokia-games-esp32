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

namespace strike {

const int SCALE = SCREEN_W >= 160 ? SCREEN_W / 80 : 1;
const int LW = SCREEN_W / SCALE, LH = SCREEN_H / SCALE;
const int OX = (SCREEN_W - LW * SCALE) / 2, OY = (SCREEN_H - LH * SCALE) / 2;
const int MIDDLE = (LH - 48) / 2;
const int SHIP_VSPEED = max(16, LH * 16 / 106);
uint8_t fb[LH][LW], shown[LH][LW];
uint16_t rowBuf[LW * SCALE * SCALE];
uint16_t C_BG, C_GRID, C_PIXEL, C_PIXEL_GRID;

void clear() { memset(fb, 0, sizeof(fb)); }
inline void px(int x, int y, uint8_t v = 1) { if (x >= 0 && y >= 0 && x < LW && y < LH) fb[y][x] = v; }

void flush() {
  for (int y = 0; y < LH; y++) {
    if (!memcmp(fb[y], shown[y], LW)) continue;
    uint16_t *d = rowBuf;
    for (int r = 0; r < SCALE; r++)
      for (int x = 0; x < LW; x++) {
        bool on = fb[y][x];
        uint16_t c = on ? C_PIXEL : C_BG, g = on ? C_PIXEL_GRID : C_GRID;
        for (int k = 0; k < SCALE; k++) *d++ = (SCALE >= 3 && (k == SCALE - 1 || r == SCALE - 1)) ? g : c;
      }
    SCREEN_LOCK();
    tft.startWrite();
    tft.setAddrWindow(OX, OY + y * SCALE, LW * SCALE, SCALE);
    tft.writePixels(rowBuf, LW * SCALE * SCALE);
    tft.endWrite();
    SCREEN_UNLOCK();
    memcpy(shown[y], fb[y], LW);
  }
}


const char FONT_CHARS[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ:-!<>.";
const uint8_t FONT[][5] = {
  {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},{7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7},
  {2,5,7,5,5},{6,5,6,5,6},{3,4,4,4,3},{6,5,5,5,6},{7,4,6,4,7},{7,4,6,4,4},{3,4,5,5,3},{5,5,7,5,5},{7,2,2,2,7},{1,1,1,5,2},
  {5,5,6,5,5},{4,4,4,4,7},{5,7,7,5,5},{6,5,5,5,5},{2,5,5,5,2},{6,5,6,4,4},{2,5,5,6,3},{6,5,6,5,5},{3,4,2,1,6},{7,2,2,2,2},
  {5,5,5,5,7},{5,5,5,5,2},{5,5,7,7,5},{5,5,2,5,5},{5,5,2,2,2},{7,1,2,4,7},{0,2,0,2,0},{0,0,7,0,0},{2,2,2,0,2},{1,2,4,2,1},
  {4,2,1,2,4},{0,0,0,0,2},
};

void glyph(int x, int y, char c, int s = 1, uint8_t v = 1) {
  const char *p = c ? strchr(FONT_CHARS, c) : nullptr;
  if (!p) return;
  const uint8_t *g = FONT[p - FONT_CHARS];
  for (int r = 0; r < 5; r++)
    for (int b = 0; b < 3; b++)
      if (g[r] & (4 >> b))
        for (int i = 0; i < s; i++) for (int j = 0; j < s; j++) px(x + b * s + i, y + r * s + j, v);
}

int textWidth(const char *s, int scale = 1) { return strlen(s) * 4 * scale - scale; }
void text(int x, int y, const char *s, int scale = 1, uint8_t v = 1) { for (; *s; s++, x += 4 * scale) glyph(x, y, *s, scale, v); }
void textCenter(int y, const char *s, int scale = 1, uint8_t v = 1) { text((LW - textWidth(s, scale)) / 2, y, s, scale, v); }

void number(int x, int y, long n, int digits) {
  char b[12];
  snprintf(b, sizeof(b), "%0*ld", digits, n);
  text(x, y, b);
}


struct Sprite { uint8_t w, h; const char *d; };

void draw(const Sprite &s, int x, int y, uint8_t v = 1) {
  for (int r = 0; r < s.h; r++)
    for (int c = 0; c < s.w; c++)
      if (s.d[r * s.w + c] == 'X') px(x + c, y + r, v);
}

const Sprite SHIP = {7, 5,
  "XXX...."
  ".XXXXX."
  "XX.XXXX"
  ".XXXXX."
  "XXX...."};

const Sprite HEART = {5, 4,
  "XX.XX"
  "XXXXX"
  ".XXX."
  "..X.."};

const Sprite FIGHTER = {6, 5,
  "...XX."
  ".XXXXX"
  "XXX.XX"
  ".XXXXX"
  "...XX."};

const Sprite WING1 = {8, 5,
  "....XXX."
  "..XXX..."
  "XXXXXXX."
  "..XXX..."
  "....XXX."};
const Sprite WING2 = {8, 5,
  "....XXX."
  "..XXX..."
  "XXXXXXXX"
  "..XXX..."
  "....XXX."};

const Sprite FREIGHTER = {7, 5,
  "..XXXXX"
  ".X...XX"
  "XXXXXXX"
  ".X...XX"
  "..XXXXX"};

const Sprite INTERCEPTOR = {6, 3,
  "..XXXX"
  "XXXXX."
  "..XXXX"};

const Sprite GUNSHIP = {8, 6,
  "...XXXXX"
  ".XX.X..X"
  "XXXXXXXX"
  "XXXXXXXX"
  ".XX.X..X"
  "...XXXXX"};

const Sprite BOOM1 = {5, 5,
  "....."
  ".X.X."
  "..X.."
  ".X.X."
  "....."};
const Sprite BOOM2 = {5, 5,
  "X...X"
  "..X.."
  ".X.X."
  "..X.."
  "X...X"};

const Sprite PICKUPS[3] = {
  {5, 5, "XXXXX" "X...X" "XXXXX" "X...X" "XXXXX"},
  {5, 5, "XXXXX" "X...X" "X.X.X" "X...X" "XXXXX"},
  {5, 5, "XXXXX" "X.X.X" "X.X.X" "X.X.X" "XXXXX"},
};

const Sprite WEAPON_ICON[3] = {
  {4, 3, "XXX." ".XXX" "XXX."},
  {4, 3, "...." "XXXX" "...."},
  {4, 3, "X.X." "X.X." "X.X."},
};

const Sprite BOSS1 = {38, 38,
  "...........................XXXXXX....."
  ".........................XXX.X.XXXX..."
  "........................X.X.X.XXXXXX.."
  ".......................X.X.X.X.XXXXXX."
  "......................X.X.X.X.XXXXXXX."
  ".....................X...X.X.X.XXXXXXX"
  ".....................X..X.X.X.XXXXXXXX"
  "....................X....X.X.X.XXXXXXX"
  "....................X...X.X.X.XXXXXXXX"
  "....................X....X.X.X.XXXXXXX"
  "....................X...X.X.X.XXXXXXXX"
  "....................X....X...X.XXXXXXX"
  "....................X...X.X.X.XXXXXXXX"
  "....................X....X.X.X.XXXXXXX"
  "..XXXXX..............X..X.X.X.XXXXXXXX"
  "....XX.XX............X...X.X.X.XXXXXX."
  "......X.XXX...........X.X.X.X...XXXXX."
  ".......X...X..........X..X.X.X.XXXXX.."
  "........X...X..........XX...X.XXXXX..."
  ".........X.X.XX........X.X.X.X.XXX...."
  "..........X...XX........X.X.X.XXXX...."
  "...........X...XX........X.X.X.XX....."
  "............X.X.XXXXXXXXXXXXXXXXXXX..."
  "............XX.XXX...X.X.X.X.XXX...X.."
  ".............XXX.XX..XX.X.X.XX.XX..X.."
  ".....XXXXXXX..XXXXX...XX.X.XXXXXX...X."
  "....X.X...X.XXXXXXX..XX.X.X.XXXXX..X.."
  "...XXXXXXX...X.XXX...X.X.X.X.XXX...X.."
  "..XX.....XX.X...XXXXX.X.X.X.X.XXXXX..."
  ".XX.......XX.X.XXX.X.X.X.X.X.X.X.X...."
  ".XX........XXXX.X.XXX.X.X.X.X.XXX....."
  "........XXXX.X.X.X.X.XXXXXXXXXX......."
  "......XXX...XX....X.X.XXX.X.X.X......."
  "....XX...X.X.XXX.X.X.XX.XX...XX......."
  "...XX.XXXXXXXXX.XXXXXX..X.X.X.X......."
  "..XXXX.........X.XXXXXXX.X...X........"
  "..XX............XXX.X.X...X.X........."
  ".XX...............XXXXXXXXXX.........."};

const Sprite BOSS1_B = {38, 38,
  "...........................XXXXXX....."
  ".........................XXX.X.XXXX..."
  "........................X.X.X.XXXXXX.."
  ".......................X.X.X.X.XXXXXX."
  "......................X.X.X.X.XXXXXXX."
  ".....................X...X.X.X.XXXXXXX"
  ".....................X..X.X.X.XXXXXXXX"
  "....................X....X.X.X.XXXXXXX"
  "....................X...X.X.X.XXXXXXXX"
  "....................X....X.X.X.XXXXXXX"
  "....................X...X.X.X.XXXXXXXX"
  "....................X....X...X.XXXXXXX"
  "....................X...X.X.X.XXXXXXXX"
  "....................X....X.X.X.XXXXXXX"
  ".....................X..X.X.X.XXXXXXXX"
  ".....XXXXX...........X...X.X.X.XXXXXX."
  "...XXXXXX.X...........X.X.X.X...XXXXX."
  "...XX...XX.X..........X..X.X.X.XXXXX.."
  ".........XX.X..........XX...X.XXXXX..."
  "..........XX.X.........X.X.X.X.XXX...."
  "..........X...X.........X.X.X.XXXX...."
  "...........X...XX........X.X.X.XX....."
  "...........XX.X.XXXXXXXXXXXXXXXXXXX..."
  "............XX.XXX...X.X.X.X.XXX...X.."
  ".............XXX.XX..XX.X.X.XX.XX..X.."
  "...XXXXXXXXXXXXXXXX...XX.X.XXXXXX...X."
  ".XX.X.X.....XXXXXXX..XX.X.X.XXXXX..X.."
  "XXXXXXXX.X.....XXX...X.X.X.X.XXX...X.."
  "X.......XXX.X.X.XXXXX.X.X.X.X.XXXXX..."
  "...........XXXXXXX.X.X.X.X.X.X.X.X...."
  "..........XXXXX.X.XXX.X.X.X.X.XXX....."
  ".......XXX.X.X.X.X.X.XXXXXXXXXX......."
  "....XXX.......X.X.X.X.XXX.X.X.X......."
  "XXXX.X...X.XXXXXXXXX.XX.XX...XX......."
  "XXXXXXXXXXX...XXXX.XXX..X.X.XX........"
  "...............XXXXXXXXX...X.X........"
  ".................XX.X.X...X.X........."
  "...................XXXXXXXXX.........."};

const Sprite BOSS1_C = {38, 38,
  "...........................XXXXXX....."
  ".........................XXX.X.XXXX..."
  "........................X.X.X.XXXXXX.."
  ".......................X.X.X.X.XXXXXX."
  "......................X.X.X.X.XXXXXXX."
  ".....................X...X.X.X.XXXXXXX"
  ".....................X..X.X.X.XXXXXXXX"
  "....................X....X.X.X.XXXXXXX"
  "....................X...X.X.X.XXXXXXXX"
  "....................X....X.X.X.XXXXXXX"
  "....................X...X.X.X.XXXXXXXX"
  "....................X....X...X.XXXXXXX"
  "....................X...X.X.X.XXXXXXXX"
  "....................X....X.X.X.XXXXXXX"
  "..XXXXX..............X..X.X.X.XXXXXXXX"
  "....XX.XX............X...X.X.X.XXXXXX."
  "......X.XXX...........X.X.X.X...XXXXX."
  ".......X...X..........X..X.X.X.XXXXX.."
  "........X...X..........XX...X.XXXXX..."
  ".........X.X.XX........X.X.X.X.XXX...."
  "..........X...XX........X.X.X.XXXX...."
  "...........X...XX........X.X.X.XX....."
  "............X.X.XXXXXXXXXXXXXXXXXXX..."
  "............XX.XXX...X.X.X.X.XXX...X.."
  "X............XXX.XX..XX.X.X.XX.XX..X.."
  "XXXXXXXXXXXXXXXXXXX...XX.X.XXXXXX...X."
  ".XXXX.......X.XXXXX..XX.X.X.XXXXX..X.."
  "....XXXX.X.....XXX...X.X.X.X.XXX...X.."
  "........XXXXX.X.XXXXX.X.X.X.X.XXXXX..."
  "............XXXXXX.X.X.X.X.X.X.X.X...."
  "...........XXXX.X.XXX.X.X.X.X.XXX....."
  ".......XXXXX.X.X.X.X.XXXXXXXXXX......."
  ".....XX.........X.X.X.XXX.X.X.X......."
  "...XXX...X.X.XXXXX.X.XX.XX...XX......."
  ".XX.XXXXXXXXX....XXXXX..X...XX........"
  "XXXX.............XXXXXXX.X.X.X........"
  "...............XXXX.X.....X.X........."
  "...................XXXXXXXXX.........."};

const Sprite BOSS1_D = {38, 38,
  "...........................XXXXXX....."
  ".........................XXX.X.XXXX..."
  "........................X.X.X.XXXXXX.."
  ".......................X.X.X.X.XXXXXX."
  "......................X.X.X.X.XXXXXXX."
  ".....................X...X.X.X.XXXXXXX"
  ".....................X..X.X.X.XXXXXXXX"
  "....................X....X.X.X.XXXXXXX"
  "....................X...X.X.X.XXXXXXXX"
  "....................X....X.X.X.XXXXXXX"
  "....................X...X.X.X.XXXXXXXX"
  "XX..................X....X...X.XXXXXXX"
  "X.X.................X...X.X.X.XXXXXXXX"
  ".X.XX...............X....X.X.X.XXXXXXX"
  "..XXXX...............X..X.X.X.XXXXXXXX"
  "....XXXX.............X...X.X.X.XXXXXX."
  ".....XX.XX............X.X.X.X...XXXXX."
  "......XX.XXX..........X..X.X.X.XXXXX.."
  ".......XX...X..........XX...X.XXXXX..."
  "........XX.X.XX........X.X.X.X.XXX...."
  "..........X.X.XXX.......X.X.X.XXXX...."
  "...........X...X.X.......X.X.X.XX....."
  "............X.X.XXXXXXXXXXXXXXXXXXX..."
  ".............X.XXX...X.X.X.X.XXX...X.."
  "..............XX.XX..XX.X.X.XX.XX..X.."
  "..XXXXXXXXXXXXXXXXX...XX.X.XXXXXX...X."
  "XXXXX.......X.XXXXX..XX.X.X.XXXXX..X.."
  "XX..XXXX.X.....XXX...X.X.X.X.XXX...X.."
  "........XXX.X.X.XXXXX.X.X.X.X.XXXXX..."
  "...........XXX.XXX.X.X.X.X.X.X.X.X...."
  "...........XXXXXX.XXX.X.X.X.X.XXX....."
  ".......XXXXX.X.X.X.X.XXXXXXXXXX......."
  "......X.......X.X.X.X.XXX.X.X.X......."
  ".....X.XXX.X.X.X.X.X.XX.XX...XX......."
  "....X.XX..XXXXXXXXXXXX..X.X.XX........"
  "...X.X........XXXXXXXXXX.X.X.X........"
  "...XX..........XXXXXX.....X.X........."
  "..XX................XXXXXXXX.........."};

const Sprite *OCTOPUS[4] = {&BOSS1, &BOSS1_B, &BOSS1_C, &BOSS1_D};

const Sprite BOSS2 = {38, 34,
  "......................................"
  "......X.................X............."
  ".......X...........XXXXX.XXXXX........"
  "........X........XX...........XX......"
  "XX......X.......XX.............XX....."
  ".XX.....X.......X...............X....."
  "...X....X.....XX.................X...."
  "...X....XXXXXX.XXXXX............X....."
  "....X...XX..........X..........XX....."
  "....X..X.X...........X........XX......"
  ".....X..XX..........XXXX.XXXXX........"
  ".....X...XXXXX.XXXXX.X..XXXXXXXXXX...X"
  "......XX.X....XX.....X.XXXX.XXXXXX...X"
  "....XXXXXXX.XXXXXXX..XXX.X.X.X.X.XXX.X"
  "...XXXXX.XXXX.X.X.XX.XX.XXX.XXX.XXXX.X"
  "...XX.XXX.XX.X.X.X.XXX.X.X.X.X.X.X.XXX"
  "..XXXXXXX..XX.X.X.X.XXX.XXX.XXX.XXX.XX"
  "..XXXXXXX..XXX.X.X.XXX.X.X.X.X.X.X.XXX"
  "..X..XXX....X.X.X.XXXXX.XXX.XXX.XXX.XX"
  "..XX.......XXX.X.X.XXX.X.X.X.X.X.X.XXX"
  "..XX.......XX.X.X.XXXXX.XXX.XXX.XXX.XX"
  "...XX.....XX.X.X.X.XXX.X.X.X.X.X.X.XXX"
  "...XXX...XXXX.X.X.XXXXX.XXX.XXX.XXX.XX"
  "...XXXXXXXX.XXXXXXX.XXXX.X.X.X.X.X.XXX"
  "..X....XX..XX..XXX...XX.XXX.XXX.XXXX.X"
  ".XX....X...X....X....XXX.X.X.X.X.XXX.X"
  ".X.....X..XX...XX...XX.XXXX.XXXXXX...X"
  "X.....X...X....X....XX..XXXXXXXXXX...X"
  ".X....X..XX...XX...XX.......X........."
  ".X...X...X....X....X.................."
  "..X...X.X....X....X..................."
  ".......XX...XX...XX..................."
  ".......X....X....X...................."
  "......X....X....X....................."};

const Sprite BOSS3 = {38, 36,
  "......................................"
  "......................................"
  ".................X.....X.....X.....X.."
  ".................X.....X.....X.....X.."
  ".................X.....X.....X.....X.."
  ".................X.....X.....X.....X.."
  "XXXX.........XXXXXXXXXXXXXXXXXXXXXXXXX"
  "XXXX.........X.......................X"
  "XXXX.........X.XXXXXXXXXXXXXXXXXXXXX.X"
  "XXXXXXXXXXXXXX.X.X.X.X.X.X.X.X.X.X.X.X"
  "XXXXXXXXXXXXXX.XX.XXXXXXXXXXXXXXX.XX.X"
  "XXXXXXXXXXXXXX.X.XXXXXXXXXXXXXXXXX.X.X"
  "XXXXXXXXXXXXXX.XX.X..XX.....XX..X.XX.X"
  "XXXXXXXXXXXXXX.X.XX.XX..XXX..XX.XX.X.X"
  "XXXX.........X.XX.X.X..X.XXX..X.X.XX.X"
  "XXXX.........X.X.XX.X..XXXXX..X.XX.X.X"
  "XXXX.........X.XX.X.X..XXXXX..X.X.XX.X"
  ".............X.X.XX.X..XXXXX..X.XX.X.X"
  ".............X.XX.X.XX..XXX..XX.X.XX.X"
  ".............X.X.XX..XX.....XX..XX.X.X"
  "XXXX.........X.XX.X...XXXXXXX...X.XX.X"
  "XXXX.........X.X.XXXXXXXXXXXXXXXXX.X.X"
  "XXXX.........X.XX.X.X.X.X.X.X.X.X.XX.X"
  "XXXXXXXXXXXXXX.X.X.X.X.X.X.X.X.X.X.X.X"
  "XXXXXXXXXXXXXX.XX.XXXXXXXXXXXXXXX.XX.X"
  "XXXXXXXXXXXXXX.X.XXX..X..X..X..XXX.X.X"
  "XXXXXXXXXXXXXX.XX.XX..X..X..X..XX.XX.X"
  "XXXXXXXXXXXXXX.X.XXX..X..X..X..XXX.X.X"
  "XXXX.........X.XX.XX..X..X..X..XX.XX.X"
  "XXXX.........X.X.XXXXXXXXXXXXXXXXX.X.X"
  "XXXX.........X.XXXXXXXXXXXXXXXXXXXXX.X"
  ".............X.......................X"
  ".............XXXXXXXXXXXXXXXXXXXXXXXXX"
  "...............XXXXXXXX.....XXXXXXXX.."
  "...............XXXXXXXX.....XXXXXXXX.."
  "...............XXXXXXXX.....XXXXXXXX.."};

const Sprite BOSS4 = {38, 36,
  ".....XXXX.........................X..."
  "........XX.......................XX..."
  ".........X.......................XX..."
  ".........XX............X........XX...."
  "..........XX......XXXXXXXXXXX...XX...."
  "..........XX.....XXXXX.X.XXXXX.XX....."
  "...........XX..XXXX.X.X.X.X.XXXXX....."
  "...........XX.XX.X.X.X.X.X.X.XXXX....."
  "............XXX.X.X.X.X.X.X.X.XXXX...."
  "............XX.X.X.X.X.X.X.X.XXX.XX..."
  "............XXX.X.X.X.X.X.X.X.X.XXX..."
  "...........XXXXX.X.X.X.X.X.X.X.X.XXX.."
  "...........XX.XXXXXXX.X.X.XXXXXXX.XX.."
  "...........X.XXXX.XXXX.X.XXXX.XXXX.X.."
  "..........XXXXXXX..XXXX.XXXXX..XXXXXX."
  "..........XX.XXXXXXXXX.X.XXXXXXXXX.XX."
  "..........XXX.XXXXXXX.X.X.XXXXXXX.XXX."
  "..........XX.X.X.X.X.X.X.X.X.X.X.X.XX."
  "..........XXX.X.X.X.X.X.X.X.X.X.X.XXX."
  "..........XX.X.X.X.X.X.X.X.X.X.X.X.XX."
  "..........XXX.X.X.X.X.X.X.X.X.X.X.XXX."
  "...........X.X.X.X.X.X.X.X.X.X.X.X.X.."
  "...........XX.X.X.X.X.X.X.X.X.X.X.XX.."
  "...........XXX.X.X.X.X.X.X.X.X.X.XXX.."
  "............XXXXXXXXXXXXXXXXXXXXXXX..."
  "............XXXX..X..X..X..X..X.XXX..."
  ".............XXX..X..X..X..X..X.XX...."
  "..............XXXXXXXXXXXXXXXXXXX....."
  "...............XXXX.XXX.X.XXXXXX......"
  "..............X..XXXXX.X.XXXXX........"
  "............XX....XXXXXXXXXXX...X....."
  "...........XX.......X..X..X......X...."
  "..........XX.......X......XX.....X...."
  "...XXXXXXX........XX.......X......X..."
  "..................X........XX.....X..."
  ".................X..........X......X.."};

const Sprite BOSS5 = {38, 34,
  "...........XX......X......XX.........."
  ".............XXXXXXXXXXXXX............"
  ".............XXXX.X.X.XXXX............"
  "............XX.X.X.X.X.X.XX..........."
  "...........XX.X.X.XXX.X.X.XX.........."
  "...........X.X.XXXXXXXXX.X.X.........."
  "..........XXX.XXX.....XXX.XXX........."
  "..........XX.X.X...X...X.X.XX........."
  "..........X.X.XX..XXX..XX.X.X........."
  ".........XXX.XXX.XXXXX.XXX.XXX........"
  "..........X.X.XX..XXX..XX.X.X........."
  "..........XX.X.X...X...X.X.XX........."
  "..........XXX.XXX..X..XXX.XXX........."
  ".........XXXXXXXXXXXXXXXXXXXXX........"
  ".....XXXXXXXXXXXXXXXXXXXXXXXXXXXXX...."
  "...XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX.."
  "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX."
  "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX"
  "XXXXXXX..XX..XX..XX..XX..XX..XX..XX..X"
  "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX"
  "..XXXXXXXXXXXXXXXXX.XXXXXXXXXXXXXXXXX."
  "...XXXXXX.....................XXXXXX.."
  ".....X...........................X...."
  "....X.............................X..."
  ".....X...........................X...."
  ".......XX.....................XX......"
  "......X...XXXXXXXXX.XXXXXXXXX...X....."
  ".....XX........XXXXXXXXX........XX...."
  ".....X.........XXXXXXXXX.........X...."
  ".....X.........XXXXXXXXX.........X...."
  "....XX.........XXXXXXXXX.........XX..."
  "....X..............X..............X..."
  "...................X.................."
  "...................X.................."};

const Sprite *BOSSES[5] = {&BOSS1, &BOSS2, &BOSS3, &BOSS4, &BOSS5};
const int BOSS_SCALE = 1;

const int TOP = 8;
const int TICK_MS = 40;
#define FX(v) ((int)((v) * 16))

enum { E_FIGHTER, E_WING, E_FREIGHTER, E_INTERCEPTOR, E_GUNSHIP };
struct EnemyType { const Sprite *s1, *s2; uint8_t hp; uint16_t points; int16_t speed; };
const EnemyType TYPES[] = {
  {&FIGHTER,     &FIGHTER,     1,  5, FX(0.9)},
  {&WING1,       &WING2,       1, 10, FX(0.8)},
  {&FREIGHTER,   &FREIGHTER,   2, 15, FX(0.5)},
  {&INTERCEPTOR, &INTERCEPTOR, 1, 10, FX(1.2)},
  {&GUNSHIP,     &GUNSHIP,     4, 25, FX(0.35)},
};

struct Enemy { bool alive; uint8_t type, hp, blink; int16_t x, y, baseY; uint16_t t; };
struct Shot { bool alive; int16_t x, y, vx, vy; };
struct Boom { bool alive; int16_t x, y; uint8_t t; };

const int MAX_ENEMIES = 14, MAX_SHOTS = 4, MAX_ENEMY_SHOTS = 16, MAX_BOOMS = 10;
Enemy enemies[MAX_ENEMIES];
Shot shots[MAX_SHOTS], enemyShots[MAX_ENEMY_SHOTS];
Boom booms[MAX_BOOMS];

// tick, enemy type, y (on a 48 px tall reference screen), count, spacing
struct Wave { uint16_t t; uint8_t type, y, count, gap; };
const Wave STAGE1[] = {{30,0,16,4,10},{150,1,24,4,10},{270,0,34,4,10},{390,1,16,5,9},{520,2,24,1,0},{600,0,12,3,10},
                       {640,0,36,3,10},{760,1,28,5,9},{900,2,16,2,40},{1020,0,24,6,7},{1150,1,20,4,10}};
const Wave STAGE2[] = {{30,3,14,3,14},{160,0,30,4,10},{280,1,18,4,10},{400,2,28,2,30},{520,3,12,4,12},{660,0,20,5,8},
                       {780,1,26,5,9},{900,4,20,1,0},{1000,3,16,4,12},{1120,2,30,2,30}};
const Wave STAGE3[] = {{30,1,14,5,8},{140,1,32,5,8},{260,2,20,2,25},{360,4,28,1,0},{460,3,12,5,10},{600,0,16,4,8},
                       {620,0,34,4,8},{760,4,20,2,40},{880,1,24,6,8},{1020,2,14,3,20},{1060,2,34,3,20}};
const Wave STAGE4[] = {{30,4,18,2,40},{150,3,14,5,10},{290,1,22,6,8},{420,2,28,3,20},{540,0,12,6,6},{680,4,24,2,30},
                       {800,3,18,5,10},{940,1,16,6,8},{1080,2,30,3,20}};
const Wave STAGE5[] = {{30,1,16,6,7},{120,0,32,6,7},{220,4,24,2,30},{330,3,14,6,9},{460,2,20,3,18},{480,2,34,3,18},
                       {600,1,26,8,6},{740,4,16,3,25},{860,3,30,6,9},{1000,0,20,8,5},{1100,2,14,3,15},{1120,2,36,3,15}};
struct Stage { const Wave *waves; uint8_t n; bool ground; };
const Stage STAGES[] = {
  {STAGE1, sizeof(STAGE1) / sizeof(Wave), false},
  {STAGE2, sizeof(STAGE2) / sizeof(Wave), true},
  {STAGE3, sizeof(STAGE3) / sizeof(Wave), false},
  {STAGE4, sizeof(STAGE4) / sizeof(Wave), true},
  {STAGE5, sizeof(STAGE5) / sizeof(Wave), false},
};
const int N_STAGES = 5;

int stage, lap;
long score, best;
int lives;
int shipX, shipY, shipYFrac;
int invincible, cooldown;
uint32_t tick, scroll;
int kills;

enum { W_MISSILE, W_LASER, W_WALL };
int weapon, ammo;
struct { bool active; int16_t x, y; uint8_t t; } special;
struct { bool alive; int16_t x, y; uint8_t type; } pickup;

struct {
  bool active, entering;
  int16_t x, y, vy;
  int hp, maxHp;
  uint8_t sprite, blink;
  uint16_t t;
} boss;

struct Star { uint8_t x, y, v; } stars[30];


const Sprite &enemySprite(const Enemy &e) {
  const EnemyType &t = TYPES[e.type];
  return (e.t / 6) & 1 ? *t.s2 : *t.s1;
}

bool overlap(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh) {
  return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah;
}

void explode(int x, int y) {
  for (auto &b : booms) if (!b.alive) { b = {true, (int16_t)x, (int16_t)y, 0}; break; }
}

const uint8_t GROUND[32] = {3,3,4,5,6,6,5,4,3,3,3,4,4,5,7,8,8,7,5,4,3,3,3,3,4,6,7,7,6,4,3,3};
int groundHeight(int column) { return GROUND[(column / 3) % 32]; }

const int8_t SINE[32] = {0,1,2,3,4,5,5,6,6,6,5,5,4,3,2,1,0,-1,-2,-3,-4,-5,-5,-6,-6,-6,-5,-5,-4,-3,-2,-1};

int difficulty() { return stage + lap * N_STAGES; }

void enemyFire(int x, int y, float vx, float vy) {
  for (auto &s : enemyShots)
    if (!s.alive) { s = {true, (int16_t)FX(x), (int16_t)FX(y), (int16_t)FX(vx), (int16_t)FX(vy)}; return; }
}

void aimedFire(int x, int y, float speed) {
  float dx = (shipX + 3) - x, dy = (shipY + 2) - y;
  if (dx > -4) dx = -4;
  float d = sqrtf(dx * dx + dy * dy);
  enemyFire(x, y, speed * dx / d, speed * dy / d);
}

void addScore(int p) { score += p; if (score > 99999) score = 99999; }


void drawHud() {
  for (int i = 0; i < lives && i < 4; i++) draw(HEART, i * 6, 1);
  draw(WEAPON_ICON[weapon], LW / 2 - 6, 2);
  number(LW / 2 - 1, 1, ammo, 2);
  number(LW - 20, 1, score, 5);
  for (int x = 0; x < LW; x += 2) px(x, 7);
}

void drawScenery() {
  for (auto &s : stars) px(s.x, s.y);
  if (STAGES[stage].ground)
    for (int x = 0; x < LW; x++) {
      int h = groundHeight(scroll + x);
      for (int y = LH - h; y < LH; y++) px(x, y, y == LH - h || ((x + y + scroll) & 1));
    }
}

void drawAll() {
  clear();
  drawScenery();
  drawHud();
  for (auto &e : enemies) if (e.alive && !(e.blink & 1)) draw(enemySprite(e), e.x >> 4, e.y >> 4);
  if (boss.active && !(boss.blink & 1)) draw(boss.sprite == 0 ? *OCTOPUS[(tick / 5) & 3] : *BOSSES[boss.sprite], boss.x >> 4, boss.y >> 4);
  for (auto &s : shots) if (s.alive) { px(s.x >> 4, s.y >> 4); px((s.x >> 4) + 1, s.y >> 4); }
  for (auto &s : enemyShots) if (s.alive) { px(s.x >> 4, s.y >> 4); px((s.x >> 4) - 1, s.y >> 4); }
  if (special.active) {
    if (weapon == W_MISSILE) {
      int x = special.x >> 4, y = special.y;
      for (int i = 0; i < 4; i++) { px(x + i, y); px(x + i, y + 1); }
      px(x + 4, y); px(x - 1, y + 1);
    } else if (weapon == W_LASER) {
      for (int x = shipX + 7; x < LW; x++) { px(x, shipY + 2); if (special.t & 1) px(x, shipY + 1); }
    } else {
      int x = special.x >> 4;
      for (int y = special.y - 20; y <= special.y + 20; y++) if (y > TOP) { px(x, y); if (y & 1) px(x + 1, y); }
    }
  }
  if (pickup.alive && ((tick / 4) & 1)) draw(PICKUPS[pickup.type], pickup.x >> 4, pickup.y);
  for (auto &b : booms) if (b.alive) draw(b.t < 4 ? BOOM1 : BOOM2, b.x, b.y);
  if (lives > 0 && !(invincible && (tick & 2))) draw(SHIP, shipX, shipY);
}


void initStars() {
  for (auto &s : stars) s = {(uint8_t)random(LW), (uint8_t)random(TOP + 1, LH), (uint8_t)random(1, 3)};
}

void moveStars() {
  for (auto &s : stars)
    if ((tick % (s.v == 1 ? 4 : 2)) == 0) {
      if (s.x == 0) { s.x = LW - 1; s.y = random(TOP + 1, LH); } else s.x--;
    }
}

void spawnEnemies() {
  const Stage &st = STAGES[stage];
  for (int w = 0; w < st.n; w++) {
    const Wave &wave = st.waves[w];
    for (int k = 0; k < wave.count; k++) {
      if (tick != (uint32_t)(wave.t + k * wave.gap)) continue;
      for (auto &e : enemies) if (!e.alive) {
        int y = TOP + (wave.y - TOP) * (LH - TOP - 10) / (48 - TOP - 10);
        e = {true, wave.type, TYPES[wave.type].hp, 0, (int16_t)FX(LW), (int16_t)FX(y), (int16_t)FX(y), 0};
        break;
      }
    }
  }
}

uint32_t lastWaveTick() {
  const Stage &st = STAGES[stage];
  uint32_t end = 0;
  for (int w = 0; w < st.n; w++) end = max<uint32_t>(end, st.waves[w].t + st.waves[w].count * st.waves[w].gap);
  return end;
}

void moveEnemies() {
  int d = difficulty();
  for (auto &e : enemies) {
    if (!e.alive) continue;
    e.t++;
    if (e.blink) e.blink--;
    e.x -= TYPES[e.type].speed + d * 2;
    switch (e.type) {
      case E_WING: e.y = e.baseY + FX(SINE[(e.t * 2) & 31]); break;
      case E_FREIGHTER:
        if (e.t % max(30, 70 - d * 6) == 20) enemyFire((e.x >> 4) - 1, (e.y >> 4) + 2, -1.4f - d * 0.1f, 0);
        break;
      case E_INTERCEPTOR:
        if ((e.x >> 4) < LW - 16) {
          int target = FX(shipY + 1), step = FX(0.5);
          if (e.y < target) e.y += min(step, target - e.y); else e.y -= min(step, e.y - target);
        }
        break;
      case E_GUNSHIP:
        if (e.t % max(28, 55 - d * 4) == 25) aimedFire((e.x >> 4) - 1, (e.y >> 4) + 3, 1.3f + d * 0.08f);
        break;
    }
    if ((e.x >> 4) < -8) e.alive = false;
  }
}

void hitEnemy(Enemy &e, int damage) {
  if (damage >= e.hp) {
    e.alive = false;
    explode(e.x >> 4, e.y >> 4);
    addScore(TYPES[e.type].points);
    sound(220, 50);
    if (++kills % 10 == 0 && !pickup.alive) {
      pickup.alive = true; pickup.x = e.x; pickup.y = e.y >> 4; pickup.type = (kills / 10) % 3;
    }
  } else {
    e.hp -= damage;
    e.blink = 4;
  }
}

void hitBoss(int damage) {
  if (!boss.active || boss.entering) return;
  boss.hp -= damage;
  boss.blink = 4;
  if (boss.hp <= 0) {
    boss.active = false;
    const Sprite &s = *BOSSES[boss.sprite];
    for (int i = 0; i < 10; i++)
      explode((boss.x >> 4) + random(s.w * BOSS_SCALE - 4), (boss.y >> 4) + random(s.h * BOSS_SCALE - 4));
    addScore(100 * (stage + 1) * (lap + 1));
    sound(150, 400);
  }
}

int bossFloor() { return LH - (STAGES[stage].ground ? 9 : 0) - BOSSES[boss.sprite]->h * BOSS_SCALE; }

void startBoss() {
  boss.active = true; boss.entering = true;
  boss.sprite = stage % 5;
  boss.x = FX(LW);
  boss.y = FX((TOP + bossFloor()) / 2);
  boss.vy = FX(0.4 + difficulty() * 0.06);
  boss.maxHp = boss.hp = 25 + 10 * difficulty();
  boss.t = 0; boss.blink = 0;
}

void moveBoss() {
  if (!boss.active) return;
  const Sprite &s = *BOSSES[boss.sprite];
  if (boss.blink) boss.blink--;
  if (boss.entering) {
    boss.x -= FX(0.5);
    if ((boss.x >> 4) <= LW - s.w * BOSS_SCALE - 3) boss.entering = false;
    return;
  }
  boss.t++;
  int phase = boss.hp * 3 > boss.maxHp * 2 ? 0 : boss.hp * 3 > boss.maxHp ? 1 : 2;
  int vy = phase == 2 ? boss.vy * 2 : boss.vy;
  boss.y += boss.vy > 0 ? abs(vy) : -abs(vy);
  if ((boss.y >> 4) <= TOP) { boss.y = FX(TOP); boss.vy = abs(boss.vy); }
  if ((boss.y >> 4) >= bossFloor()) { boss.y = FX(bossFloor()); boss.vy = -abs(boss.vy); }

  int d = difficulty();
  int bx = (boss.x >> 4) - 1, by = (boss.y >> 4) + s.h * BOSS_SCALE / 2;
  float speed = 1.2f + d * 0.12f;
  if (phase == 0 && boss.t % max(24, 48 - d * 4) == 0) aimedFire(bx, by, speed);
  if (phase == 1 && boss.t % max(26, 44 - d * 3) == 0) {
    enemyFire(bx, by, -speed, -0.5f); enemyFire(bx, by, -speed, 0); enemyFire(bx, by, -speed, 0.5f);
  }
  if (phase == 2) {
    int cycle = boss.t % max(36, 56 - d * 3);
    if (cycle == 0 || cycle == 5 || cycle == 10) aimedFire(bx, by, speed + 0.3f);
    if (cycle == 24) { enemyFire(bx, by - 3, -speed, -0.6f); enemyFire(bx, by + 3, -speed, 0.6f); }
  }
}

bool hitsBoss(int x, int y, int w, int h) {
  if (!boss.active) return false;
  const Sprite &s = *BOSSES[boss.sprite];
  return overlap(x, y, w, h, boss.x >> 4, boss.y >> 4, s.w * BOSS_SCALE, s.h * BOSS_SCALE);
}

void moveShots() {
  for (auto &s : shots) {
    if (!s.alive) continue;
    s.x += s.vx;
    int x = s.x >> 4, y = s.y >> 4;
    if (x >= LW) { s.alive = false; continue; }
    for (auto &e : enemies) {
      if (!e.alive) continue;
      const Sprite &sp = enemySprite(e);
      if (overlap(x, y, 2, 1, e.x >> 4, e.y >> 4, sp.w, sp.h)) { hitEnemy(e, 1); s.alive = false; break; }
    }
    if (s.alive && hitsBoss(x, y, 2, 1)) { hitBoss(1); s.alive = false; }
  }
  for (auto &s : enemyShots) {
    if (!s.alive) continue;
    s.x += s.vx; s.y += s.vy;
    int x = s.x >> 4, y = s.y >> 4;
    if (x < -2 || y <= TOP || y >= LH) s.alive = false;
  }
}

void fireSpecial() {
  if (special.active || ammo <= 0) return;
  ammo--;
  special.active = true; special.t = 0;
  special.x = FX(shipX + 7); special.y = shipY + 2;
  sound(weapon == W_LASER ? 1200 : 600, 120);
}

void moveSpecial() {
  if (!special.active) return;
  special.t++;
  if (weapon == W_MISSILE) {
    special.x += FX(2.5);
    int x = special.x >> 4, y = special.y;
    for (auto &e : enemies) {
      if (!e.alive) continue;
      const Sprite &s = enemySprite(e);
      if (overlap(x - 1, y, 6, 2, e.x >> 4, e.y >> 4, s.w, s.h)) hitEnemy(e, 5);
    }
    if (hitsBoss(x - 1, y, 6, 2)) { hitBoss(6); explode(x, y - 2); special.active = false; }
    if (x >= LW) special.active = false;
  } else if (weapon == W_LASER) {
    int y = shipY + 1;
    for (auto &e : enemies) {
      if (!e.alive) continue;
      const Sprite &s = enemySprite(e);
      if (overlap(shipX + 7, y, LW, 2, e.x >> 4, e.y >> 4, s.w, s.h)) hitEnemy(e, 9);
    }
    if (hitsBoss(shipX + 7, y, LW, 2)) hitBoss(1);
    if (special.t >= 10) special.active = false;
  } else {
    special.x += FX(2);
    int x = special.x >> 4, y0 = special.y - 20;
    for (auto &e : enemies) {
      if (!e.alive) continue;
      const Sprite &s = enemySprite(e);
      if (overlap(x, y0, 2, 41, e.x >> 4, e.y >> 4, s.w, s.h)) hitEnemy(e, 9);
    }
    for (auto &s : enemyShots)
      if (s.alive && overlap(x - 1, y0, 4, 41, s.x >> 4, s.y >> 4, 1, 1)) s.alive = false;
    if (hitsBoss(x, y0, 2, 41)) { hitBoss(8); special.active = false; }
    if (x >= LW) special.active = false;
  }
}

void movePickup() {
  if (!pickup.alive) return;
  pickup.x -= FX(0.5);
  if ((pickup.x >> 4) < -5) { pickup.alive = false; return; }
  if (overlap(shipX, shipY, 7, 5, pickup.x >> 4, pickup.y, 5, 5)) {
    if (pickup.type == weapon) ammo = min(99, ammo + 3);
    else { weapon = pickup.type; ammo = 3; }
    pickup.alive = false;
    addScore(10);
    sound(1500, 80);
  }
}

void loseLife() {
  explode(shipX + 1, shipY);
  sound(110, 350);
  lives--;
  invincible = 50;
  shipX = 4; shipY = (TOP + LH) / 2 - 4;
}

void checkShip() {
  if (invincible) { invincible--; return; }
  int hx = shipX + 1, hy = shipY + 1, hw = 5, hh = 3;
  for (auto &s : enemyShots)
    if (s.alive && overlap(hx, hy, hw, hh, (s.x >> 4) - 1, s.y >> 4, 2, 1)) { s.alive = false; loseLife(); return; }
  for (auto &e : enemies) {
    if (!e.alive) continue;
    const Sprite &s = enemySprite(e);
    if (overlap(hx, hy, hw, hh, e.x >> 4, e.y >> 4, s.w, s.h)) { hitEnemy(e, 99); loseLife(); return; }
  }
  if (hitsBoss(hx, hy, hw, hh)) { loseLife(); return; }
  if (STAGES[stage].ground)
    for (int x = shipX; x < shipX + 7; x++)
      if (shipY + 4 >= LH - groundHeight(scroll + x)) { loseLife(); return; }
}

void moveShip() {
  if (btnHeld(BTN_UP) != btnHeld(BTN_DOWN)) {
    shipYFrac += btnHeld(BTN_DOWN) ? SHIP_VSPEED : -SHIP_VSPEED;
    shipY += shipYFrac >> 4;
    shipYFrac &= 15;
  } else shipYFrac = 0;
  if (btnHeld(BTN_LEFT))  shipX--;
  if (btnHeld(BTN_RIGHT)) shipX++;
  shipX = constrain(shipX, 0, LW - 7);
  shipY = constrain(shipY, TOP + 1, LH - 5);

  if (cooldown) cooldown--;
  if (btnHeld(BTN_A) && !cooldown) {
    for (auto &s : shots) if (!s.alive) {
      s = {true, (int16_t)FX(shipX + 7), (int16_t)FX(shipY + 2), (int16_t)FX(3), 0};
      cooldown = 5;
      sound(2400, 6);
      break;
    }
  }
  if (btnPressed(BTN_B)) fireSpecial();
}

void moveBooms() { for (auto &b : booms) if (b.alive && ++b.t >= 8) b.alive = false; }


void waitTick(uint32_t &next) {
  GAME_IDLE();
  int32_t left = (int32_t)(next - millis());
  if (left > 0) delay(left);
  next = max<uint32_t>(next + TICK_MS, (uint32_t)millis());
}

void waitMs(int ms) {
  uint32_t until = millis() + ms;
  while ((int32_t)(until - millis()) > 0) { GAME_IDLE(); delay(15); }
}

void messageBox(const char *line1, const char *line2) {
  for (int y = MIDDLE + 17; y < MIDDLE + 36; y++)
    for (int x = 6; x < LW - 6; x++) px(x, y, y == MIDDLE + 17 || y == MIDDLE + 35 || x == 6 || x == LW - 7);
  textCenter(MIDDLE + 20, line1);
  if (line2) textCenter(MIDDLE + 28, line2);
}

void showStage() {
  char t[12];
  snprintf(t, sizeof(t), "STAGE %d", stage + 1);
  uint32_t next = millis();
  for (int i = 0; i < 40; i++) {
    tick++; moveStars();
    clear(); drawScenery(); drawHud();
    textCenter(MIDDLE + 20, t, 2);
    flush();
    waitTick(next);
  }
}

void pauseGame() {
  messageBox("PAUSE", nullptr);
  flush();
  btnClear();
  while (!btnPressed(BTN_START)) { GAME_IDLE(); delay(15); }
  btnClear();
}

bool playStage() {
  memset(enemies, 0, sizeof(enemies)); memset(shots, 0, sizeof(shots));
  memset(enemyShots, 0, sizeof(enemyShots)); memset(booms, 0, sizeof(booms));
  special.active = false; pickup.alive = false; boss.active = false;
  shipX = 4; shipY = (TOP + LH) / 2 - 4; invincible = 0; cooldown = 0;
  tick = 0; scroll = 0;
  showStage();
  tick = 0;
  uint32_t end = lastWaveTick();
  bool bossCame = false;
  int afterBoss = -1;
  uint32_t next = millis();
  btnClear();

  for (;;) {
    if (btnPressed(BTN_START)) { pauseGame(); next = millis(); }
    tick++;
    if (STAGES[stage].ground && (tick & 1)) scroll++;
    moveStars();
    if (!bossCame) spawnEnemies();
    moveShip();
    moveEnemies();
    moveBoss();
    moveShots();
    moveSpecial();
    movePickup();
    moveBooms();
    if (lives > 0) checkShip();

    if (!bossCame && tick > end + 60) {
      bool empty = true;
      for (auto &e : enemies) if (e.alive) empty = false;
      if (empty) { startBoss(); bossCame = true; sound(400, 300); }
    }
    if (bossCame && !boss.active && afterBoss < 0) afterBoss = 50;
    drawAll();
    flush();

    if (lives <= 0) {
      for (int i = 0; i < 20; i++) { moveBooms(); drawAll(); flush(); waitTick(next); }
      return false;
    }
    if (afterBoss > 0 && --afterBoss == 0) return true;
    waitTick(next);
  }
}

void stageClear() {
  int bonus = 50 * (stage + 1);
  addScore(bonus);
  clear(); drawHud();
  char b[16]; snprintf(b, sizeof(b), "BONUS %d", bonus);
  messageBox("STAGE CLEAR", b);
  flush();
  sound(880, 120); waitMs(150); sound(1320, 200);
  waitMs(2000);
}

void victory() {
  clear(); drawHud();
  messageBox("YOU WIN!", "NOW HARDER...");
  flush();
  waitMs(3000);
}

void gameOver() {
  bool record = score > best;
  if (record) { best = score; prefs.putLong("best", best); }
  char b[16]; snprintf(b, sizeof(b), "%05ld", score);
  clear(); drawHud();
  messageBox("GAME OVER", record ? "NEW RECORD!" : b);
  flush();
  waitMs(800);
  btnClear();
  while (!btnPressed(BTN_A) && !btnPressed(BTN_START)) { GAME_IDLE(); delay(15); }
}


struct BigLetter { char c; uint8_t w; const char *d; };
const BigLetter BIG_LETTERS[] = {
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

const BigLetter *bigLetter(char c) {
  for (auto &l : BIG_LETTERS) if (l.c == c) return &l;
  return nullptr;
}

int bigWidth(const char *s) {
  int w = 0;
  for (; *s; s++) { const BigLetter *l = bigLetter(*s); if (l) w += l->w * 2 + 2; }
  return w - 2 + 3;
}

void slantedTitle(int y, const char *s) {
  int x = (LW - bigWidth(s)) / 2;
  for (; *s; s++) {
    const BigLetter *l = bigLetter(*s);
    if (!l) continue;
    for (int r = 0; r < 7; r++)
      for (int c = 0; c < l->w; c++)
        if (l->d[r * l->w + c] == 'X')
          for (int j = 0; j < 2; j++) {
            int yy = r * 2 + j, slant = (13 - yy) / 4;
            px(x + c * 2 + slant, y + yy, 0);
            px(x + c * 2 + 1 + slant, y + yy, 0);
          }
    x += l->w * 2 + 2;
  }
}

void titleScreen() {
  initStars();
  uint32_t next = millis();
  int top = (LH - 60) / 2;
  int sx = -8;
  btnClear();
  for (tick = 0;; tick++) {
    moveStars();
    memset(fb, 1, sizeof(fb));
    for (auto &s : stars) px(s.x, s.y, 0);
    slantedTitle(top, "SPACE");
    slantedTitle(top + 17, "STRIKE");
    sx = sx > LW ? -8 : sx + 1;
    draw(SHIP, sx, top + 40, 0);
    if ((tick / 12) & 1) textCenter(top + 54, PLAY_TEXT, 1, 0);
    else { char r[16]; snprintf(r, sizeof(r), "BEST %05ld", best); textCenter(top + 54, r, 1, 0); }
    flush();
    if (btnPressed(BTN_A)) { sound(1000, 80); return; }
    waitTick(next);
  }
}

void initScreen() {
  C_BG         = tft.color565(170, 200, 150);
  C_GRID       = tft.color565(156, 186, 136);
  C_PIXEL      = tft.color565(24, 36, 24);
  C_PIXEL_GRID = tft.color565(60, 76, 54);
  SCREEN_LOCK();
  tft.fillScreen(tft.color565(12, 16, 12));
  tft.fillRect(0, max(0, OY - 6), SCREEN_W, min(SCREEN_H, LH * SCALE + 12), C_BG);
  SCREEN_UNLOCK();
  memset(shown, 2, sizeof(shown));
}

void play() {
  initScreen();
  best = prefs.getLong("best", 0);
  randomSeed(esp_random());
  for (;;) {
    titleScreen();
    stage = 0; lap = 0; score = 0; lives = 3; kills = 0;
    weapon = W_MISSILE; ammo = 3;
    initStars();
    for (;;) {
      if (!playStage()) break;
      stageClear();
      if (++stage >= N_STAGES) { victory(); stage = 0; lap++; }
    }
    gameOver();
  }
}

}  // namespace strike
