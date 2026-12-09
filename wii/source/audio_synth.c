/* Turtle Tactics - Wii port: sound synth.
   Renders the four web sounds (kelp bite, hit, start, finish) to PCM at boot.
   The maths mirror the WebAudio voices in js/audio.js. No Wii calls here, so the
   same code builds and runs on a desktop for testing. */
#include "tt.h"

#define SRATE 32000
#define FLOAT_CAP (SRATE * 2)

enum { W_TRI = 0, W_SINE = 1, W_SQUARE = 2, W_SAW = 3 };

static float scratch[FLOAT_CAP];
static int scratch_len;

s16 snd_bite_buf[AUDIO_BITE_SAMPLES] __attribute__((aligned(32)));
s16 snd_hit_buf[AUDIO_HIT_SAMPLES] __attribute__((aligned(32)));
s16 snd_start_buf[AUDIO_START_SAMPLES] __attribute__((aligned(32)));
s16 snd_finish_buf[AUDIO_FINISH_SAMPLES] __attribute__((aligned(32)));

int snd_bite_len;
int snd_hit_len;
int snd_start_len;
int snd_finish_len;

#define PI2 6.283185307179586

static void synth_clear(double seconds)
{
  int n = (int)(seconds * SRATE);

  if (n > FLOAT_CAP) n = FLOAT_CAP;
  if (n < 16) n = 16;
  memset(scratch, 0, sizeof(float) * n);
  scratch_len = n;
}

static double wave_at(int wave, double phase)
{
  switch (wave) {
    case W_SINE:
      return sin(PI2 * phase);
    case W_SQUARE:
      return phase < 0.5 ? 1.0 : -1.0;
    case W_SAW:
      return 2.0 * phase - 1.0;
    default:
      return 4.0 * fabs(phase - 0.5) - 1.0;
  }
}

/* One note with the same 6 ms attack and exponential fall as the web synth. */
static void synth_note(double t0, double freq, int wave, double dur, double gain, double glide)
{
  int start = (int)(t0 * SRATE);
  int n = (int)(dur * SRATE);
  int i;
  double phase = 0.0;
  double glide_at = dur * 0.85;

  if (glide < 20.0) glide = 20.0;

  for (i = 0; i < n; i++) {
    int idx = start + i;
    double t = (double)i / SRATE;
    double f, env;

    if (idx < 0) continue;
    if (idx >= scratch_len) break;

    f = freq;
    if (glide != freq) {
      if (t < glide_at && glide_at > 0.0) f = freq * pow(glide / freq, t / glide_at);
      else f = glide;
    }

    phase += f / SRATE;
    while (phase >= 1.0) phase -= 1.0;

    if (t < 0.006) env = 0.0001 * pow(gain / 0.0001, t / 0.006);
    else if (dur > 0.006) env = gain * pow(0.0001 / gain, (t - 0.006) / (dur - 0.006));
    else env = 0.0;

    scratch[idx] += (float)(wave_at(wave, phase) * env);
  }
}

/* Short filtered noise burst, used for the hit and the end shimmer. */
static void synth_noise(double t0, double dur, double gain, double cutoff)
{
  int start = (int)(t0 * SRATE);
  int n = (int)(dur * SRATE);
  int i;
  double lp = 0.0;
  double a = 1.0 - exp(-PI2 * cutoff / SRATE);

  for (i = 0; i < n; i++) {
    int idx = start + i;
    double t = (double)i / SRATE;
    double r, env;

    if (idx < 0) continue;
    if (idx >= scratch_len) break;

    r = ((double)rand() / (double)RAND_MAX) * 2.0 - 1.0;
    lp += (r - lp) * a;
    env = gain * (1.0 - t / dur);
    scratch[idx] += (float)(lp * 2.0 * env);
  }
}

/* One echo line: 115 ms, 0.32 feedback, like the web echo bus. */
static void synth_echo(double wet)
{
  static float line[SRATE / 4];
  int d = (int)(0.115 * SRATE);
  int i;

  if (d < 1) d = 1;
  if (d >= (int)(sizeof(line) / sizeof(line[0]))) d = (int)(sizeof(line) / sizeof(line[0])) - 1;
  memset(line, 0, sizeof(line));

  for (i = 0; i < scratch_len; i++) {
    int idx = i % d;
    float e = line[idx];

    line[idx] = (float)(scratch[i] * wet + e * 0.32);
    scratch[i] += e * 0.55f;
  }
}

/* Scale the buffer to a fixed peak so every sound is easy to hear on a TV. */
static void render(s16 *out, int cap, int *len_out, double target)
{
  int n = scratch_len;
  int i;
  double peak = 0.0, gain;

  if (n > cap) n = cap;
  for (i = 0; i < n; i++) {
    double v = fabs(scratch[i] * 0.55);
    if (v > peak) peak = v;
  }
  gain = (peak > 0.0001) ? target / peak : 0.0;

  for (i = 0; i < n; i++) {
    double v = scratch[i] * 0.55 * gain;
    if (v > 1.0) v = 1.0;
    if (v < -1.0) v = -1.0;
    out[i] = (s16)(v * 32767.0);
  }
  while (n < cap && (n % 16) != 0) out[n++] = 0;   /* pad to a 32 byte boundary */
  *len_out = n;
}

static void build_bite(void)
{
  synth_clear(0.62);
  synth_note(0.0, 587.33, W_TRI, 0.24, 0.19, 587.33);
  synth_note(0.0, 1174.66, W_SINE, 0.16, 0.07, 1174.66);
  synth_note(0.03, 880.0, W_SINE, 0.12, 0.05, 300.0);
  synth_echo(0.40);
  render(snd_bite_buf, AUDIO_BITE_SAMPLES, &snd_bite_len, 0.62);
}

static void build_hit(void)
{
  synth_clear(0.60);
  synth_note(0.0, 170.0, W_SAW, 0.34, 0.20, 70.0);
  synth_note(0.0, 320.0, W_SQUARE, 0.16, 0.07, 120.0);
  synth_noise(0.0, 0.26, 0.11, 620.0);
  synth_echo(0.10);
  render(snd_hit_buf, AUDIO_HIT_SAMPLES, &snd_hit_len, 0.80);
}

static void build_start(void)
{
  synth_clear(0.60);
  synth_note(0.0, 523.25, W_TRI, 0.15, 0.17, 523.25);
  synth_note(0.10, 783.99, W_TRI, 0.32, 0.16, 783.99);
  synth_echo(0.40);
  render(snd_start_buf, AUDIO_START_SAMPLES, &snd_start_len, 0.62);
}

static void build_finish(void)
{
  static const int steps[8] = { 0, 4, 7, 12, 16, 19, 24, 28 };
  int i;

  synth_clear(1.90);
  for (i = 0; i < 8; i++) {
    double f = 523.25 * pow(2.0, steps[i] / 12.0);
    double t = i * 0.085;

    synth_note(t, f, W_TRI, 0.90, 0.15, f);
    synth_note(t, f * 2.0, W_SINE, 0.50, 0.045, f * 2.0);
  }
  synth_noise(0.10, 0.70, 0.045, 2400.0);
  synth_echo(0.50);
  render(snd_finish_buf, AUDIO_FINISH_SAMPLES, &snd_finish_len, 0.72);
}

void synth_build(void)
{
  srand(7);
  build_bite();
  build_hit();
  build_start();
  build_finish();
}
