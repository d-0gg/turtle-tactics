/* Turtle Tactics - Wii port: sound output through libogc ASND. */
#include <asndlib.h>

#include "tt.h"

#define VOICE_BITE 0
#define VOICE_HIT 1
#define VOICE_START 2
#define VOICE_FINISH 3

static int ready;
static int bite_pitch[8];

void audio_init(void)
{
  static const int pentatonic[8] = { 0, 2, 4, 7, 9, 12, 14, 16 };
  int i;

  if (ready) return;

  synth_build();
  ASND_Init();
  ASND_Pause(0);

  for (i = 0; i < 8; i++) {
    double mul = pow(2.0, pentatonic[i] / 12.0);
    int p = (int)(AUDIO_RATE * mul + 0.5);

    if (p < 1) p = 1;
    if (p > MAX_PITCH) p = MAX_PITCH;
    bite_pitch[i] = p;
  }
  ready = 1;
}

static void play(int voice, s16 *buf, int len, int pitch, int volume)
{
  if (!ready || len <= 0) return;
  ASND_StopVoice(voice);
  ASND_SetVoice(voice, VOICE_MONO_16BIT, pitch, 0, buf, len * 2, volume, volume, NULL);
}

void audio_bite(int streak)
{
  if (streak < 0) streak = 0;
  if (streak > 7) streak = 7;
  play(VOICE_BITE, snd_bite_buf, snd_bite_len, bite_pitch[streak], 200);
}

void audio_hit(void)
{
  play(VOICE_HIT, snd_hit_buf, snd_hit_len, AUDIO_RATE, 210);
}

void audio_start(void)
{
  play(VOICE_START, snd_start_buf, snd_start_len, AUDIO_RATE, 200);
}

void audio_finish(void)
{
  play(VOICE_FINISH, snd_finish_buf, snd_finish_len, AUDIO_RATE, 200);
}
