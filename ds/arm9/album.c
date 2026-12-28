// The album: fourteen songs, all ambient; three have a quiet slow beat, the others only the far timpani. A song is a seed for the composer, a full set of synth settings and a short written theme.
#pragma GCC optimize("Os")
#include "game.h"
#include <string.h>
#define T_ 0x80
static const Song songs[N_SONG] = {
    // sounds: pad lead bass drums arp | key mode style drone | sliders in percent | theme
    {"Vigil", 1982, {0, 0, 0, 0, 0}, 2, -1, 0, 0, {{50, 50, 50, 70}, {20, 50, 50, 0}, {50, 50, 50, 70}, {60, 0, 50, 70}, {33, 50, 50, 50}, {33, 55, 62, 85}, {35, 55, 40, 50}}, {0}, 0, 0, 0},
    {"Contrail", 7301, {1, 1, 2, 0, 0}, 9, 1, 3, 0, {{42, 70, 72, 74}, {26, 62, 45, 22}, {60, 60, 60, 66}, {30, 0, 40, 45}, {33, 50, 50, 50}, {12, 35, 55, 45}, {55, 30, 40, 42}}, {5, T_ | 5, 0, 4, 3, T_ | 3, 0, 0, 1, T_ | 1, 2, 3, 2, T_ | 2, T_ | 2, 0}, 2, 1, 1},
    {"Grapnel", 4090, {0, 2, 1, 1, 0}, 4, 2, 2, 0, {{50, 58, 60, 74}, {22, 20, 40, 46}, {30, 30, 40, 74}, {25, 15, 40, 34}, {50, 40, 40, 42}, {24, 60, 55, 60}, {40, 60, 60, 54}}, {0}, 0, 0, 0},
    {"Cavern", 616, {2, 1, 2, 0, 2}, 7, 4, 4, 1, {{45, 66, 75, 72}, {26, 60, 40, 9}, {60, 50, 66, 64}, {20, 0, 30, 40}, {15, 60, 72, 26}, {8, 30, 60, 40}, {30, 28, 30, 46}}, {8, T_ | 8, 7, 5, 0, 0, 4, 5, 3, T_ | 3, T_ | 3, 0, 0, 0, 0, 0}, 2, 1, 1},
    {"Belfry", 2551, {2, 1, 0, 0, 2}, 5, 10, 1, 0, {{60, 55, 65, 70}, {32, 45, 40, 48}, {50, 50, 50, 55}, {35, 0, 60, 36}, {33, 66, 66, 28}, {20, 45, 40, 50}, {15, 50, 65, 60}}, {0}, 0, 0, 0},
    {"Rogue", 8812, {0, 2, 1, 1, 0}, 0, 3, 2, 0, {{42, 55, 55, 74}, {20, 10, 30, 24}, {25, 20, 35, 80}, {22, 10, 30, 36}, {33, 50, 50, 50}, {26, 70, 50, 55}, {60, 65, 70, 48}}, {1, 0, 1, 2, 0, 1, 0, 0, 1, 0, 1, 4, 0, 3, 2, 0}, 0, 0, 1},
    {"Altitude", 3377, {1, 0, 0, 0, 0}, 11, 5, 1, 0, {{58, 72, 70, 82}, {20, 60, 62, 19}, {55, 60, 60, 62}, {40, 0, 40, 50}, {33, 50, 50, 50}, {20, 45, 70, 75}, {25, 45, 45, 58}}, {3, T_ | 3, T_ | 3, 4, 5, T_ | 5, 8, T_ | 8, 7, T_ | 7, 5, T_ | 5, 4, T_ | 4, T_ | 4, 0}, 0, 1, 1},
    {"Gargoyle", 5120, {1, 2, 2, 0, 0}, 6, 6, 3, 0, {{38, 55, 55, 62}, {18, 40, 60, 34}, {40, 60, 50, 78}, {35, 0, 25, 52}, {66, 30, 40, 40}, {14, 50, 66, 55}, {66, 58, 55, 40}}, {0}, 0, 0, 0},
    {"Afterburner", 9423, {0, 0, 1, 1, 2}, 2, 1, 1, 2, {{50, 55, 58, 78}, {20, 45, 50, 23}, {28, 25, 38, 74}, {28, 0, 45, 38}, {50, 66, 60, 24}, {36, 62, 58, 70}, {35, 70, 60, 58}}, {1, 0, 3, 0, 5, T_ | 5, 4, 3, 4, T_ | 4, 0, 2, 3, T_ | 3, T_ | 3, 0}, 0, 1, 1},
    {"Tailwind", 1207, {0, 1, 0, 0, 0}, 9, 9, 1, 0, {{62, 62, 65, 82}, {28, 50, 45, 17}, {50, 50, 55, 66}, {45, 0, 45, 52}, {33, 66, 60, 44}, {24, 50, 45, 70}, {12, 45, 40, 64}}, {1, T_ | 1, 3, 5, T_ | 5, 6, T_ | 6, 5, 8, T_ | 8, T_ | 8, 6, 5, T_ | 5, T_ | 5, 0}, 4, 1, 1},
    // one for each place, and one for the airship
    {"Redline", 6607, {2, 0, 1, 1, 1}, 4, 1, 2, 0, {{40, 52, 55, 70}, {18, 30, 40, 40}, {30, 25, 40, 76}, {24, 10, 35, 36}, {60, 55, 50, 44}, {30, 66, 52, 60}, {50, 66, 62, 52}}, {1, 0, 5, 0, 4, T_ | 4, 3, 0, 1, 0, 6, 0, 5, T_ | 5, T_ | 5, 0}, 0, 0, 1},
    {"Undercroft", 2904, {1, 2, 2, 0, 0}, 9, 4, 3, 0, {{44, 58, 60, 68}, {18, 38, 50, 12}, {44, 50, 48, 74}, {28, 5, 30, 40}, {50, 45, 45, 42}, {18, 52, 58, 56}, {55, 50, 50, 46}}, {8, 0, 7, 5, T_ | 5, 0, 4, 0, 5, T_ | 5, 3, 0, 1, T_ | 1, T_ | 1, 0}, 2, 0, 1},
    {"Whiteout", 5813, {2, 1, 0, 0, 2}, 7, 5, 1, 0, {{66, 70, 74, 80}, {28, 58, 56, 18}, {56, 58, 60, 56}, {42, 0, 50, 44}, {25, 66, 70, 32}, {12, 38, 62, 58}, {18, 40, 50, 60}}, {5, T_ | 5, T_ | 5, 8, 7, T_ | 7, 5, T_ | 5, 3, T_ | 3, T_ | 3, 4, 5, T_ | 5, T_ | 5, 0}, 1, 1, 1},
    {"Silkwing", 4471, {0, 1, 1, 0, 2}, 2, 9, 0, 0, {{60, 60, 68, 80}, {28, 54, 48, 15}, {52, 48, 52, 68}, {48, 0, 45, 46}, {20, 60, 66, 30}, {20, 44, 55, 66}, {22, 42, 44, 56}}, {1, T_ | 1, 5, T_ | 5, 6, 5, 3, T_ | 3, 2, T_ | 2, 3, 5, 1, T_ | 1, T_ | 1, 0}, 4, 1, 1},
};
#define LONG_SONG 170.0f
const char *song_name(int i) { return songs[i].name; }
const uint8_t *song_theme(void) { return g.song >= 0 && songs[g.song].has_theme ? songs[g.song].theme : 0; }
int song_theme_sound(void) { return g.song >= 0 ? songs[g.song].sound_theme : 0; }
bool song_theme_slow(void) { return g.song >= 0 && songs[g.song].slow; }
void song_play(int i) {
    i = imod(i, N_SONG); const Song *s = &songs[i]; Synth *y = &g.syn; g.song = i; g.songt = 0; memcpy(y->sound, s->sound, 5); y->key = s->key; y->mode = s->mode; y->style = s->style; y->drone = s->drone;
    for (int t = 0; t < N_TAB; t++) for (int k = 0; k < 4; k++) y->v[t][k] = s->v[t][k] / 100.0f; music_set_seed(s->seed);
}
void album_step(float dt) { if (g.song < 0) return; g.songt += dt; if (g.roll_on && g.songt > LONG_SONG) song_play(g.song + 1); }

