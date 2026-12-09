/* Turtle Tactics - Wii port of the game rules and drawing code.
   This file is a direct port of js/level.js, js/pixels.js and js/game.js. */
#include "tt.h"

/* ------------------------------------------------------------------ */
/* state                                                               */
/* ------------------------------------------------------------------ */

enum { ST_TITLE = 0, ST_PLAY = 1, ST_OVER = 2, ST_DONE = 3 };

#define MAX_KELP 48
#define MAX_JELLY 12
#define MAX_FAR 200
#define MAX_MID 160
#define MAX_NEAR 100
#define MAX_FLOOR 90
#define MAX_BUBBLE 80
#define MAX_PART 260
#define MAX_POPUP 16
#define MAX_MOTE 42
#define MAX_TBUB 32

typedef struct {
  double x, y, vx, vy;
  int facing;
  double chew, invuln, trail;
} Player;

typedef struct {
  double x, y, r, vx, vy, wob, age, life;
} Bubble;

typedef struct {
  double x, y, vx, vy, life, max;
  int size, ring;
  u16 color;
} Particle;

typedef struct {
  double x, y, life, max;
  char label[8];
} Popup;

typedef struct {
  double x, y, s, v, a, phase;
} Mote;

typedef struct {
  double x, y, r, v, phase;
} TBub;

static Kelp levelKelp[MAX_KELP];
static Jelly levelJelly[MAX_JELLY];
static Stalk farK[MAX_FAR];
static Stalk midK[MAX_MID];
static Stalk nearK[MAX_NEAR];
static Blob floorB[MAX_FLOOR];
static Shaft shafts[12];
static Blob ledges[3];
static Vent vents[7];
static int nkelp0, njelly0, nfar, nmid, nnear, nfloor, nshaft, nledge, nvent;

static double exitX = 2400.0, exitY = 300.0, exitTrigger = 2384.0;

static Kelp kelp[MAX_KELP];
static int nkelp;
static Jelly jelly[MAX_JELLY];
static int njelly;

static Bubble bubbles[MAX_BUBBLE];
static int nbubbles;
static Particle parts[MAX_PART];
static int nparts;
static Popup popups[MAX_POPUP];
static int npopups;
static Mote motes[MAX_MOTE];
static TBub tbubs[MAX_TBUB];
static int ntbubs;

static struct {
  int state;
  double time, runTime;
  int score, hearts, maxHearts, eaten, totalKelp;
  Player p;
  double camx, camy;
  int combo;
  double comboTimer, flash, shake;
} G;

static double clampd(double v, double lo, double hi)
{
  return v < lo ? lo : (v > hi ? hi : v);
}

static double frand(double a, double b)
{
  return a + ((double)rand() / (double)RAND_MAX) * (b - a);
}

/* ------------------------------------------------------------------ */
/* level                                                               */
/* ------------------------------------------------------------------ */

static const int MAIN_KELP[27][2] = {
  { 148, 252 }, { 214, 206 }, { 286, 268 }, { 356, 232 }, { 432, 200 }, { 512, 258 },
  { 596, 222 }, { 668, 270 }, { 748, 212 }, { 826, 256 }, { 906, 226 }, { 986, 272 },
  { 1064, 214 }, { 1146, 264 }, { 1230, 230 }, { 1312, 272 }, { 1396, 206 }, { 1478, 258 },
  { 1562, 232 }, { 1648, 272 }, { 1732, 210 }, { 1820, 262 }, { 1904, 228 }, { 1992, 268 },
  { 2082, 212 }, { 2170, 258 }, { 2252, 230 }
};

static const int POCKET[3][3][2] = {
  { { 466, 136 }, { 506, 100 }, { 546, 136 } },
  { { 1090, 350 }, { 1130, 382 }, { 1170, 350 } },
  { { 1560, 128 }, { 1600, 92 }, { 1640, 128 } }
};

static const double JELLY_DATA[10][7] = {
  { 812, 236, 30, 4.2, 10, 0.4, 1.0 },
  { 918, 158, 22, 5.1, 12, 1.7, 0.9 },
  { 1016, 300, 18, 4.6, 9, 3.1, 1.0 },
  { 1150, 196, 34, 5.6, 14, 0.9, 1.1 },
  { 1288, 286, 24, 4.0, 10, 2.4, 0.95 },
  { 1420, 186, 30, 5.3, 12, 4.2, 1.0 },
  { 1548, 300, 22, 4.4, 11, 1.2, 0.9 },
  { 1704, 214, 34, 5.9, 13, 3.6, 1.05 },
  { 1860, 288, 26, 4.8, 10, 0.2, 1.0 },
  { 2004, 196, 30, 5.5, 12, 2.9, 1.0 }
};

static unsigned int rngState;

static void rng_seed(unsigned int s)
{
  rngState = s;
}

static double rng_next(void)
{
  rngState = rngState * 1664525u + 1013904223u;
  return (double)rngState / 4294967296.0;
}

