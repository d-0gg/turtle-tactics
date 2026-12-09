/* Host check for the synth: builds the four sounds, prints levels and writes
   WAV files so the shapes can be checked without a Wii. */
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

static void write_wav(const char *path, const s16 *b, int n)
{
  FILE *f = fopen(path, "wb");
  int i;

  if (!f) return;
  fwrite("RIFF", 1, 4, f);
  put32(f, 36 + n * 2);
  fwrite("WAVEfmt ", 1, 8, f);
  put32(f, 16);
  put16(f, 1);
  put16(f, 1);
  put32(f, AUDIO_RATE);
  put32(f, AUDIO_RATE * 2);
  put16(f, 2);
  put16(f, 16);
  fwrite("data", 1, 4, f);
  put32(f, n * 2);
  for (i = 0; i < n; i++) put16(f, (unsigned int)(b[i] & 0xFFFF));
  fclose(f);
}

/* Normalised autocorrelation pitch estimate over the first 120 ms.
   The first strong lag wins, so an octave-down match does not fool it. */
static double pitch_est(const s16 *b, int n)
{
  int win = (int)(0.12 * AUDIO_RATE);
  int lag, i;
  double best = 0.0;
  int best_lag = 0;
  double r[400];

  if (win > n) win = n;
  for (lag = 0; lag < 400; lag++) r[lag] = 0.0;

  for (lag = 16; lag < 400 && lag < win; lag++) {
    double num = 0.0, ea = 0.0, eb = 0.0;

    for (i = 0; i + lag < win; i++) {
      double a = b[i] / 32768.0;
      double c = b[i + lag] / 32768.0;

      num += a * c;
      ea += a * a;
      eb += c * c;
    }
    r[lag] = (ea > 0.0 && eb > 0.0) ? num / sqrt(ea * eb) : 0.0;
    if (r[lag] > best) {
      best = r[lag];
      best_lag = lag;
    }
  }

  for (lag = 16; lag < best_lag; lag++) {
    if (r[lag] >= best * 0.9 && r[lag] >= r[lag - 1] && r[lag] >= r[lag + 1]) {
      best_lag = lag;
      break;
    }
  }
  return best_lag ? (double)AUDIO_RATE / best_lag : 0.0;
}

static void stats(const char *name, const s16 *b, int n, const char *wav)
{
  double peak = 0.0, sum = 0.0;
  int i, zc = 0, onsets = 0;
  double last_env = 0.0;

  for (i = 0; i < n; i++) {
    double v = b[i] / 32768.0;

    if (fabs(v) > peak) peak = fabs(v);
    sum += v * v;
    if (i > 0 && b[i - 1] < 0 && b[i] >= 0) zc++;
  }
  /* crude onset count: frames of 256 samples whose level jumps up */
  for (i = 0; i + 256 < n; i += 256) {
    double e = 0.0;
    int k;

    for (k = 0; k < 256; k++) e += fabs(b[i + k] / 32768.0);
    e /= 256.0;
    if (e > last_env * 1.8 && e > 0.01) onsets++;
    last_env = e;
  }

  printf("%-6s dur=%.2fs peak=%.2f rms=%.3f onsets=%d pitch=%.0fHz\n",
         name, (double)n / AUDIO_RATE, peak, sqrt(sum / n), onsets, pitch_est(b, n));
  (void)zc;
  write_wav(wav, b, n);
}

int main(void)
{
  synth_build();
  stats("bite", snd_bite_buf, snd_bite_len, "/tmp/tt-wii/bite.wav");
  stats("hit", snd_hit_buf, snd_hit_len, "/tmp/tt-wii/hit.wav");
  stats("start", snd_start_buf, snd_start_len, "/tmp/tt-wii/start.wav");
  stats("finish", snd_finish_buf, snd_finish_len, "/tmp/tt-wii/finish.wav");
  return 0;
}
