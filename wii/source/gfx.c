/* Turtle Tactics - Wii port: software canvas, pixel font, drawing helpers.
   Every helper here mirrors the matching function in js/pixels.js. */
#include "tt.h"

u16 FB[VW * VH];

static u8 galpha = 255;

/* current transform: screen = o + local * s */
static double ox = 0.0, oy = 0.0, sx = 1.0, sy = 1.0;
static struct { double ox, oy, sx, sy; u8 a; } wstack[8];
static int wdepth = 0;

static u8 vigTab[VW * VH];
static u8 glowLime[64 * 64];
static u8 glowRose[76 * 76];
static u8 glowGold[190 * 190];

/* ------------------------------------------------------------------ */
/* transform                                                           */
/* ------------------------------------------------------------------ */

void gfx_alpha(u8 a)
{
  galpha = a;
}

void gfx_save(void)
{
  if (wdepth < 8) {
    wstack[wdepth].ox = ox;
    wstack[wdepth].oy = oy;
    wstack[wdepth].sx = sx;
    wstack[wdepth].sy = sy;
    wstack[wdepth].a = galpha;
    wdepth++;
  }
}

void gfx_restore(void)
{
  if (wdepth > 0) {
    wdepth--;
    ox = wstack[wdepth].ox;
    oy = wstack[wdepth].oy;
    sx = wstack[wdepth].sx;
    sy = wstack[wdepth].sy;
    galpha = wstack[wdepth].a;
  }
}

void gfx_reset(void)
{
  ox = 0.0;
  oy = 0.0;
  sx = 1.0;
  sy = 1.0;
  galpha = 255;
  wdepth = 0;
}

void gfx_translate(double dx, double dy)
{
  ox += dx * sx;
  oy += dy * sy;
}

void gfx_scale(double nsx, double nsy)
{
  sx *= nsx;
  sy *= nsy;
}

/* ------------------------------------------------------------------ */
/* pixels                                                             */
/* ------------------------------------------------------------------ */

static inline void put(int x, int y, u16 c)
{
  u16 d;
  int r, g, b, dr, dg, db;

  if (x < 0 || x >= VW || y < 0 || y >= VH) return;
  if (galpha >= 255) {
    FB[y * VW + x] = c;
    return;
  }
  d = FB[y * VW + x];
  r = (c >> 11) & 0x1F;
  g = (c >> 5) & 0x3F;
  b = c & 0x1F;
  dr = (d >> 11) & 0x1F;
  dg = (d >> 5) & 0x3F;
  db = d & 0x1F;
  r = dr + ((r - dr) * galpha) / 255;
  g = dg + ((g - dg) * galpha) / 255;
  b = db + ((b - db) * galpha) / 255;
  FB[y * VW + x] = (u16)((r << 11) | (g << 5) | b);
}

static void fill_span(int x0, int y, int x1, u16 c)
{
  int x;

  if (y < 0 || y >= VH) return;
  if (x0 < 0) x0 = 0;
  if (x1 > VW) x1 = VW;
  if (x0 >= x1) return;

  if (galpha >= 255) {
    u16 *row = FB + y * VW;
    for (x = x0; x < x1; x++) row[x] = c;
    return;
  }
  for (x = x0; x < x1; x++) put(x, y, c);
}

static void fill_box(int x0, int y0, int x1, int y1, u16 c)
{
  int y;

  if (x0 > x1) { int t = x0; x0 = x1; x1 = t; }
  if (y0 > y1) { int t = y0; y0 = y1; y1 = t; }
  for (y = y0; y < y1; y++) fill_span(x0, y, x1, c);
}

void gfx_clear(u16 c)
{
  int i;

  if (galpha >= 255) {
    for (i = 0; i < VW * VH; i++) FB[i] = c;
    return;
  }
  fill_box(0, 0, VW, VH, c);
}

