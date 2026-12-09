/* Turtle Tactics - Wii homebrew port. Shared types and palette. */
#ifndef TT_H
#define TT_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define VW 480
#define VH 270
#define WORLD_W 2520
#define WORLD_H 440

typedef uint16_t u16;
typedef uint8_t u8;
#ifndef __GCTYPES_H__
typedef int16_t s16;
#endif

#define RGB565(r, g, b) ((u16)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

/* Palette from js/pixels.js, plus the scene colours used in js/game.js. */
#define COL_INK          RGB565(10, 20, 28)
#define COL_DEEP         RGB565(18, 36, 48)
#define COL_NAVY         RGB565(27, 50, 65)
#define COL_STEEL        RGB565(43, 78, 96)
#define COL_SLATE        RGB565(63, 109, 124)
#define COL_SEA          RGB565(94, 152, 161)
#define COL_FOAM         RGB565(142, 196, 182)
#define COL_MIST         RGB565(174, 216, 201)
#define COL_CREAM        RGB565(242, 230, 200)
#define COL_SAND         RGB565(214, 196, 158)
#define COL_ORANGE       RGB565(224, 112, 64)
#define COL_EMBER        RGB565(184, 73, 42)
#define COL_GOLD         RGB565(240, 165, 74)
#define COL_LIME         RGB565(205, 234, 109)
#define COL_LIME_DEEP    RGB565(141, 187, 72)
#define COL_LIME_PALE    RGB565(233, 248, 168)
#define COL_OLIVE        RGB565(92, 122, 88)
#define COL_MOSS         RGB565(65, 94, 79)
#define COL_KELP_DARK    RGB565(44, 74, 69)
#define COL_ROSE         RGB565(201, 114, 142)
#define COL_ROSE_PALE    RGB565(234, 178, 194)
#define COL_ROSE_DEEP    RGB565(143, 74, 100)
#define COL_SHELL        RGB565(77, 139, 104)
#define COL_SHELL_DARK   RGB565(47, 95, 74)
#define COL_CARAPACE     RGB565(138, 123, 77)
#define COL_CARA_LIGHT   RGB565(179, 160, 106)
#define COL_CARA_DARK    RGB565(92, 82, 50)
#define COL_SKIN         RGB565(124, 192, 157)
#define COL_SKIN_DARK    RGB565(76, 141, 118)
#define COL_HEART        RGB565(224, 96, 79)
#define COL_HEART_DARK   RGB565(141, 49, 40)

#define COL_HUD_TEXT     RGB565(157, 196, 188)
#define COL_HEART_EMPTY  RGB565(44, 69, 80)
#define COL_PLATE        RGB565(194, 92, 52)
#define COL_EYE          RGB565(34, 22, 16)
#define COL_HEAD_LIGHT   RGB565(149, 214, 179)

#define COL_TITLE_INK    RGB565(8, 19, 28)
#define COL_TITLE_BG     RGB565(37, 58, 73)
#define COL_PANEL_INK    RGB565(18, 48, 57)
#define COL_PANEL_FILL   RGB565(22, 49, 61)

#define COL_FLOOR_A      RGB565(43, 80, 75)
#define COL_FLOOR_B      RGB565(33, 59, 58)
#define COL_FLOOR_BLOB   RGB565(53, 87, 79)
#define COL_FLOOR_LIGHT  RGB565(64, 99, 90)
#define COL_LEDGE_DARK   RGB565(36, 64, 63)
#define COL_LEDGE_LIGHT  RGB565(47, 81, 76)

#define COL_ARCH_DARK    RGB565(29, 59, 60)
#define COL_ARCH_LIGHT   RGB565(53, 96, 90)
#define COL_ARCH_TOP     RGB565(58, 101, 93)
#define COL_ARCH_BASE    RGB565(47, 76, 72)
#define COL_ARCH_BASE_L  RGB565(60, 92, 82)

#define COL_FAR_STALK    RGB565(35, 71, 82)
#define COL_FAR_LEAF     RGB565(42, 86, 97)
#define COL_MID_STALK    RGB565(49, 87, 90)
#define COL_MID_LEAF     RGB565(58, 99, 90)
#define COL_NEAR_STALK_A RGB565(69, 100, 92)
#define COL_NEAR_LEAF_A  RGB565(77, 114, 89)
#define COL_NEAR_STALK_B RGB565(61, 90, 84)
#define COL_NEAR_LEAF_B  RGB565(68, 101, 81)

