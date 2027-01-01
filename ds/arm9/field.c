// The airfield across the east river, and the Peregrine: a stealth fighter that has to be flown, not pointed.
// It turns by banking and pulling, and a hard turn costs speed. Too slow and it falls. It needs a runway to leave and to come back to
#include "game.h"
#pragma GCC optimize("Os")
#define GEAR 1.7f
#define FLOOR .45f
#define G_ 20.0f
#define SPAN (LOOP * ST)
#define FTR (g.craft == V_PEREGRINE)
static float mn(float a, float b) { return a < b ? a : b; }
static float mx(float a, float b) { return a > b ? a : b; }
Fighter ft;
static void say(const char *s, float t) { ft.say = s; ft.sayt = t; }

// ---- the ground
float field_z(float z) { return fl((z - 1400) / SPAN + .5f) * SPAN; }                       // the city loops, and so does the field
bool field_in(float x, float z) { return zone(fl(x / AVE), fl(z / ST)) == Z_FIELD; }
bool paved(float x, float z) {
    z -= field_z(z); if (fabsf(x - RUN_X) < RUN_W + 1) return z > RUN_A - 40 && z < RUN_B + 40; if (z > 1340 && z < 1510 && x > 1144 && x < 1242) return true;
    if (fabsf(x - 1232) < 10) return z > RUN_A + 8 && z < RUN_B - 8; return x > 1222 && x < RUN_X && (fabsf(z - RUN_A - 20) < 12 || fabsf(z - 1425) < 12 || fabsf(z - RUN_B + 20) < 12); }
void fighter_at(float near, float *x, float *y, float *z, float *yaw) { if (ft.away) { *x = ft.x; *y = ft.y; *z = ft.z; *yaw = ft.yaw; } else { *x = BAY_X; *y = FLOOR; *z = BAY_Z + field_z(near); *yaw = PI_F / 2; } }
bool fighter_near(void) { Pilot *p = &g.p; if (!p->on || FTR || p->state == P_DRIVE || p->state == P_BOAT || p->state == P_HANG) return false; float x, y, z, w; fighter_at(p->z, &x, &y, &z, &w); return fabsf(p->y - y) < 5 && hypotf(p->x - x, p->z - z) < 11; }
void fighter_push(float *x, float *z) {                             // it is solid: a long narrow middle and the wings
    if (FTR || !field_in(*x, *z)) return; float X, Y, Z, w; fighter_at(*z, &X, &Y, &Z, &w); if (g.p.y > Y + 2.4f) return; float s = sinf(w), c = cosf(w), dx = *x - X, dz = *z - Z, a = dx * c - dz * s, b = dx * s + dz * c, side = 2.1f - fabsf(a), end = b > 0 ? 8.2f - b : b + 7.6f; if (side <= 0 || end <= 0) return;
    if (side < end) a += a < 0 ? -side : side; else b += b > 0 ? end : -end; *x = X + a * c + b * s; *z = Z - a * s + b * c; }
void field_tick(float dt) {
    ft.sayt = mx(0, ft.sayt - dt); ft.cone = mx(0, ft.cone - dt); if (FTR || !ft.away) return; float X = g.p.on ? g.p.x : g.x, Z = g.p.on ? g.p.z : g.z; if (hypotf(X - ft.x, Z - ft.z) > 380) ft.away = ft.belly = false; }        // towed back in when no one is looking

// ---- in and out of it
void fighter_in(void) {
    Jet *j = &g.jet; float x, y, z, w; if (FTR) { x = j->x; y = j->y - GEAR; z = j->z; w = j->yaw; } else { if (g.craft) { Berth *b = &g.fleet[g.craft]; b->x = j->x; b->y = j->y - GEAR; b->z = j->z; b->yaw = j->yaw; b->away = true; } fighter_at(g.p.z, &x, &y, &z, &w); }
    if (ft.belly) { say("It will not fly like that", 3); g.p.say = ft.say; g.p.sayt = 3; return; }
    g.craft = V_PEREGRINE; g.p.on = false; j->state = J_FLY; j->gear = true; j->to.luna = false; g.x = x; g.y = y + GEAR; g.z = z; g.yaw = g.cam = w; g.speed = g.pitch = g.roll = g.boost = 0; g.roll_ = g.loop = g.dive = g.boom = 0; g.glide = g.street = g.autop = g.has_way = g.has_alt = false; g.p.sayt = 0; g.cd = 18;
    ft = (Fighter){.gear = true, .ground = true}; say("A: power. Out, then right to the runway", 6); if (x > 1200) say("A: power  B: brakes", 3); sfx(SFX_LAUNCH); }