void gfx_rect(double x, double y, double w, double h, u16 c)
{
  double X0 = ox + x * sx, Y0 = oy + y * sy;
  double X1 = ox + (x + w) * sx, Y1 = oy + (y + h) * sy;
  fill_box((int)floor(X0), (int)floor(Y0), (int)floor(X1), (int)floor(Y1), c);
}

void gfx_ellipse(double cx, double cy, double rx, double ry, u16 c)
{
  double ax = fabs(rx * sx);
  double ay = fabs(ry * sy);
  int X, Y, y, span;
  int AY;

  if (ax < 0.5) ax = 0.5;
  if (ay < 0.5) ay = 0.5;
  X = (int)floor(ox + cx * sx + 0.5);
  Y = (int)floor(oy + cy * sy + 0.5);
  AY = (int)ceil(ay);

  for (y = -AY; y <= AY; y++) {
    double t = 1.0 - ((double)y * y) / (ay * ay);
    if (t <= 0.0) continue;
    span = (int)floor(ax * sqrt(t) + 0.5);
    if (span <= 0) continue;
    fill_span(X - span, Y + y, X + span + 1, c);
  }
}

void gfx_ring(double cx, double cy, double rx, double ry, u16 c)
{
  double ax = fabs(rx * sx);
  double ay = fabs(ry * sy);
  int X, Y, y, span;

  X = (int)floor(ox + cx * sx + 0.5);
  Y = (int)floor(oy + cy * sy + 0.5);
  if (ax < 0.5) ax = 0.5;
  if (ay < 0.5) ay = 0.5;

  for (y = -(int)ceil(ay); y <= (int)ceil(ay); y++) {
    double t = 1.0 - ((double)y * y) / (ay * ay);
    if (t <= 0.0) continue;
    span = (int)floor(ax * sqrt(t) + 0.5);
    if (span <= 0) continue;
    put(X - span, Y + y, c);
    put(X + span, Y + y, c);
  }
}

void gfx_line(double x0, double y0, double x1, double y1, u16 c, double thick)
{
  double dx, dy, len;
  int steps, i, off;

  if (thick < 1.0) thick = 1.0;
  x0 = ox + x0 * sx;
  y0 = oy + y0 * sy;
  x1 = ox + x1 * sx;
  y1 = oy + y1 * sy;

  dx = x1 - x0;
  dy = y1 - y0;
  len = fmax(fabs(dx), fabs(dy));
  steps = (int)(len + 0.5);
  if (steps < 1) steps = 1;
  off = (int)floor(thick / 2.0);

  for (i = 0; i <= steps; i++) {
    int px = (int)floor(x0 + (dx * i) / steps + 0.5);
    int py = (int)floor(y0 + (dy * i) / steps + 0.5);
    fill_box(px - off, py - off, px - off + (int)thick, py - off + (int)thick, c);
  }
}

void gfx_panel(double x, double y, double w, double h, int hasFill, u16 fill, u16 border)
{
  double X = floor(x), Y = floor(y), W = floor(w), H = floor(h);

  if (hasFill) {
    gfx_rect(X + 2, Y + 1, W - 4, H - 2, fill);
    gfx_rect(X + 1, Y + 2, W - 2, H - 4, fill);
    gfx_rect(X, Y + 3, W, H - 6, fill);
  }
  if (border) {
    gfx_rect(X + 3, Y, W - 6, 1, border);
    gfx_rect(X + 3, Y + H - 1, W - 6, 1, border);
    gfx_rect(X, Y + 3, 1, H - 6, border);
    gfx_rect(X + W - 1, Y + 3, 1, H - 6, border);
    gfx_rect(X + 2, Y + 1, 1, 1, border);
    gfx_rect(X + W - 3, Y + 1, 1, 1, border);
    gfx_rect(X + 2, Y + H - 2, 1, 1, border);
    gfx_rect(X + W - 3, Y + H - 2, 1, 1, border);
    gfx_rect(X + 1, Y + 2, 1, 1, border);
    gfx_rect(X + W - 2, Y + 2, 1, 1, border);
    gfx_rect(X + 1, Y + H - 3, 1, 1, border);
    gfx_rect(X + W - 2, Y + H - 3, 1, 1, border);
  }
}