#define COL_WATER_TOP    RGB565(22, 48, 62)
#define COL_WATER_MID    RGB565(31, 66, 84)
#define COL_WATER_LOW    RGB565(42, 84, 104)

#define COL_BUBBLE       RGB565(191, 226, 214)
#define COL_BUBBLE_T     RGB565(207, 232, 222)
#define COL_VIGNETTE     RGB565(3, 10, 14)
#define COL_SCANLINE     RGB565(6, 14, 20)
#define COL_SHAFT        RGB565(198, 234, 220)

/* ------------------------------------------------------------------ */
/* gfx: software canvas and pixel helpers                              */
/* ------------------------------------------------------------------ */

extern u16 FB[VW * VH];

enum { ALIGN_LEFT = 0, ALIGN_CENTER = 1, ALIGN_RIGHT = 2 };
enum { GLOW_LIME = 0, GLOW_ROSE = 1, GLOW_GOLD = 2 };

void gfx_init(void);
void gfx_alpha(u8 a);
void gfx_save(void);
void gfx_restore(void);
void gfx_reset(void);
void gfx_translate(double dx, double dy);
void gfx_scale(double sx, double sy);

void gfx_clear(u16 c);
void gfx_rect(double x, double y, double w, double h, u16 c);
void gfx_ellipse(double cx, double cy, double rx, double ry, u16 c);
void gfx_ring(double cx, double cy, double rx, double ry, u16 c);
void gfx_line(double x0, double y0, double x1, double y1, u16 c, double thick);
void gfx_panel(double x, double y, double w, double h, int hasFill, u16 fill, u16 border);
void gfx_heart(double x, double y, int scale, u16 c);
void gfx_glow(int kind, double x, double y, double w, double h);
void gfx_shaft(double x, double top, double bot, double w, double lean, u16 color);
void gfx_grad_v(double x, double y, double w, double h, u16 c0, u8 a0, u16 c1, u8 a1);
void gfx_scanlines(int y0, int y1, u8 a);
void gfx_vignette(int x0, int y0, int w, int h, u8 maxAlpha);

int gfx_text_width(const char *s, int scale, int spacing);
void gfx_text(const char *s, double x, double y, int scale, int spacing, int align, u16 color);
void gfx_text_shadow(const char *s, double x, double y, int scale, int spacing, int align,
                     u16 color, u16 shadow, int shx, int shy);
void gfx_text_outline(const char *s, double x, double y, int scale, int spacing, int align,
                      u16 color, u16 shadow, int shx, int shy, u16 outline);

/* ------------------------------------------------------------------ */
/* game                                                                */
/* ------------------------------------------------------------------ */

typedef struct {
  double x, y, phase, size;
  int alive;
} Kelp;

typedef struct {
  double base_x, base_y, bob, period, drift, phase, size;
  double x, y;
} Jelly;

typedef struct {
  double x, y, h, phase, tone;
} Stalk;

typedef struct {
  double x, y, rx, ry;
} Blob;

typedef struct {
  double x, w, lean;
} Shaft;

typedef struct {
  double x, y, rate;
} Vent;

void game_init(void);
void game_enter(void);
void game_update(double dt, double ix, double iy);
void game_render(void);
void game_stats(int *state, int *score, int *hearts, double *px, double *py, int *eaten);
#ifdef TT_TEST
void game_test_state(int state);
#endif

/* ------------------------------------------------------------------ */
/* sound                                                               */
/* ------------------------------------------------------------------ */

#define AUDIO_RATE 32000
#define AUDIO_BITE_SAMPLES 32768
#define AUDIO_HIT_SAMPLES 32768
#define AUDIO_START_SAMPLES 32768
#define AUDIO_FINISH_SAMPLES 65536

extern s16 snd_bite_buf[];
extern s16 snd_hit_buf[];
extern s16 snd_start_buf[];
extern s16 snd_finish_buf[];
extern int snd_bite_len;
extern int snd_hit_len;
extern int snd_start_len;
extern int snd_finish_len;

void synth_build(void);
void audio_init(void);
void audio_bite(int streak);
void audio_hit(void);
void audio_start(void);
void audio_finish(void);

#endif
