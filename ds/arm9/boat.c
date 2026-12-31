// The marina on the east river, five boats, and water that moves: a swell, the wakes of the ships that go up and down, and the wake he leaves himself.
// The water is a square of heights that goes along with the eye. The same heights are drawn, float the boats, and throw them
#pragma GCC optimize("Os")
#include "game.h"
#include "art.h"
#define SPAN (LOOP * ST)
#define G_ 21.0f
static float mn(float a, float b) { return a < b ? a : b; }
static float mx(float a, float b) { return a > b ? a : b; }
//                              name         top  pull hump turn  grip jet   mass wake  half width, nose, tail, where he stands, sits: 0 hidden
const Hull hulls[N_BOAT] = {
    {"Grebe",       74, 34, 13, 2.3f,  2.4f, .85f, .5f,  .55f, 1,    2.8f, 2.4f, -.5f, 1.5f, "R in the air: flip or roll"},
    {"Shearwater",  88, 24, 20, 1.35f, 1.7f, .3f,  1.3f, 1,    1.9f, 5.6f, 4.8f, -1.2f, 1.2f, "R: trim the bow up"},
    {"Gannet",     138, 34, 30, .95f,  1.3f, .3f,  1.8f, .8f,  2.9f, 8.2f, 6.4f, 0, 0, "R: both engines"},
    {"Pelican",     27, 9,  99, .9f,   2.6f, .9f,  9,    2.3f, 3.1f, 6.2f, 6,    0, 0, "R: the water cannon"},
    {"Tern",        40, 13, 17, 1.5f,  3.4f, 0,    .6f,  .5f,  1.3f, 4,    3.1f, -1.9f, 1, "R: up on the foils"},
};
Boat bt; Water wt; static bool away_[N_BOAT]; static float at_[N_BOAT][3];
static const float home_[N_BOAT][3] = {{733, 12, 0}, {752, 13, 0}, {774, 14, 0}, {748, -15, PI_F}, {772, -12, PI_F}};       // from the middle of the pier
static const struct { float x, v, phase; int8_t kind; } ships[N_SHIP] = {{956, 17, 0, 0}, {846, -11, 700, 1}, {956, 17, 1450, 0}, {846, -14, 2200, 0}};

float dock_z(float z) { return DOCK_Z + fl((z - DOCK_Z) / SPAN + .5f) * SPAN; }
void boat_at(int k, float near, float *x, float *z, float *yaw) { if (bt.in && k == bt.kind) { *x = bt.x; *z = bt.z; *yaw = bt.yaw; } else if (away_[k]) { *x = at_[k][0]; *z = at_[k][1]; *yaw = at_[k][2]; } else { *x = home_[k][0]; *z = dock_z(near) + home_[k][1]; *yaw = home_[k][2]; } }
bool boat_left(int k) { return away_[k]; }
void ship_at(int i, float near, float *x, float *z, float *v) { float a = ships[i].phase + ships[i].v * (g.t - fl(g.t / 2800) * 2800); *x = ships[i].x; *z = a + fl((near - a) / SPAN + .5f) * SPAN; *v = ships[i].v; }
int ship_kind(int i) { return ships[i].kind; }
float ship_top(float x, float z, float *v) { if (fabsf(x - 900) > 70) return 0; for (int i = 0; i < N_SHIP; i++) { float X, Z; ship_at(i, z, &X, &Z, v); float b = (z - Z) * (*v > 0 ? 1 : -1), a = fabsf(x - X); if (a > 6.5f || fabsf(b) > 25) continue; return ships[i].kind ? b > 8 && a < 4 ? 12 : 4.5f : b > 20 ? 4 : 11; } return 0; }

// ---- the water
float water_h(float x, float z) {
    if (!wt.on) return 0; float i = (x - wt.x0) / WAVE_S, j = (z - wt.z0) / WAVE_S; int a = fl(i), b = fl(j); if (a < 0 || b < 0 || a >= WAVE_N - 1 || b >= WAVE_N - 1) return 0; i -= a; j -= b; const int16_t *p = &wt.h[b][a];
    float t = p[0] + (p[1] - p[0]) * i, u = p[WAVE_N] + (p[WAVE_N + 1] - p[WAVE_N]) * i; return (t + (u - t) * j) / 32; }
