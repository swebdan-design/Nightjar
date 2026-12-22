// The garage: which vehicles exist, where each one hides, finding them, the ones that come when he whistles, the Hawkmoth in the air, and Luna.
// Only one vehicle is ever awake (g.ride, the nearest to him). The others are just a place in g.fleet.
#pragma GCC optimize("Os")
#include "game.h"
#include <stdio.h>
static float mn(float a, float b) { return a < b ? a : b; }
static float mx(float a, float b) { return a > b ? a : b; }
const Kind kinds[N_VEH] = {
    //  name        top pull brk turn  mass  rings              r     w    nose  tail  marks       roof: from, to, half width, height
    {"Dorhawk",     98, 36, 62, 2.0f,  1.4f, {-4.3f, -.4f, 3.4f}, 1.85f, 2.4f, 5.6f, 6.5f, 1.5f, 2.7f, {{-3, .3f, .9f, 2.45f}, {-5.1f, 4.1f, 2.1f, 1.7f}, {-6.2f, 5.3f, 2.1f, 1.2f}}, 0, 0},
    {"Poorwill",    58, 46, 80, 3.3f,  .5f,  {-2, 0, 1.6f},       1.5f,  2,    3.2f, 3.9f, 1.4f, 1.2f, {{-2.2f, 1.2f, 1, 2.75f}, {-3.4f, 2.7f, 1.5f, 1.9f}, {0, 0, 0, 0}}, K_SPIN | K_COMES, 0},
    {"Potoo",       48, 14, 34, 1.3f,  9,    {-3.9f, 0, 3.8f},    1.9f,  2.3f, 6.1f, 5.8f, 1.6f, 3.4f, {{-4.4f, -.5f, 1.2f, 4.3f}, {-5.5f, .8f, 1.9f, 3.2f}, {.8f, 5, 1.7f, 2.4f}}, K_RAM | K_THROW, 0},
    {"Hawkmoth",    52, 30, 60, 2.4f,  .6f,  {-4, 0, 2.4f},       4.2f,  1.6f, 3.4f, 5.9f, 1, 1,       {{-1.8f, 1.2f, .9f, 2.9f}, {-5, 2.6f, .9f, 2.4f}, {0, 0, 0, 0}}, K_AIR | K_COMES, 1.85f},
    {"Swift",      135, 40, 48, 1.55f, .6f,  {-5, -1, 3.4f},      1.95f, 2.6f, 5.3f, 6.7f, 1.8f, 3.6f, {{-3, .8f, .9f, 2.2f}, {-6, 4.6f, 2, 1.5f}, {0, 0, 0, 0}}, K_WING, 0},
    {"Frogmouth",  108, 60, 54, 1.45f, 3,    {-3, .6f, 3.6f},     2.1f,  2.4f, 5.5f, 4.9f, 1.9f, 3,    {{-2.6f, .6f, 1.1f, 2.3f}, {-4.4f, 4.6f, 2.1f, 1.6f}, {0, 0, 0, 0}}, K_RAM | K_NITRO, 0},
    {"Oilbird",     88, 24, 50, 1.4f,  2.6f, {-6.6f, -1, 5},      1.85f, 2,    7,    8.9f, 1.5f, 4.6f, {{-3.4f, 1.8f, 1.1f, 2.8f}, {-8, 6, 1.8f, 1.8f}, {0, 0, 0, 0}}, K_PING, 0},
    {"Pennant",    190, 45, 60, 1.1f,  1,    {-4, 0, 4},          3,     1.6f, 7.5f, 7,    1, 1,       {{-5, 6, 1.4f, 2.6f}, {-3, 2, 6, 2.1f}, {0, 0, 0, 0}}, K_PLANE, 1.7f},
    {"Bullbat",    120, 85, 60, 2.8f,  1,    {-3, 0, 3},          2.4f,  1.5f, 4.5f, 5.4f, 1, 1,       {{-4, 4, 1.2f, 2.9f}, {-2, 1.6f, 4.5f, 2.2f}, {0, 0, 0, 0}}, K_PLANE, 2.7f},
};
// homes: x, z, heading. A roof home is the middle of the tallest building on that block
static const struct { float x, z, yaw; int8_t roof, cx, cz; } homes[N_VEH] = {{0, 640, 0, 0, 0, 0}, {-184, 690, 0, 0, 0, 0}, {-250, 250, PI_F / 2, 0, 0, 0}, {450, 875, 0, 1, 4, 17}, {589.6f, 2725, PI_F, 0, 0, 0}, {110.4f, 1175, 0, 0, 0, 0}, {310.4f, 2075, 0, 0, 0, 0}, {650, 1625, 0, 1, 6, 32}, {-650, 1975, 0, 1, -7, 39}};
#define SPAN (LOOP * ST)