void fighter_home(void) { ft = (Fighter){0}; }
void fighter_leave(void) { Jet *j = &g.jet; ft.away = true; ft.x = j->x; ft.y = j->y - GEAR; ft.z = j->z; ft.yaw = j->yaw; }          // he walked off, and called something else
void fighter_eject(const char *why) {
    float s = sinf(g.yaw), c = cosf(g.yaw), v = mn(g.speed, 44), x = g.x, y = g.y, z = g.z, w = g.yaw; bool hit = why != 0; fighter_home(); g.craft = 0; g.roll = g.pitch = g.boost = 0; jet_away(x - s * 300, z - c * 300);
    g.p = (Pilot){.on = true, .state = P_AIR, .pose = POSE_JUMP, .x = x - s * (hit ? 9 : 2), .y = y + 4, .z = z - c * (hit ? 9 : 2), .vx = s * v * (hit ? -.3f : 1), .vz = c * v * (hit ? -.3f : 1), .vy = 40, .yaw = w, .cam = w, .cd = 14, .up = 4.6f, .tl = -.2f}; g.p.by = 1; g.p.sx = x - s * 12; g.p.sz = z - c * 12; g.p.sy = FLOOR; g.mix = .4f; rope.state = 0;
    g.p.say = why ? why : "Out he goes"; g.p.sayt = 3.5f; g.swell = 1; sfx(SFX_LAUNCH); if (hit) { sfx(SFX_CRASH); g.boom = 1.5f; } }
void fighter_button(void) {                                         // Y gets out, as it does everywhere: on the ground it stops first, in the air it asks
    if (ft.ground) { ft.halt = true; if (g.speed > 3) say("Stopping", 1.5f); return; }
    if (ft.ask > 0) { fighter_eject(0); return; } ft.ask = 2.5f; say("Y again: eject", 2.5f); }
void fighter_wheels(void) {                                         // X
    if (ft.ground) return;
    if (!ft.gear && g.speed > 112) { say("Too fast for the wheels", 1.8f); sfx(SFX_COO); return; } ft.gear = !ft.gear; sfx(SFX_DOOR); say(ft.gear ? "Wheels down" : "Wheels up", 1.4f); }

// ---- how it flies
static void on_ground(float dt, int ix, int iy, uint32_t held) {
    bool go = held & KEY_A; if (go) ft.halt = false; bool stop = ft.halt || held & KEY_B; float v = g.speed; if (ft.halt && v < 1) { ft.halt = false; jet_down(); return; } ft.lit += ((go ? 1 : 0) - ft.lit) * mn(1, dt * 1.6f); g.boost = ft.lit > .5f;
    bool hard = paved(g.x, g.z); float a = ft.lit * (ft.belly ? 0 : 30) - (stop ? 21 : .8f) - (hard ? 0 : 2 + v * .16f) - (ft.belly ? 20 : 0) - v * v * .0009f; v = mx(0, v + a * dt); g.yaw += ix * dt * (v < 24 ? v * .045f : 26 / v);
    ft.path = ft.aoa = 0; ft.load = 1; ft.stall = 0; ft.vec = 0; g.roll += (ix * mn(.06f, v * .002f) - g.roll) * mn(1, dt * 5); float nose = iy > 0 && v > 30 && !ft.belly ? .2f : 0; g.pitch += (nose - g.pitch) * mn(1, dt * 3.4f);
    g.cam += wrapf(g.yaw - g.cam) * mn(1, dt * 3.2f); float x = g.x + sinf(g.yaw) * v * dt, z = g.z + cosf(g.yaw) * v * dt; g.y = FLOOR + (ft.belly ? .9f : GEAR);
    { float s = sinf(g.yaw), c = cosf(g.yaw); bool wall = false; for (int i = -1; i < 2; i++) if (in_wall(x + s * i * 5, 3, z + c * i * 5, 1.6f)) wall = true; if (wall) { if (v > 26) { fighter_eject("Through the wall. He got out"); return; } if (v > 2) sfx(SFX_CRASH); v = 0; x = g.x - s * .3f; z = g.z - c * .3f; } }
    if (!field_in(x, z)) { if (v > 26) { fighter_eject("Off the end. He got out"); return; } v = 0; x = g.x; z = g.z; } g.x = x; g.z = z; g.speed = v; ft.fast = false;
    if (v > 44 && g.pitch > .12f && !ft.belly) { ft.ground = false; ft.air = 0; ft.path = .07f; ft.clear = false; g.y += .2f; say("Off the ground. X: wheels up", 3); g.swell = 1; }
    if (ft.belly && v < 1 && ft.sayt <= 0) say("Y: climb out", 2); }