static const char HEART[6][8] = {
  "0110110", "1111111", "1111111", "0111110", "0011100", "0001000"
};

void gfx_heart(double x, double y, int scale, u16 c)
{
  int r, col;

  for (r = 0; r < 6; r++) {
    for (col = 0; col < 7; col++) {
      if (HEART[r][col] == '1') {
        gfx_rect(x + col * scale, y + r * scale, scale, scale, c);
      }
    }
  }
}

/* ------------------------------------------------------------------ */
/* soft radial glows, precomputed from the canvas gradients           */
/* ------------------------------------------------------------------ */

static void build_glow(u8 *tab, int size, double a0, double a1)
{
  int x, y;
  double half = size / 2.0;

  for (y = 0; y < size; y++) {
    for (x = 0; x < size; x++) {
      double dx = (x + 0.5) - half;
      double dy = (y + 0.5) - half;
      double d = sqrt(dx * dx + dy * dy) / half;
      double a;

      if (d >= 1.0) {
        tab[y * size + x] = 0;
        continue;
      }
      if (d <= 0.55) {
        a = a0 + (a1 - a0) * (d / 0.55);
      } else {
        a = a1 * (1.0 - (d - 0.55) / 0.45);
      }
      if (a < 0) a = 0;
      tab[y * size + x] = (u8)(a * 255.0 + 0.5);
    }
  }
}

void gfx_glow(int kind, double x, double y, double w, double h)
{
  const u8 *tab;
  u16 color;
  int size, X0, Y0, DW, DH, px, py;
  u8 keep = galpha;

  if (kind == GLOW_LIME) {
    tab = glowLime;
    size = 64;
    color = RGB565(203, 232, 106);
  } else if (kind == GLOW_ROSE) {
    tab = glowRose;
    size = 76;
    color = RGB565(233, 178, 194);
  } else {
    tab = glowGold;
    size = 190;
    color = RGB565(240, 165, 74);
  }

  X0 = (int)floor(ox + (x - w / 2.0) * sx);
  Y0 = (int)floor(oy + (y - h / 2.0) * sy);
  DW = (int)(w * fabs(sx));
  DH = (int)(h * fabs(sy));
  if (DW <= 0 || DH <= 0) return;

  for (py = 0; py < DH; py++) {
    int ty = py * size / DH;
    if (ty >= size) ty = size - 1;
    for (px = 0; px < DW; px++) {
      int tx = px * size / DW;
      u8 a;

      if (tx >= size) tx = size - 1;
      a = tab[ty * size + tx];
      if (!a) continue;
      galpha = (u8)((a * keep) / 255);
      put(X0 + px, Y0 + py, color);
    }
  }
  galpha = keep;
}

/* ------------------------------------------------------------------ */
/* light shafts, gradients, scanlines, vignette                       */
/* ------------------------------------------------------------------ */

void gfx_shaft(double x, double top, double bot, double w, double lean, u16 color)
{
  int y, y0 = (int)floor(top), y1 = (int)ceil(bot);
  double X = ox + x * sx;

  for (y = y0; y <= y1; y++) {
    double t = (y - top) / (bot - top);
    int a, xa, xb;

    if (t < 0) t = 0;
    if (t > 1) t = 1;
    a = (int)((0.06 + (0.012 - 0.06) * t) * 255.0);
    xa = (int)floor(X + lean * t * 0.7);
    xb = (int)floor(X + w * sx + lean * t);
    galpha = (u8)a;
    fill_span(xa, y, xb, color);
  }
  galpha = 255;
}