static float home_z(int k, float z) { return homes[k].z + fl((z - homes[k].z) / SPAN + .5f) * SPAN; }
void fleet_at_(int k, float z, float *X, float *Z) {               // where a vehicle is, near enough for the map
    if (k && k == g.craft) { *X = g.jet.state == J_FLY ? g.x : g.jet.x; *Z = g.jet.state == J_FLY ? g.z : g.jet.z; } else if (k == g.ride.kind) { *X = g.ride.x; *Z = g.ride.z; } else if (g.fleet[k].away) { *X = g.fleet[k].x; *Z = g.fleet[k].z; } else { *X = homes[k].x; *Z = home_z(k, z); } }
static void stow(void) { Ride *r = &g.ride; Berth *b = &g.fleet[r->kind]; b->x = r->x; b->y = r->y; b->z = r->z; b->yaw = r->yaw; }
Ride other = {.kind = -1};
static void spot_of(int k, float pz, Ride *r) {
    Berth *b = &g.fleet[k]; *r = (Ride){.kind = k}; if (b->away) { r->x = b->x; r->y = b->y; r->z = b->z; r->yaw = b->yaw; return; }
    r->x = homes[k].x; r->z = home_z(k, pz); r->yaw = homes[k].yaw; if (homes[k].roof) { Cell *c = cell(homes[k].cx, fl(r->z / ST)); int h = 0; for (int i = 0; i < c->n; i++) if (c->b[i].h > h) { h = c->b[i].h; r->x = (c->b[i].x - (c->b[i].w >> 2)) / 32.0f; r->z = c->b[i].z / 32.0f - (c->b[i].type == 1 ? 2.5f : 0); } } r->y = land_y(r->x, r->z, homes[k].roof ? 900 : 0);
}
static void wake(int k, float pz) { stow(); spot_of(k, pz, &g.ride); }
void fleet_use(int k) { if (k != g.ride.kind) wake(k, g.p.on ? g.p.z : g.z); g.fleet[k].away = true; }
void fleet_free(int k) { if (g.ride.kind == k) wake(k ? 0 : 1, g.p.on ? g.p.z : g.z); }
void way_street(float x, float z) { float A = clampf(fl(x / AVE + .5f), -6, 6) * AVE, S = fl(z / ST + .5f) * ST; if (fabsf(x - A) < fabsf(z - S) || fabsf(x) > 640) { g.wx = A + (z > g.ride.z ? 7 : -7); g.wz = z; } else { g.wx = x; g.wz = S; } }
void fleet_init(void) { g.fleet[V_DORHAWK].found = g.fleet[V_DORHAWK].away = true; g.luna.a = -1.1f; luna_step(0); }

