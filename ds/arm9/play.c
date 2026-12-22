// Flying, landing and the pilot on foot. Same rules and numbers as the browser concept.
#include "game.h"
Game g;
#define GEAR 1.7f
#define TALL 2.7f
static float card_of(float yaw, bool ns) { return ns ? (cosf(yaw) >= 0 ? 0 : PI_F) : (sinf(yaw) >= 0 ? PI_F / 2 : -PI_F / 2); }
static float lowness(float y) { return clampf((55 - y) / 40, 0, 1); }
static float minf(float a, float b) { return a < b ? a : b; }
static float maxf(float a, float b) { return a > b ? a : b; }

// ---------------------------------------------------------------- the city as solid boxes, 1/32 units
typedef struct { int x, z, a, b, y0, y1; } Box;
typedef struct { int cx, cz, n; bool ok; Box b[150]; } Solid;
static Solid solid[4]; static int solid_i;
void solids_reset(void) { for (int i = 0; i < 4; i++) solid[i].ok = false; }
static Solid *boxes(float x, float z) {
    int cx = fl(x / AVE), cz = fl(z / ST);
    for (int i = 0; i < 4; i++) if (solid[i].ok && solid[i].cx == cx && solid[i].cz == cz) return &solid[i];
    Solid *s = &solid[solid_i = (solid_i + 1) & 3]; s->ok = true; s->cx = cx; s->cz = cz; s->n = 0;
    for (int i = -1; i < 2; i++) for (int j = -1; j < 2; j++) { Cell *c = cell(cx + i, cz + j); for (int k = 0; k < c->n; k++) for (int p = 0; p < c->b[k].np; p++) { Part *q = &c->b[k].p[p]; s->b[s->n++] = (Box){q->x, q->z, (q->a + q->c) / 2, (q->b + q->d) / 2, q->y0, q->y1}; } }
    int l = fl(((cz + .5f) - 2.5f) / LOOP + .5f); int bz = U((l * LOOP + 2.5f) * ST);
    for (int e = -1; e < 2; e += 2) s->b[s->n++] = (Box){U(e * 900), bz, U(220), U(5), U(22), U(25)};
    return s;
}
static float base_y(float x, float z) { int q = zone(fl(x / AVE), fl(z / ST)); return q == Z_RIVER ? -.6f : q == Z_PARK ? .7f : .45f; }
static float ground(float x, float z, float feet) {
    int best = U(base_y(x, z)), X = U(x), Z = U(z), F = U(feet + 1.2f); bool hit = false; Solid *s = boxes(x, z);
    for (int i = 0; i < s->n; i++) { Box *b = &s->b[i]; if (b->y1 > best && b->y1 <= F && abs(X - b->x) < b->a + 10 && abs(Z - b->z) < b->b + 10) { best = b->y1; hit = true; } }
    return hit ? best / 32.0f : base_y(x, z);
}
static bool blocked(float x, float y, float z, float r) { int X = U(x), Y = U(y), Z = U(z), R = U(r); Solid *s = boxes(x, z); for (int i = 0; i < s->n; i++) { Box *b = &s->b[i]; if (Y < b->y1 + R && Y > b->y0 - R && abs(X - b->x) < b->a + R && abs(Z - b->z) < b->b + R) return true; } return false; }
static bool inside(float x, float y, float z, float r) { int X = U(x), Y = U(y), Z = U(z), R = U(r), cx = fl(x / AVE), cz = fl(z / ST); for (int j = -1; j < 2; j++) { Cell *c = cell(cx, cz + j); for (int k = 0; k < c->n; k++) { Bld *b = &c->b[k]; if (Y < b->h + R && abs(X - b->x) < b->w + R && abs(Z - b->z) < b->d + R) return true; } } return false; }