void gfx_grad_v(double x, double y, double w, double h, u16 c0, u8 a0, u16 c1, u8 a1)
{
  int y0 = (int)floor(y), y1 = (int)ceil(y + h);
  int Y, X0 = (int)floor(x), X1 = (int)ceil(x + w);
  int rows = y1 - y0;

  if (rows <= 0) return;
  for (Y = 0; Y < rows; Y++) {
    int a = a0 + (int)(((int)a1 - (int)a0) * Y / rows);
    galpha = (u8)a;
    fill_span(X0, y0 + Y, X1, c0);
  }
  galpha = 255;
  (void)c1;
}

void gfx_scanlines(int y0, int y1, u8 a)
{
  int y;

  galpha = a;
  for (y = y0; y < y1; y++) {
    if (y % 3 == 0) fill_span(0, y, VW, COL_SCANLINE);
  }
  galpha = 255;
}

void gfx_vignette(int x0, int y0, int w, int h, u8 maxAlpha)
{
  int x, y;

  if (x0 < 0) x0 = 0;
  if (y0 < 0) y0 = 0;
  if (x0 + w > VW) w = VW - x0;
  if (y0 + h > VH) h = VH - y0;
  if (w <= 0 || h <= 0) return;

  for (y = y0; y < y0 + h; y++) {
    for (x = x0; x < x0 + w; x++) {
      int a = vigTab[y * VW + x];
      if (!a) continue;
      a = a * maxAlpha / 132;
      if (!a) continue;
      galpha = (u8)(a > 255 ? 255 : a);
      put(x, y, COL_VIGNETTE);
    }
  }
  galpha = 255;
}

/* ------------------------------------------------------------------ */
/* 5x7 bitmap font                                                     */
/* ------------------------------------------------------------------ */

typedef struct {
  char ch;
  u8 rows[7];
} Glyph;

static const Glyph FONT[] = {
  { ' ', { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
  { 'A', { 0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } },
  { 'B', { 0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E } },
  { 'C', { 0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E } },
  { 'D', { 0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E } },
  { 'E', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F } },
  { 'F', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10 } },
  { 'G', { 0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0E } },
  { 'H', { 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } },
  { 'I', { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x1F } },
  { 'J', { 0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C } },
  { 'K', { 0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11 } },
  { 'L', { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F } },
  { 'M', { 0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11 } },
  { 'N', { 0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11 } },
  { 'O', { 0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } },
  { 'P', { 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10 } },
  { 'Q', { 0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D } },
  { 'R', { 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 } },
  { 'S', { 0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E } },
  { 'T', { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 } },
  { 'U', { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } },
  { 'V', { 0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04 } },
  { 'W', { 0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11 } },
  { 'X', { 0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11 } },
  { 'Y', { 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04 } },
  { 'Z', { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F } },
  { '0', { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E } },
  { '1', { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E } },
  { '2', { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F } },
  { '3', { 0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E } },
  { '4', { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 } },
  { '5', { 0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E } },
  { '6', { 0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E } },
  { '7', { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 } },
  { '8', { 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E } },
  { '9', { 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C } },
  { '.', { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04 } },
  { ',', { 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x08 } },
  { ':', { 0x00, 0x04, 0x00, 0x00, 0x04, 0x00, 0x00 } },
  { '!', { 0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04 } },
  { '?', { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04 } },
  { '-', { 0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00 } },
  { '/', { 0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10 } },
  { '\'', { 0x04, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00 } },
  { '+', { 0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00 } },
  { '>', { 0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08 } },
  { '<', { 0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02 } },
  { '(', { 0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02 } },
  { ')', { 0x02, 0x04, 0x02, 0x02, 0x02, 0x04, 0x02 } }
};

#define FONT_COUNT ((int)(sizeof(FONT) / sizeof(FONT[0])))

static const Glyph *glyph_for(char c)
{
  int i;

  if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
  for (i = 0; i < FONT_COUNT; i++) {
    if (FONT[i].ch == c) return &FONT[i];
  }
  return &FONT[41]; /* '?' */
}

