/* Turtle Tactics - Wii platform layer: video out, controllers, main loop.
   The game itself lives in game.c and gfx.c and knows nothing about the Wii.
   The canvas is shown through GX: the VI reads the external framebuffer as
   YUY2, so raw RGB565 writes do not work. We upload the canvas as an RGB565
   texture and draw one quad from it. Two framebuffers stop tearing. */
#include <gccore.h>
#include <ogc/gu.h>
#include <wiiuse/wpad.h>

#include "tt.h"

/* GX wants a texture height that is a multiple of 4, so the 270 row canvas
   is padded with two spare rows. */
#define TEXH (VH + 2)

static void *xfb[2] = { NULL, NULL };
static int fb_cur = 0;
static GXRModeObj *rmode = NULL;

/* Canvas quad in EFB pixels. Fixed, so we work it out once. */
static f32 quad_x1, quad_y0, quad_y1;

static u8 gp_fifo[256 * 1024] __attribute__((aligned(32)));
static u16 tex_data[VW * TEXH] __attribute__((aligned(32)));
static GXTexObj tex_obj;

/* Copy the canvas into the 4x4 tile layout GX uses for RGB565. */
static void pack_texture(void)
{
  u16 *dst = tex_data;
  int ty, tx, py, px;

  for (ty = 0; ty < TEXH; ty += 4) {
    for (tx = 0; tx < VW; tx += 4) {
      for (py = 0; py < 4; py++) {
        int y = ty + py;
        const u16 *src;

        if (y >= VH) y = VH - 1;
        src = FB + y * VW + tx;
        for (px = 0; px < 4; px++) *dst++ = src[px];
      }
    }
  }
}

static void gx_setup(void)
{
  Mtx44 proj;
  Mtx model;
  GXColor black = { 0, 0, 0, 255 };
  u16 copy_h;
  int dh, oy;

  GX_Init(gp_fifo, sizeof(gp_fifo));

  GX_SetViewport(0, 0, rmode->fbWidth, rmode->efbHeight, 0.0f, 1.0f);
  GX_SetScissor(0, 0, rmode->fbWidth, rmode->efbHeight);
  GX_SetDispCopySrc(0, 0, rmode->fbWidth, rmode->efbHeight);
  copy_h = GX_SetDispCopyYScale(GX_GetYScaleFactor(rmode->efbHeight, rmode->xfbHeight));
  GX_SetDispCopyDst(rmode->fbWidth, copy_h);
  GX_SetCopyFilter(rmode->aa, (u8 *)rmode->sample_pattern, GX_TRUE, rmode->vfilter);
  GX_SetFieldMode(rmode->field_rendering,
                  (rmode->viHeight == 2 * rmode->xfbHeight) ? GX_ENABLE : GX_DISABLE);
  GX_SetCopyClear(black, 0x00ffffff);

  /* One texture, no lighting, no blend, no z test. */
  GX_SetCullMode(GX_CULL_NONE);
  GX_SetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
  GX_SetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
  GX_SetColorUpdate(GX_TRUE);
  GX_SetAlphaUpdate(GX_FALSE);
  GX_SetNumChans(0);
  GX_SetNumTexGens(1);
  GX_SetNumTevStages(1);
  GX_SetNumIndStages(0);
  GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXCOORDNULL, GX_COLORNULL);
  GX_SetTevOp(GX_TEVSTAGE0, GX_REPLACE);
  GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);

  GX_SetVtxDesc(GX_VA_POS, GX_DIRECT);
  GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT);
  GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
  GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);

  /* Pixel coordinates to clip space: x to the right, y down. */
  memset(&proj, 0, sizeof(proj));
  proj[0][0] = 2.0f / (f32)rmode->fbWidth;
  proj[0][3] = -1.0f;
  proj[1][1] = -2.0f / (f32)rmode->efbHeight;
  proj[1][3] = 1.0f;
  proj[2][2] = 1.0f;
  proj[3][3] = 1.0f;
  GX_LoadProjectionMtx(proj, GX_ORTHOGRAPHIC);

  guMtxIdentity(model);
  GX_LoadPosMtxImm(model, GX_PNMTX0);
  GX_SetCurrentMtx(GX_PNMTX0);

  GX_InitTexObj(&tex_obj, tex_data, VW, TEXH, GX_TF_RGB565,
                GX_CLAMP, GX_CLAMP, GX_FALSE);

  /* Keep 16:9: a full width band, centred, in EFB pixels. */
  dh = rmode->fbWidth * 9 / 16;
  oy = (rmode->efbHeight - dh) / 2;
  if (oy < 0) {
    oy = 0;
    dh = rmode->efbHeight;
  }
  quad_x1 = (f32)rmode->fbWidth;
  quad_y0 = (f32)oy;
  quad_y1 = (f32)(oy + dh);
}

/* Draw the canvas as one quad. */
static void draw_canvas(void)
{
  GX_InvalidateTexAll();
  GX_LoadTexObj(&tex_obj, GX_TEXMAP0);

  GX_Begin(GX_QUADS, GX_VTXFMT0, 4);
  GX_Position3f32(0.0f, quad_y0, 0.0f);
  GX_TexCoord2f32(0.0f, 0.0f);
  GX_Position3f32(quad_x1, quad_y0, 0.0f);
  GX_TexCoord2f32(1.0f, 0.0f);
  GX_Position3f32(quad_x1, quad_y1, 0.0f);
  GX_TexCoord2f32(1.0f, 1.0f);
  GX_Position3f32(0.0f, quad_y1, 0.0f);
  GX_TexCoord2f32(0.0f, 1.0f);
  GX_End();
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
  double ix, iy;

  VIDEO_Init();
  WPAD_Init();
  PAD_Init();
  audio_init();

  rmode = VIDEO_GetPreferredMode(NULL);
  xfb[0] = MEM_K0_TO_K1(SYS_AllocateFramebuffer(rmode));
  xfb[1] = MEM_K0_TO_K1(SYS_AllocateFramebuffer(rmode));

  VIDEO_Configure(rmode);
  VIDEO_SetNextFramebuffer(xfb[0]);
  VIDEO_SetBlack(FALSE);
  VIDEO_Flush();
  VIDEO_WaitVSync();
  if (rmode->viTVMode & VI_NON_INTERLACE) VIDEO_WaitVSync();

  gx_setup();
  game_init();

  while (1) {
    ix = 0;
    iy = 0;
    if (read_input(&ix, &iy)) game_enter();
    game_update(1.0 / 60.0, ix, iy);
    game_render();

    pack_texture();
    DCFlushRange(tex_data, sizeof(tex_data));
    draw_canvas();

    /* Copy into the buffer that is not on screen, then show it at the next
       vertical sync. One GX_DrawDone waits for both the draw and the copy. */
    GX_CopyDisp(xfb[fb_cur], GX_TRUE);
    GX_DrawDone();

    VIDEO_SetNextFramebuffer(xfb[fb_cur]);
    VIDEO_Flush();
    VIDEO_WaitVSync();
    fb_cur ^= 1;
  }

  return 0;
}