// ---------------------------------------------------------------- coming when he whistles
static bool in_way(float x, float z, float X, float Z) { float D = hypotf(X - x, Z - z); int n = (int)(D / 4) + 1; for (int i = 1; i < n; i++) { float a = x + (X - x) * i / n, b = z + (Z - z) * i / n; if (wall_push(&a, &b, .45f, 1.6f)) return true; } return false; }
static void come(float dt) {
    Ride *r = &g.ride; Pilot *p = &g.p; float dx = p->x - r->x, dz = p->z - r->z, D = hypotf(dx, dz); r->ct += dt; if (!p->on || r->ct > 25) { r->come = 0; r->vx = r->vz = r->f = 0; return; }
    if (kinds[r->kind].f & K_AIR) {                                  // over the roofs, then down beside him. In mid-air it comes fast enough to catch him
        bool fall = r->come == 2 && (p->state == P_AIR || p->state == P_GLIDE); if (r->come == 2 && !fall) r->come = 1; float v = fall ? 95 : 46, near = fall ? 0 : 9.5f, go = mn(v, mx(0, D - near) * (fall ? 9 : 2)), tx = D > .1f ? dx / D * go : 0, tz = D > .1f ? dz / D * go : 0;
        if (fall && D < 7 && fabsf(p->y - r->y) < 7) { r->come = 0; car_in(); return; }
        r->vx += (tx - r->vx) * mn(1, dt * (fall ? 9 : 2.5f)); r->vz += (tz - r->vz) * mn(1, dt * (fall ? 9 : 2.5f)); float X = r->x + r->vx * dt, Z = r->z + r->vz * dt; if (D > 3) r->yaw += wrapf(atan2f(dx, dz) - r->yaw) * mn(1, dt * 4);
        float ty = fall ? p->y - 1 : D > 26 ? mx(p->y + 14, r->y) : p->y; bool hit = wall_push(&X, &Z, r->y, fall ? .6f : 3); r->x = X; r->z = Z; if (hit && !fall) ty = r->y + 60; r->vy += (clampf((ty - r->y) * 3, fall ? -110 : -24, fall ? 70 : 42) - r->vy) * mn(1, dt * (fall ? 12 : 5)); r->y += r->vy * dt; r->wheel += dt * 26; r->pitch += (go * .005f - r->pitch) * mn(1, dt * 4);
        float f = land_y(r->x, r->z, r->y); if (r->y < f) { r->y = f; r->vy = 0; } if (D < 11 && !fall && fabsf(ty - r->y) < .4f) { r->come = 0; r->pitch = 0; r->vx = r->vz = r->vy = 0; if (p->y - f < 3 && f > 0) r->y = f; } return; }
    // a car: straight at him if nothing is between them, else along the streets, an avenue and a cross street at a time
    float tx = p->x, tz = p->z; bool see = D < 70 && !in_way(r->x, r->z, tx, tz); if (see && D < 8.5f) { r->come = 0; r->vx = r->vz = r->f = 0; r->honk = .3f; sfx(SFX_HORN + 1); return; }
    int ix; bool gas, brake; float was = r->x, waz = r->z; steer_to(tx, tz, see, &ix, &gas, &brake);
    car_move(dt, ix, gas, brake, false); if (hypotf(r->x - was, r->z - waz) < 2 * dt) { if ((r->lost += dt) > 2) { r->lost = 0; float x = r->x, z = r->z; car_park(p->x, p->z); if (r->x == x && r->z == z) r->come = 0; } } else r->lost = 0;
}
// the way a driver goes: straight there if he can see it, else along the avenue and the cross street
void steer_to(float tx, float tz, bool see, int *ix, bool *gas, bool *brake) {
    Ride *r = &g.ride; float px = tx, pz = tz; if (!see) { float A = fl(px / AVE + .5f) * AVE, S = fl(pz / ST + .5f) * ST, s0 = fl(r->z / ST + .5f) * ST; if (fabsf(r->x - A) < 9) { tx = A + 4; tz = fabsf(px - A) < 22 ? pz : S; if (fabsf(tz - r->z) < 5) tx = px; } else if (fabsf(r->z - s0) < 5) { tx = A; tz = s0; } else { tx = fabsf(imod((int)r->x, AVE) - 50) > 29 ? r->x : A; tz = s0; } }
    float d = wrapf(atan2f(tx - r->x, tz - r->z) - r->yaw); bool slow = fabsf(d) > (r->come ? .9f : .45f) || (!r->come && hypotf(tx - r->x, tz - r->z) < 6 + r->f * .75f) || (see && hypotf(px - r->x, pz - r->z) < 24); if (fabsf(d) > 2 && r->spin == 0 && r->come) r->spin = d > 0 ? PI_F : -PI_F;
    *ix = d > .07f ? 1 : d < -.07f ? -1 : 0; *gas = !slow || r->f < 13; *brake = slow && r->f > 16;
}
bool whistle(void) {                                                // Select on foot: the last of the clever ones, if it is close enough to hear
    int b = -1; float bd = 230; for (int k = 0; k < N_VEH; k++) if ((kinds[k].f & K_COMES) && g.fleet[k].found) { float X, Z; fleet_at_(k, g.p.z, &X, &Z); float D = hypotf(X - g.p.x, Z - g.p.z) + (k == g.last ? -60 : 0); if (D < bd) { bd = D; b = k; } }
    if (b < 0) return false; fleet_use(b); g.ride.come = 1; g.ride.ct = g.ride.lost = 0; g.p.call = .9f; g.p.say = b == V_HAWKMOTH ? "The Hawkmoth lifts off" : "The Poorwill wakes up"; g.p.sayt = 2; sfx(SFX_COO); return true;
}
bool catch_him(void) {                                              // Y in mid-air, with the Hawkmoth hanging about
    Ride *r = &g.ride; if (r->kind != V_HAWKMOTH || !g.fleet[r->kind].found || r->come == 2) return false; if (g.p.state != P_AIR && g.p.state != P_GLIDE) return false; if (hypotf(r->x - g.p.x, r->z - g.p.z) > 90) return false; r->come = 2; r->ct = 0; g.fleet[r->kind].away = true; return true; }