static void build_level(void)
{
  int i, pi, ki;
  double x;

  rng_seed(0x7a17c3u);

  nkelp0 = 0;
  for (i = 0; i < 27; i++) {
    levelKelp[nkelp0].x = MAIN_KELP[i][0];
    levelKelp[nkelp0].y = MAIN_KELP[i][1];
    levelKelp[nkelp0].phase = i * 1.37 + 0.4;
    levelKelp[nkelp0].size = 1.0 + (i % 4) * 0.07;
    nkelp0++;
  }
  for (pi = 0; pi < 3; pi++) {
    for (ki = 0; ki < 3; ki++) {
      levelKelp[nkelp0].x = POCKET[pi][ki][0];
      levelKelp[nkelp0].y = POCKET[pi][ki][1];
      levelKelp[nkelp0].phase = pi * 2.1 + ki * 1.6;
      levelKelp[nkelp0].size = 0.98 + ki * 0.06;
      nkelp0++;
    }
  }

  njelly0 = 10;
  for (i = 0; i < 10; i++) {
    levelJelly[i].base_x = JELLY_DATA[i][0];
    levelJelly[i].base_y = JELLY_DATA[i][1];
    levelJelly[i].bob = JELLY_DATA[i][2];
    levelJelly[i].period = JELLY_DATA[i][3];
    levelJelly[i].drift = JELLY_DATA[i][4];
    levelJelly[i].phase = JELLY_DATA[i][5];
    levelJelly[i].size = JELLY_DATA[i][6];
    levelJelly[i].x = levelJelly[i].base_x;
    levelJelly[i].y = levelJelly[i].base_y;
  }

  nfar = 0;
  for (x = 0; x < WORLD_W * 0.35 + 540 && nfar < MAX_FAR; x += 26 + rng_next() * 22) {
    farK[nfar].x = x;
    farK[nfar].y = 300 + rng_next() * 190;
    farK[nfar].h = 110 + rng_next() * 170;
    farK[nfar].phase = rng_next() * 9;
    nfar++;
  }

  nmid = 0;
  for (x = 0; x < WORLD_W * 0.62 + 540 && nmid < MAX_MID; x += 30 + rng_next() * 26) {
    midK[nmid].x = x;
    midK[nmid].y = 320 + rng_next() * 170;
    midK[nmid].h = 80 + rng_next() * 140;
    midK[nmid].phase = rng_next() * 9;
    nmid++;
  }

  nnear = 0;
  for (i = 0; i < 72 && nnear < MAX_NEAR; i++) {
    int skip = 0;
    double nx = 20 + rng_next() * (WORLD_W - 60);
    int k;

    for (k = 0; k < nkelp0; k++) {
      if (fabs(levelKelp[k].x - nx) < 28) {
        skip = 1;
        break;
      }
    }
    if (!skip) {
      nearK[nnear].x = nx;
      nearK[nnear].y = 392 + rng_next() * 36;
      nearK[nnear].h = 70 + rng_next() * 120;
      nearK[nnear].phase = rng_next() * 9;
      nearK[nnear].tone = rng_next();
      nnear++;
    } else {
      rng_next();
    }
  }

  nfloor = 0;
  for (x = -30; x < WORLD_W + 60 && nfloor < MAX_FLOOR; x += 44 + rng_next() * 46) {
    floorB[nfloor].x = x;
    floorB[nfloor].y = 404 + rng_next() * 22;
    floorB[nfloor].rx = 24 + rng_next() * 34;
    floorB[nfloor].ry = 10 + rng_next() * 13;
    nfloor++;
  }

  nshaft = 12;
  for (i = 0; i < 12; i++) {
    shafts[i].x = 30 + i * 190 + rng_next() * 50;
    shafts[i].w = 26 + rng_next() * 30;
    shafts[i].lean = 26 + rng_next() * 26;
  }

  nledge = 3;
  ledges[0].x = 506;  ledges[0].y = 54;  ledges[0].rx = 88; ledges[0].ry = 26;
  ledges[1].x = 1130; ledges[1].y = 424; ledges[1].rx = 92; ledges[1].ry = 26;
  ledges[2].x = 1600; ledges[2].y = 46;  ledges[2].rx = 88; ledges[2].ry = 26;

  nvent = 7;
  vents[0].x = 506;  vents[0].y = 150; vents[0].rate = 2.4;
  vents[1].x = 1130; vents[1].y = 400; vents[1].rate = 2.0;
  vents[2].x = 1600; vents[2].y = 150; vents[2].rate = 2.4;
  vents[3].x = 300;  vents[3].y = 402; vents[3].rate = 0.8;
  vents[4].x = 760;  vents[4].y = 404; vents[4].rate = 0.7;
  vents[5].x = 1350; vents[5].y = 402; vents[5].rate = 0.7;
  vents[6].x = 1980; vents[6].y = 404; vents[6].rate = 0.8;
}

/* ------------------------------------------------------------------ */
/* spawning helpers                                                    */
/* ------------------------------------------------------------------ */

static void spawn_bubble(double x, double y, double r)
{
  Bubble *b;

  if (nbubbles >= MAX_BUBBLE) return;
  b = &bubbles[nbubbles++];
  b->x = x;
  b->y = y;
  b->vx = 0;
  b->vy = -frand(14, 32);
  b->wob = frand(0, 6.28);
  b->age = 0;
  b->life = frand(2.4, 4.6);
  if (r <= 0) r = frand(1, 2.6);
  b->r = r;
}

static void add_popup(double x, double y, const char *label)
{
  Popup *p;

  if (npopups >= MAX_POPUP) return;
  p = &popups[npopups++];
  p->x = x;
  p->y = y;
  p->life = 0.9;
  p->max = 0.9;
  strncpy(p->label, label, sizeof(p->label) - 1);
  p->label[sizeof(p->label) - 1] = 0;
}

static void add_particle(double x, double y, double vx, double vy, double life,
                         int size, u16 color, int ring)
{
  Particle *p;

  if (nparts >= MAX_PART) return;
  p = &parts[nparts++];
  p->x = x;
  p->y = y;
  p->vx = vx;
  p->vy = vy;
  p->life = life;
  p->max = life;
  p->size = size;
  p->color = color;
  p->ring = ring;
}

/* ------------------------------------------------------------------ */
/* run control                                                         */
/* ------------------------------------------------------------------ */

static void begin_run(void)
{
  int i;

  G.score = 0;
  G.hearts = G.maxHearts;
  G.eaten = 0;
  G.combo = 0;
  G.comboTimer = 0;
  G.flash = 0;
  G.shake = 0;
  G.runTime = 0;
  nparts = 0;
  nbubbles = 0;
  npopups = 0;

  nkelp = nkelp0;
  for (i = 0; i < nkelp0; i++) {
    kelp[i] = levelKelp[i];
    kelp[i].alive = 1;
  }
  njelly = njelly0;
  for (i = 0; i < njelly0; i++) {
    jelly[i] = levelJelly[i];
    jelly[i].x = jelly[i].base_x;
    jelly[i].y = jelly[i].base_y;
  }

  G.p.x = 72;
  G.p.y = 252;
  G.p.vx = 0;
  G.p.vy = 0;
  G.p.facing = 1;
  G.p.chew = 0;
  G.p.invuln = 0;
  G.p.trail = 0;
  G.camx = 0;
  G.camy = clampd(252 - VH * 0.56, 0, WORLD_H - VH);
  G.state = ST_PLAY;
}

void game_init(void)
{
  int i;

  memset(&G, 0, sizeof(G));
  G.state = ST_TITLE;
  G.maxHearts = 3;
  G.time = 0;

  gfx_init();
  build_level();

  nkelp = nkelp0;
  for (i = 0; i < nkelp0; i++) {
    kelp[i] = levelKelp[i];
    kelp[i].alive = 1;
  }
  njelly = njelly0;
  for (i = 0; i < njelly0; i++) jelly[i] = levelJelly[i];
  G.totalKelp = nkelp0;

  for (i = 0; i < MAX_MOTE; i++) {
    motes[i].x = frand(0, VW);
    motes[i].y = frand(0, VH);
    motes[i].s = 1 + frand(0, 1.4);
    motes[i].v = 3 + frand(0, 9);
    motes[i].a = 0.08 + frand(0, 0.2);
    motes[i].phase = frand(0, 6.28);
  }
  ntbubs = 0;
  nbubbles = 0;
  nparts = 0;
  npopups = 0;

  begin_run();
  G.state = ST_TITLE;
}

