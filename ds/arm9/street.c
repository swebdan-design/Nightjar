// Street life: traffic, pedestrians, birds, steam. People and birds are pure functions of place and time; only traffic keeps state.
#include "game.h"
#pragma GCC optimize("Os")
Car cars[N_CAR]; Person folk[N_FOLK]; int n_folk; static uint32_t seed = 9; static bool cold = true;
static float rnd(void) { seed = seed * 1664525u + 1013904223u; return (seed >> 16) * (1.0f / 65536); }
static float mn(float a, float b) { return a < b ? a : b; }

// lights: a 15 second cycle, 9 green, rolling up each avenue as a wave
bool light_red(int ave, int j) { float p = (g.t + j * 1.7f + ave * 3) * (1 / 15.0f); return p - fl(p) > .6f; }
static float mxz(float a) { return a > 0 ? a : 0; }
float car_x(const Car *c) { return c->ave * AVE + c->dir * (c->lane ? 6.4f : 2.2f) + c->off; }
static bool cz_ok(const Car *c, const Ride *r) { return fabsf(car_x(c) - r->x) < 7 && fabsf(c->z - r->z) < 50; }
// ---- street furniture that breaks: lamp posts with their traffic lights, and the food carts
Wreck wreck[N_WRECK]; static int wreck_i;
const Wreck *wrecked(int kind, int i, int j, int d) { for (int k = 0; k < N_WRECK; k++) { const Wreck *w = &wreck[k]; if (w->on && w->i == i && w->j == j && w->kind == kind && (kind || w->d == d)) return w; } return 0; }
bool cart_at(int i, int j, int *d) { int h = H16(i, j, 81); *d = h & 1 ? 1 : -1; return h > FR(.86) && i > -7 && i < 7 && zone(*d < 0 ? i - 1 : i, j) != Z_RIVER; }
int street_hit(float *x, float *z, float r, float vx, float vz) {   // 0 missed, 1 knocked it down, 2 too slow for that: it held, and he is pushed back
    int i = fl(*x / AVE + .5f), n = 0; if (i < -6 || i > 6) return 0; float off = *x - i * AVE; int d = off < 0 ? -1 : 1, j = fl(*z / ST);
    for (int kind = 0; kind < 2; kind++) { float X, Z; int e = d; if (kind) { if (!cart_at(i, j, &e) || e != d) continue; X = i * AVE + d * 17.5f; Z = j * ST + 34; } else { if (zone(d < 0 ? i - 1 : i, j) == Z_RIVER) continue; X = i * AVE + d * 13.1f; Z = j * ST + 13; }
        float dx = *x - X, dz = *z - Z, R = r + (kind ? 1.4f : .3f), D = dx * dx + dz * dz; if (D >= R * R || wrecked(kind, i, j, d)) continue; if (vx * vx + vz * vz > 64) { wreck[wreck_i] = (Wreck){true, kind, d, i, j, X, Z, vx, vz, g.t}; wreck_i = (wreck_i + 1) % N_WRECK; n = 1; continue; }
        D = sqrtf(D); if (D < .01f) { D = 1; dx = 1; } *x = X + dx / D * R; *z = Z + dz / D * R; if (!n) n = 2; } return n; }
