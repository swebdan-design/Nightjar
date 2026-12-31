// Packed models, unpacked when they are wanted. See model() in tools/bake.js.
#include "game.h"
#include "veh0_bin.h"
#include "veh1_bin.h"
#include "veh2_bin.h"
#include "veh3_bin.h"
#include "veh4_bin.h"
#include "veh5_bin.h"
#include "veh6_bin.h"
#include "veh7_bin.h"
#include "veh8_bin.h"
#include "veh9_bin.h"
#include "veh10_bin.h"
#include "veh11_bin.h"
#include "veh12_bin.h"
#include "veh13_bin.h"
#include "veh14_bin.h"
#include "veh15_bin.h"
static const uint8_t *const veh[] = {veh0_bin, veh1_bin, veh2_bin, veh3_bin, veh4_bin, veh5_bin, veh6_bin, veh7_bin, veh8_bin, veh9_bin, veh10_bin, veh11_bin, veh12_bin, veh13_bin, veh14_bin, veh15_bin};
#define ROOM ((MODEL_BIG + 35) & ~31)
#define tmp_ (SPARE + SPARE_PAGE)
#define hero_ (tmp_ + ROOM)
#define luna_ (hero_ + ROOM)
#define craft_ (luna_ + 4096)
#define more_ (craft_ + ((PLANE_BIG + 35) & ~31))
_Static_assert(SPARE_PAGE + 3 * ROOM + 4096 + PLANE_BIG + 128 < 44000 && LUNA_BIG < 4000, "the lent room is full");
void mesh_load(Mesh *m, const uint8_t *src, int n, void *tmp, void *out) {
    unpack(src, tmp, n); const uint16_t *h = tmp; uint16_t *o = out; m->nf = h[0]; m->nv = h[1]; m->np = h[2]; m->nc = h[3]; int N = m->nv * m->np * 3 + m->nf * 4; const uint8_t *lo = (const uint8_t *)tmp + 8, *hi = lo + N; m->v = (int16_t *)o; m->f = o + m->nv * m->np * 3; int at = 0;
    for (int q = 0; q < m->np; q++) for (int k = 0; k < 3; k++) { int l = 0; int16_t *d = m->v + q * m->nv * 3 + k; for (int i = 0; i < m->nv; i++, at++, d += 3) { l += (int16_t)(lo[at] | hi[at] << 8); *d = l; } }
    int l = 0; for (int i = 0; i < m->nf * 4; i++, at++) { l += (int16_t)(lo[at] | hi[at] << 8); m->f[i] = l; } const uint8_t *s = hi + N; uint8_t *d = (uint8_t *)(o + N); for (int i = 0; i < m->nf * 2 + m->nc * 8; i++) d[i] = s[i]; m->t = d; m->id = d + m->nf; m->ch = (int16_t *)(d + m->nf * 2);
}
// two of his vehicles can be in sight at once, so two are kept
const Mesh *mesh_vehicle(int k) { static Mesh m[2]; static int have[2] = {-1, -1}, last; int i = have[0] == k ? 0 : have[1] == k ? 1 : -1; if (i < 0) { i = !last; mesh_load(&m[i], veh[k], veh_big[k], tmp_, i ? more_ : hero_); have[i] = k; } last = i; return &m[i]; }
// the whole garage, for the hangar. Each face is marked by its size, so that what stands further off can be drawn with fewer: 32 small, 128 middling
static Mesh *all;
const Mesh *hang_mesh(int k) { return &all[k]; }
void hang_load(uint8_t *mem) {
    all = (Mesh *)mem; uint8_t *tmp = mem + 1024, *out = tmp + ROOM; for (int k = 0; k < M_LUNA; k++) { Mesh *m = &all[k]; mesh_load(m, veh[k], veh_big[k], tmp, out); out += (veh_big[k] + 35) & ~31;
        for (int i = 0; i < m->nf; i++) { float A = 0; const int16_t *p = m->v + m->f[i * 4] * 3; for (int e = 1; e < 3; e++) { const int16_t *q = m->v + m->f[i * 4 + e] * 3, *r = m->v + m->f[i * 4 + e + 1] * 3; float ux = q[0] - p[0], uy = q[1] - p[1], uz = q[2] - p[2], wx = r[0] - p[0], wy = r[1] - p[1], wz = r[2] - p[2], a = uy * wz - uz * wy, b = uz * wx - ux * wz, c = ux * wy - uy * wx; A += sqrtf(a * a + b * b + c * c); } A *= .5f / 65536; m->t[i] |= A < .3f ? 32 : A < .62f ? 128 : 0; } music_pump(); } }
const Mesh *mesh_boat(int k) { static Mesh m[N_BOAT]; uint32_t *room = city_boats(); if (!room[0]) { room[0] = 1; uint8_t *o = (uint8_t *)(room + 1); for (int i = 0; i < N_BOAT; i++) { int n = veh_big[V_BOATS + i]; mesh_load(&m[i], veh[V_BOATS + i], n, tmp_, o); o += (n + 7) & ~3; } } return &m[k]; }          // small, so all five are kept
const Mesh *mesh_craft(int k) { static Mesh m; static int have = -1; if (have != k) { mesh_load(&m, veh[k], veh_big[k], tmp_, craft_); have = k; } return &m; }
const Mesh *mesh_luna(void) { static Mesh m; if (!m.v) mesh_load(&m, veh[M_LUNA], veh_big[M_LUNA], tmp_, luna_); return &m; }