void game_enter(void)
{
  if (G.state == ST_TITLE || G.state == ST_OVER || G.state == ST_DONE) {
    audio_start();
    begin_run();
  }
}

/* ------------------------------------------------------------------ */
/* update                                                              */
/* ------------------------------------------------------------------ */

static void update_player(double dt, double ix, double iy)
{
  Player *p = &G.p;
  const double accel = 560.0;

  p->vx += ix * accel * dt;
  p->vy += iy * accel * 0.76 * dt;
  p->vx -= p->vx * (ix != 0 ? 4.6 : 5.4) * dt;
  p->vy -= p->vy * (iy != 0 ? 5.0 : 5.8) * dt;

  p->vx = clampd(p->vx, -126, 126);
  p->vy = clampd(p->vy, -102, 102);

  p->x += p->vx * dt;
  p->y += p->vy * dt;

  if (fabs(p->vx) > 6) p->facing = p->vx > 0 ? 1 : -1;

  if (p->x < 18) { p->x = 18; p->vx *= 0.25; }
  if (p->x > WORLD_W - 28) { p->x = WORLD_W - 28; p->vx *= 0.25; }
  if (p->y < 28) { p->y = 28; p->vy *= 0.25; }
  if (p->y > 392) { p->y = 392; p->vy *= 0.25; }

  if (p->invuln > 0) p->invuln = fmax(0, p->invuln - dt);
  if (p->chew > 0) p->chew = fmax(0, p->chew - dt);
}

static void update_jellies(void)
{
  int i;

  for (i = 0; i < njelly; i++) {
    Jelly *j = &jelly[i];
    j->x = j->base_x + sin(G.time * 0.42 + j->phase) * j->drift;
    j->y = j->base_y + sin((G.time * 3.14159265358979 * 2.0) / j->period + j->phase) * j->bob;
  }
}

static void eat_kelp(Kelp *k)
{
  Player *p = &G.p;
  int i;

  k->alive = 0;
  G.score += 10;
  G.eaten += 1;
  G.combo = G.combo + 1;
  if (G.combo > 8) G.combo = 8;
  G.comboTimer = 2.4;
  p->chew = 0.38;
  audio_bite(G.combo - 1);
  add_popup(k->x, k->y - 26, "+10");

  for (i = 0; i < 10; i++) {
    add_particle(k->x, k->y - 12, frand(-80, 80), frand(-70, 40), frand(0.35, 0.7),
                 i % 3 == 0 ? 3 : 2, i % 3 == 0 ? COL_LIME_PALE : COL_LIME, 0);
  }
  for (i = 0; i < 5; i++) {
    spawn_bubble(k->x + frand(-12, 12), k->y - frand(4, 20), frand(1, 2.4));
  }
  add_particle(k->x, k->y - 12, 0, 0, 0.34, 2, COL_LIME_PALE, 1);
}

static void check_pickups(void)
{
  Player *p = &G.p;
  double mx = p->x + p->facing * 13;
  double my = p->y + 1;
  int i;

  for (i = 0; i < nkelp; i++) {
    double dx, dy;

    if (!kelp[i].alive) continue;
    dx = mx - kelp[i].x;
    dy = my - (kelp[i].y - 12);
    if (dx * dx + dy * dy < 400.0) eat_kelp(&kelp[i]);
  }
}

static void damage(Jelly *j)
{
  Player *p = &G.p;
  double dx, dy, len;
  int i;

  G.hearts -= 1;
  G.flash = 1;
  G.shake = 1;
  p->invuln = 1.7;
  G.combo = 0;
  G.comboTimer = 0;
  audio_hit();

  dx = p->x - j->x;
  dy = p->y - j->y;
  len = sqrt(dx * dx + dy * dy);
  if (len < 0.001) len = 1;
  p->vx = (dx / len) * 190;
  p->vy = (dy / len) * 170;

  for (i = 0; i < 14; i++) {
    add_particle(p->x, p->y, frand(-90, 90), frand(-90, 90), frand(0.3, 0.7),
                 2, (i % 2) ? COL_HEART : COL_ROSE_PALE, 0);
  }

  if (G.hearts <= 0) {
    G.hearts = 0;
    G.state = ST_OVER;
  }
}

static void check_hazards(void)
{
  Player *p = &G.p;
  int i;

  if (p->invuln > 0) return;
  for (i = 0; i < njelly; i++) {
    double dx = p->x - jelly[i].x;
    double dy = p->y - jelly[i].y;
    double rr = 15 + 5 * jelly[i].size;

    if (dx * dx + dy * dy < rr * rr) {
      damage(&jelly[i]);
      return;
    }
  }
}

static void complete_run(void)
{
  int i;

  if (G.state != ST_PLAY) return;
  G.state = ST_DONE;
  audio_finish();
  for (i = 0; i < 34; i++) {
    u16 c = (i % 3 == 0) ? COL_GOLD : ((i % 3 == 1) ? COL_CREAM : COL_FOAM);
    add_particle(exitX + frand(-46, 46), exitY + frand(-70, 60),
                 frand(-50, 50), frand(-90, -10), frand(0.7, 1.7),
                 i % 4 == 0 ? 3 : 2, c, 0);
  }
}

static void update_ambient(double dt)
{
  Player *p = &G.p;
  int i;

  for (i = 0; i < nvent; i++) {
    if (rand() / (double)RAND_MAX < vents[i].rate * dt) {
      spawn_bubble(vents[i].x + frand(-9, 9), vents[i].y, frand(1, 2.2));
    }
  }

  p->trail -= dt;
  if (p->trail <= 0) {
    double speed = sqrt(p->vx * p->vx + p->vy * p->vy);
    p->trail = 0.15;
    if (speed > 24) spawn_bubble(p->x - p->facing * 9, p->y + 2, frand(1, 2.1));
  }
}

static void update_bubbles(double dt)
{
  int i;

  for (i = nbubbles - 1; i >= 0; i--) {
    Bubble *b = &bubbles[i];

    b->age += dt;
    b->y += b->vy * dt;
    b->x += sin(b->age * 2.2 + b->wob) * 9 * dt;
    if (b->age > b->life || b->y < -20) {
      bubbles[i] = bubbles[--nbubbles];
    }
  }
}

