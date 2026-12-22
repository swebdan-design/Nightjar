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
static const uint8_t *const veh[] = {veh0_bin, veh1_bin, veh2_bin, veh3_bin, veh4_bin, veh5_bin, veh6_bin, veh7_bin, veh8_bin, veh9_bin};
#define ROOM ((MODEL_BIG + 35) & ~31)
#define tmp_ (SPARE + SPARE_PAGE)
#define hero_ (tmp_ + ROOM)
#define luna_ (hero_ + ROOM)
#define craft_ (luna_ + 4096)
_Static_assert(SPARE_PAGE + 2 * ROOM + 4096 + PLANE_BIG + 64 < 44000 && LUNA_BIG < 4000, "the lent room is full");
void mesh_load(Mesh *m, const uint8_t *src, int n, void *tmp, void *out) {
    unpack(src, tmp, n); const uint16_t *h = tmp; uint16_t *o = out; m->nf = h[0]; m->nv = h[1]; m->np = h[2]; m->nc = h[3]; int N = m->nv * m->np * 3 + m->nf * 4; const uint8_t *lo = (const uint8_t *)tmp + 8, *hi = lo + N; m->v = (int16_t *)o; m->f = o + m->nv * m->np * 3; int at = 0;
    for (int q = 0; q < m->np; q++) for (int k = 0; k < 3; k++) { int l = 0; int16_t *d = m->v + q * m->nv * 3 + k; for (int i = 0; i < m->nv; i++, at++, d += 3) { l += (int16_t)(lo[at] | hi[at] << 8); *d = l; } }
    int l = 0; for (int i = 0; i < m->nf * 4; i++, at++) { l += (int16_t)(lo[at] | hi[at] << 8); m->f[i] = l; } const uint8_t *s = hi + N; uint8_t *d = (uint8_t *)(o + N); for (int i = 0; i < m->nf * 2 + m->nc * 8; i++) d[i] = s[i]; m->t = d; m->id = d + m->nf; m->ch = (int16_t *)(d + m->nf * 2);
}
const Mesh *mesh_vehicle(int k) { static Mesh m; static int have = -1; if (have != k) { mesh_load(&m, veh[k], veh_big[k], tmp_, hero_); have = k; } return &m; }
const Mesh *mesh_craft(int k) { static Mesh m; static int have = -1; if (have != k) { mesh_load(&m, veh[k], veh_big[k], tmp_, craft_); have = k; } return &m; }
const Mesh *mesh_luna(void) { static Mesh m; if (!m.v) mesh_load(&m, veh[M_LUNA], veh_big[M_LUNA], tmp_, luna_); return &m; }