// ---- your own songs: four places, and everything is kept on the card
#include <fat.h>
#include <stdio.h>
#include <string.h>
typedef struct { uint32_t magic, size; Slot now, slot[N_SLOT]; Opts o; int32_t tint, song, roll_on; uint32_t sum; } Save;
typedef struct { uint32_t magic; uint8_t found[12], mine, pad[3]; uint32_t sum; } Tail;                         // vehicles, after the older part, so an older save still loads and an older game still reads this one
static Slot slots[N_SLOT]; static uint32_t last_sum; static bool card; static const char file_[] = "/nightjar.sav", tmp_[] = "/nightjar.new";
// the course and the mountain were longer from the second kind on, so times from the first are let go
typedef struct { uint32_t magic; PlaceBest best[4]; uint32_t sum; } Tail2;                                                   // records, after that
static Tail2 tail2(void) { Tail2 t = {.magic = 0x32545342}; memcpy(t.best, best, sizeof best); t.sum = 2166136261u; for (unsigned i = 0; i < offsetof(Tail2, sum); i++) t.sum = (t.sum ^ ((uint8_t *)&t)[i]) * 16777619u; return t; }
// an owl's picture, as a file any computer can open: postcard1.bmp to postcard3.bmp

void postcard_write(int k, const uint8_t *b) {
    if (!card) return; char n[24]; snprintf(n, sizeof n, "postcard%d.bmp", k + 1); FILE *f = fopen(n, "wb"); if (!f) return; static const uint8_t h[62] = {'B', 'M', 0x3E, 0x18, 0, 0, 0, 0, 0, 0, 62, 0, 0, 0, 40, 0, 0, 0, 0, 1, 0, 0, 192, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0x18, 0, 0, 0x13, 0x0B, 0, 0, 0x13, 0x0B, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 26, 26, 26, 0, 204, 220, 228, 0};
    fwrite(h, 1, 62, f); for (int y = 191; y >= 0; y--) fwrite(b + y * 32, 1, 32, f); fclose(f); }