__attribute__((optimize("O2"), target("arm"))) void water_step(float dt) {
    const Cam *c = &g.eye; wt.on = g.live && c->x > 640 && c->x < 1160 && c->y < 60; if (!wt.on) return; wt.t += dt; if (wt.t > 6283.185f) wt.t -= 6283.185f;
    float s = sinf(c->yaw), k = cosf(c->yaw); wt.x0 = (fl((c->x + s * 46) / WAVE_S) - WAVE_N / 2) * WAVE_S; wt.z0 = (fl((c->z + k * 46) / WAVE_S) - WAVE_N / 2) * WAVE_S; float dz = dock_z(c->z), T = wt.t; int amp = (int)((.62f + .75f * g.o.rain) * 32);
    int ca[WAVE_N]; for (int i = 0; i < WAVE_N; i++) { float x = wt.x0 + i * WAVE_S, e = mn(x - 700, 1100 - x), f = e <= 0 ? 0 : clampf(.3f + e / 90, 0, 1); int m = i < WAVE_N - 1 - i ? i : WAVE_N - 1 - i; ca[i] = (int)(f * 256) * (m > 3 ? 3 : m) / 3; }
    float sX[N_SHIP], sZ[N_SHIP], sv[N_SHIP]; for (int n = 0; n < N_SHIP; n++) ship_at(n, c->z, &sX[n], &sZ[n], &sv[n]);
    for (int j = 0; j < WAVE_N; j++) {
        float z = wt.z0 + j * WAVE_S, calm = clampf((fabsf(z - dz) - 40) / 70, .2f, 1); int m = j < WAVE_N - 1 - j ? j : WAVE_N - 1 - j, r = (m > 3 ? 3 : m) * 256 / 3, a1 = sinLerp((int)((z * .105f - T * 1.5f) * 5215.19f)), p2 = (int)((z * .17f + T * 1.9f) * 5215.19f), p3 = (int)((z * .06f - T * 1.2f) * 5215.19f), x2 = (int)(.075f * WAVE_S * 5215.19f), x3 = (int)(.21f * WAVE_S * 5215.19f); p2 += (int)(wt.x0 * .075f * 5215.19f); p3 -= (int)(wt.x0 * .21f * 5215.19f);
        int s2 = sinLerp(p2), o2 = sinLerp(p2 - x2), s3 = sinLerp(p3), o3 = sinLerp(p3 + x3), k2 = 2 * cosLerp(x2), k3 = 2 * cosLerp(x3); int lee = (int)(calm * 256), row[WAVE_N]; for (int i = 0; i < WAVE_N; i++) { row[i] = 8192 + (a1 * 5 + s2 * 3 + s3 * 2) * 205 / 2048; row[i] = row[i] * amp >> 12; int n2 = (k2 * s2 >> 12) - o2, n3 = (k3 * s3 >> 12) - o3; o2 = s2; s2 = n2; o3 = s3; s3 = n3; }                                  // about twice amp from trough to crest
        for (int n = 0; n < N_SHIP; n++) { float X = sX[n], Z = sZ[n], v = sv[n], b = (Z - z) * (v > 0 ? 1 : -1) + 22; if (b < 0 || b > 210) continue; int cx = U(X - wt.x0), out = U(5.5f + b * .36f), high = (int)((ships[n].kind ? 74 : 96) * mn(b / 14, 1) * (1 - b / 210)), in = (int)(high * .32f * (1 + sinf(b * .42f)));
            for (int i = 0; i < WAVE_N; i++) { int d = i * U(WAVE_S) - cx; d = d < 0 ? -d : d; int h = d < out ? in : 0, g = d < out ? out - d : d - out, e = g < 288 ? high * (288 - g) * 228 >> 16 : 0; row[i] += e > h ? e : h; } }          // the V behind a ship, and the smaller waves between its arms
        for (int i = 0; i < WAVE_N; i++) { int x = (int)(wt.x0 + i * WAVE_S); wt.h[j][i] = (row[i] * (x < 830 ? lee : 256) >> 8) * (ca[i] * r >> 8) >> 8; } }
    int gx = wt.x0 * 32, gz = wt.z0 * 32, bx = U(bt.x - wt.x0), bz = U(bt.z - wt.z0), sq = U(WAVE_S); for (int q = 1; q < N_TRAIL - 1; q++) { int m = bt.ti - q; const Trail *w = &bt.trail[m < 0 ? m + N_TRAIL : m]; if (w->a <= 0) continue; int age = w->age; if (age <= 64 || age > 1792) continue;          // his own, two ridges that spread and sink
        int o = w->w + (age * 115 >> 8), cx = w->x - gx, cz = w->z - gz, ox = w->c * o >> 8, oz = w->s * o >> 8, high = w->a * (1792 - age) * 37 >> 16; if (bt.in && abs(cx - bx) + abs(cz - bz) < U(18)) continue;
        for (int e = -1; e < 2; e += 2) { int x = cx + ox * e, z = cz - oz * e; if (x < 0 || z < 0) continue; int a = x / sq, b = z / sq; for (int j = b; j < b + 2; j++) for (int i = a; i < a + 2; i++) { if (i < 1 || j < 1 || i >= WAVE_N - 1 || j >= WAVE_N - 1) continue; int u = abs(x - i * sq), v = abs(z - j * sq), d = u > v ? u + v * 3 / 8 : v + u * 3 / 8; d = sq * 5 / 4 - d; if (d <= 0) continue; int l = 2 * amp + (high * d * 341 >> 16); if (l > wt.h[j][i]) wt.h[j][i] = l; } } } }

