#include "font.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef uint32_t U;
#define W 960
#define H 540
#define ROOT "/dev_hdd0/game/SPKT00001/USRDIR/"
#define BG 0x091326
#define NAVY 0x122341
#define TEAL 0x54edce
#define PAPER 0xfff3d7
#define AMBER 0xffc03c
#define SOFT 0xa6bfd8
static U frame[H][W];
static void box(int X, int Y, int w, int h, U col) {
  int end = X + w, bot = Y + h;
  if (end > W)
    end = W;
  if (bot > H)
    bot = H;
  for (int j = Y < 0 ? 0 : Y; j < bot; j++)
    for (int i = X < 0 ? 0 : X; i < end; i++)
      frame[j][i] = col;
}
static void label(int X, int Y, const char *s, int z, U col) {
  for (; *s; s++, X += 10 * z) {
    int c = (unsigned char)*s - 32;
    if (c < 0 || c > 95)
      continue;
    for (int j = 0; j < 18; j++)
      for (int i = 0; i < 10; i++)
        if (glyph[c][j][i] > 87)
          box(X + i * z, Y + j * z, z, z, col);
  }
}
static void center(int y, const char *s, int scale, U color) {
  label((W - strlen(s) * 10 * scale) / 2, y, s, scale, color);
}