static void touch(float sink) {
    float off = fabsf(g.x - RUN_X); bool run = off < RUN_W + 1; if (fabsf(g.roll) > .5f || sink > 17) { fighter_eject("Too hard. He got out"); return; }
    if (!ft.gear) { ft.ground = ft.belly = true; sfx(SFX_CRASH); sfx(SFX_SKID); say("No wheels! She slides", 4); return; }
    if (sink > 11) { ft.path = .09f; g.speed *= .92f; g.y = FLOOR + GEAR + .3f; sfx(SFX_SKID); say("Bounced. Hold her off", 2.5f); return; }
    ft.ground = true; sfx(SFX_SKID); music_note(sink < 3.5f ? 8 : 5); if (sink < 3.5f) g.swell = 1; say(!run ? "Down, on the grass" : sink < 3.5f ? off < 6 ? "Perfect. On the line" : "Smooth landing" : sink < 7 ? "Good landing" : "Down, and firm", 4); }
void fighter_step(float dt, int ix, int iy, uint32_t held, uint32_t dn) {
    g.autop = g.street = g.has_alt = false; if (ft.ground) { on_ground(dt, ix, iy, held); return; }
    ft.air += dt; ft.ask = mx(0, ft.ask - dt); bool burn = held & KEY_A, brake = held & KEY_B, vec = held & KEY_R; float v = g.speed, was = v; if (burn && ft.lit < .1f) sfx(SFX_LAUNCH); ft.lit += ((burn ? 1 : 0) - ft.lit) * mn(1, dt * 5); g.boost = ft.lit > .5f;
    float stall = ft.gear ? 31 : 37, most = v * v / (stall * stall), top = vec ? 9 : 7.5f; if (most > top) most = top;                  // how many times its own weight the wing can carry
    float bank = ix * (ft.gear ? .75f : 1.32f), rate = (1.6f + mn(v, 110) * .022f) * dt; g.roll += clampf(-bank - g.roll, -rate, rate); float r = -g.roll, cr = cosf(r), sr = sinf(r);
    float hold = mn(cosf(ft.path) / mx(cr, .26f), most), pull = iy > 0 ? mx(0, mn(most * .85f, top) - 1) * (ft.gear ? .4f : 1) : 0, n = mn(hold + pull, most); if (iy < 0) n = ft.gear ? -.3f : -1.6f;
    ft.vec += ((vec ? 1 : 0) - ft.vec) * mn(1, dt * 4);                                 // the nozzles tilt: the nose goes round whatever the wing thinks
    float turn = (iy < 0 ? 1 : n) * sr * G_ / v, climb = (iy < 0 ? ft.gear ? -.55f : -1.6f : mx(0, n - hold)) * (iy < 0 ? 1 : mx(cr, .12f)) * G_ / v; if (climb > 1.15f) climb = 1.15f; if (turn > 1.5f) turn = 1.5f; if (turn < -1.5f) turn = -1.5f;
    turn += ft.vec * ix * mx(.25f, 1.5f - v * .009f); ft.path += (climb + (vec && iy > 0 ? .25f : 0)) * dt; g.yaw += turn * dt;
    float lack = clampf(1 - most / mx(1, cosf(ft.path)), 0, 1); ft.stall += (lack - ft.stall) * mn(1, dt * 6); if (lack > 0) { ft.path -= lack * (ft.vec > .5f && burn ? .35f : 1.5f) * G_ / mx(v, 14) * dt; ft.path = mx(ft.path, -1.1f); }        // not enough wing for the speed: the nose drops, and falling is what mends it
    if (!iy && !ft.gear && fabsf(ft.path) < .1f) ft.path *= 1 - mn(1, dt * 1.5f); ft.path = clampf(ft.path, -1.25f, 1.25f); { float roof = (300 - g.y) / 60; if (roof < -.2f) roof = -.2f; if (ft.path > roof) ft.path += (roof - ft.path) * mn(1, dt * 3); if (ft.gear && ft.clear && !iy && g.y < 7 && ft.path < -.05f) ft.path += (-.05f - ft.path) * mn(1, dt * 1.6f); }        // the air is thin at the top, and there is a cushion of it over the runway
    float a = clampf(.02f + (n - 1) * .03f + mx(0, 75 - v) * .0042f, -.12f, .34f) + ft.vec * (iy > 0 ? 1.05f : .3f); ft.aoa += (a - ft.aoa) * mn(1, dt * 4); ft.load += (n - ft.load) * mn(1, dt * 6);
    float push = burn ? 62 : brake ? 1.5f : 3 + g.throttle * 25, sa = sinf(mx(0, ft.aoa - .25f)), drag = v * v * .00116f * ((ft.gear ? 2.1f : 1) + (brake ? 1.7f : 0)) + n * n * 7500 / (v * v + 400) + sa * sa * (30 + v * .9f);
    v += (push * cosf(ft.aoa) - drag - G_ * sinf(ft.path)) * dt; v = clampf(v, 12, 236); if (ft.gear && v > 125) { ft.gear = false; sfx(SFX_DOOR); say("Wheels up: too fast", 2); }
    if (was < MACH && v >= MACH) { ft.cone = .7f; g.boom = g.y < 90 ? 1.6f : .45f; g.swell = 1; sfx(SFX_CRASH); say("Through the sound barrier", 2); } g.speed = v; g.boom = mx(0, g.boom - dt);
    g.pitch = ft.path + ft.aoa; float shake = ft.stall > .1f ? sinf(g.t * 70) * .02f * ft.stall : 0; g.roll += shake;
    float ch = cosf(ft.path) * v * dt, x0 = g.x, z0 = g.z; for (int i = 1; i < 3; i++) { g.x = x0 + sinf(g.yaw) * ch * i / 2; g.z = z0 + cosf(g.yaw) * ch * i / 2; g.y += sinf(ft.path) * v * dt / 2; if (in_wall(g.x, g.y, g.z, 1.8f)) { fighter_eject("Hit. He got out"); return; } }
    if (g.y > 150) { float L = luna_top(g.x, g.z); if (L > 0) { float lo = 2 * g.luna.y - L - 5, hi = L + 5; if (g.y < hi && g.y > lo) g.y += g.y > g.luna.y ? mn(hi - g.y, dt * 140) : -mn(g.y - lo, dt * 140); } }
    float feet = g.y - (ft.gear ? GEAR : .9f), sink = -sinf(ft.path) * v; if (feet > 5) ft.clear = true;
    if (feet <= FLOOR) { if (!field_in(g.x, g.z)) { fighter_eject(zone(fl(g.x / AVE), fl(g.z / ST)) == Z_RIVER ? "In the river. He got out" : "Into the street. He got out"); return; } if (sink > 0) { touch(sink); if (!FTR) return; } g.y = mx(g.y, FLOOR + (ft.gear ? GEAR : .9f)); }
    { static int turn_; if (!(turn_++ & 3)) { float ahead = mn(v * 1.7f, 330), X = g.x, Z = g.z, Y = g.y; bool w = false; for (int i = 1; i < 6 && !w; i++) { float d = ahead * i / 5; X = g.x + sinf(g.yaw) * d; Z = g.z + cosf(g.yaw) * d; Y = g.y + sinf(ft.path) * d; if (Y < 2 && !(ft.gear && field_in(X, Z))) w = true; else if (Y < 185 && in_wall(X, Y, Z, 4)) w = true; } if (w && !ft.warn) sfx(SFX_COO); ft.warn = w; } }
    g.M += (.2f - g.M) * .06f; float d = wrapf(g.yaw - g.cam); g.cam += clampf(d * mn(1, dt * 5), -2 * dt, 2 * dt); if (fabsf(d) > .7f) g.cam = g.yaw - (d > 0 ? .7f : -.7f); (void)dn; }