// ---- in and out
bool boat_near(int *which) { Pilot *p = &g.p; if (!p->on || p->state == P_DRIVE || p->state == P_BOAT || p->state == P_HANG || p->y > 7 || fabsf(p->x - 900) > 240) return false; int b = -1; float bd = 12; for (int k = 0; k < N_BOAT; k++) { float x, z, y; boat_at(k, p->z, &x, &z, &y); float s = sinf(y), c = cosf(y), dx = p->x - x, dz = p->z - z, l = mx(0, fabsf(dx * c - dz * s) - hulls[k].w), m = mx(0, fabsf(dx * s + dz * c) - hulls[k].tail), D = hypotf(l, m); if (D < bd) { bd = D; b = k; } } *which = b; return b >= 0; }
void boat_in(int k) { Pilot *p = &g.p; float x, z, y; boat_at(k, p->z, &x, &z, &y); bt = (Boat){.in = true, .kind = k, .x = x, .z = z, .yaw = y, .best = bt.best, .wet = 1}; bt.y = bt.w = water_h(x, z); p->state = P_BOAT; p->ride = p->swings = p->hook = 0; p->flip = 0; p->vy = 0; p->line = 0; rope.state = 0; p->say = hulls[k].name; p->sayt = 2.5f; sfx(SFX_DOOR); }
static void leave(void) { Boat *b = &bt; away_[b->kind] = true; at_[b->kind][0] = b->x; at_[b->kind][1] = b->z; at_[b->kind][2] = b->yaw; b->in = false; }
static void thrown(const char *t, float up) { Boat *b = &bt; Pilot *p = &g.p; leave(); { float X = b->x < 900 ? 697.5f : 1102.5f, Z = b->z; wall_push(&X, &Z, .45f, .8f); p->sx = X; p->sz = Z; p->sy = .45f; } p->state = P_AIR; p->pose = POSE_JUMP; p->x = b->x; p->z = b->z; p->y = mx(b->y, 0) + 4; p->vx = b->vx * .5f; p->vz = b->vz * .5f; p->vy = up; p->swings = 1; p->flip = .85f; p->say = t; p->sayt = 2.5f; g.jet.gear = g.jet.gear; sfx(SFX_LAUNCH); }
void boat_button(void) {
    Boat *b = &bt; Pilot *p = &g.p; if (b->air > 0) return; float best = 14, X = 0, Z = 0, Y = 0; float dz = dock_z(b->z), px = clampf(b->x, 702, DOCK_X1 - 2), D = hypotf(b->x - px, b->z - dz); if (D < best) { best = D; X = px; Z = dz + clampf(b->z - dz, -2, 2); Y = DOCK_Y; }
    for (int e = -1; e < 2; e += 2) { float w = e < 0 ? b->x - 700 : 1100 - b->x; if (w < best) { best = w; X = e < 0 ? 697.5f : 1102.5f; Z = b->z; Y = .45f; float a = X, c = Z; if (wall_push(&a, &c, .45f, .8f)) { X = a; Z = c; } } }
    if (best < 14) { if (fabsf(b->f) > 12) { p->say = "Slow down first"; p->sayt = 1.5f; return; } leave(); p->state = P_GROUND; p->x = X; p->z = Z; p->y = Y; p->vx = p->vz = p->vy = 0; p->yaw = b->yaw; p->sx = X; p->sz = Z; p->sy = Y; p->pose = POSE_IDLE; p->by = 1; p->bx = p->bz = 0; sfx(SFX_DOOR); return; }
    thrown("A: open wings  Y: the jet", 46); }        // out in the middle there is only up