static void update_particles(double dt)
{
  int i;

  for (i = nparts - 1; i >= 0; i--) {
    Particle *p = &parts[i];

    p->life -= dt;
    if (p->life <= 0) {
      parts[i] = parts[--nparts];
      continue;
    }
    if (!p->ring) {
      p->x += p->vx * dt;
      p->y += p->vy * dt;
      p->vx -= p->vx * 2.2 * dt;
      p->vy -= p->vy * 2.2 * dt;
      p->vy -= 12 * dt;
    }
  }
}

static void update_popups(double dt)
{
  int i;

  for (i = npopups - 1; i >= 0; i--) {
    popups[i].life -= dt;
    popups[i].y -= 34 * dt;
    if (popups[i].life <= 0) popups[i] = popups[--npopups];
  }
}

static void update_camera(double dt)
{
  Player *p = &G.p;
  double tx = clampd(p->x - VW * 0.38, 0, WORLD_W - VW);
  double ty = clampd(p->y - VH * 0.56, 0, WORLD_H - VH);

  G.camx += (tx - G.camx) * fmin(1.0, 5.5 * dt);
  G.camy += (ty - G.camy) * fmin(1.0, 3.4 * dt);
}

static void update_title_bubbles(double dt)
{
  int i;

  if (G.state == ST_TITLE && rand() / (double)RAND_MAX < dt * 5) {
    if (ntbubs < MAX_TBUB) {
      TBub *b = &tbubs[ntbubs++];
      b->x = frand(24, VW - 24);
      b->y = VH + 8;
      b->r = frand(1, 2.4);
      b->v = frand(9, 22);
      b->phase = frand(0, 6.28);
    }
  }

  for (i = ntbubs - 1; i >= 0; i--) {
    tbubs[i].y -= tbubs[i].v * dt;
    tbubs[i].x += sin(G.time * 1.5 + tbubs[i].phase) * 5 * dt;
    if (tbubs[i].y < 6) tbubs[i] = tbubs[--ntbubs];
  }
}

void game_update(double dt, double ix, double iy)
{
  G.time += dt;
  G.flash = fmax(0, G.flash - dt * 2.6);
  G.shake = fmax(0, G.shake - dt * 2.4);
  update_title_bubbles(dt);

  if (G.state == ST_PLAY) {
    G.runTime += dt;
    update_player(dt, ix, iy);
    update_jellies();
    check_pickups();
    check_hazards();
    if (G.p.x > exitTrigger) complete_run();
    update_ambient(dt);
    update_bubbles(dt);
    update_particles(dt);
    update_popups(dt);
    update_camera(dt);
    if (G.comboTimer > 0) {
      G.comboTimer -= dt;
      if (G.comboTimer <= 0) G.combo = 0;
    }
  } else {
    update_bubbles(dt * 0.5);
    update_particles(dt * 0.5);
    update_popups(dt * 0.6);
    update_camera(dt * 0.6);
  }
}

/* ------------------------------------------------------------------ */
/* drawing: world                                                      */
/* ------------------------------------------------------------------ */

static void draw_kelp_stalk(double sx, double base_y, double height, double phase,
                            u16 stalk_color, u16 leaf_color, double thick)
{
  int segs = (int)(height / 20.0);
  double cx = sx, cy = base_y;
  int i;

  if (segs < 4) segs = 4;
  for (i = 0; i < segs; i++) {
    double t = (double)i / segs;
    double sway = sin(G.time * 0.85 + phase + t * 2.4) * (3 + 10 * t);
    double nx = sx + sway;
    double ny = base_y - (height * (i + 1)) / segs;

    gfx_line(cx, cy, nx, ny, stalk_color, thick);
    if (i % 2 == 0 && i > 0) {
      int dir = (i % 4 == 0) ? 1 : -1;
      gfx_ellipse(nx + dir * 5, ny + 1, 5, 2, leaf_color);
    }
    cx = nx;
    cy = ny;
  }
}

static void draw_shafts(void)
{
  double off_x = G.camx * 0.22;
  int i;

  for (i = 0; i < nshaft; i++) {
    double x = shafts[i].x - off_x;

    if (x < -140 || x > VW + 140) continue;
    gfx_shaft(x, -16, VH + 12, shafts[i].w, shafts[i].lean, COL_SHAFT);
  }
}

static void draw_far_layer(void)
{
  double off_x = G.camx * 0.34;
  double off_y = G.camy * 0.34;
  int i;

  for (i = 0; i < nfar; i++) {
    double x = farK[i].x - off_x;

    if (x < -70 || x > VW + 70) continue;
    draw_kelp_stalk(x, farK[i].y - off_y, farK[i].h, farK[i].phase,
                    COL_FAR_STALK, COL_FAR_LEAF, 3);
  }
}

static void draw_mid_layer(void)
{
  double off_x = G.camx * 0.62;
  double off_y = G.camy * 0.62;
  int i;

  for (i = 0; i < nmid; i++) {
    double x = midK[i].x - off_x;

    if (x < -70 || x > VW + 70) continue;
    draw_kelp_stalk(x, midK[i].y - off_y, midK[i].h, midK[i].phase,
                    COL_MID_STALK, COL_MID_LEAF, 2);
  }
}

static void draw_floor(void)
{
  int i;

  gfx_rect(0, 408, WORLD_W, WORLD_H - 408, COL_FLOOR_A);
  gfx_rect(0, 424, WORLD_W, WORLD_H - 424, COL_FLOOR_B);
  for (i = 0; i < nfloor; i++) {
    if (floorB[i].x + floorB[i].rx < G.camx - 20) continue;
    if (floorB[i].x - floorB[i].rx > G.camx + VW + 20) continue;
    gfx_ellipse(floorB[i].x, floorB[i].y, floorB[i].rx, floorB[i].ry, COL_FLOOR_BLOB);
    gfx_ellipse(floorB[i].x - floorB[i].rx * 0.2, floorB[i].y - floorB[i].ry * 0.35,
                floorB[i].rx * 0.55, floorB[i].ry * 0.45, COL_FLOOR_LIGHT);
  }
}

