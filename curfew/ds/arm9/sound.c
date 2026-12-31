// Every sound is worked out when the machine starts: one bell, one saw, one soft wave and some noise. The ARM7 copies the channel list to the chip
#include "game.h"
#include "../shared.h"
#include "sound.h"
#define SOUND_VOL(n) ((uint32_t)(n))
#define SOUND_PAN(n) ((uint32_t)(n) << 16)
#define SOUND_REPEAT (1u << 27)
#define SOUND_ONE_SHOT (1u << 28)
#define SOUND_FORMAT_8BIT 0u
static SndShared sh ALIGN(32); bool sound_on = true;
#define N_BELL 40960
static int8_t bell_[N_BELL] ALIGN(4), noise_[16384] ALIGN(4), saw_[64] ALIGN(4), soft_[64] ALIGN(4), pluck_[8192] ALIGN(4);
static const struct { const int8_t *s; int len, loop; float base; int rate; } wave[] = {{bell_, N_BELL, -1, 262, 16384}, {noise_, 16384, 0, 1, 1}, {saw_, 64, 0, 256, 16384}, {soft_, 64, 0, 256, 16384}, {pluck_, 8192, -1, 262, 16384}};
typedef struct { int32_t vol, tgt, up, dn; int32_t rate, slide; int left; uint8_t w, pan; } Ch; static volatile Ch ch[N_CH];                              // vol in 16.16 of 0..127
static uint32_t timer_of(int rate) { if (rate < 260) rate = 260; if (rate > 65000) rate = 65000; return 65536 - 16756991 / rate; }
static void start(int c, int w, int rate, int vol, int pan, int up, int dn, int slide, int left) { int old = enterCriticalSection(); volatile Ch *q = ch + c; q->w = w; q->rate = rate; q->tgt = vol << 16; q->vol = up ? 0 : vol << 16; q->up = up; q->dn = dn; q->slide = slide; q->left = left; q->pan = pan; volatile SndCh *s = &sh.ch[c]; s->src = (uint32_t)wave[w].s; s->loop = 0; s->len = wave[w].len / 4; s->timer = timer_of(rate); s->cnt = SOUND_VOL(up ? 0 : vol) | SOUND_PAN(pan) | (wave[w].loop < 0 ? SOUND_ONE_SHOT : SOUND_REPEAT) | SOUND_FORMAT_8BIT | BIT(31); s->gen++; leaveCriticalSection(old); }
// sixty times a second: volumes fall, noise slides down
void snd_irq(void) { for (int i = 0; i < N_CH; i++) { volatile Ch *q = ch + i; if (!(sh.ch[i].cnt & BIT(31))) continue; if (q->up) { q->vol += q->up; if (q->vol >= q->tgt) { q->vol = q->tgt; q->up = 0; } } else if (q->left > 0) q->left--; else if (q->dn) q->vol = (int64_t)q->vol * q->dn >> 16; if (q->slide) q->rate = (int64_t)q->rate * q->slide >> 16; if (q->dn && !q->up && q->vol < 0x6000) { sh.ch[i].cnt = 0; continue; } int v = q->vol >> 16; if (v > 127) v = 127; if (!sound_on) v = 0; sh.ch[i].timer = timer_of(q->rate); sh.ch[i].cnt = SOUND_VOL(v) | SOUND_PAN(q->pan) | (wave[q->w].loop < 0 ? SOUND_ONE_SHOT : SOUND_REPEAT) | SOUND_FORMAT_8BIT | BIT(31); } DC_FlushRange(&sh, sizeof sh); }
static int fall(float sec) { float n = sec * 60 / 4.5f; return (int)(65536 * (n < 1 ? .37f : 1 - 1 / n)); }                                   // the multiplier that takes a sound to nothing in so many seconds
static int free_ch(int a, int b) { int best = a; int32_t v = 0x7FFFFFFF; for (int i = a; i <= b; i++) { if (!(sh.ch[i].cnt & BIT(31))) return i; if (ch[i].vol < v) { v = ch[i].vol; best = i; } } return best; }
void burst(float f, float dur, float vol) { if (!sound_on || !G.live) return; start(free_ch(2, 4), 1, clampi((int)(f * 9), 1500, 32000), clampi((int)(vol * 150), 1, 110), 64, 0, fall(dur), 65536 - (int)(900 / (dur * 10)), 0); }
void bell(float f, float vol, float dur) { if (!sound_on || !G.live) return; f = tune_snap(f); start(free_ch(5, 6), 0, (int)(f * 16384 / 262), clampi((int)(vol * 420), 1, 120), 64, 0, fall(dur * 1.6f), 0, 6); }
void mus_note(int c, int w, float f, float vol, float pan, float up, float hold, float down) { start(MUS0 + c, w, (int)(f * wave[w].rate / wave[w].base), clampi((int)(vol * 127), 1, 110), clampi(64 + (int)(pan * 50), 0, 127), up > .02f ? (int)(vol * 127 * 65536 / (up * 60)) + 1 : 0, fall(down), 0, hold < 0 ? 1 << 28 : (int)(hold * 60)); }
void mus_bend(int c, int w, float f) { ch[MUS0 + c].rate = (int)(f * wave[w].rate / wave[w].base); } void mus_off(int c, float down) { ch[MUS0 + c].left = 0; ch[MUS0 + c].dn = fall(down); }
void mus_hit(int c, int rate, float vol, float pan, float dur, float slide) { start(MUS0 + c, 1, rate, clampi((int)(vol * 127), 1, 110), clampi(64 + (int)(pan * 50), 0, 127), 0, fall(dur), slide > 0 ? 65536 - (int)(slide * 65536) : 0, 0); }
void mus_kick(int c, float vol) { start(MUS0 + c, 3, 9000, clampi((int)(vol * 127), 1, 127), 64, 0, fall(.35f), 57500, 1); }
int mus_live(int c) { return sh.ch[MUS0 + c].cnt >> 31; }
void sound_init(void) {
    static const int m[6] = {128, 256, 305, 384, 512, 701}, a[6] = {900, 1800, 980, 620, 1050, 430}, d[6] = {1, 2, 3, 4, 5, 9}; int env[6] = {4096, 4096, 4096, 4096, 4096, 4096}; for (int i = 0; i < N_BELL; i++) { int s = 0; for (int k = 0; k < 6; k++) { s += (sinLerp((i * m[k] * 262 / 128) & 32767) * (a[k] * env[k] >> 12)) >> 12; if (!(i & 63)) env[k] -= env[k] * d[k] >> 9; } int v = s * 127 / 5900; bell_[i] = i < 24 ? v * i / 24 : v; }
    { int b = 0, p = 0; for (int i = 0; i < 16384; i++) { b += ((rndi(4096) - 2048) - b) >> 1; p += (b - p) >> 1; noise_[i] = clampi(p / 9, -127, 127); } } for (int i = 0; i < 64; i++) { int s = 0; for (int k = 1; k < 9; k++) s += sinLerp(i * 512 * k & 32767) / k; saw_[i] = clampi(s / 72, -127, 127); s = sinLerp(i * 512) + sinLerp(i * 1024 & 32767) / 4 + sinLerp(i * 1536 & 32767) / 7; soft_[i] = clampi(s / 44, -127, 127); }
    { int e = 4096; for (int i = 0; i < 8192; i++) { int s = 0; for (int k = 1; k < 6; k++) s += (sinLerp(i * 524 * k & 32767) * (k == 1 ? 4096 : e * e / 4096 / k)) >> 12; pluck_[i] = clampi((s * e >> 12) / 60, -127, 127); if (!(i & 15)) e -= e >> 7; } }
    DC_FlushAll(); fifoSendValue32(FIFO_USER_01, (uint32_t)&sh); tune_init(); }
