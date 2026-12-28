// Coldwing: the mountain. The ground is worked out once, when he arrives, onto a grid of heights and tones; riding and drawing both read that grid.
// Three runs leave the top and meet at the lodge: Moonlight (left, wide, kickers and rolls), Timberline (middle, trees, logs, a cliff) and the Flume (right, a half pipe).
#pragma GCC optimize("Os")
#include "game.h"
#include <string.h>
Cold mtn;
#define DROP .34f
#define END ((float)COLD_END)
static float smf(float a, float b, float x) { x = clampf((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }
static float split(float z) { return smf(60, 260, z) * (1 - smf(END - 250, END - 50, z)); }
static float mid(int run, float z) { float s = split(z), m = 6 * sinf(z * .021f); return run == 0 ? -78 * s + m : run == 1 ? m * 1.2f : 80 * s + m * .6f; }
static const int16_t kick_at[][2] = {{0, 330}, {0, 620}, {0, 900}, {2, 1700}, {1, 1010}, {0, 1180}, {0, 1330}, {1, 1360}, {0, 1530}, {1, 1610}};        // run, how far down
#define N_KICK 10
static const int16_t log_at[N_LOG][3] = {{-3, 296, 316}, {5, 470, 494}, {-6, 596, 614}, {2, 872, 900}, {-4, 1090, 1118}, {4, 1180, 1212}, {-2, 1430, 1466}, {5, 1500, 1530}};
static float kx[N_KICK], logs[N_LOG][6];
static const float roll_at[] = {180, 470, 760, 1060, 1440};
static float grid(float x, float z) { float i = clampf((x + 144) / COLD_S, 0, COLD_X - 1.01f), j = clampf((z + 36) / COLD_S, 0, COLD_Z - 1.01f); int a = (int)i, b = (int)j; i -= a; j -= b; const int16_t *p = mtn.h + b * COLD_X + a; float t = p[0] + (p[1] - p[0]) * i, u = p[COLD_X] + (p[COLD_X + 1] - p[COLD_X]) * i; return (t + (u - t) * j) / 32; }
float cold_h(float x, float z) {
    if (!mtn.h) return 0; float h = grid(x, z); for (int k = 0; k < N_KICK; k++) { float d = z - kick_at[k][1]; if (d <= -11 || d > 0 || fabsf(x - kx[k]) > 4.5f) continue; h += d < -7 ? .1f + (d + 11) * .1f : d < -3.5f ? .5f + (d + 7) * .314f : 1.6f + (d + 3.5f) * .514f; } return h; }
void cold_load(void *mem) {
    uint8_t *m = mem; mtn = (Cold){0}; mtn.h = (int16_t *)m; m += COLD_X * COLD_Z * 2; mtn.t = m; m += COLD_X * COLD_Z; mtn.tree = (Tree *)(((uintptr_t)m + 3) & ~(uintptr_t)3); m = (uint8_t *)(mtn.tree + N_TREE); mtn.card = m; float sa[COLD_X], ca[COLD_X], sb[COLD_X], cb[COLD_X]; for (int i = 0; i < COLD_X; i++) { float x = i * COLD_S - 144; sa[i] = sinf(x * .02f); ca[i] = cosf(x * .02f); sb[i] = sinf(x * .19f); cb[i] = cosf(x * .19f); }
    for (int j = 0; j < COLD_Z; j++) { float z = j * COLD_S - 36, s = split(z), w = 1 - smf(1580, 1640, z), a = mid(0, z), b = mid(1, z), c = mid(2, z), r = 1.5f * smf(40, 70, z), s1 = sinf(z * .083f) * r, c1 = cosf(z * .083f) * r, s2 = sinf(z * .05f) * .8f, c2 = cosf(z * .05f) * .8f, base = -DROP * clampf(z, 0, END), pad = 0; w *= smf(280, 330, z) * 6.5f; for (int k = 0; k < 5; k++) { float d = fabsf(z - roll_at[k]); if (d < 15) pad += 1.6f + 1.6f * cosf(d * PI_F / 15); } float cliff = 5.5f * (1 - smf(699, 705, z)) * smf(560, 690, z) + 7 * (1 - smf(1279, 1285, z)) * smf(1140, 1270, z), wb = 24 - 11 * s, wc = 24 - s, flat = smf(0, 12, z); if (z > END) flat = 0;
        for (int i = 0; i < COLD_X; i++) { float x = i * COLD_S - 144, da = fabsf(x - a), db = fabsf(x - b), dc = fabsf(x - c), side = da - 24, q = db - wb, y = base; if (q < side) side = q; q = dc - wc; if (q < side) side = q; if (side > 0) { q = side * side * .03f; y += q > 24 ? 24 : q; } y += (s1 * ca[i] + c1 * sa[i] + sb[i] * c2 + cb[i] * s2) * flat; if (dc < 19 && w > 0) { q = dc / 19; y -= w * (1 - q * q * q); } if (da < 26 && pad > 0) y += pad * (1 - da / 26 * da / 26); if (db < 24 && cliff > 0) y += cliff * (1 - (db > 13 ? (db - 13) / 11 : 0)); mtn.h[j * COLD_X + i] = (int16_t)(y * 32); } }
    for (int j = 0; j < COLD_Z; j++) for (int i = 0; i < COLD_X; i++) { const int16_t *p = mtn.h + j * COLD_X + i; int a = i ? -1 : 0, b = i < COLD_X - 1, c = j ? -COLD_X : 0, d = j < COLD_Z - 1 ? COLD_X : 0; float gx = (p[b] - p[a]) / (32.0f * COLD_S * (b - a)), gz = (p[d] - p[c]) / (32.0f * COLD_S * ((d > 0) + (c < 0))), l = (.62f * gx + .62f - .48f * gz) / sqrtf(1 + gx * gx + gz * gz); int v = (int)((l * 340 - 48) / 8) + (H16(i, j, 6) >> 14) - 1 - (j & 1) * 2; mtn.t[j * COLD_X + i] = v > 31 ? 31 : v < 6 ? 6 : v; }
    int n = 0; for (int i = 0; i < 800 && n < N_TREE; i++) { float z = 26 + i * 2.3f + (H16(i, 5, 3) & 7) * .4f, x = 0, best_ = 0; for (int k = 0; k < 2; k++) { x = (H16(i, k, 9) * 276 >> 16) - 138; float s = fabsf(x - mid(0, z)) - 26, q = fabsf(x - mid(1, z)) - 24 + 10 * split(z), r = fabsf(x - mid(2, z)) - 26; if (q < s) s = q; if (r < s) s = r; best_ = s; if (s > 0) break; } if (best_ <= 0) continue; mtn.tree[n++] = (Tree){(int16_t)(x * 32), (int16_t)(z * 16), (int16_t)((grid(x, z) - 1) * 32), 8 + (H16(i, 7, 1) * 7 >> 16), i % 3}; } mtn.n = n;
    for (int k = 0; k < N_KICK; k++) kx[k] = kick_at[k][0] == 1 ? 0 : mid(kick_at[k][0], kick_at[k][1]); for (int k = 0; k < N_KICK; k++) { mtn.kick[k][0] = kx[k]; mtn.kick[k][1] = kick_at[k][1]; }
    for (int k = 0; k < N_LOG; k++) { float *l = logs[k], x = log_at[k][0] + mid(1, log_at[k][1]) * 1; l[0] = l[3] = x; l[2] = log_at[k][1]; l[5] = log_at[k][2]; l[1] = grid(x, l[2]) + 1.1f; l[4] = grid(x, l[5]) + 1.1f; }
    static const int16_t owl[3][3] = {{0, 646, 16}, {1, 1070, 11}, {2, 1420, 25}}; for (int k = 0; k < 3; k++) { mtn.owl[k][0] = mid(owl[k][0], owl[k][1]) + owl[k][2]; mtn.owl[k][2] = owl[k][1]; mtn.owl[k][1] = grid(mtn.owl[k][0], mtn.owl[k][2]); } mtn.front = -80; mtn.ready = true;
}
bool cold_ready(void) { return true; }
int cold_rails(const float (**R)[6]) { *R = logs; return N_LOG; }
const float *cold_log(int k) { return logs[k]; }
bool cold_walls(float *x, float *z) { float X = clampf(*x, -138, 138), Z = clampf(*z, -21, END + 45); bool hit = X != *x || Z != *z; *x = X; *z = Z; return hit; }
static void cable_car(void) { rider_reset(); postcards(); }
void cold_start(float *x, float *z, float *yaw) { *x = 4; *z = -6; *yaw = 0; }
bool cold_tree(float x, float y, float z) {                         // has he hit one? They are in order down the hill
    int a = 0, b = mtn.n, X = (int)(x * 32), Z = (int)(z * 16); while (a < b) { int m = (a + b) >> 1; if (mtn.tree[m].z < Z - 24) a = m + 1; else b = m; } for (; a < mtn.n && mtn.tree[a].z < Z + 24; a++) { const Tree *t = &mtn.tree[a]; int d = t->x - X; if (d < 38 && d > -38 && y < t->y / 32.0f + t->s) return true; } return false; }
void cold_clear(float *x, float z) {                                // out of the trees, toward the nearest run
    float to = 0, d = 1e9f; for (int k = 0; k < 3; k++) { float m = mid(k, z), q = fabsf(*x - m); if (q < d) { d = q; to = m; } } for (int i = 0; i < 90 && (cold_tree(*x, cold_h(*x, z), z) || cold_tree(*x, cold_h(*x, z), z + 4)); i++) *x += *x < to ? 1.5f : -1.5f; }
void cold_step(float dt) {
    Cold *c = &mtn; Rider *r = &rd; float x = r->on ? r->x : g.p.x, y = r->on ? r->y : g.p.y, z = r->on ? r->z : g.p.z; if (c->flash > 0) c->flash--;
    // the bell. Ring it, and the mountain comes down after him
    if (!c->rung && (x - BELL_X) * (x - BELL_X) + (z - BELL_Z) * (z - BELL_Z) < 6) { c->rung = true; c->wait = 3.2f; c->front = -90; c->speed = 26; r->say = "The bell! Go!"; r->sayt = 2.5f; g.p.say = r->say; g.p.sayt = 2.5f; sfx(SFX_CRASH); music_note(8); }
    if (c->rung && c->wait > 0) { c->wait -= dt; if (c->wait <= 0) sfx(SFX_LAUNCH); }
    else if (c->rung) { float gap = z - c->front, v = gap > 170 ? 60 : c->speed; c->speed += (51 - c->speed) * .12f * dt; c->front += v * dt; if (gap < 1 && r->state != R_CRASH && z < END - 10) { c->rung = false; c->front = -90; c->buried = true; if (r->on) rider_crash("Buried!"); else { g.p.say = "Buried!"; g.p.sayt = 2; rider_reset(); g.p.x = 0; g.p.z = -15; g.p.y = cold_h(0, -15); } } if (c->front > END - 10) { c->rung = false; c->front = -90; if (z > END - 15 && r->on) rider_score("Outran it", 1000); } }
    if (!r->on) return; if (c->buried && r->state == R_CRASH && r->t > 1.2f) { c->buried = false; rider_reset(); return; }
    if (r->state != R_CRASH && r->state != R_GRIND && cold_tree(x, y, z)) { rider_crash("Off!"); return; }
    if (z < 14) { r->lap = 0; r->clock = false; } else if (z < END - 10) { r->clock = true; r->lap += dt; c->low = z < c->low ? z : c->low; } else if (r->clock) { r->clock = false; r->lastlap = r->lap; if (r->started && (!best[3].lap || r->lap < best[3].lap)) { best[3].lap = r->lap; r->say = "Fastest run!"; r->sayt = 2.5f; } r->started = false; } if (z < 14) r->started = true;
    if (z > END + 35 && r->state == R_GROUND) { rider_bank(); shut_go(0, 3, 0, .4f, cable_car); }                          // the cable car takes him back up
    // an owl with a camera takes any trick done close to it
    int tr = r->mult; if (tr > c->tricks) for (int k = 0; k < 3; k++) { float dx = x - c->owl[k][0], dz = z - c->owl[k][2]; if (!(c->took >> k & 1) && dx * dx + dz * dz < 1500) { c->took |= 1 << k; c->shoot = k + 1; r->say = "Flash! Postcard taken"; r->sayt = 2.5f; } } c->tricks = tr;
}
void cold_map(void (*line)(int, int, int, int, int), int light, int hot, int dim) {      // drawn the way ski hills draw it: down is down
    static uint8_t px[3][28]; static bool made; if (!made) { made = true; for (int k = 0; k < 3; k++) for (int i = 0; i < 28; i++) px[k][i] = 67 + (int)(mid(k, i * 70) * .36f); }
    for (int k = 0; k < 3; k++) for (int i = 0; i < 27; i++) if (k != 1 || i & 1) line(px[k][i], 16 + i * 4, px[k][i + 1], 20 + i * 4, light); for (int k = 0; k < N_KICK; k++) { int X = 67 + (int)(mtn.kick[k][0] * .36f), Y = 16 + (int)(kick_at[k][1] * .0563f); line(X - 3, Y, X + 3, Y, hot); } for (int k = 0; k < 3; k++) { int X = 67 + (int)(mtn.owl[k][0] * .36f), Y = 16 + (int)(mtn.owl[k][2] * .0563f), c = mtn.took >> k & 1 ? dim : light; line(X - 2, Y - 2, X + 2, Y + 2, c); line(X + 2, Y - 2, X - 2, Y + 2, c); }
    if (mtn.rung && mtn.front > 0) { int Y = 16 + (int)(mtn.front * .0563f); line(12, Y, 122, Y, hot); line(12, Y - 1, 122, Y - 1, light); } }
