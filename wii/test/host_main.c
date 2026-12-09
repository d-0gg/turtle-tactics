/* Host test harness: runs the ported Wii game code on this Mac so the rules and
   the drawing can be checked without a console. Writes a BMP screenshot. */
#include <stdio.h>
#include <stdlib.h>

#include "tt.h"

static void put32(FILE *f, unsigned int v)
{
  fputc(v & 0xFF, f);
  fputc((v >> 8) & 0xFF, f);
  fputc((v >> 16) & 0xFF, f);
  fputc((v >> 24) & 0xFF, f);
}

static void put16(FILE *f, unsigned int v)
{
  fputc(v & 0xFF, f);
  fputc((v >> 8) & 0xFF, f);
}

static void write_bmp(const char *path)
{
  FILE *f = fopen(path, "wb");
  int row_bytes = VW * 3;
  int pad = (4 - (row_bytes % 4)) % 4;
  int stride = row_bytes + pad;
  int x, y;

  if (!f) {
    fprintf(stderr, "cannot write %s\n", path);
    return;
  }
  fputc('B', f);
  fputc('M', f);
  put32(f, 54 + stride * VH);
  put16(f, 0);
  put16(f, 0);
  put32(f, 54);
  put32(f, 40);
  put32(f, VW);
  put32(f, VH);
  put16(f, 1);
  put16(f, 24);
  put32(f, 0);
  put32(f, stride * VH);
  put32(f, 2835);
  put32(f, 2835);
  put32(f, 0);
  put32(f, 0);

  for (y = VH - 1; y >= 0; y--) {
    for (x = 0; x < VW; x++) {
      u16 c = FB[y * VW + x];
      int r = ((c >> 11) & 0x1F) * 255 / 31;
      int g = ((c >> 5) & 0x3F) * 255 / 63;
      int b = (c & 0x1F) * 255 / 31;

      fputc(b, f);
      fputc(g, f);
      fputc(r, f);
    }
    for (x = 0; x < pad; x++) fputc(0, f);
  }
  fclose(f);
}

static void report(const char *tag)
{
  int state = 0, score = 0, hearts = 0, eaten = 0;
  double px = 0, py = 0;

  game_stats(&state, &score, &hearts, &px, &py, &eaten);
  printf("%s state=%d score=%d hearts=%d eaten=%d x=%.0f y=%.0f\n",
         tag, state, score, hearts, eaten, px, py);
}

int main(int argc, char **argv)
{
  int mode = argc > 1 ? atoi(argv[1]) : 0;
  const char *out = argc > 2 ? argv[2] : "/tmp/tt-frame.bmp";
  int i;

  srand(12345);
  game_init();

  if (mode == 0) {
    game_update(1.0 / 60.0, 0, 0);
    game_render();
    report("title");
  } else if (mode == 1) {
    game_enter();
    for (i = 0; i < 90; i++) game_update(1.0 / 60.0, 1, 0);
    game_render();
    report("right90");
  } else if (mode == 2) {
    game_enter();
    for (i = 0; i < 240; i++) game_update(1.0 / 60.0, 1, 0);
    for (i = 0; i < 60; i++) game_update(1.0 / 60.0, 1, -1);
    game_render();
    report("right300");
  } else if (mode == 3) {
    game_enter();
    for (i = 0; i < 900; i++) game_update(1.0 / 60.0, 1, 0);
    game_render();
    report("right900");
  } else if (mode == 4 || mode == 5) {
    game_enter();
    for (i = 0; i < 700; i++) game_update(1.0 / 60.0, 1, 0);
    game_test_state(mode == 4 ? 3 : 2);
    for (i = 0; i < 30; i++) game_update(1.0 / 60.0, 0, 0);
    game_render();
    report(mode == 4 ? "complete" : "gameover");
  }

  write_bmp(out);
  printf("wrote %s\n", out);
  return 0;
}
