// The island, block by block. Same hash and same numbers as the browser concept, so it is the same city.
#include "game.h"
#include <string.h>
#define NCELL 512
static Cell cache[NCELL];
static uint32_t stamp = 1;
void city_reset(void) { stamp++; }
// when the city is tuned the blocks change a few at a time, or a slider being dragged would rebuild every tower in sight on every frame.
// A block waiting its turn keeps its old shape, and a new setting waits until the last one has reached everything in view
static float tall_ = 1, thick_ = .92f; static int left_ = 20; static bool late_;
bool city_tune(float height, float density) {
    bool busy = late_, was = busy; late_ = false; left_ = 20; static bool wave; if (busy) { wave = true; return false; }
    if (tall_ != height || thick_ != density) { tall_ = height; thick_ = density; stamp++; wave = true; return true; } bool end = wave && !was; wave = false; return end; }
static bool lent;                                                   // while a place has the memory, no one may look a block up: it would write over the place
uint8_t *city_lend(void) { lent = true; return (uint8_t *)cache; }
void city_back(void) { lent = false; memset(cache, 0, sizeof cache); stamp++; }

int zone(int cx, int cz) {
    int z = imod(cz, LOOP);
    if ((cx >= -11 && cx < -7) || (cx >= 7 && cx < 11)) return Z_RIVER;
    if (cx < -11 || cx >= 11) return Z_BOROUGH;
    if (cx >= -2 && cx < 2 && z >= 34 && z < 46) return Z_PARK;
    return z < 9 ? Z_DOWNTOWN : z < 16 ? Z_VILLAGE : z < 34 ? Z_MIDTOWN : Z_UPTOWN;
}
static void part(Bld *b, int n, float a, float bz, float c, float d, float y0, float y1, int m, float dx, float dz) {
    Part *p = &b->p[b->np++]; *p = (Part){b->x + U(dx), b->z + U(dz), U(a), U(bz), U(c), U(d), U(y0), U(y1), n, m};
}
static void build(Bld *q, float x, float z, float w, float d, float h, int type) {
    q->x = U(x); q->z = U(z); q->w = U(w); q->d = U(d); q->h = U(h); q->type = type; q->np = 0;
#define BX(rx, rz, y0, y1, m) part(q, 4, rx, rz, rx, rz, y0, y1, m, 0, 0)
#define TP(rx, rz, y0, y1, m, k) part(q, 4, rx, rz, (rx) * (k), (rz) * (k), y0, y1, m, 0, 0)
    switch (type) {
    case 0: BX(w, d, 0, h * .5f, 0); BX(w * .78f, d * .78f, h * .5f, h * .74f, 0); BX(w * .52f, d * .54f, h * .74f, h * .93f, 0); BX(w * .3f, d * .3f, h * .93f, h, 1); break;
    case 1: BX(w, d, 0, h * .96f, 0); BX(w * 1.06f, d * 1.06f, h * .96f, h, 1);
        part(q, 4, 2.2f, 2.2f, 2.2f, 2.2f, h, h + 3, 1, w * .35f, d * .3f); part(q, 8, 2.8f, 2.8f, 2.8f, 2.8f, h + 3, h + 8, 1, w * .35f, d * .3f); part(q, 8, 3.1f, 3.1f, 0, 0, h + 8, h + 11, 1, w * .35f, d * .3f); break;
    case 2: BX(w * .95f, d * .95f, 0, h, M_GLASS); part(q, 4, w * .2f, d * .5f, w * .2f, d * .5f, h, h + 5, 1, w * .72f, 0); break;
    case 3: BX(w, d, 0, h * .66f, 0); for (int s = -1; s < 2; s += 2) { part(q, 4, w * .3f, d * .5f, w * .3f, d * .5f, h * .66f, h * .92f, 0, s * w * .62f, 0); part(q, 4, w * .2f, d * .3f, w * .08f, d * .12f, h * .92f, h * 1.06f, 2, s * w * .62f, 0); } break;
    case 4: BX(17, 13, 0, 34, 0); BX(13, 10, 34, 128, 0); BX(10, 8, 128, 146, 0); BX(6, 6, 146, 158, 1); part(q, 8, 3, 3, 2.6f, 2.6f, 158, 172, 2, 0, 0); part(q, 4, .9f, .9f, 0, 0, 172, 200, 1, 0, 0); break;
    case 5: BX(13, 13, 0, 50, 0); BX(9.5f, 9.5f, 50, 112, 0); TP(9.5f, 9.5f, 112, 122, 2, .82f); TP(7.8f, 7.8f, 122, 131, 1, .74f); TP(5.8f, 5.8f, 131, 139, 2, .66f); TP(3.8f, 3.8f, 139, 148, 1, .35f); TP(1.3f, 1.3f, 148, 180, 1, 0); break;
    case 7: part(q, 8, 30, 13.5f, 31, 14, 0, 14, 0, 0, 0); part(q, 8, 31.6f, 14.6f, 31.6f, 14.6f, 14, 16.5f, 2, 0, 0); part(q, 8, 31, 14, 25, 10, 16.5f, 20, 1, 0, 0); for (int i = 0; i < 4; i++) part(q, 4, .7f, .7f, 2.2f, .7f, 20, 36, i & 1 ? 1 : 1, i & 1 ? 20 : -20, i & 2 ? 6 : -6); break;      // the Roost
    case 8: part(q, 4, 1.5f, 1.5f, 1.1f, 1.1f, 0, 14, 1, -6.5f, 0); part(q, 4, 1.5f, 1.5f, 1.1f, 1.1f, 0, 14, 1, 6.5f, 0); part(q, 4, 8.5f, 1.4f, 8.5f, 1.4f, 14, 16, 1, 0, 0); part(q, 4, 5, .5f, 5, .5f, 11, 13.4f, 2, 0, 0); part(q, 3, 1.6f, 1.6f, 0, 0, 16, 21, 1, 0, 0); break;      // down to the Underspan
    case 9: BX(16, 9, 0, 9, 0); TP(17, 10, 9, 13, 1, .5f); part(q, 4, 1.4f, 1.4f, .9f, .9f, 0, 44, 1, 12, -12); part(q, 4, 5, .8f, 5, .8f, 42, 44, 2, 12, -12); break;      // the cable car
    default: part(q, 3, 11, 15, 11, 15, 0, 58, 0, 0, 0); part(q, 3, 12, 16.4f, 12, 16.4f, 58, 62, 1, 0, 0);
    }
}
Cell *cell(int cx, int cz) {
    static Cell none; if (lent) return &none;
    Cell *c = &cache[((uint32_t)cx * 31 + (uint32_t)cz) & (NCELL - 1)];
    if (c->cx == cx && c->cz == cz && c->stamp) { if (c->stamp == stamp) return c; if (left_ <= 0) { late_ = true; return c; } left_--; }
    c->stamp = stamp; c->cx = cx; c->cz = cz; c->n = 0;
    int n = zone(cx, cz), z = imod(cz, LOOP); float X = cx * AVE + AVE / 2, Z = cz * ST + ST / 2;
    if (n == Z_RIVER || n == Z_PARK) return c;
    int s = cx == -1 && z == 18 ? 4 : cx == 1 && z == 24 ? 5 : cx == 0 && z == 14 ? 6 : cx == -6 && z == 25 ? 7 : cx == 6 && z == 2 ? 8 : cx == -5 && z == 51 ? 9 : 0;
    if (s > 6) { build(&c->b[c->n++], X, Z, s == 7 ? 31 : s == 8 ? 8 : 16, s == 7 ? 14 : s == 8 ? 2 : 9, s == 7 ? 20 : s == 8 ? 15 : 44, s); return c; }
    if (s) { build(&c->b[c->n++], X, Z, s == 4 ? 17 : 13, s == 6 ? 15 : 13, s == 4 ? 158 : s == 5 ? 148 : 62, s); return c; }
    static const uint8_t tall[] = {0, 20, 0, 105, 26, 118, 48}, base[] = {0, 9, 0, 34, 14, 38, 26};
    for (int k = 0; k < 2; k++) {
        if (hashf(cx * 2 + k, z, 1) > thick_) continue;
        float r = hashf(cx * 2 + k, z, 2), h = (base[n] + r * r * tall[n]) * tall_;
        bool edge = z >= 33 && z <= 46 && (cx == -3 || cx == 2);
        int t = edge && h < 90 ? 3 : h < 46 ? 1 : hashf(cx, z, 5 + k) < .5f ? 2 : 0;
        build(&c->b[c->n++], X + (k ? 16 : -16), Z, 12.5f + hashf(cx, z, 3 + k) * 2.5f, 12 + hashf(cx, z, 7 + k) * 2, h, t);
    }
    return c;
}
int deck_near(float x, float z, float *cx, float *cz, float *hw) {
    if (fabsf(x) < 650 || fabsf(x) > 1150) return 0;
    int l = fl((z / ST - 2.5f) / LOOP + .5f); *cz = (l * LOOP + 2.5f) * ST; *cx = x < 0 ? -900 : 900; *hw = 220; return fabsf(z - *cz) < 60;
}
