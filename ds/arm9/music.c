// Stand-in used when the private music engine is not present: the game runs, silently.
#ifndef WITH_HUSH
#include "game.h"
void music_init(void) {} void music_pump(void) {} void music_world(void) {} void music_mute(int l, bool m) { (void)l; (void)m; } void music_reseed(void) {} void music_try(int t) { (void)t; } int music_level(int l) { (void)l; return 0; } const char *music_chord(void) { return "- -"; } const char *music_section(void) { return "Silent build"; }
#endif
