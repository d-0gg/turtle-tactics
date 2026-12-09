/* Turtle Tactics - Wii platform layer: video out, controllers, main loop.
   The game itself lives in game.c and gfx.c and knows nothing about the Wii. */
#include <gccore.h>
#include <wiiuse/wpad.h>

#include "tt.h"

static void *xfb = NULL;
static GXRModeObj *rmode = NULL;
static int fbw = 640;
static int fbh = 480;
static u16 xmap[720];

/* Copy the 480x270 canvas into the video buffer, keeping 16:9. */
static void present(void)
{
  u16 *fb = (u16 *)xfb;
  int dh = fbw * 9 / 16;
  int oy = (fbh - dh) / 2;
  int x, y;

  if (oy < 0) {
    oy = 0;
    dh = fbh;
  }
  for (y = 0; y < dh; y++) {
    const u16 *src = FB + (y * VH / dh) * VW;
    u16 *dst = fb + (oy + y) * fbw;

    for (x = 0; x < fbw; x++) dst[x] = src[xmap[x]];
  }
}

static int abs_i(int v)
{
  return v < 0 ? -v : v;
}

/* Read all pads. Returns 1 when the player asks to start or retry. */
static int read_input(double *ix, double *iy)
{
  u32 held, down;
  int start = 0;
  WPADData *w;

  WPAD_ScanPads();
  held = WPAD_ButtonsHeld(0);
  down = WPAD_ButtonsDown(0);

  if (held & WPAD_BUTTON_LEFT) *ix -= 1;
  if (held & WPAD_BUTTON_RIGHT) *ix += 1;
  if (held & WPAD_BUTTON_UP) *iy -= 1;
  if (held & WPAD_BUTTON_DOWN) *iy += 1;
  /* The nunchuk and classic buttons also show up in the pad button mask. */
  if (down & (WPAD_BUTTON_A | WPAD_BUTTON_2 | WPAD_BUTTON_PLUS |
              WPAD_NUNCHUK_BUTTON_C | WPAD_CLASSIC_BUTTON_A | WPAD_CLASSIC_BUTTON_PLUS)) {
    start = 1;
  }

  w = WPAD_Data(0);
  if (w->exp.type == WPAD_EXP_NUNCHUK) {
    int nx = (int)w->exp.nunchuk.js.pos.x - 128;
    int ny = (int)w->exp.nunchuk.js.pos.y - 128;

    if (abs_i(nx) > 38) *ix += nx / 90.0;
    if (abs_i(ny) > 38) *iy -= ny / 90.0;
  } else if (w->exp.type == WPAD_EXP_CLASSIC) {
    int cx = (int)w->exp.classic.ljs.pos.x - 32;
    int cy = (int)w->exp.classic.ljs.pos.y - 32;

    if (abs_i(cx) > 8) *ix += cx / 22.0;
    if (abs_i(cy) > 8) *iy -= cy / 22.0;
  }

  if (down & WPAD_BUTTON_HOME) exit(0);

  PAD_ScanPads();
  held = PAD_ButtonsHeld(0);
  if (held & PAD_BUTTON_LEFT) *ix -= 1;
  if (held & PAD_BUTTON_RIGHT) *ix += 1;
  if (held & PAD_BUTTON_UP) *iy -= 1;
  if (held & PAD_BUTTON_DOWN) *iy += 1;
  if (PAD_ButtonsDown(0) & (PAD_BUTTON_A | PAD_BUTTON_START)) start = 1;

  if (abs_i(PAD_StickX(0)) > 20) *ix += PAD_StickX(0) / 70.0;
  if (abs_i(PAD_StickY(0)) > 20) *iy -= PAD_StickY(0) / 70.0;

  if (*ix < -1) *ix = -1;
  if (*ix > 1) *ix = 1;
  if (*iy < -1) *iy = -1;
  if (*iy > 1) *iy = 1;
  if (*ix != 0 && *iy != 0) {
    *ix *= 0.70710678;
    *iy *= 0.70710678;
  }

  return start;
}

int main(void)
{
  int i;
  double ix, iy;

  VIDEO_Init();
  WPAD_Init();
  PAD_Init();
  audio_init();

  rmode = VIDEO_GetPreferredMode(NULL);
  xfb = MEM_K0_TO_K1(SYS_AllocateFramebuffer(rmode));
  fbw = rmode->fbWidth;
  fbh = rmode->xfbHeight;

  VIDEO_Configure(rmode);
  VIDEO_ClearFrameBuffer(rmode, xfb, COLOR_BLACK);
  VIDEO_SetNextFramebuffer(xfb);
  VIDEO_SetBlack(FALSE);
  VIDEO_Flush();
  VIDEO_WaitVSync();
  if (rmode->viTVMode & VI_NON_INTERLACE) VIDEO_WaitVSync();

  for (i = 0; i < (int)(sizeof(xmap) / sizeof(xmap[0])); i++) {
    int v = i * VW / fbw;

    xmap[i] = (u16)(v < VW ? v : VW - 1);
  }

  game_init();

  while (1) {
    ix = 0;
    iy = 0;
    if (read_input(&ix, &iy)) game_enter();
    game_update(1.0 / 60.0, ix, iy);
    game_render();
    present();

    DCFlushRange(xfb, fbw * fbh * 2);
    VIDEO_Flush();
    VIDEO_WaitVSync();
  }

  return 0;
}