// ---------------------------------------------------------------- the Hawkmoth: up and down with A and B, along with the pad
void hover_step(float dt, int ix, int iy, bool up, bool dn) {
    Ride *r = &g.ride; const Kind *k = &kinds[r->kind]; float f = land_y(r->x, r->z, r->y), high = r->y - f; bool wet = f < 0; if (iy && high < 1.5f && !dn) up = true; if (high < .1f && !up) ix = 0;
    r->steer += (ix - r->steer) * mn(1, dt * 5); r->yaw = wrapf(r->yaw + r->steer * k->turn * .8f * dt); float s = sinf(r->yaw), c = cosf(r->yaw), top = k->top * (.6f + .4f * g.throttle), want = high < .4f ? 0 : iy > 0 ? top : iy < 0 ? -16 : 0, w = high < .4f ? 0 : g.o.rain;
    float wx = w * (sinf(g.t * .7f) * 4 + sinf(g.t * .23f) * 5), wz = w * sinf(g.t * .41f) * 5, a = mn(1, dt * (iy ? 1.1f : 1.5f)), px = r->vx, pz = r->vz; r->vx += (s * want + wx - r->vx) * a; r->vz += (c * want + wz - r->vz) * a; r->vy += ((up ? 24 : dn ? -19 : high < .1f ? 0 : sinf(g.t * 1.9f) * .8f) - r->vy) * mn(1, dt * 3.5f);
    r->x += r->vx * dt; r->z += r->vz * dt; r->y += r->vy * dt; float X = r->x, Z = r->z; if (wall_push(&X, &Z, r->y, 3.6f)) { float nx = X - r->x, nz = Z - r->z, L = sqrtf(nx * nx + nz * nz), v; if (L > .001f) { nx /= L; nz /= L; v = r->vx * nx + r->vz * nz; if (v < 0) { r->vx -= nx * v * 1.3f; r->vz -= nz * v * 1.3f; if (v < -14 && r->ding <= 0) { r->ding = .4f; r->shake = .4f; sfx(SFX_CRASH); } } } r->x = X; r->z = Z; }
    f = land_y(r->x, r->z, r->y); if (wet || f < 0) f = 2.2f; if (r->y <= f) { r->y = f; if (r->vy < 0) r->vy = 0; if (!wet) { r->vx *= 1 - mn(1, dt * 6); r->vz *= 1 - mn(1, dt * 6); } } if (r->y > 212) r->y = 212;
    float ax = (r->vx - px) / mx(dt, .01f), az = (r->vz - pz) / mx(dt, .01f), v = r->vx * s + r->vz * c; r->f = v; r->pitch += (clampf((ax * s + az * c) * .009f + v * .0035f, -.35f, .4f) - r->pitch) * mn(1, dt * 4); r->roll += (clampf(-r->steer * (.1f + fabsf(v) * .005f), -.4f, .4f) - r->roll) * mn(1, dt * 4);
    r->wheel += dt * 26; if (r->wheel > 6283) r->wheel -= 6283.185f; r->ding = mx(0, r->ding - dt); r->shake *= 1 - mn(1, dt * 6);
}
// where the line hangs from: the Hawkmoth's belly, or the end of one of Luna's tails
void hook_at(int h, float *x, float *y, float *z, float *vx, float *vy, float *vz) {
    if (h == 1) { const Ride *r = &g.ride; *x = r->x; *y = r->y + .9f; *z = r->z; *vx = r->vx; *vy = r->vy; *vz = r->vz; return; }
    const Luna *l = &g.luna; float a = h == 2 ? -23 : 23, b = -108; *x = l->x + a * l->c + b * l->s; *z = l->z + b * l->c - a * l->s; *y = l->y - 3; *vx = l->s * l->v; *vz = l->c * l->v; *vy = 0; }