const char *boat_hint(void) { return bt.air > 0 ? "In the air" : fabsf(bt.x - 900) > 186 || (fabsf(bt.z - dock_z(bt.z)) < 17 && bt.x < DOCK_X1 + 12) ? "Y: Step ashore" : "Y: Leap out"; }
const char *boat_tip(void) {
    const Boat *b = &bt; if (g.p.sayt > 0 && g.p.say) return g.p.say; if (b->air > .5f && b->kind == B_GREBE && !b->spin) return "R and the pad: flip or roll"; if (b->time < 6) return b->kind == B_TERN ? "Steer across the wind  B: spill" : "A: throttle  B: astern"; if (b->time < 11) return hulls[b->kind].tip; if (b->time < 16) return b->kind == B_TERN ? "A: lean out against the heel" : "Cross a wake fast to jump it";
    if (b->kind == B_TERN && b->luff) return "Into the wind: turn away"; if (b->kind == B_TERN && fabsf(b->heel) > .8f) return "Going over! A: lean out"; return ""; }
float wind_dir(void) { return 1.2f + sinf(g.t * .021f) * .5f; }            // which way it blows

// ---- under way
static void spray(float x, float y, float z, float vx, float vy, float vz) { Drop *d = &wt.drop[wt.di = (wt.di + 1) % N_DROP]; *d = (Drop){x, y, z, vx, vy, vz, .9f}; }
void boat_step(float dt, int ix, int iy, uint32_t held, uint32_t dn) {
    Boat *b = &bt; const Hull *k = &hulls[b->kind]; Pilot *p = &g.p; bool gas = held & KEY_A || (iy > 0 && b->air <= 0), back = held & KEY_B || (iy < 0 && b->air <= 0), hit = dn & KEY_R, r = held & KEY_R, sail = b->kind == B_TERN; float f0 = b->f; b->time += dt;
    float s = sinf(b->yaw), c = cosf(b->yaw), L = (k->nose + k->tail) * .42f, hb = water_h(b->x + s * L, b->z + c * L), hs = water_h(b->x - s * L, b->z - c * L), hl = water_h(b->x - c * k->w, b->z + s * k->w), hr = water_h(b->x + c * k->w, b->z - s * k->w), w = hb * .3f + hs * .3f + (hl + hr) * .2f, vs = clampf((w - b->w) / mx(dt, .01f), -16, 19), slope = (hb - hs) / (2 * L); b->w = w;
    float f = b->vx * s + b->vz * c, l = b->vx * c - b->vz * s, top = k->top * (sail ? 1 : .5f + .5f * g.throttle), push = 0, astern = 0; bool afloat = b->air <= 0;
    b->heat = mx(0, b->heat - dt * .16f); if (b->kind == B_GANNET && hit && b->heat < 1 && b->nitro <= 0) { b->nitro = 2.2f; b->heat += .7f; sfx(SFX_LAUNCH); } b->nitro = mx(0, b->nitro - dt); if (b->nitro > 0) { gas = true; top = k->top * 1.22f; }
    float trim = b->kind == B_SHEARWATER && r ? 1 : 0; b->trim += (trim - b->trim) * mn(1, dt * 4); top *= 1 + b->trim * .14f; b->jet = b->kind == B_PELICAN && r;
    // a hull pushes water until it is going fast enough to climb on top of it. Below that speed it squats and labours; above it, it flies along the surface
    float want = f > k->hump ? 1 : f < k->hump * .72f ? 0 : b->plane; b->plane += (want - b->plane) * mn(1, dt * 1.7f); float near_top = (f > k->hump * .55f && b->plane < .8f ? k->hump * 1.25f + (top - k->hump * 1.25f) * b->plane : top); if (k->hump > 90) near_top = top;
    if (sail) {                                                        // no engine: what the wind gives, by how far off it he points
        float off = fabsf(wrapf(b->yaw - wind_dir() - PI_F)), gust = .85f + .15f * sinf(g.t * .9f) + .25f * g.o.rain, drive = off < .62f ? 0 : off < 1.6f ? (off - .62f) / .98f : 1 - (off - 1.6f) * .26f, side = sinf(wrapf(b->yaw - wind_dir())); bool spill = back; b->luff = off < .62f; b->side += ((side > 0 ? 1 : -1) - b->side) * mn(1, dt * 5);
        push = drive * gust * k->pull * (spill ? .1f : 1); near_top = top * mx(.2f, drive * gust) * (b->foil > .6f ? 1.5f : 1); float over = side * gust * (spill ? .2f : 1.05f) * (1 + b->foil * .1f) - (gas ? side * .62f : 0); b->heel += (over - b->heel) * mn(1, dt * .9f); if (fabsf(b->heel) > 1.02f && afloat) { b->heel = 0; b->vx = b->vz = 0; thrown("Over she goes", 24); return; }
        b->foil += ((r && f > 20 ? 1 : 0) - b->foil) * mn(1, dt * 1.6f); gas = push > 0; if (spill) f -= f * .4f * dt; }
    else { push = gas && afloat ? k->pull * (b->nitro > 0 ? 2 : 1) : 0; astern = back && afloat ? 1 : 0; }
    if (afloat) {
        if (push > 0) f += push * (1.06f - mx(0, f) / mx(near_top, 1)) * dt; f -= f * (gas ? .04f : f > k->hump ? .32f : .55f) * dt; if (astern > 0) f = f > .5f ? f - (9 + 6 / k->mass) * dt : mx(-8, f - 7 * dt);       // there are no brakes on a boat, only astern
        f -= slope * G_ * .8f * dt;                                      // up a wave costs, down one pays: it can be ridden
        b->steer += (ix - b->steer) * mn(1, dt * (k->mass > 5 ? 2 : 4.5f)); float way = clampf(fabsf(f) / (k->hump > 90 ? 9 : 15), 0, 1) * (1 - k->jet) + k->jet * (gas || astern > 0 ? 1 : .12f), turn = k->turn * way * (1 - .45f * clampf(f / k->top, 0, 1)) * (f < -1 ? -1 : 1) * (1 - b->trim * .4f); if (b->kind == B_PELICAN) turn = k->turn * (.75f + .25f * way);
        float a = b->steer * turn * dt, o = b->yaw; b->yaw = wrapf(b->yaw + a); f -= fabsf(b->steer) * f * .3f * dt; float vx = sinf(o) * f + cosf(o) * l, vz = cosf(o) * f - sinf(o) * l; s = sinf(b->yaw); c = cosf(b->yaw); f = vx * s + vz * c; l = vx * c - vz * s; l *= expf(-k->grip * (1 - .35f * b->plane) * dt); }        // the bow comes round first and the rest slides after it
    b->vx = s * f + c * l; b->vz = c * f - s * l; b->x += b->vx * dt; b->z += (b->vz + (b->plane < .5f ? .8f : 0)) * dt; b->f = f;
    // up and down. Water pushes up and never pulls down, so off the back of a steep wave there is nothing under it but air
    float lift = b->foil * 1.7f, sit = w + lift - .12f; vs = mn(vs + slope * mx(f, 0) * (k->mass < 1 ? .75f : .55f), 21);          // the face of a wave throws him, harder the faster he takes it
    b->vy -= G_ * dt; float gap = b->y - sit; if (gap < 0) { float in = -gap; if (in > 1.6f) in = 1.6f; b->vy += (in * (b->foil > .5f ? 40 : 95) - (b->vy - vs) * (vs > b->vy && k->mass < 5 ? 19 : 8.5f)) * dt; if (b->vy > 21) b->vy = 21; if (b->y < sit - 1.7f) b->y = sit - 1.7f; } b->y += b->vy * dt; if (b->y < -.7f) { b->y = -.7f; b->vy = mx(b->vy, 0); }
    bool up = b->y > sit + .35f && b->foil < .3f; float lie = -atanf(slope) - b->plane * .05f - (push > 0 && b->plane < .7f && f > 3 ? .1f : 0) - b->trim * (.05f + .05f * sinf(g.t * 7)), roll = sail ? b->heel * .8f : clampf((hr - hl) / (2 * k->w), -.3f, .3f) * .7f + b->steer * clampf(f / 40, 0, 1) * (k->mass < 1 ? .5f : k->mass > 5 ? -.12f : .28f); lie = -lie; roll = -roll;
    if (up) {
        b->air += dt; if (b->air > .12f) { b->steer *= 1 - mn(1, dt * 3); b->pitch += (clampf(b->vy * .012f, -.35f, .3f) - (iy > 0 ? .35f : iy < 0 ? -.35f : 0) - b->pitch) * mn(1, dt * 1.8f); }
        if (b->kind == B_GREBE && r && !b->spin && b->air > .15f && (ix || iy)) { b->spin = ix ? 1 : 2; b->way = ix ? ix : iy; b->turned = 0; sfx(SFX_LINE); } if (b->spin) { float q = mn(9.4f * dt, 2 * PI_F - b->turned); b->turned += q; if (b->turned >= 2 * PI_F - .8f && !b->done) { b->done = true; } } }
    else { if (b->air > .3f) {                                           // back down
            float off = b->spin && !b->done ? 1 : fabsf(b->pitch - lie), slam = mx(0, vs - b->vy); if (off > .75f) { b->air = 0; b->spin = 0; b->done = false; b->turned = 0; b->vx *= .3f; b->vz *= .3f; thrown("Wiped out", 22); return; }
            float lose = clampf((slam - 7) * .012f / mn(k->mass, 2) + mx(0, off - .22f) * .6f, 0, .4f); b->vx *= 1 - lose; b->vz *= 1 - lose; b->shake = clampf(slam * .03f, 0, .7f); sfx(SFX_CRASH); for (int i = 0; i < 6; i++) { float a = i * 1.05f; spray(b->x + s * k->nose * .4f, w + .5f, b->z + c * k->nose * .4f, sinf(a) * 9 + b->vx * .5f, 9 + (i & 1) * 5, cosf(a) * 9 + b->vz * .5f); }
            
#ifdef PROBE
            dbg[47]++; dbg[36] += (int)(b->air * 100); if (b->done) dbg[37]++;
#endif
            if (b->air > .55f || b->done) { static char t[28]; int n = (int)(b->air * 10); const char *q = b->done ? b->spin == 1 ? "Barrel roll  " : b->way > 0 ? "Front flip  " : "Back flip  " : b->air > b->best ? "Best jump yet  " : "Air  "; int m = 0; while (q[m]) { t[m] = q[m]; m++; } t[m++] = '0' + n / 10; t[m++] = '.'; t[m++] = '0' + n % 10; t[m++] = 's'; t[m] = 0; p->say = t; p->sayt = 2.5f; g.swell = 1; music_note(b->done ? 9 : 5); if (b->air > b->best) b->best = b->air; } }
        b->air = 0; b->spin = 0; b->done = false; b->turned = 0; b->pitch += (lie - b->pitch) * mn(1, dt * (k->mass > 5 ? 3 : 7)); b->roll += (roll - b->roll) * mn(1, dt * (k->mass > 5 ? 2.5f : 6)); }
    // what it can hit: the banks, the pier, the bridge, the ships and the other boats
    float hard = 0; for (int i = 0; i < 3; i++) { float at = i == 0 ? k->nose - k->w * .8f : i == 1 ? 0 : -k->tail + k->w, R = k->w * .85f, X = b->x + s * at, Z = b->z + c * at, x = X, z = Z; x = clampf(x, 700 + R, 1100 - R); if (b->y < 8) wall_push(&x, &z, b->y > 1.5f ? b->y : 0, R);
        for (int n = 0; n < N_SHIP; n++) { float sx, sz, v; ship_at(n, z, &sx, &sz, &v); float qx = 5.6f + R - fabsf(x - sx), qz = 24 + R - fabsf(z - sz); if (qx <= 0 || qz <= 0 || b->y > 5) continue; if (qx < qz) x += x < sx ? -qx : qx; else z += z < sz ? -qz : qz; }
        for (int n = 0; n < N_BOAT; n++) { if (n == b->kind) continue; float sx, sz, y; boat_at(n, z, &sx, &sz, &y); float dx = x - sx, dz = z - sz, D = hypotf(dx, dz), q = R + hulls[n].w * 1.4f - D; if (q > 0 && D > .1f && b->y < 3) { x += dx / D * q; z += dz / D * q; } }
        float dx = x - X, dz = z - Z, D = hypotf(dx, dz); if (D < .001f) continue; float nx = dx / D, nz = dz / D, v = b->vx * nx + b->vz * nz; b->x += dx; b->z += dz; b->yaw += clampf((dx * c - dz * s) * at / (at * at + 9), -.1f, .1f); if (v < 0) { if (-v > hard) hard = -v; b->vx -= nx * v * 1.35f; b->vz -= nz * v * 1.35f; } }
    b->ding = mx(0, b->ding - dt); if (hard > 5 && b->ding <= 0) { b->ding = .4f; b->shake = mn(1, hard / 40); sfx(SFX_CRASH); if (hard > 52 && k->mass < 5) { b->vx = b->vz = 0; thrown("Thrown clear! A: open wings", 40); return; } } b->shake *= 1 - mn(1, dt * 5);
    // the trail, spray from the shoulders, and the cannon
    bool wet = b->air <= 0; b->far += fabsf(b->f) * dt; if (b->far > 4.2f || (b->far > .5f && b->trail[b->ti].age > 128)) { b->far = 0; b->ti = (b->ti + 1) % N_TRAIL; b->trail[b->ti] = (Trail){U(b->x - s * k->tail), U(b->z - c * k->tail), 0, (int)(s * 256), (int)(c * 256), U(k->w * .8f), U(wet && b->foil < .4f ? k->wake * clampf(b->f / mn(k->hump, 18), 0, 1) * (1 - .25f * b->plane) : 0)}; }
    if (wet && b->f > k->hump * .6f && b->foil < .5f) for (int e = -1; e < 2; e += 2) { static int turn_; if (++turn_ & 1 && fabsf(b->steer) < .3f) continue; float j = (turn_ * 37 & 15) * .1f, v = mn(b->f, 70); spray(b->x + s * k->nose * .35f + c * e * k->w, w + .3f, b->z + c * k->nose * .35f - s * e * k->w, b->vx * .55f + c * e * v * (.12f + j * .06f), 3 + v * (.05f + j * .05f), b->vz * .55f - s * e * v * (.12f + j * .06f)); }
    if (b->jet) spray(b->x + s * 1, b->y + 8, b->z + c * 1, b->vx + s * 34 + sinf(g.t * 9) * c * 3, 17 + sinf(g.t * 13) * 2, b->vz + c * 34 - sinf(g.t * 9) * s * 3);
    p->x = b->x + s * k->stand; p->z = b->z + c * k->stand; p->y = b->y + k->deck; p->vx = b->vx; p->vz = b->vz; p->vy = 0; p->yaw = b->yaw; p->ph = 0; p->pose = b->kind == B_GREBE && b->plane > .5f ? POSE_LAND : POSE_IDLE; p->bank = b->roll; p->sayt = mx(0, p->sayt - dt); p->wet = 0; float look = b->yaw + clampf(atan2f(l, mx(f, 10)) * .5f, -.45f, .45f); p->cam = wrapf(p->cam + wrapf(look - p->cam) * mn(1, dt * 3.2f)); (void)f0; }