static void draw_near_decor(void)
{
  int i;

  for (i = 0; i < nledge; i++) {
    if (ledges[i].x + ledges[i].rx < G.camx - 40) continue;
    if (ledges[i].x - ledges[i].rx > G.camx + VW + 40) continue;
    gfx_ellipse(ledges[i].x, ledges[i].y, ledges[i].rx, ledges[i].ry, COL_LEDGE_DARK);
    gfx_ellipse(ledges[i].x, ledges[i].y - 4, ledges[i].rx * 0.88,
                ledges[i].ry * 0.66, COL_LEDGE_LIGHT);
  }

  for (i = 0; i < nnear; i++) {
    u16 stalk = nearK[i].tone > 0.6 ? COL_NEAR_STALK_A : COL_NEAR_STALK_B;
    u16 leaf = nearK[i].tone > 0.6 ? COL_NEAR_LEAF_A : COL_NEAR_LEAF_B;

    if (nearK[i].x < G.camx - 70 || nearK[i].x > G.camx + VW + 70) continue;
    draw_kelp_stalk(nearK[i].x, nearK[i].y, nearK[i].h, nearK[i].phase, stalk, leaf, 2);
  }
}

static void draw_pickups(void)
{
  int i;

  for (i = 0; i < nkelp; i++) {
    Kelp *k = &kelp[i];
    double sway;
    double s;

    if (k->x < G.camx - 50 || k->x > G.camx + VW + 50) continue;
    sway = sin(G.time * 1.5 + k->phase) * 3;

    if (!k->alive) {
      gfx_save();
      gfx_alpha(102);
      gfx_line(k->x, k->y, k->x + 1, k->y - 5, COL_LIME_DEEP, 2);
      gfx_ellipse(k->x + 1, k->y - 6, 4, 2, COL_OLIVE);
      gfx_restore();
      continue;
    }

    s = k->size;
    gfx_glow(GLOW_LIME, k->x + sway * 0.6, k->y - 15 * s, 58, 58);

    gfx_line(k->x, k->y, k->x + sway, k->y - 14 * s, COL_LIME_DEEP, 2);
    gfx_line(k->x + sway, k->y - 14 * s, k->x + sway * 1.5, k->y - 24 * s, COL_LIME, 2);

    gfx_ellipse(k->x + sway * 0.7 - 6, k->y - 10 * s, 6, 3, COL_LIME_DEEP);
    gfx_ellipse(k->x + sway * 0.7 + 6, k->y - 13 * s, 6, 3, COL_LIME);
    gfx_ellipse(k->x + sway * 1.2 - 6, k->y - 19 * s, 5, 2, COL_LIME);
    gfx_ellipse(k->x + sway * 1.2 + 6, k->y - 17 * s, 5, 2, COL_LIME_PALE);
    gfx_ellipse(k->x + sway * 1.5, k->y - 25 * s, 3, 3, COL_LIME_PALE);

    if ((sin(G.time * 2.6 + k->phase) + 1) * 0.5 > 0.62) {
      gfx_rect(floor(k->x + sway * 1.5 + 7), floor(k->y - 27 * s), 1, 1, COL_CREAM);
      gfx_rect(floor(k->x + sway * 1.5 - 9), floor(k->y - 21 * s), 1, 1, COL_CREAM);
    }
  }
}

static void draw_paddle(double x1, double y1, double x2, double y2, u16 color, double thick)
{
  gfx_line(x1, y1, x2, y2, COL_INK, thick + 2);
  gfx_line(x1, y1, x2, y2, color, thick);
}

static void draw_turtle(void)
{
  Player *p = &G.p;
  double t = G.time;
  double bob = sin(t * 2.3 + 0.5) * 1.2;
  double speed = sqrt(p->vx * p->vx + p->vy * p->vy);
  double flap = sin(t * (speed > 26 ? 7.5 : 3.2));

  gfx_save();
  gfx_translate(p->x, p->y + bob);
  gfx_scale(p->facing, 1);
  if (p->invuln > 0 && ((int)floor(p->invuln * 12)) % 2 == 0) gfx_alpha(89);

  gfx_ellipse(-2, 1, 16, 12, RGB565(6, 16, 24));

  draw_paddle(-10, -4, -20, -12 + flap * 2, COL_SKIN_DARK, 3);
  gfx_line(-13, 3, -19, 6, COL_CARA_DARK, 3);
  draw_paddle(-9, 3, -18, 8 + flap * 2, COL_SKIN_DARK, 4);

  gfx_ellipse(-2, 0, 14, 11, COL_INK);
  gfx_ellipse(-2, 1, 13, 10, COL_CARA_DARK);
  gfx_ellipse(-2, 0, 12, 9, COL_CARAPACE);
  gfx_ellipse(-6, -4, 6, 3, COL_CARA_LIGHT);

  gfx_rect(-6, -7, 1, 7, COL_CARA_DARK);
  gfx_rect(3, -7, 1, 8, COL_CARA_DARK);
  gfx_rect(-11, -1, 19, 1, COL_CARA_DARK);
  gfx_rect(-8, -8, 6, 1, COL_CARA_LIGHT);
  gfx_ellipse(-2, 7, 9, 3, COL_INK);
  gfx_ellipse(-2, 6, 7.5, 2, COL_SAND);

  gfx_ellipse(12, 1, 5, 4, COL_INK);
  gfx_ellipse(12, 1, 4, 3, COL_SKIN);
  gfx_ellipse(16, -1, 7, 6, COL_INK);
  gfx_ellipse(16, -1, 6, 5, COL_SKIN);
  gfx_ellipse(14, -3, 3, 2, COL_HEAD_LIGHT);

  gfx_rect(15, -4, 3, 3, COL_INK);
  gfx_rect(15, -4, 1, 1, COL_CREAM);
  gfx_rect(19, 1, 3, 3, COL_CREAM);
  gfx_rect(16, 4, 5, 1, COL_EMBER);

  if (p->chew > 0) {
    gfx_rect(16, 3, 6, 3, COL_EMBER);
    gfx_rect(16, 3, 6, 1, COL_CREAM);
  }

  draw_paddle(2, 5, 6 + flap * 0.8, 13 + flap * 2, COL_SKIN, 4);

  gfx_restore();
}

