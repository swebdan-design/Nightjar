// Stand-in used when the private music engine is not present: the game runs, silently.
#ifndef WITH_HUSH
#include "game.h"
static uint32_t seed_;
void music_init(void) {} void music_pump(void) {} void music_start(void) {} void music_world(void) {} void music_mute(int l, bool m) { (void)l; (void)m; } void music_reseed(void) { seed_++; } void music_try(int t) { (void)t; } int music_level(int l) { (void)l; return 0; } const char *music_chord(void) { return "- -"; } const char *music_section(void) { return "Silent build"; }
void sfx(int k) { (void)k; } uint32_t music_seed(void) { return seed_; } void music_set_seed(uint32_t s) { seed_ = s; } void music_next_part(void) {} void music_note(int n) { (void)n; } int music_pos(void) { return -1; } const char *music_step_name(int n) { static const char *const t[] = {"C", "D", "E", "F", "G", "A", "B", "C"}; return t[(n - 1) & 7]; }
#endif
