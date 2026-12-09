/* Host builds: the game calls the sound hooks, but a desktop run has no ASND.
   Keep the hooks empty so the test harness can render and check the game. */
#include "tt.h"

void audio_init(void) {}
void audio_bite(int streak) { (void)streak; }
void audio_hit(void) {}
void audio_start(void) {}
void audio_finish(void) {}