static void draw_jellies(void)
{
  double t = G.time;
  int i, k, seg;

  for (i = 0; i < njelly; i++) {
    Jelly *j = &jelly[i];
    double s, pulse, cx, cy;

    if (j->x < G.camx - 60 || j->x > G.camx + VW + 60) continue;
    s = j->size;
    pulse = sin(t * 1.9 + j->phase);
    cx = j->x;
    cy = j->y + pulse * 1.2;

    gfx_glow(GLOW_ROSE, cx, cy, 76 * s, 76 * s);

    for (k = -2; k <= 2; k++) {
      double tx = cx + k * 4 * s;
      double ty = cy + 5 * s;

      for (seg = 0; seg < 4; seg++) {
        double nx = tx + sin(t * 2.1 + j->phase + seg * 0.9 + k) * 2.6 * s;
        double ny = ty + 6 * s;

        gfx_line(tx, ty, nx, ny, (k % 2) ? COL_ROSE_PALE : COL_ROSE, 1);
        tx = nx;
        ty = ny;
      }
    }

    gfx_ellipse(cx, cy + 1, 10 * s, 8 * s, COL_ROSE_DEEP);
    gfx_ellipse(cx, cy + 1, 9 * s, 7 * s, COL_ROSE);
    gfx_ellipse(cx, cy + 2, 6.5 * s, 4.5 * s, COL_ROSE_PALE);
    gfx_ellipse(cx - 3 * s, cy - 2 * s, 2 * s, 1.5 * s, RGB565(251, 228, 234));
    gfx_ellipse(cx, cy + 6 * s, 7 * s, 2 * s, COL_ROSE_DEEP);
  }
}

static void draw_exit_arch(void)
{
  double ex = exitX;
  double ey = exitY;
  double t = G.time;
  int i;

  gfx_glow(GLOW_GOLD, ex, ey - 6, 214, 214);

  gfx_alpha(18);
  gfx_rect(ex - 32, ey - 58, 64, 112, RGB565(242, 230, 200));
  gfx_alpha(255);
  gfx_ellipse(ex - 56, ey, 20, 78, COL_ARCH_DARK);
  gfx_ellipse(ex - 56, ey - 6, 16, 70, COL_ARCH_LIGHT);
  gfx_ellipse(ex + 56, ey, 20, 78, COL_ARCH_DARK);
  gfx_ellipse(ex + 56, ey - 6, 16, 70, COL_ARCH_LIGHT);
  gfx_ellipse(ex, ey - 62, 62, 24, COL_ARCH_DARK);
  gfx_ellipse(ex, ey - 64, 56, 19, COL_ARCH_TOP);

  gfx_ellipse(ex - 44, ey + 46, 10, 6, COL_ROSE_DEEP);
  gfx_ellipse(ex - 42, ey + 44, 7, 4, COL_ROSE);
  gfx_ellipse(ex + 46, ey - 26, 8, 5, COL_ROSE_DEEP);
  gfx_ellipse(ex + 48, ey - 24, 5, 3, COL_ROSE_PALE);
  gfx_ellipse(ex + 2, ey - 76, 9, 5, COL_ROSE);

  gfx_ellipse(ex, ey + 78, 74, 20, COL_ARCH_BASE);
  gfx_ellipse(ex, ey + 74, 62, 14, COL_ARCH_BASE_L);

  for (i = 0; i < 3; i++) {
    double a = 0.3 + 0.5 * fmax(0, sin(t * 3 - i * 0.9));
    double bx = ex - 12 + i * 16;

    gfx_alpha((u8)(a * 255));
    gfx_line(bx, ey - 7, bx + 6, ey, COL_CREAM, 2);
    gfx_line(bx + 6, ey, bx, ey + 7, COL_CREAM, 2);
    gfx_alpha(255);
  }

  gfx_panel(ex - 58, ey - 100, 116, 32, 1, COL_PANEL_INK, COL_ORANGE);
  gfx_text("REEF EXIT", ex, ey - 92, 2, 1, ALIGN_CENTER, COL_GOLD);
  gfx_rect(ex - 58, ey - 68, 3, 5, COL_ORANGE);
  gfx_rect(ex + 55, ey - 68, 3, 5, COL_ORANGE);
}

static void draw_bubbles(void)
{
  int i;

  for (i = 0; i < nbubbles; i++) {
    Bubble *b = &bubbles[i];
    double fade = clampd(1 - b->age / b->life, 0, 1);

    gfx_alpha((u8)(0.6 * fade * 255));
    gfx_ring(b->x, b->y, b->r, b->r, COL_BUBBLE);
    gfx_alpha(255);
  }
}

static void draw_particles(void)
{
  int i;

  for (i = 0; i < nparts; i++) {
    Particle *p = &parts[i];
    double k = p->life / p->max;

    if (p->ring) {
      double r = 4 + (1 - k) * 16;
      gfx_alpha((u8)(k * 0.8 * 255));
      gfx_ring(p->x, p->y, r, r, p->color);
      gfx_alpha(255);
    } else {
      gfx_alpha((u8)(fmin(1, k + 0.2) * 255));
      gfx_rect(floor(p->x), floor(p->y), p->size, p->size, p->color);
      gfx_alpha(255);
    }
  }
}

static void draw_popups(void)
{
  int i;

  for (i = 0; i < npopups; i++) {
    Popup *p = &popups[i];

    gfx_alpha((u8)(fmin(1, (p->life / p->max) * 1.7) * 255));
    gfx_text_shadow(p->label, p->x, p->y, 1, 1, ALIGN_CENTER, COL_GOLD, COL_TITLE_INK, 2, 2);
    gfx_alpha(255);
  }
}

static void draw_motes(void)
{
  int i;

  for (i = 0; i < MAX_MOTE; i++) {
    Mote *m = &motes[i];
    double y = fmod(m->y - G.time * m->v - 6, VH);
    double x = m->x + sin(G.time * 0.7 + m->phase) * 4;

    if (y < 0) y += VH;
    gfx_alpha((u8)(m->a * 255));
    gfx_rect(floor(x), floor(y), m->s, m->s, COL_BUBBLE_T);
    gfx_alpha(255);
  }
}

static void render_world(void)
{
  double sh = G.shake;
  double sx = floor(-G.camx + sin(G.time * 63) * sh * 4);
  double sy = floor(-G.camy + cos(G.time * 51) * sh * 3);
  int y;

  /* water gradient */
  for (y = 0; y < VH; y++) {
    double t = (double)y / VH;
    u16 c;

    if (t < 0.45) {
      c = COL_WATER_TOP;
    } else {
      c = COL_WATER_MID;
    }
    /* simple two-tone plus a soft lower band, as on the web build */
    if (t < 0.45) {
      double k = t / 0.45;
      int r = 22 + (int)((31 - 22) * k);
      int g = 48 + (int)((66 - 48) * k);
      int b = 62 + (int)((84 - 62) * k);
      c = RGB565(r, g, b);
    } else {
      double k = (t - 0.45) / 0.55;
      int r = 31 + (int)((42 - 31) * k);
      int g = 66 + (int)((84 - 66) * k);
      int b = 84 + (int)((104 - 84) * k);
      c = RGB565(r, g, b);
    }
    gfx_rect(0, y, VW, 1, c);
  }

  draw_shafts();
  draw_far_layer();
  draw_mid_layer();

  gfx_save();
  gfx_translate(sx, sy);
  draw_floor();
  draw_near_decor();
  draw_pickups();
  draw_exit_arch();
  draw_jellies();
  draw_turtle();
  draw_bubbles();
  draw_particles();
  draw_popups();
  gfx_restore();

  draw_motes();
}

