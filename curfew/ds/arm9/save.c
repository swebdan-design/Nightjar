// Bells, pages, streets walked and settings, kept on the card. Written to a second file first, so a power cut cannot lose the old one
#include "game.h"
#include <stdio.h>
#include <fat.h>
#define MAGIC 0x55464E4A
typedef struct { uint32_t magic, sum, done, seen[3]; int32_t ink, sound, wrecks, downed; uint8_t rung[8]; } Save;
static bool card; static const char *const file_ = "/nightjar-curfew.sav", *const tmp_ = "/nightjar-curfew.tmp";
static uint32_t sum_of(const Save *s) { uint32_t h = 2166136261u; const uint8_t *q = (const uint8_t *)&s->done; for (unsigned i = 0; i < sizeof *s - 8; i++) h = (h ^ q[i]) * 16777619u; return h; }
void save_init(void) { card = fatInitDefault(); if (!card) return; for (int t = 0; t < 2; t++) { Save s; FILE *f = fopen(t ? tmp_ : file_, "rb"); if (!f) continue; bool ok = fread(&s, 1, sizeof s, f) == sizeof s && s.magic == MAGIC && s.sum == sum_of(&s); fclose(f); if (!ok) continue; G.done = s.done & 0xFFFFFF; memcpy(G.seen, s.seen, 12); G.wrecks = s.wrecks; G.downed = s.downed; sound_on = s.sound; G.bells = 0; for (int i = 0; i < 7; i++) if ((G.rung[i] = s.rung[i] & 1)) { G.bells++; for (int l = 0; l < N_LAMP; l++) if (lamps[l].id == bells[i].par) lamp_on[l] = 1; } set_ink((unsigned)s.ink % 5); return; } }
void save_now(void) { if (!card || !G.live) return; Save s = {MAGIC, 0, G.done, {G.seen[0], G.seen[1], G.seen[2]}, G.ink, sound_on, G.wrecks, G.downed, {0}}; memcpy(s.rung, G.rung, 7); s.sum = sum_of(&s); FILE *f = fopen(tmp_, "wb"); if (!f) return; bool ok = fwrite(&s, 1, sizeof s, f) == sizeof s; ok = !fclose(f) && ok; if (ok) { remove(file_); rename(tmp_, file_); } }