// would a patrol car there be inside another car, or his
__attribute__((noinline, optimize("Os"))) bool cop_hits(int i, float X, float z) { const Ride *r = &g.ride; if (!r->drop && r->y < 3 && fabsf(r->z - z) < 8 && fabsf(r->x - X) < 3.4f) return true; for (int k = 0; k < N_CAR; k++) if (k != i && cars[k].on && fabsf(cars[k].z - z) < 7 && fabsf(car_x(&cars[k]) - X) < 3) return true; return false; }
void traffic(float dt_, float px, float pz) { static int odd; odd ^= 1;
    for (int k = 0; k < N_WRECK; k++) if (wreck[k].on && (fabsf(wreck[k].z - pz) > 270 || fabsf(wreck[k].x - px) > 330)) wreck[k].on = false;        // mended once he is well away
    static float lx, lz; if (fabsf(px - lx) > 60 || fabsf(pz - lz) > 60) { cold = true; for (int i = 0; i < N_CAR; i++) cars[i].on = false; } lx = px; lz = pz; int cx = fl(px / AVE);
    const Ride *r = &g.ride; float turn = fabsf(sinf(r->yaw)), rw = 2.9f + turn * 4 + (g.p.on && g.p.state == P_DRIVE && fabsf(r->f) > 25), rl = 6 - turn * 4; int rx = U(r->x), rz = U(r->z), rw_ = U(rw);
    for (int i = 0; i < N_CAR; i++) { Car *c = &cars[i]; float dt = dt_; if (c->on && !c->cop && fabsf(c->z - pz) > 130) { if ((i & 1) == odd) continue; dt *= 2; }          // far off, every second frame is plenty
        if (c->on && (fabsf(c->z - pz) > 236 || fabsf(c->ave * AVE - px) > 262)) c->on = false;
        if (i >= 15 && nt.cur == JOB_RIDE) { if (!c->on) continue; if (!c->cop && fabsf(c->z - pz) > 150) { c->on = false; continue; } }          // the getaway gets a clearer road
        if (!c->on) { Car n = {.on = true, .ave = rnd() < .75f ? cx + (int)(rnd() * 2) : cx - 1 + (int)(rnd() * 4), .dir = rnd() < .5f ? -1 : 1, .lane = rnd() < .5f}; if (n.ave < -6 || n.ave > 6) continue; float r = rnd(); n.type = r < .45f ? 0 : r < .75f ? 1 : r < .9f ? 2 : 3; if (n.type == 3) n.lane = 1; n.z = cold ? pz + (rnd() - .5f) * 440 : pz + (rnd() < .5f ? -1 : 1) * (222 + rnd() * 12); n.v = 12; bool ok = true; for (int k = 0; k < N_CAR; k++) if (cars[k].on && cars[k].ave == n.ave && cars[k].dir == n.dir && cars[k].lane == n.lane && fabsf(cars[k].z - n.z) < 24) ok = false; if (ok) *c = n; continue; }
        if (c->cop) {                                             // a patrol car: down the kerb side, past the lights, and it pulls in ahead of him or turns after him
            bool in = cop_hits(i, car_x(c), c->z); float q = (pz - c->z) * c->dir; if (q < -34) { float X = car_x(c); c->dir = -c->dir; c->off += X - car_x(c); c->v = 4; } float was = c->off; c->off += clampf(c->dir * 4.0f - c->off, -13 * dt, 13 * dt); if (!in && cop_hits(i, car_x(c), c->z)) c->off = was; float v = q > -9 ? 38 : 0, X = car_x(c), room = 90; for (int k = 0; k < N_CAR; k++) if (k != i && cars[k].on) { float e = (cars[k].z - c->z) * c->dir; if ((e > 0 || (e == 0 && k < i)) && e - 11 < room && fabsf(car_x(&cars[k]) - X) < 3.2f) room = e - 11; } if (g.p.on && g.p.state == P_DRIVE && fabsf(r->x - X) < 4.5f && !r->drop) { float e = (r->z - c->z) * c->dir; if (e > 0) room = mn(room, e - 13); } v = mn(v, mxz(room * 1.6f)); c->v += clampf(v - c->v, -48 * dt, 20 * dt); was = c->z; c->z += c->dir * c->v * dt; if (!in && cop_hits(i, car_x(c), c->z)) { c->z = was; c->v = 0; } continue; }
        if (c->hop > 0) { c->hop -= dt * .85f; if (c->hop <= 0) { c->hop = 0; c->wait = -3; sfx(SFX_CRASH); } c->v = 0; continue; }
        float len = car_shape[c->type].L / 32.0f, front = c->dir * c->z + len, gap = 90; int d = c->dir;               // measured along its own direction
        for (int k = 0; k < N_CAR; k++) { Car *o = &cars[k]; if (k == i || !o->on || o->ave != c->ave || (o->cop ? fabsf(car_x(o) - car_x(c)) > 3.3f : o->dir != d || o->lane != c->lane)) continue; float q = d * o->z - car_shape[o->type].L / 32.0f - front; if (d * o->z > d * c->z && q < gap) gap = q - 1.5f; }
        { int k = fl((front + 12.5f) / ST + .98f); float stop = k * ST - 12.5f - front; if (stop < 34 && stop > -1 && light_red(c->ave, d * k)) gap = mn(gap, stop); }
        if (r->drop && r->y < 60 && cz_ok(c, r)) { if (d * (r->z - c->z) < 0) gap = 90; else gap = mn(gap, mxz(d * r->z - 9 - front)); }       // a car coming down on its canopy: those ahead drive on, those behind wait
        bool him = false; if (g.p.on && g.p.y < 3 && g.p.ride != i + 1 && fabsf(g.p.x - car_x(c)) < 3) { float q = d * g.p.z - front; if (q > -1 && q < 26) { gap = mn(gap, q - 3); him = true; } }
        { int cz_ = abs(rz - U(c->z)); if (!r->drop && cz_ < U(60) && abs(rx - c->ave * U(AVE) - d * (c->lane ? 205 : 70)) < rw_) { float q = d * r->z - rl - front; if (q > -3 && q < 34) { gap = mn(gap, q - 3); him = g.p.on; } } if (r->in && r->honk > 0 && gap > 12 && cz_ < U(40) && d * (r->z - c->z) < 0) gap = 90; }
        float v = clampf(gap * 1.3f, 0, (d < 0 ? 19 : 16) - c->type * 1.5f); c->v += clampf(v - c->v, -70 * dt, 9 * dt); c->z += d * c->v * dt;
        if (c->off != 0 || c->shove != 0) { c->off += c->shove * dt; c->shove *= 1 - mn(1, dt * 4); float q = car_x(c) - c->ave * AVE; if (q > 12.2f) c->off -= q - 12.2f; if (q < -12.2f) c->off -= q + 12.2f; if (fabsf(c->shove) < .5f && c->v > 3) { float e = 1.6f * dt; c->off = fabsf(c->off) < e ? 0 : c->off - (c->off > 0 ? e : -e); if (c->off == 0) c->shove = 0; } }       // shoved aside by the plough; drifts back to its lane once it moves
        if (him && c->v < 1) { c->wait += dt; if (c->wait > 1.3f) { c->wait = -2.5f - rnd() * 2; sfx(SFX_HORN + c->type); } } else if (!him) c->wait = 0;
    }
    cold = false;
}
// the car under or against him: 0 none, else index + 1. top gets the roof height at that spot
int car_at(float x, float z, float pad, float *top) { for (int i = 0; i < N_CAR; i++) { Car *c = &cars[i]; if (!c->on) continue; const CarShape *s = &car_shape[c->type]; float dz = (z - c->z) * c->dir; if (fabsf(x - car_x(c)) > s->W / 32.0f + pad || fabsf(dz) > s->L / 32.0f + pad) continue; int q = U(dz), y = s->p[5][1]; for (int k = 0; k < 5; k++) if (q <= s->p[k + 1][0]) { int a = s->p[k][0], b = s->p[k + 1][0]; y = q < a ? s->p[k][1] : s->p[k][1] + (s->p[k + 1][1] - s->p[k][1]) * (q - a) / (b - a); break; } *top = y / 32.0f + .2f; return i + 1; } return 0; }