/* ------------------------------------------------------------------ */
/* drawing: screens                                                    */
/* ------------------------------------------------------------------ */

static void draw_frame_rect(double x, double y, double w, double h, double t, u16 c)
{
  gfx_rect(x, y, w, t, c);
  gfx_rect(x, y + h - t, w, t, c);
  gfx_rect(x, y, t, h, c);
  gfx_rect(x + w - t, y, t, h, c);
}

static void round_block(double x, double y, double w, double h, double r, u16 c)
{
  gfx_rect(x + r, y, w - r * 2, h, c);
  gfx_rect(x, y + r, w, h - r * 2, c);
}

static void draw_title_turtle(double cx, double cy)
{
  double bob = sin(G.time * 1.7) * 1.5;
  double x = floor(cx);
  double y = floor(cy + bob);
  double base_y = y + 14;
  double rx = 40, ry = 30;
  int i;

  round_block(x - 50, y + 2, 13, 8, 3, COL_EMBER);

  {
    const int legs[4][2] = { { -35, 14 }, { -18, 17 }, { 8, 17 }, { 24, 14 } };

    for (i = 0; i < 4; i++) {
      round_block(x + legs[i][0], base_y + legs[i][1] - 14, 13, 14, 3, COL_EMBER);
      gfx_rect(x + legs[i][0] + 2, base_y + legs[i][1] - 3, 9, 3, COL_PLATE);
    }
  }

  for (i = 0; i <= (int)ry + 2; i++) {
    double p = 1 - (double)i / (ry + 2);
    int w = (int)((rx + 2) * sqrt(fmax(0, 1 - p * p)) + 0.5);

    gfx_rect(x - 4 - w, base_y - ry - 2 + i, w * 2 + 1, 1, COL_EMBER);
  }
  for (i = 0; i <= (int)ry; i++) {
    double p = 1 - (double)i / ry;
    int w = (int)(rx * sqrt(fmax(0, 1 - p * p)) + 0.5);

    gfx_rect(x - 4 - w, base_y - ry + i, w * 2 + 1, 1, i < 3 ? COL_GOLD : COL_ORANGE);
  }

  gfx_rect(x - 16, y - 10, 2, 20, COL_PLATE);
  gfx_rect(x + 8, y - 12, 2, 22, COL_PLATE);
  gfx_rect(x - 30, y + 2, 22, 2, COL_PLATE);
  gfx_rect(x - 2, y + 2, 26, 2, COL_PLATE);

  gfx_rect(x - 18, y - 9, 24, 2, COL_GOLD);
  gfx_rect(x - 30, y + 13, 58, 3, COL_CREAM);
  gfx_rect(x - 30, y + 16, 58, 2, COL_PLATE);

  round_block(x + 26, y - 8, 20, 16, 5, COL_EMBER);
  round_block(x + 27, y - 7, 18, 14, 5, COL_ORANGE);
  round_block(x + 36, y - 18, 26, 24, 8, COL_EMBER);
  round_block(x + 37, y - 17, 24, 22, 7, COL_ORANGE);
  gfx_rect(x + 41, y - 14, 13, 3, COL_GOLD);

  gfx_rect(x + 50, y - 8, 5, 5, COL_EYE);
  gfx_rect(x + 50, y - 8, 2, 2, COL_CREAM);
  gfx_rect(x + 59, y - 1, 4, 6, COL_CREAM);
  gfx_rect(x + 57, y + 6, 6, 1, COL_EMBER);

  gfx_alpha(115);
  gfx_rect(x + 65, y - 14, 2, 2, COL_CREAM);
  gfx_rect(x + 69, y - 21, 2, 2, COL_CREAM);
  gfx_alpha(255);
}

static void draw_title(void)
{
  double t = G.time;
  const double SX = 20, SY = 20, SW = VW - 40, SH = VH - 40;
  double bob = sin(t * 1.3) * 1;
  int i;

  gfx_clear(COL_TITLE_INK);

  draw_frame_rect(11, 11, VW - 22, VH - 22, 3, COL_EMBER);
  draw_frame_rect(14, 14, VW - 28, VH - 28, 4, COL_CREAM);
  draw_frame_rect(18, 18, VW - 36, VH - 36, 2, COL_ORANGE);

  gfx_rect(SX, SY, SW, SH, COL_TITLE_BG);

  gfx_alpha(28);
  for (i = (int)SY + 2; i < (int)(SY + SH); i += 4) gfx_rect(SX, i, SW, 1, COL_MIST);
  gfx_alpha(36);
  for (i = (int)SY + 4; i < (int)(SY + SH); i += 4) gfx_rect(SX, i, SW, 1, COL_TITLE_INK);
  gfx_alpha(255);

  gfx_grad_v(SX, SY, SW, SH * 0.6, COL_MIST, 26, COL_TITLE_INK, 0);
  gfx_grad_v(SX, SY + SH * 0.45, SW, SH * 0.55, COL_TITLE_INK, 0, COL_TITLE_INK, 77);

  for (i = 0; i < ntbubs; i++) {
    gfx_alpha(71);
    gfx_ring(tbubs[i].x, tbubs[i].y, tbubs[i].r, tbubs[i].r, COL_BUBBLE_T);
    gfx_alpha(255);
  }

  gfx_text_outline("TURTLE", VW / 2.0, 30 + bob, 6, 1, ALIGN_CENTER,
                   COL_CREAM, COL_PLATE, 3, 4, RGB565(18, 34, 45));
  gfx_text_outline("TACTICS", VW / 2.0, 76 + bob, 6, 1, ALIGN_CENTER,
                   COL_CREAM, COL_PLATE, 3, 4, RGB565(18, 34, 45));

  draw_title_turtle(VW / 2.0, 162);

  gfx_alpha((u8)((0.8 + 0.2 * sin(t * 3.4)) * 255));
  gfx_text_shadow("PRESS A TO START", VW / 2.0, 208, 2, 2, ALIGN_CENTER,
                  COL_ORANGE, COL_TITLE_INK, 1, 2);
  gfx_alpha(255);

  gfx_alpha(15);
  for (i = (int)SY; i < (int)(SY + SH); i += 3) gfx_rect(SX, i, SW, 1, COL_SCANLINE);
  gfx_alpha(255);

  gfx_vignette((int)SX, (int)SY, (int)SW, (int)SH, 82);
}