Cam fighter_cam(void) {
    float tilt = ft.ground ? -.1f : ft.path * .82f, s = sinf(g.cam), c = cosf(g.cam), want = 21 + clampf(g.speed * .045f + ft.lit * 3, 0, 12), up = 5.4f; while (want > 9 && in_wall(g.x - s * want, g.y + up, g.z - c * want, .6f)) want -= 1;
    g.cd += (want - g.cd) * (want < g.cd ? .6f : .07f); float h = cosf(tilt) * g.cd, q = (g.boom > 1 ? (g.boom - 1) * 1.6f : 0) + ft.stall * .35f + ft.lit * .06f; static float pt; pt += (tilt - pt) * .2f;
    return (Cam){g.x - s * h, mx(land_y(g.x - s * h, g.z - c * h, g.y + 4) + 2, g.y + up - sinf(pt) * g.cd + q * sinf(g.t * 80)), g.z - c * h, g.cam, pt - .13f, g.roll * .34f}; }

// ---- the other planes land here by hand too, with the same buttons as the Peregrine: fly down to the ground, B brakes, A is power, Down lifts off, Y stops and gets out
int roll_down(float dt, int ix, int iy, uint32_t held) {             // 2: rolling, and nothing else moves it
    float low = FLOOR + GEAR; if (!field_in(g.x, g.z)) { ft.wheels = ft.halt = false; return 0; }
    if (!ft.wheels) { if (g.y > low + .05f || iy > 0) return 0; ft.wheels = true; ft.halt = g.has_alt = g.street = false; sfx(SFX_SKID); music_note(5); say(paved(g.x, g.z) ? "Down" : "Down, on the grass", 1.5f); }
    bool go = held & KEY_A; if (go) ft.halt = false; bool stop = ft.halt || held & KEY_B; float v = mx(0, g.speed + (stop ? -28 : go ? 24 : -2.5f) * dt); if (v > 75) v = mx(75, v - 30 * dt);
    g.boost = go; g.pitch *= .8f; g.roll *= .8f; g.y = low; g.yaw += ix * dt * mn(v * .045f, .6f); g.cam += wrapf(g.yaw - g.cam) * mn(1, dt * 3.2f); float x = g.x + sinf(g.yaw) * v * dt, z = g.z + cosf(g.yaw) * v * dt; if (in_wall(x, 3, z, 5) || !field_in(x, z)) v = 0; else { g.x = x; g.z = z; } g.speed = v;
    if (iy > 0 && v > 14) { ft.wheels = false; g.y += .3f; g.pitch = .12f; return 0; } if (ft.halt && v < 1.5f) { ft.wheels = ft.halt = false; jet_down(); } return 2; }