// ---------------------------------------------------------------- the jet finds a place and flies there
static Spot spot(float x, float y, float z, float yaw) {
    int cx = fl(x / AVE), cz = fl(z / ST + .5f); Spot best = {x, base_y(x, z), z, yaw, false}; float bd = 1e9f, sy = sinf(yaw), cy = cosf(yaw);
#define TRY(SX, SY, SZ, YAW, PAD) do { float dx = (SX) - x, dz = (SZ) - z, D = sqrtf(dx * dx + dz * dz), d = D + fabsf((SY) - y) * .7f - (dx * sy + dz * cy) / (D > 0 ? D : 1) * 5; if (d < bd) { bd = d; best = (Spot){SX, SY, SZ, YAW, PAD}; } } while (0)
    for (int i = -7; i <= 7; i++) for (int j = -2; j <= 2; j++) { int q = zone(cx + i, cz + j); if (q == Z_RIVER || zone(cx + i, cz + j - 1) == Z_RIVER) continue;
        float a = (cx + i) * AVE + 27, b = a + AVE - 54, X = clampf(x, a, b), Z = (cz + j) * ST, s = sy >= 0 ? 1 : -1; if ((X - x) * (X - x) + (Z - z) * (Z - z) < 121) X = x + s * 13 < a || x + s * 13 > b ? x - s * 13 : x + s * 13;
        TRY(X, q == Z_PARK ? .7f : .45f, Z, s * PI_F / 2, false); }
    for (int i = -1; i < 2; i++) for (int j = -2; j <= 2; j++) { Cell *c = cell(cx + i, fl(z / ST) + j); for (int k = 0; k < c->n; k++) { Bld *b = &c->b[k]; if (b->type != 2) continue; float X = (b->x - (b->w >> 2)) / 32.0f, Y = b->h / 32.0f, Z = b->z / 32.0f; TRY(X, Y, Z, cy >= 0 ? 0 : PI_F, true); } }
    return best;
}
static float ease(float t) { return t * t * (3 - 2 * t); }
static void send(Spot to, bool near) {
    Jet *j = &g.jet; float D = hypotf(j->x - to.x, j->z - to.z);
    if (near && D > 280) { float a = g.p.cam + PI_F + .5f; j->x = to.x + sinf(a) * 260; j->z = to.z + cosf(a) * 260; j->y = 170; D = 260; }
    float top = maxf(j->y, to.y + GEAR + 10); int n = (int)(D / 10) + 1;
    for (int i = 0; i <= n; i++) { float x = j->x + (to.x - j->x) * i / n, z = j->z + (to.z - j->z) * i / n; int X = U(x), Z = U(z); Solid *s = boxes(x, z); for (int k = 0; k < s->n; k++) { Box *b = &s->b[k]; if (b->a > 64 && abs(X - b->x) < b->a + 320 && abs(Z - b->z) < b->b + 320) top = maxf(top, b->y1 / 32.0f + 10); } }
    float rise = top - j->y; j->state = J_COMING; j->t = 0; j->fx = j->x; j->fy = j->y; j->fz = j->z; j->to = to; j->top = top; j->a = rise > 1 ? .35f + rise / 90 : 0; j->b = D > 2 ? .7f + D / 85 : .2f; j->c = .9f + (top - to.y) / 55;
}
static void jet_step(float dt) {
    Jet *j = &g.jet; if (j->state != J_COMING) return; j->t += dt; Spot *to = &j->to;
    float u = j->a > 0 ? clampf(j->t / j->a, 0, 1) : 1, v = clampf((j->t - j->a) / j->b, 0, 1), w = clampf((j->t - j->a - j->b) / j->c, 0, 1), e = ease(v), ox = j->x, oz = j->z;
    j->x = j->fx + (to->x - j->fx) * e; j->z = j->fz + (to->z - j->fz) * e; j->y = j->fy + (j->top - j->fy) * ease(u) + (to->y + GEAR - j->top) * (1 - powf(1 - w, 2.2f));
    float dx = to->x - j->fx, dz = to->z - j->fz, D = hypotf(dx, dz), head = D > 12 ? atan2f(dx, dz) : to->yaw, turn = wrapf((v < .75f ? head : to->yaw) - j->yaw) * minf(1, dt * 4);
    j->yaw += turn; j->roll += (clampf(-turn / dt * .35f, -.6f, .6f) * (1 - w) - j->roll) * minf(1, dt * 5); j->pitch = hypotf(j->x - ox, j->z - oz) / dt * -.002f; j->boost = v > 0 && v < .6f && D > 60 ? .6f : 0; j->gear = w > .25f;
    if (w >= 1) { j->state = J_PARKED; j->roll = j->pitch = j->boost = 0; j->yaw = to->yaw; j->y = to->y + GEAR; }
}

