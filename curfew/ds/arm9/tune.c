// The little tune: it starts with one low note, and each bell he rings brings another part in
#ifndef WITH_HUSH
#include "game.h"
#include "sound.h"
static int step, key; static float next; static const int8_t scale[7] = {0, 3, 7, 10, 12, 15, 19}; static const float roots[4] = {98, 98, 77.8f, 87.3f}; static const float semi[20] = {1, 1.0595f, 1.1225f, 1.1892f, 1.2599f, 1.3348f, 1.4142f, 1.4983f, 1.5874f, 1.6818f, 1.7818f, 1.8877f, 2, 2.1189f, 2.2449f, 2.3784f, 2.5198f, 2.6697f, 2.8284f, 2.9966f};
void tune_init(void) {} void music_next(void) { key = (key + 5) % 12; step = 0; } void music_event(int k) { (void)k; } float tune_snap(float f) { return f; }
void tune_step(float dt) { if (!sound_on || G.screen) return; next -= dt; if (next > 0) return; next += .2f; if (next < 0) next = 0; float root = roots[(step >> 4) & 3] * semi[key] * (key > 6 ? .5f : 1); int b = step & 15, n = G.bells; if (!b) { mus_note(0, WV_SOFT, root / 2, .30f, 0, .3f, 2.2f, 1.2f); if (n > 0) for (int k = 0; k < 3; k++) mus_note(1 + k, WV_SOFT, root * semi[scale[k ? k + 2 : 0]], .09f, k - 1, .6f, 1.8f, 1.2f); }
    if (n > 1 && (b & 3) == 2) mus_note(4, WV_PLUCK, root * 2 * semi[scale[step * 5 % 7]], .22f, -.5f, 0, 0, 1.2f); if (n > 2 && (b == 0 || b == 6 || b == 10)) mus_note(5, WV_PLUCK, root / 2, .4f, 0, 0, 0, .5f); if (n > 3 && !(b & 1)) mus_note(6, WV_PLUCK, root * 4 * semi[scale[(step * 3 + 2) % 7]], .09f, .6f, 0, 0, .5f); if (n > 4 && (b == 4 || b == 12)) mus_hit(7, 26000, .12f, .2f, .14f, 0); if (n > 5 && b == 8) mus_note(8, WV_BELL, root * 2.996f, .1f, .3f, 0, .1f, 2.6f); step++; }
#endif