static Tail tail(void) { Tail t = {.magic = 0x54454C46}; for (int i = 0; i < N_VEH; i++) t.found[i] = g.fleet[i].found; t.mine = g.mine; t.sum = 2166136261u; for (unsigned i = 0; i < offsetof(Tail, sum); i++) t.sum = (t.sum ^ ((uint8_t *)&t)[i]) * 16777619u; return t; }
static uint32_t sum_of(const Save *s) { const uint8_t *p = (const uint8_t *)s; uint32_t h = 2166136261u; for (unsigned i = 0; i < offsetof(Save, sum); i++) h = (h ^ p[i]) * 16777619u; return h; }
static void grab(Slot *s) { memset(s, 0, sizeof *s); s->used = 1; s->seed = music_seed(); memcpy(&s->syn, &g.syn, sizeof(Synth)); memcpy(&s->seq, &g.seq, sizeof(Seq)); }
static void fill(Save *s) { memset(s, 0, sizeof *s); s->magic = 0x524A544E; s->size = sizeof *s; grab(&s->now); memcpy(s->slot, slots, sizeof slots); memcpy(&s->o, &g.o, sizeof(Opts)); s->tint = g.tint; s->song = g.song; s->roll_on = g.roll_on; s->sum = sum_of(s); }
// the leads were first made much louder and brighter; a save that still holds a song's old lead, untouched, takes the soft one
static void soften(void) { static const uint8_t was[N_SONG][2] = {{50, 70}, {40, 70}, {55, 62}, {50, 62}, {55, 55}, {45, 58}, {58, 74}, {42, 56}, {62, 74}, {60, 66}, {48, 62}, {44, 58}, {60, 64}, {56, 66}}; if (g.song < 0) return; float *v = g.syn.v[TAB_LEAD]; const uint8_t *w = was[g.song], *n = songs[g.song].v[TAB_LEAD]; if (fabsf(v[0] - w[0] / 100.0f) < .001f && fabsf(v[3] - w[1] / 100.0f) < .001f) { v[0] = n[0] / 100.0f; v[3] = n[3] / 100.0f; } }
static bool sane(Slot *s) { Synth *y = &s->syn; Seq *q = &s->seq; if (!s->used) return true; for (int i = 0; i < 5; i++) if (y->sound[i] > 2) return false; for (int i = 0; i < N_TAB; i++) for (int k = 0; k < 4; k++) if (!(y->v[i][k] >= 0 && y->v[i][k] <= 1)) return false;
    for (int i = 0; i < 64; i++) if ((q->n[i / 16][i % 16] & 15) > 8) return false; return y->key >= 0 && y->key < 12 && y->mode >= -1 && y->mode < 12 && y->style < 5 && y->drone < 3 && q->sound < N_VOX && q->oct < 3 && q->cur < 4 && (q->bars == 1 || q->bars == 2 || q->bars == 4); }