// ---- what he is told
bool on_approach(float *dist, int *lamps) {                         // lined up with one end or the other. lamps: how many of the four beside the runway show white, two is right
    float b = field_z(g.z), s = cosf(g.yaw); if (fabsf(s) < .86f || fabsf(g.x - RUN_X) > 130) return false; float at = b + (s > 0 ? RUN_A + 90 : RUN_B - 90), d = (at - g.z) * (s > 0 ? 1 : -1); *dist = d; if (d < 12 || d > 950) return false; float k = (g.y - 2) / d; *lamps = k > .19f ? 4 : k > .145f ? 3 : k > .095f ? 2 : k > .06f ? 1 : 0; return true; }
const char *fighter_hint(void) { return ft.ground ? g.speed > 3 ? "Y: Stop, get out" : "Y: Get out" : ft.ask > 0 ? "Y again: eject" : "Y twice: eject"; }
const char *fighter_tip(void) {
    float d; int l; if (ft.sayt > 0 && ft.say) return ft.say; if (ft.ground) return ft.belly ? "" : g.speed > 42 ? "Down: lift the nose" : "A: power  B: brakes"; if (ft.stall > .12f) return "Stall: nose down, and A"; if (ft.warn) return "Pull up";
    if (on_approach(&d, &l) && g.y < 130) return !ft.gear ? d < 700 ? "The runway. X: wheels down" : "The runway ahead" : l > 2 ? "Too high" : l < 2 ? "Too low" : g.speed > 82 ? "Too fast: hold B" : "On the slope. Hold it"; if (ft.gear && g.y < 14 && field_in(g.x, g.z)) return ft.clear ? "Ease her down" : ""; if (ft.gear && ft.clear && g.speed < 60) return "Slow: A for power"; return ft.air < 9 ? "Down and turn: pull round" : ft.air < 18 ? "A: burner  B: brake  R: vector" : ft.air < 25 ? "X: wheels up or down" : ""; }
