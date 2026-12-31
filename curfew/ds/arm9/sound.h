#pragma once
#define MUS0 7
#define N_MUS 9
enum { WV_BELL, WV_NOISE, WV_SAW, WV_SOFT, WV_PLUCK };
void mus_note(int c, int w, float f, float vol, float pan, float up, float hold, float down); void mus_bend(int c, int w, float f); void mus_off(int c, float down); void mus_hit(int c, int rate, float vol, float pan, float dur, float slide); void mus_kick(int c, float vol); int mus_live(int c);
void tune_init(void); void tune_step(float dt); float tune_snap(float f);