bool vent(int i, int j) { return i > -7 && i < 7 && H16(i, j, 41) < FR(.45); }
float vent_lift(float x, float y, float z) { int i = fl(x / AVE), j = fl(z / ST); if (y > 46 || !vent(i, j)) return 0; float dx = x - i * AVE - 9, dz = z - j * ST - 4, q = 1 - (dx * dx + dz * dz) / 30; return q > 0 ? q * (1 - y / 60) : 0; }

// everyone on the pavements near the camera, where they are this instant
static void add(float x, float z, float vz, int type, int id, bool still) {
    if (n_folk >= N_FOLK) return; Person *p = &folk[n_folk]; *p = (Person){.type = type, .id = id, .yaw = vz < 0 ? PI_F : 0, .frame = still && type != 4 ? 1 : (int)(g.t * (type == 4 ? 2.4f : 2.2f + fabsf(vz)) + (id & 3)) & 3};
    if (g.p.on) { float dx = x - g.p.x, dz = z - g.p.z, h = g.p.y, d = fabsf(dz) < 14 && fabsf(dx) < 14 && h < 14 ? sqrtf(dx * dx + dz * dz) : 99; if (d < 14) { float sp = hypotf(g.p.vx, g.p.vz); bool wheels = g.p.state == P_DRIVE; float R = wheels ? 5.5f : sp > 20 || g.p.state == P_GLIDE ? 4.2f : 2.3f; if (d < R) { float q = (R - d) / (d > .1f ? d : .1f); if (fabsf(dx) > .05f || d > .1f) { x += dx * q; z += dz * q * .5f; } else x += R; }        // the crowd parts around him
            p->near = d; if (type != 4 && ((sp > 20 && d < 7) || (g.p.state != P_GROUND && d < (wheels && sp < 8 ? 0 : 9)))) { p->frame = 4; p->yaw = atan2f(-dx, -dz); } else if (d < 5.5f && sp < 6 && type != 4) { p->yaw = atan2f(-dx, -dz); p->frame = (id & 3) == 0 && ((int)(g.t * 1.4f) & 3) ? 4 : 1; } } }
    Jet *j = &g.jet; float jx = j->state == J_FLY ? g.x : j->x, jy = j->state == J_FLY ? g.y : j->y, jz = j->state == J_FLY ? g.z : j->z; if (type != 4 && j->state != J_PARKED && jy < 20) { float dx = x - jx, dz = z - jz; if (dx * dx + dz * dz < 900) { p->frame = 4; p->yaw = atan2f(-dx, -dz); x += dx > 0 ? .8f : -.8f; } }
    if (sn.on) { if (sn.alarm > 0) p->frame = 4; if (sn.hitf > 0 && id == sn.hit) { p->fall = sn.hitf; p->frame = 1; } }
    if (!(g.p.on && g.p.state == P_DRIVE)) car_push(&x, &z); p->x = x; p->z = z; n_folk++;
}
void crowd(float px, float pz) {
    n_folk = 0; if (snipe_mark(&folk[0])) n_folk = 1; int cx = fl(px / AVE + .5f); static const float sp[4] = {1.2f, -1.6f, 2.1f, -1}; int near = (int)(px - cx * AVE);
    for (int a = 0; a < (g.p.on && g.p.state == P_DRIVE ? 1 : 2); a++) { int i = a ? cx + (near > 0 ? 1 : -1) : cx; if (i < -6 || i > 6) continue;
        for (int d = -1; d < 2; d += 2) { for (int L = 0; L < 4; L++) { int s0 = fl((pz - g.t * sp[L]) / 21); for (int k = -4; k <= 4; k++) { int s = s0 + k, h = H16(s, i * 8 + d * 3 + L, 34); if (h < FR(.42)) continue; float z = s * 21 + g.t * sp[L] + (h & 255) * .06f; if (fabsf(z - pz) > 88 || zone(d < 0 ? i - 1 : i, fl(z / ST)) == Z_RIVER) continue; int ty = (h >> 3) & 3; add(i * AVE + d * (14.3f + L * .95f), z, sp[L], ty, h, false); } }
            for (int j = fl(pz / ST) - 1; j <= fl(pz / ST) + 1; j++) if (H16(i * 2 + d, j, 61) < FR(.22) && zone(d < 0 ? i - 1 : i, j) != Z_RIVER) add(i * AVE + d * 17.6f, j * ST + 17, d, 4, 7000 + H16(i, j, 62), true); } }
}
const char *chatter(const Person *p) {
    static const char *const say[] = {"Nice coat.", "Lovely night for it.", "Is that yours up there?", "Mind the taxis.", "You dropped a feather.", "Late again...", "Did you just fly?", "My roof is that way.", "Smells like rain.", "Can I get a lift?", "Heard you coming.", "Watch the steam vents!", "Big city, small night.", "Going up?", "Never seen a jet that quiet.", "Best view is from the roof."};
    static const char *const sax[] = {"Any requests?", "This one's in your key.", "Stay for the chorus.", "I play till the moon sets."}; return p->type == 4 ? sax[p->id & 3] : say[p->id >> 4 & 15]; }