int gfx_text_width(const char *s, int scale, int spacing)
{
  int n = (int)strlen(s);

  if (n <= 0) return 0;
  if (scale < 1) scale = 1;
  if (spacing < 0) spacing = 0;
  return n * (5 + spacing) * scale - spacing * scale;
}

static void paint(const char *s, int x, int y, u16 color, int scale, int spacing)
{
  const char *p;

  for (p = s; *p; p++) {
    const Glyph *g = glyph_for(*p);
    int r, c;

    for (r = 0; r < 7; r++) {
      u8 row = g->rows[r];
      int run = -1;

      for (c = 0; c <= 5; c++) {
        int on = (c < 5) && ((row >> (4 - c)) & 1);
        if (on && run < 0) {
          run = c;
        } else if (!on && run >= 0) {
          gfx_rect(x + run * scale, y + r * scale, (c - run) * scale, scale, color);
          run = -1;
        }
      }
    }
    x += (5 + spacing) * scale;
  }
}

void gfx_text(const char *s, double x, double y, int scale, int spacing, int align, u16 color)
{
  int w = gfx_text_width(s, scale, spacing);
  double sx0 = x;

  if (align == ALIGN_CENTER) sx0 = x - w / 2.0;
  else if (align == ALIGN_RIGHT) sx0 = x - w;
  paint(s, (int)floor(sx0 + 0.5), (int)floor(y + 0.5), color, scale, spacing);
}

void gfx_text_shadow(const char *s, double x, double y, int scale, int spacing, int align,
                     u16 color, u16 shadow, int shx, int shy)
{
  int w = gfx_text_width(s, scale, spacing);
  double sx0 = x;
  int X, Y;

  if (align == ALIGN_CENTER) sx0 = x - w / 2.0;
  else if (align == ALIGN_RIGHT) sx0 = x - w;
  X = (int)floor(sx0 + 0.5);
  Y = (int)floor(y + 0.5);
  paint(s, X + shx, Y + shy, shadow, scale, spacing);
  paint(s, X, Y, color, scale, spacing);
}

void gfx_text_outline(const char *s, double x, double y, int scale, int spacing, int align,
                      u16 color, u16 shadow, int shx, int shy, u16 outline)
{
  static const int ring[8][2] = {
    { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 },
    { -1, -1 }, { 1, -1 }, { -1, 1 }, { 1, 1 }
  };
  int w = gfx_text_width(s, scale, spacing);
  double sx0 = x;
  int X, Y, i;

  if (align == ALIGN_CENTER) sx0 = x - w / 2.0;
  else if (align == ALIGN_RIGHT) sx0 = x - w;
  X = (int)floor(sx0 + 0.5);
  Y = (int)floor(y + 0.5);
  if (shadow) paint(s, X + shx, Y + shy, shadow, scale, spacing);
  for (i = 0; i < 8; i++) paint(s, X + ring[i][0], Y + ring[i][1], outline, scale, spacing);
  paint(s, X, Y, color, scale, spacing);
}

/* ------------------------------------------------------------------ */
/* init                                                               */
/* ------------------------------------------------------------------ */

void gfx_init(void)
{
  int x, y;
  double r0 = VH * 0.38, r1 = VH * 0.98;

  gfx_reset();

  for (y = 0; y < VH; y++) {
    for (x = 0; x < VW; x++) {
      double dx = x - VW / 2.0;
      double dy = y - VH / 2.0;
      double d = sqrt(dx * dx + dy * dy);
      double t = (d - r0) / (r1 - r0);

      if (t <= 0) {
        vigTab[y * VW + x] = 0;
      } else {
        if (t > 1) t = 1;
        vigTab[y * VW + x] = (u8)(t * 132.0 + 0.5);
      }
    }
  }

  build_glow(glowLime, 64, 0.34, 0.10);
  build_glow(glowRose, 76, 0.30, 0.09);
  build_glow(glowGold, 190, 0.42, 0.14);
}