void boat_tick(float dt) {
    int da = (int)(dt * 256 + .5f); for (int i = 0; i < N_TRAIL; i++) if (bt.trail[i].age < 9999) bt.trail[i].age += da; for (int i = 0; i < N_DROP; i++) { Drop *d = &wt.drop[i]; if (d->t <= 0) continue; d->t -= dt; d->vy -= 26 * dt; d->x += d->vx * dt; d->y += d->vy * dt; d->z += d->vz * dt; if (d->y < 0) d->t = 0; }
    float X = g.p.on ? g.p.x : g.x, Z = g.p.on ? g.p.z : g.z; if (!(bt.in && g.p.on && g.p.state == P_BOAT)) bt.in = false; for (int k = 0; k < N_BOAT; k++) if (away_[k] && hypotf(at_[k][0] - X, at_[k][1] - Z) > 620) away_[k] = false;          // someone brings it back
    Pilot *p = &g.p; float v; if (p->on && p->state == P_GROUND && p->y > 2 && p->y < 14 && ship_top(p->x, p->z, &v) > 0) p->z += v * dt; }
Cam boat_cam(void) {
    Boat *b = &bt; const Hull *k = &hulls[b->kind]; Pilot *p = &g.p; float d = 9 + (k->nose + k->tail) * .75f + clampf(b->f * .05f, 0, 5) + (b->kind == B_TERN ? 5 : 0), h = 4.4f + (k->nose + k->tail) * .13f + (b->kind == B_PELICAN ? 2 : 0), s = sinf(p->cam), c = cosf(p->cam), q = b->shake * sinf(g.t * 70); while (d > 5 && in_wall(b->x - s * d, 3 + h, b->z - c * d, .7f)) d -= 1;
    p->cd += (d - p->cd) * (d < p->cd ? .4f : .08f); b->eye += (b->y - b->eye) * (b->air > .2f ? .12f : .07f); float X = b->x - s * p->cd, Z = b->z - c * p->cd, y = mx(b->eye + h, water_h(X, Z) + 1.6f); return (Cam){X, y + q * .5f, Z, p->cam, -.15f + q * .012f, b->roll * -.16f}; }