void sound_step(float dt) { if (!G.live) return; if (!(sh.ch[0].cnt & BIT(31))) { start(0, 2, 3000, 1, 60, 0, 0, 0, 0); start(1, 1, 24000, 1, 64, 0, 0, 0, 0); } static float rev; float top = P.mode == M_PLANE ? air_[P.plane].top : P.mode == M_BOAT ? boats_[P.boat].top : cars_[P.m].top, v = fabsf(P.v) / top, r = P.mode == M_CAR ? fmodf(v, .34f) * 2.2f + .12f + v * .2f : v * .8f + .1f; rev += (r - rev) * minf(1, dt * 7); int hum = P.mode == M_PLANE ? air_[P.plane].hum : P.mode == M_BOAT ? boats_[P.boat].hum : P.mode == M_CAR ? cars_[P.m].hum : 0; bool on = hum && G.room < 0 && !G.screen; ch[0].rate = (int)(hum * (.7f + rev * 1.5f) * 64); ch[0].vol = on ? (int)(7 + (P.gas != 0) * 7 + rev * 6) << 16 : 0; float wind = P.mode == M_PLANE ? minf(1, P.v / 90) : P.state == S_GLIDE ? .7f : 0; ch[1].vol = G.screen ? 0 : G.room >= 0 ? 2 << 16 : (int)((G.rain * 13 + wind * 16) * 65536); ch[1].rate = 21000 - (int)(wind * 9000) + (int)(fsin(G.t * .7f) * 1200); tune_step(dt); }