// ---------------------------------------------------------------- the pilot
static void step_out(void) { Jet *j = &g.jet; Pilot *p = &g.p; float a = j->yaw + PI_F; *p = (Pilot){.on = true, .state = P_AIR, .pose = POSE_JUMP, .x = j->x + sinf(a) * 7.2f, .y = j->y, .z = j->z + cosf(a) * 7.2f, .vy = 7, .yaw = j->yaw, .cam = j->yaw, .cd = 12, .up = 4.6f, .tl = -.2f}; p->sx = p->x; p->sy = j->y - GEAR; p->sz = p->z; }
static bool close_by(void) { return hypotf(g.jet.x - g.p.x, g.jet.z - g.p.z) < 17 && fabsf(g.jet.y - g.p.y) < 7; }
void pilot_button(void) {
    Jet *j = &g.jet; Pilot *p = &g.p;
    if (!p->on) { if (j->state != J_FLY) return; j->x = g.x; j->y = g.y; j->z = g.z; j->yaw = g.yaw; j->roll = g.roll; j->pitch = 0; j->gear = false; g.autop = g.has_way = false; send(spot(g.x + sinf(g.yaw) * 22, g.y, g.z + cosf(g.yaw) * 22, g.yaw), false); return; }
    if (j->state == J_PARKED && close_by()) { p->on = false; j->state = J_FLY; j->gear = false; g.x = j->x; g.y = j->y + 1; g.z = j->z; g.yaw = j->yaw; g.speed = 6; g.pitch = g.roll = g.boost = 0; g.street = !j->to.pad; g.has_alt = true; g.altT = j->to.pad ? minf(205, j->to.y + 22) : 8; return; }
    if (j->state == J_COMING) return; if (p->state == P_GROUND) p->call = .9f; j->gear = false; float t = p->state == P_GROUND ? 0 : minf(maxf(p->y - ground(p->x, p->z, p->y), 0) / maxf(-p->vy, 5), 8);      // called in the air: meet him where he comes down
    send(spot(p->x + p->vx * t, t > 0 ? ground(p->x + p->vx * t, p->z + p->vz * t, p->y) : p->y, p->z + p->vz * t, p->cam), true);
}
static void open_wings(Pilot *p) { float v = hypotf(p->vx, p->vz); p->state = P_GLIDE; p->gs = maxf(17, v); p->sink = clampf(-p->vy * .6f, 2, 22); if (v > 4) p->yaw = atan2f(p->vx, p->vz); }
static void fold(Pilot *p) { if (p->state != P_GLIDE) return; p->state = P_AIR; p->vx = sinf(p->yaw) * p->gs; p->vz = cosf(p->yaw) * p->gs; p->vy = -p->sink; }
static void jump(Pilot *p) { if (p->state == P_GROUND || p->coy > 0) { p->vy = 17; p->y += .1f; p->state = P_AIR; p->coy = 0; } else if (p->state == P_AIR) open_wings(p); else fold(p); }
static float down(float v, float dt) { return maxf(0, v - dt); }
static void pilot_step(float dt, int ix, int iy, bool sprint) {
    Pilot *p = &g.p; float was = p->y; p->call = down(p->call, dt); p->land = down(p->land, dt); p->wet = down(p->wet, dt); p->ph += dt * (p->state == P_GROUND ? hypotf(p->vx, p->vz) / 11 : 1); if (p->ph > 64) p->ph -= 64;
    if (p->state == P_GLIDE) {
        float want = iy > 0 ? 42 : iy < 0 ? 15 : 27, sink = iy > 0 ? 19 : iy < 0 ? 3.2f : 6; p->gs += (want - p->gs) * dt * (iy > 0 ? 1.4f : .9f); float lift = iy < 0 ? maxf(0, p->gs - 17) * .75f : 0; p->sink += (sink - lift - p->sink) * dt * 2.6f;
        p->bank += (ix * .8f - p->bank) * minf(1, dt * 5); p->yaw += p->bank * 1.9f * dt; p->cam += wrapf(p->yaw - p->cam) * minf(1, dt * 2.6f); p->vx = sinf(p->yaw) * p->gs; p->vz = cosf(p->yaw) * p->gs; p->vy = -p->sink;
    } else {
        bool moving = ix || iy; float top = p->land > 0 ? 7 : sprint ? 27 : 17, a = p->cam + (moving ? atan2f(ix, iy) : 0), k = minf(1, dt * (p->state == P_GROUND ? 11 : 3)); if (moving || p->state == P_GROUND) { p->vx += ((moving ? sinf(a) * top : 0) - p->vx) * k; p->vz += ((moving ? cosf(a) * top : 0) - p->vz) * k; }
        if (moving) { p->yaw += wrapf(a - p->yaw) * minf(1, dt * 12); float d = wrapf(p->yaw - p->cam); if (fabsf(d) < 2.4f) p->cam += d * minf(1, dt * 1.3f); } p->bank *= 1 - minf(1, dt * 8);
        if (p->state == P_AIR) { p->vy = maxf(-62, p->vy - 32 * dt); p->coy = down(p->coy, dt); }
    }
    p->x += p->vx * dt; p->z += p->vz * dt; if (p->state != P_GROUND) p->y += p->vy * dt;
    Solid *s = boxes(p->x, p->z); for (int i = 0; i < s->n; i++) { Box *b = &s->b[i]; int X = U(p->x), Z = U(p->z); if (b->y1 <= U(was + 1.2f) || b->y0 >= U(p->y + TALL)) continue; int px = b->a + 23 - abs(X - b->x), pz = b->b + 23 - abs(Z - b->z); if (px <= 0 || pz <= 0) continue;
        if (px < pz) { p->x += (X < b->x ? -px : px) / 32.0f; p->vx = 0; } else { p->z += (Z < b->z ? -pz : pz) / 32.0f; p->vz = 0; }
        if (p->state == P_GLIDE) { p->yaw += wrapf(card_of(p->yaw, px < pz) - p->yaw) * minf(1, dt * 6); p->gs = maxf(12, p->gs - dt * 25); } }
    Jet *j = &g.jet; if (!ix && !iy && p->state == P_GROUND && j->state == J_COMING) p->cam += wrapf(atan2f(j->to.x - p->x, j->to.z - p->z) - p->cam) * minf(1, dt * 1.6f);
    if (j->state != J_FLY && fabsf(j->y - p->y) < 14 && j->y > p->y - 2) {      // the whole wing is solid, in the jet's own axes: x across, z towards the nose
        float s_ = sinf(j->yaw), c_ = cosf(j->yaw), dx = p->x - j->x, dz = p->z - j->z, lx = dx * c_ - dz * s_, lz = dx * s_ + dz * c_, side = 10.6f - fabsf(lx), nose = 7.7f - .65f * fabsf(lx) - lz, tail = lz + 6.3f;
        if (side > 0 && nose > 0 && tail > 0) { float q = j->state == J_PARKED ? 99 : dt * 14; if (side < nose && side < tail) lx += (lx < 0 ? -1 : 1) * minf(side, q); else if (tail < nose) lz -= minf(tail, q); else lz += minf(nose, q); p->x = j->x + lx * c_ + lz * s_; p->z = j->z - lx * s_ + lz * c_; } }
    float f = ground(p->x, p->z, maxf(was, p->y));
    if (p->state == P_GROUND) { if (p->y - f > 1.3f) { p->state = P_AIR; p->vy = 0; p->coy = .12f; } else p->y = f; }
    else if (p->y <= f) { p->y = f; p->land = p->state == P_GLIDE || p->vy < -20 ? .28f : 0; p->state = P_GROUND; p->vy = 0; }
    else if (p->state == P_AIR && p->vy < -26 && p->y - f < 13 && p->y - f > 3) open_wings(p);            // the coat catches him if you forget
    if (p->state == P_GROUND) { if (f < 0) { p->wet = 1.4f; p->x = p->sx; p->y = p->sy; p->z = p->sz; p->vx = p->vz = 0; } else if (hypotf(p->vx, p->vz) < 30) { p->sx = p->x; p->sy = p->y; p->sz = p->z; } }
    p->pose = p->state == P_GLIDE ? POSE_GLIDE : p->state == P_AIR ? p->vy > -4 ? POSE_JUMP : POSE_FALL : p->land > .05f ? POSE_LAND : p->call > 0 ? POSE_CALL : hypotf(p->vx, p->vz) > 2 ? POSE_RUN : POSE_IDLE;
}
static Cam pilot_cam(void) { Pilot *p = &g.p; bool gl = p->state == P_GLIDE || (p->state == P_AIR && p->vy < -14); float up = gl ? 7 : 4.6f, d = gl ? 14 : 11, s = sinf(p->cam), c = cosf(p->cam); while (d > 5 && blocked(p->x - s * d, p->y + up, p->z - c * d, 1)) d -= 1; p->cd += (d - p->cd) * (d < p->cd ? .5f : .08f); p->up += (up - p->up) * .08f; p->tl += ((gl ? -.3f : -.2f) - p->tl) * .08f; return (Cam){p->x - s * p->cd, p->y + p->up, p->z - c * p->cd, p->cam, p->tl, p->bank * -.12f}; }
static Cam jet_cam(void) { float s = sinf(g.cam), c = cosf(g.cam), l = lowness(g.y), up = 10 - l * 4.6f, d = 27 - l * 3; while (d > 7 && inside(g.x - s * d, g.y + up, g.z - c * d, 1.5f)) d -= 2; g.cd += (d - g.cd) * (d < g.cd ? .6f : .08f); return (Cam){g.x - s * g.cd, maxf(3, g.y + up), g.z - c * g.cd, g.cam, -.18f + l * .15f + g.pitch * .35f, g.roll * -.16f}; }
Cam game_view(void) {
    if (g.screen != SC_FLY) return (Cam){40 + sinf(g.t * .1f) * 14, 128, 540 + g.t * 4, sinf(g.t * .05f) * .2f, -.1f, 0};
    if (g.p.on) g.eye = pilot_cam(); if (g.mix > .999f) return g.eye; Cam a = jet_cam(); if (g.mix < .01f) return a;
    Cam b = g.eye; float m = ease(g.mix);
#define L(k) (a.k + (b.k - a.k) * m)
    return (Cam){L(x), L(y), L(z), a.yaw + wrapf(b.yaw - a.yaw) * m, L(pitch), L(roll)};
}
const char *hint(void) { Jet *j = &g.jet; if (!g.p.on) return j->state == J_FLY ? "Y: Land, get out" : "Landing"; return j->state == J_COMING ? "Jet on its way" : close_by() ? "Y: Get in" : j->y < g.p.y - 7 && hypotf(j->x - g.p.x, j->z - g.p.z) < 42 ? "Jet is below you" : "Y: Call jet"; }
bool hint_busy(void) { return g.jet.state == J_COMING; }
const char *tip(void) { Pilot *p = &g.p; return !p->on ? "" : p->wet > 0 ? "Fished out" : p->state == P_GLIDE ? "A: fold wings" : p->state == P_AIR ? "A: open wings" : "A: jump  B: sprint"; }