#ifdef PROBE                                                       // a test helmsman: 1 and 2 flat out up and down the river, in and out of the ships' wakes, 3 any button at all. Tipped out, he takes the next boat
int bbot; void boat_bot(uint32_t *held, uint32_t *dn) {
    static int tick, ashore, kind; if (!bbot || !g.p.on) return; if (g.p.state != P_BOAT) { if (++ashore > 90) { extern void probe(int, float, float, float, float); ashore = 0; kind = (kind + 1) % N_BOAT; probe(23, kind, 900, g.p.z, bbot > 1 ? PI_F : 0); } return; } ashore = 0; tick++; if (bbot > 2) { static uint32_t mash; if (tick % 23 == 0) mash = (mash * 1103515245 + 12345 + tick) & 0x7FFFFFFF; uint32_t q = (mash >> 8) & (KEY_A | KEY_B | KEY_R | KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN), o; if (mash >> 24 & 3) q |= KEY_A; if ((mash >> 27) == 3) q |= KEY_Y; static uint32_t was_; o = was_; was_ = q; *held = q; *dn = q & ~o; return; } uint32_t k = KEY_A; float want = bbot > 1 ? PI_F : 0, mid = 900 + 45 * sinf(g.t * .23f); want += clampf((mid - bt.x) * .02f, -.9f, .9f) * (bbot > 1 ? -1 : 1); float e = wrapf(want - bt.yaw); if (fabsf(e) > .06f) k |= e > 0 ? KEY_RIGHT : KEY_LEFT; if (bt.kind != B_PELICAN && (tick % 150) < 40) k |= KEY_R; if (bt.kind == B_GREBE && bt.air > .2f) k |= KEY_R | KEY_RIGHT; if (bt.kind == B_TERN && fabsf(bt.heel) < .4f) k &= ~KEY_A;
    *dn = k & ~*held; *held = k; static uint32_t was; *dn = k & ~was; was = k; dbg[30] = (int)(bt.air * 100); if (dbg[31] < (int)(bt.best * 100)) dbg[31] = (int)(bt.best * 100); }
#endif