#ifdef PROBE                                                       // a test pilot with the same buttons as anyone: off the runway, round, and down again
int fbot; static int leg, tick; void fighter_bot(uint32_t *held, uint32_t *dn) {
    static int on; if (fbot != on) { on = fbot; leg = 0; tick = 0; } if (!fbot || !FTR || g.p.on) return; uint32_t k = 0, d = 0; tick++; float b = field_z(g.z), way = 0, high = 0; bool steer = true;
    if (leg == 0) { k |= KEY_A; steer = false; if (g.speed > 48) k |= KEY_DOWN; if (!ft.ground && g.y > 14) { d |= KEY_X; leg = 1; } }
    else if (leg == 1) { high = 120; if (g.speed < 130) k |= KEY_A; if (g.z > b + 2100) leg = 2; }                      // out, to the north
    else if (leg == 2) { way = PI_F * .999f; high = 95; if (g.speed < 110) k |= KEY_A; if (fabsf(wrapf(way - g.yaw)) < .25f) leg = 3; }       // round to the right, and back past the field
    else if (leg == 3) { way = PI_F + clampf((g.x - 1560) * .004f, -.6f, .6f); high = 80; if (g.speed < 95) k |= KEY_A; if (g.z < b + 560) leg = 4; }
    else if (leg == 4) { way = 0; high = 68; if (g.speed < 85) k |= KEY_A; else if (g.speed > 95) k |= KEY_B; if (fabsf(wrapf(g.yaw)) < .3f) { leg = 5; if (!ft.gear) d |= KEY_X; } }
    else if (leg == 5) { float at = b + RUN_A + 90 - g.z; way = clampf((RUN_X - g.x) * .012f, -.7f, .7f); high = 2 + at * .12f; if (high > 62) high = 62; if (at < 45) high = 3; if (!ft.gear && g.speed < 105 && !(tick & 31)) d |= KEY_X; if (g.speed < (at < 60 ? 46 : 60)) k |= KEY_A; else if (g.speed > (at < 60 ? 52 : 68)) k |= KEY_B; if (ft.ground) leg = 6; }
    else { steer = false; k |= KEY_B; if (g.speed < 1) { leg = g.z > b + 1500 ? 7 : 0; dbg[26]++; if (leg == 7) { k = 0; d = KEY_Y; } } }
    if (steer) { float e = wrapf(way - g.yaw); if (fabsf(e) > .3f || (fabsf(e) > .02f && (tick & 7) < 1 + fabsf(e) * 26)) k |= e > 0 ? KEY_RIGHT : KEY_LEFT; bool hard = fabsf(e) > .5f; float want = clampf((high - g.y) * .016f, leg == 5 ? -.17f : -.5f, .5f), q = want - ft.path; if (leg == 5 && g.y < 9) want = -.045f, q = want - ft.path; if (hard && q > -.1f) k |= KEY_DOWN; else if (fabsf(q) > .012f && (tick & 3) < 1 + fabsf(q) * 20) k |= q > 0 ? KEY_DOWN : KEY_UP; }
    *held = (*held & (KEY_START | KEY_TOUCH)) | k | d; *dn = (*dn & (KEY_START | KEY_TOUCH)) | d; dbg[29] = leg; }
#endif