void save_init(void) {
    card = fatInitDefault(); if (!card) return; static Save s; bool ok = false; for (int t = 0; t < 2 && !ok; t++) { FILE *f = fopen(t ? tmp_ : file_, "rb"); if (!f) continue; ok = fread(&s, 1, sizeof s, f) == sizeof s && s.magic == 0x524A544E && s.size == sizeof s && s.sum == sum_of(&s) && sane(&s.now); for (int i = 0; i < N_SLOT; i++) ok = ok && sane(&s.slot[i]); Tail w; if (ok && fread(&w, 1, sizeof w, f) == sizeof w && w.magic == 0x54454C46) { uint32_t h = 2166136261u; for (unsigned i = 0; i < offsetof(Tail, sum); i++) h = (h ^ ((uint8_t *)&w)[i]) * 16777619u; if (h == w.sum) { for (int i = 1; i < N_VEH; i++) g.fleet[i].found = w.found[i] == 1; if (w.mine < N_VEH && g.fleet[w.mine].found) g.mine = w.mine; } Tail2 u; if (fread(&u, 1, sizeof u, f) == sizeof u && (u.magic == 0x54534542 || u.magic == 0x32545342)) { h = 2166136261u; for (unsigned i = 0; i < offsetof(Tail2, sum); i++) h = (h ^ ((uint8_t *)&u)[i]) * 16777619u; if (h == u.sum) { memcpy(best, u.best, sizeof best); if (u.magic == 0x54534542) best[1].lap = best[3].lap = 0; } } } fclose(f); } if (!ok) return;
    memcpy(&g.syn, &s.now.syn, sizeof(Synth)); memcpy(&g.seq, &s.now.seq, sizeof(Seq)); music_set_seed(s.now.seed); memcpy(slots, s.slot, sizeof slots); memcpy(&g.o, &s.o, sizeof(Opts)); g.tint = imod(s.tint, 5); set_tint(g.tint); g.song = s.song < N_SONG && s.song >= -1 ? s.song : 0; g.roll_on = s.roll_on; soften(); last_sum = s.sum ^ tail().sum ^ tail2().sum;
}
void save_now(void) {                                                             // written to a second file first, so a power cut cannot lose the old one
    if (!card) return; static Save s; fill(&s); Tail w = tail(); Tail2 u = tail2(); if ((s.sum ^ w.sum ^ u.sum) == last_sum) return; FILE *f = fopen(tmp_, "wb"); if (!f) return; bool ok = fwrite(&s, 1, sizeof s, f) == sizeof s && fwrite(&w, 1, sizeof w, f) == sizeof w && fwrite(&u, 1, sizeof u, f) == sizeof u; ok = !fclose(f) && ok; if (!ok) return; remove(file_); if (!rename(tmp_, file_)) last_sum = s.sum ^ w.sum ^ u.sum;
}
bool slot_used(int i) { return slots[i].used; }
void slot_save(int i) { grab(&slots[i]); g.song = -1; save_now(); }
void slot_load(int i) { if (!slots[i].used) return; memcpy(&g.syn, &slots[i].syn, sizeof(Synth)); memcpy(&g.seq, &slots[i].seq, sizeof(Seq)); music_set_seed(slots[i].seed); g.song = -1; }