void go_street(bool on) { g.street = on; g.has_alt = true; g.altT = on ? 8 : 100; g.idle = 0; }
void game_init(void) { g = (Game){.screen = SC_MENU, .o = {1, .92f, .25f, .35f}, .z = 560, .y = 100, .speed = 40, .throttle = .4f, .autop = true, .has_alt = true, .altT = 100, .cd = 27, .M = .2f, .syn = {.mode = -1, .key = 2, .v = {{.5f, .5f, .5f, .7f}, {.5f, .5f, .5f, .7f}, {.5f, .5f, .5f, .7f}, {.333f, .55f, .62f, .85f}}}}; city_reset(); solids_reset(); }

void game_step(float dt, uint32_t held, uint32_t dn) {
    static float tuned[2] = {1, .92f}; if (tuned[0] != g.o.height || tuned[1] != g.o.density) { tuned[0] = g.o.height; tuned[1] = g.o.density; city_reset(); solids_reset(); }
    g.t += dt; if (g.t > 3000) g.t -= 3000; if (!g.touch) { g.bend *= .79f; g.swell = down(g.swell, dt * .09f); } g.mix = clampf(g.mix + (g.p.on ? dt : -dt) * 1.3f, 0, 1);
    if (dn & KEY_START) g.screen = g.screen == SC_MENU ? SC_FLY : SC_MENU;
    else if (dn & KEY_X) { g.tint = (g.tint + 1) % 5; set_tint(g.tint); }
    else if ((dn & KEY_Y) && (g.screen == SC_FLY || g.screen == SC_MENU)) { g.screen = SC_FLY; pilot_button(); }
    else if (dn & KEY_SELECT) { if (g.jet.state == J_FLY) { g.screen = SC_FLY; g.autop = false; go_street(!g.street); } }
    else if (g.screen == SC_MENU) { if (dn & KEY_UP) g.sel = (g.sel + N_MENU - 1) % N_MENU; if (dn & KEY_DOWN) g.sel = (g.sel + 1) % N_MENU; if (dn & KEY_A) { g.screen = g.sel; return; } if (dn & KEY_B) { g.screen = SC_FLY; return; } }
    else if (g.screen != SC_FLY && (dn & KEY_B)) g.screen = SC_MENU;
    else if (g.screen == SC_SYNTH) {
        if (dn & (KEY_L | KEY_R)) g.tab = (g.tab + (dn & KEY_R ? 1 : 3)) & 3;
        if (dn & KEY_UP) g.row = (g.row + 4) % 5; if (dn & KEY_DOWN) g.row = (g.row + 1) % 5; if (dn & KEY_A) music_try(g.tab);
        if (!g.row) { if (dn & (KEY_LEFT | KEY_RIGHT)) synth_pick(-1, dn & KEY_RIGHT ? 1 : -1); } else if (held & (KEY_LEFT | KEY_RIGHT)) { float *v = &g.syn.v[g.tab][g.row - 1]; *v = clampf(*v + (held & KEY_RIGHT ? dt : -dt) * .6f, 0, 1); }
    }
    if (g.screen != SC_FLY) return;
    if (g.p.on && (dn & KEY_A)) jump(&g.p); if (g.p.on && (dn & KEY_B)) fold(&g.p);
    int ix = !!(held & KEY_RIGHT) - !!(held & KEY_LEFT), iy = !!(held & KEY_DOWN) - !!(held & KEY_UP); float tx = ix, ty = iy;
    if (g.jet.state != J_FLY) { Jet *j = &g.jet; jet_step(dt); g.x = j->x; g.y = j->y; g.z = j->z; g.yaw = j->yaw; g.roll = j->roll; g.pitch = j->pitch; g.boost = j->boost; g.speed = 0; if (!g.p.on || g.mix > .99f) g.cam += wrapf(g.yaw - g.cam) * minf(1, dt * 2.5f); if (!g.p.on && j->state == J_PARKED) step_out(); if (g.p.on) pilot_step(dt, ix, -iy, held & KEY_B); return; }
    if (ix || iy) g.autop = g.has_way = false; if (iy) g.has_alt = false; float low = lowness(g.y);
    if (g.autop) { g.idle += dt; if (g.idle > (g.street ? 24 : 12)) go_street(!g.street); }
    if (g.has_way) { float dx = g.wx - g.x, dz = g.wz - g.z; if (hypotf(dx, dz) < 22) g.has_way = false; else tx = clampf(wrapf(atan2f(dx, dz) - g.yaw) * 2, -1, 1); }
    else if (!ix && (g.street || low > .5f)) { int q = fl(g.yaw / (PI_F / 2) + .5f); float card = q * (PI_F / 2), cc = cosf(card); bool ns = fabsf(cc) > .5f; float off = ns ? fl(g.x / AVE + .5f) * AVE - g.x : fl(g.z / ST + .5f) * ST - g.z, aim = card + clampf(off * (ns ? cc : -sinf(card)) * .03f, -.6f, .6f); tx = clampf(wrapf(aim - g.yaw) * 2.4f, -1, 1); }
    else if (g.autop) tx = clampf(sinf(g.t * .3f) * .16f - sinf(g.yaw) * 1.1f, -1, 1);
    if (!iy && g.has_alt) ty = clampf((g.altT + (g.autop && !g.street ? sinf(g.t * .3f) * 14 : 0) - g.y) / 22, -1.5f, 1);
    g.boost = held & KEY_A ? 1 : 0; float want = (18 + g.throttle * 55) * (g.boost ? 1.9f : held & KEY_B ? .4f : 1) * (1 - low * .3f), k = 1 - expf(-dt * 3);
    g.speed += (want - g.speed) * k; g.roll += (tx * -.75f - g.roll) * k; g.pitch += (ty * .5f - g.pitch) * k; g.yaw += tx * dt * (.85f + low * .55f);
    g.x += sinf(g.yaw) * g.speed * dt; g.z += cosf(g.yaw) * g.speed * dt; g.y = clampf(g.y + sinf(g.pitch) * g.speed * dt, 6, 215);
    if (g.y > 48 && !(g.has_alt && g.altT == 8)) g.street = false; else if (g.y < 24 && !g.has_alt && !iy) { g.street = true; g.has_alt = true; g.altT = maxf(8, g.y); }
    g.M += (.2f + lowness(g.y) * .16f - g.M) * .06f; g.cam += (g.yaw - g.cam) * (1 - expf(-dt * 3.2f));
    int cx = fl(g.x / AVE), cz = fl(g.z / ST); for (int j = -1; j < 2; j++) { Cell *c = cell(cx, cz + j); for (int i = 0; i < c->n; i++) { Bld *b = &c->b[i]; float bx = b->x / 32.0f, bz = b->z / 32.0f, px = b->w / 32.0f + 5 - fabsf(g.x - bx), pz = b->d / 32.0f + 5 - fabsf(g.z - bz), py = b->h / 32.0f + 5 - g.y; if (px <= 0 || pz <= 0 || py <= 0) continue;
        if (py < 10 && py < minf(px, pz) + 6) { g.y += minf(py, dt * 95); continue; }
        if (px < pz) g.x += (g.x < bx ? -1 : 1) * minf(px, dt * 120); else g.z += (g.z < bz ? -1 : 1) * minf(pz, dt * 120);
        g.yaw += wrapf(card_of(g.yaw, px < pz) - g.yaw) * minf(1, dt * (ix ? 2 : 4)); g.speed *= 1 - dt * .8f; } }
}

#ifdef PROBE
void probe(int cmd, float x, float y, float z, float yaw) {
    g.screen = SC_FLY; g.autop = g.has_way = false; g.jet.state = J_FLY; g.p.on = false; g.mix = 0; g.x = x; g.y = y; g.z = z; g.yaw = g.cam = yaw; g.speed = 20; g.has_alt = true; g.altT = y; g.street = y < 24;
    if (cmd == 2) { g.y = 200; Spot s = spot(x, 95, z, yaw); Jet *j = &g.jet; j->to = s; j->x = s.x; j->z = s.z; j->y = s.y + GEAR; j->yaw = s.yaw; j->state = J_PARKED; j->gear = true; g.x = j->x; g.y = j->y; g.z = j->z; step_out(); g.mix = 1; }
}
#endif