bool tail_grab(Pilot *p) { if (p->y < 95) return false;                                         // no wall in reach, but Luna overhead: hang from a tail
    for (int h = 2; h < 4; h++) { float x, y, z, a, b, c; hook_at(h, &x, &y, &z, &a, &b, &c); float D = sqrtf((x - p->x) * (x - p->x) + (y - p->y) * (y - p->y) + (z - p->z) * (z - p->z)); if (D > 75 || y < p->y + 6) continue; p->hook = h; p->want = 26; p->len = D; p->line = 0; p->state = P_HANG; p->swings++; p->ax = x; p->ay = y; p->az = z; sfx(SFX_LINE); return true; } return false; }

// ---------------------------------------------------------------- Luna: round and round the city, all night
void luna_step(float dt) {
    static float owed; static int n; owed += dt; if (dt > 0 && (g.p.on ? g.p.y : g.y) < 95 && ++n & 7) return; dt = owed; owed = 0;         // from the street she can move a few times a second
    Luna *l = &g.luna; const float A = 560, B = 1150; float pz = g.p.on ? g.p.z : g.z, dx, dz, D, ox = l->x, oz = l->z, os = l->s, oc = l->c; dx = -A * sinf(l->a); dz = B * cosf(l->a); D = sqrtf(dx * dx + dz * dz); { float want = g.p.aboard && !luna_north() ? 42 : LUNA_V; l->v += clampf(want - l->v, -9 * dt, 5 * dt); if (l->v < LUNA_V) l->v = LUNA_V; } l->a += l->v * dt / D; if (l->a > PI_F) l->a -= 2 * PI_F;
    l->x = A * cosf(l->a); l->z = 1450 + B * sinf(l->a); l->z += fl((pz - l->z) / SPAN + .5f) * SPAN; l->y = 178 + sinf(g.t * .25f) * 1.2f; l->s = -A * sinf(l->a) / D; l->c = B * cosf(l->a) / D; l->yaw = atan2f(l->s, l->c); if (dt <= 0 || fabsf(oz - l->z) > 100) return;
#define CARRY(X, Z) do { float x_ = (X) - ox, z_ = (Z) - oz, a_ = x_ * oc - z_ * os, b_ = x_ * os + z_ * oc; (X) = l->x + a_ * l->c + b_ * l->s; (Z) = l->z + b_ * l->c - a_ * l->s; } while (0)
    Pilot *p = &g.p; if (p->on && p->state == P_GROUND && p->aboard) CARRY(p->x, p->z); Ride *r = &g.ride; if (!r->come && r->y > 150 && !(r->in && r->vy > 1)) { float t = luna_top(r->x, r->z); if (t > 0 && fabsf(r->y - t) < 2) CARRY(r->x, r->z); }
    Jet *j = &g.jet; if (j->state != J_FLY && j->to.luna) { luna_pad(&j->to); if (j->state == J_PARKED) { j->x = j->to.x; j->z = j->to.z; j->y = j->to.y + 1.7f; j->yaw = j->to.yaw; } }
}
void luna_pad(Spot *s) { const Luna *l = &g.luna; s->x = l->x + l->s * 14; s->z = l->z + l->c * 14; s->y = luna_top(s->x, s->z) + .3f; s->yaw = l->yaw; s->pad = s->luna = true; }
float luna_top(float x, float z) {                                  // the back of the hull at a point, or -1 beside it. The rings are those of the model, 7.6 to one
    const Luna *l = &g.luna; float dx = x - l->x, dz = z - l->z; if (fabsf(dx) > 76 || fabsf(dz) > 76) return -1; float a = fabsf(dx * l->c - dz * l->s), b = dx * l->s + dz * l->c; static const float R[7][3] = {{-61, 5.3f, 5.6f}, {-38, 12.9f, 12.5f}, {-12.2f, 18.2f, 17.5f}, {19.8f, 19, 18.2f}, {45.6f, 15.6f, 14.8f}, {60.8f, 9.1f, 8.7f}, {68.4f, 2.3f, 2.3f}};
    for (int i = 0; i < 6; i++) if (b >= R[i][0] && b < R[i + 1][0]) { float t = (b - R[i][0]) / (R[i + 1][0] - R[i][0]), w = (R[i][1] + (R[i + 1][1] - R[i][1]) * t) * 1.05f, h = (R[i][2] + (R[i + 1][2] - R[i][2]) * t) * 1.05f; if (a > w * .8f) return -1; return l->y + (a < w * .588f ? h * (1 - .191f * a / (w * .588f)) : h * (.809f - .5f * (a - w * .588f) / (w * .363f))); } return -1; }