static void draw_hud(void)
{
  int i;

  gfx_grad_v(0, 0, VW, 48, COL_TITLE_INK, 148, COL_TITLE_INK, 0);

  gfx_ellipse(14, 21, 4, 7, COL_LIME_DEEP);
  gfx_ellipse(11, 17, 4, 2, COL_LIME);
  gfx_ellipse(17, 19, 4, 2, COL_LIME);

  {
    char buf[8];

    gfx_text("SCORE", 24, 11, 1, 1, ALIGN_LEFT, COL_HUD_TEXT);
    snprintf(buf, sizeof(buf), "%03d", G.score);
    gfx_text_shadow(buf, 24, 20, 2, 1, ALIGN_LEFT, COL_CREAM, COL_TITLE_INK, 1, 1);
  }

  for (i = 0; i < G.maxHearts; i++) {
    double hx = VW - 12 - (G.maxHearts - i) * 18.0;

    if (i < G.hearts) {
      gfx_heart(hx, 13, 2, COL_HEART_DARK);
      gfx_heart(hx, 12, 2, COL_HEART);
    } else {
      gfx_heart(hx, 12, 2, COL_HEART_EMPTY);
    }
  }

  if (G.flash > 0) {
    gfx_alpha((u8)(G.flash * 0.24 * 255));
    gfx_rect(0, 0, VW, VH, COL_HEART);
    gfx_alpha(255);
  }
}

static double prompt_alpha(void)
{
  return 0.55 + 0.45 * sin(G.time * 4.4);
}

static void draw_game_over(void)
{
  double w = 304, h = 156;
  double x = (VW - w) / 2, y = 58;
  int i;

  gfx_alpha(189);
  gfx_rect(0, 0, VW, VH, COL_TITLE_INK);
  gfx_alpha(255);

  gfx_panel(x, y, w, h, 1, COL_PANEL_FILL, COL_ORANGE);
  gfx_panel(x + 4, y + 4, w - 8, h - 8, 0, 0, RGB565(242, 230, 200));

  gfx_text_shadow("OUT OF SHELL", VW / 2.0, y + 18, 3, 1, ALIGN_CENTER,
                  COL_ORANGE, COL_TITLE_INK, 2, 3);
  gfx_text("THE JELLIES GOT YOU", VW / 2.0, y + 50, 1, 1, ALIGN_CENTER, COL_HUD_TEXT);

  for (i = 0; i < G.maxHearts; i++) gfx_heart(VW / 2.0 - 23 + i * 18, y + 62, 2, COL_HEART_EMPTY);

  {
    char buf[16];

    snprintf(buf, sizeof(buf), "SCORE %03d", G.score);
    gfx_text(buf, VW / 2.0, y + 88, 2, 1, ALIGN_CENTER, COL_CREAM);
  }

  gfx_alpha((u8)(prompt_alpha() * 255));
  gfx_text_shadow("PRESS A TO RETRY", VW / 2.0, y + 118, 2, 1, ALIGN_CENTER,
                  COL_GOLD, COL_TITLE_INK, 1, 2);
  gfx_alpha(255);
}

static void draw_complete(void)
{
  double w = 334, h = 172;
  double x = (VW - w) / 2, y = 50;
  int i;

  gfx_alpha(184);
  gfx_rect(0, 0, VW, VH, COL_TITLE_INK);
  gfx_alpha(255);

  gfx_panel(x, y, w, h, 1, COL_PANEL_FILL, COL_ORANGE);
  gfx_panel(x + 4, y + 4, w - 8, h - 8, 0, 0, RGB565(242, 230, 200));

  gfx_text_shadow("REEF REACHED!", VW / 2.0, y + 18, 3, 1, ALIGN_CENTER,
                  COL_GOLD, COL_TITLE_INK, 2, 3);
  gfx_text("FINAL SCORE", VW / 2.0, y + 52, 1, 1, ALIGN_CENTER, COL_HUD_TEXT);

  {
    char buf[8];
    char kelpBuf[24];

    snprintf(buf, sizeof(buf), "%03d", G.score);
    gfx_text(buf, VW / 2.0, y + 62, 3, 1, ALIGN_CENTER, COL_CREAM);
    snprintf(kelpBuf, sizeof(kelpBuf), "KELP %d / %d", G.eaten, G.totalKelp);
    gfx_text(kelpBuf, VW / 2.0, y + 92, 1, 1, ALIGN_CENTER, COL_HUD_TEXT);
  }

  for (i = 0; i < G.maxHearts; i++) {
    double hx = VW / 2.0 - 23 + i * 18;

    if (i < G.hearts) {
      gfx_heart(hx, y + 107, 2, COL_HEART_DARK);
      gfx_heart(hx, y + 106, 2, COL_HEART);
    } else {
      gfx_heart(hx, y + 106, 2, COL_HEART_EMPTY);
    }
  }

  gfx_alpha((u8)(prompt_alpha() * 255));
  gfx_text_shadow("PRESS A TO REPLAY", VW / 2.0, y + 132, 2, 1, ALIGN_CENTER,
                  COL_GOLD, COL_TITLE_INK, 1, 2);
  gfx_alpha(255);
}

static void draw_crt(void)
{
  gfx_scanlines(0, VH, 26);
  gfx_vignette(0, 0, VW, VH, 132);
}

#ifdef TT_TEST
void game_test_state(int state)
{
  G.state = state;
}
#endif

void game_stats(int *state, int *score, int *hearts, double *px, double *py, int *eaten)
{
  if (state) *state = G.state;
  if (score) *score = G.score;
  if (hearts) *hearts = G.hearts;
  if (px) *px = G.p.x;
  if (py) *py = G.p.y;
  if (eaten) *eaten = G.eaten;
}

void game_render(void)
{
  if (G.state == ST_TITLE) {
    draw_title();
    return;
  }
  render_world();
  draw_crt();
  draw_hud();
  if (G.state == ST_OVER) draw_game_over();
  if (G.state == ST_DONE) draw_complete();
}