bool send_down(void) { int k = g.mine; do k = (k + 1) % N_VEH; while (!g.fleet[k].found || kinds[k].f & K_PLANE); g.mine = k; g.order = true; static char t[32]; snprintf(t, sizeof t, "Send down: %s", kinds[k].name); g.p.say = t; g.p.sayt = 4; sfx(SFX_COO); return true; }

// every frame: Luna drifts, the nearest vehicle wakes, he finds things
void fleet_step(float dt) {
    Pilot *p = &g.p; Ride *r = &g.ride; luna_step(dt); hang_tick(dt); if (hang.on) return; p->aboard = p->y > 150 && p->on && p->state == P_GROUND && luna_top(p->x, p->z) > 0;
    if (p->on && (p->state == P_DRIVE || (p->state == P_HANG && p->hook == 1))) { g.last = r->kind; return; } if (r->come) { come(dt); return; }
    if (g.order && p->on && p->state == P_GROUND && !p->aboard) { g.order = false; fleet_use(g.mine); if (kinds[g.mine].f & K_AIR) { g.ride.x = p->x + 60; g.ride.z = p->z - 40; g.ride.y = p->y + 70; g.ride.come = 1; g.ride.ct = 0; } else car_park(p->x, p->z); return; }
    static int turn; if (++turn & 7) return;                        // a few times a second is plenty to look round
    float x = p->on ? p->x : g.x, y = p->on ? p->y : g.y, z = p->on ? p->z : g.z, bd = hypotf(r->x - x, r->z - z) - 12; int best = r->kind;
    for (int k = 0; k < N_VEH; k++) { float X, Z; fleet_at_(k, z, &X, &Z); float D = hypotf(X - x, Z - z); if (k && k == g.craft) continue; if (k != r->kind && D < bd) { bd = D; best = k; } if (D > 700 && k != V_DORHAWK && k != g.mine && g.fleet[k].away) { g.fleet[k].away = false; if (k == r->kind) { int o = k ? 0 : 1; wake(o, z); best = o; } } }      // left far behind: it goes home
    if (best != r->kind) wake(best, z);
    { int two = -1; bd = 240; for (int k = 0; k < N_VEH; k++) { if (k == r->kind || (k && k == g.craft)) continue; float X, Z; fleet_at_(k, z, &X, &Z); float D = hypotf(X - x, Z - z); if (D < bd) { bd = D; two = k; } } if (two < 0) other.kind = -1; else if (two != other.kind || g.fleet[two].away) spot_of(two, z, &other); }        // the next nearest is only looked at
    if (p->on && !g.fleet[r->kind].found && hypotf(r->x - x, r->z - z) < 17 && fabsf(r->y - y) < 9) fleet_found(r->kind);
}
void fleet_found(int k) { static char t[36]; if (g.fleet[k].found) return; g.fleet[k].found = true; snprintf(t, sizeof t, "You found the %s!", kinds[k].name); g.p.say = t; g.p.sayt = 4; sfx(SFX_COO); save_now(); }
