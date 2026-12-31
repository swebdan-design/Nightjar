// Inside Luna: the hatch under her stern, the hangar with every vehicle he has found, and the drop back into the city.
#pragma GCC optimize("Os")
#include "game.h"
#include <stdio.h>
Hang hang; static float mn(float a, float b) { return a < b ? a : b; } static float mx(float a, float b) { return a > b ? a : b; }
// a point in her own axes: a across, b towards the bow, h up
void luna_at(float a, float b, float h, float *x, float *y, float *z) { const Luna *l = &g.luna; *x = l->x + a * l->c + b * l->s; *z = l->z + b * l->c - a * l->s; *y = l->y + h; }
static bool moth(void) { return g.p.on && g.p.state == P_DRIVE && g.ride.kind == V_HAWKMOTH; }
bool hatch_near(void) {                                             // beside her or below. From above, Y lands on her back as before
    if (g.place || hang.on || (!moth() && (g.p.on || g.jet.state != J_FLY))) return false; if (hang.open > 0) return false; float x = g.p.on ? g.p.x : g.x, y = g.p.on ? g.p.y : g.y, z = g.p.on ? g.p.z : g.z; return y > 118 && y < g.luna.y + 17 && hypotf(g.luna.x - x, g.luna.z - z) < 142; }
bool hatch_foot(void) { return !g.place && !hang.on && g.p.on && g.p.aboard && g.p.state == P_GROUND; }
bool hang_has(int i) { return i == 0 || g.fleet[i - 1].found; }
// the room: x across, z along it towards the hatch. Where each one stands, the way it faces. 0 is the jet, on the turntable; the Pennant hangs from the roof
const float hang_at[N_VEH + 1][4] = {{0, .5f, 22, PI_F}, {-10.5f, 0, -43, 2.5f}, {10.5f, 0, -43, -2.5f}, {-11, 0, -12, 2.5f}, {12.5f, 0, 6, -2.36f}, {-11, 0, -28, 2.5f}, {10.5f, 0, -29, -2.5f}, {-11.5f, 0, 6, 2.5f}, {0, 10.5f, -20, PI_F}, {12.5f, 0, -12, -PI_F / 2}};
void hang_box(int i, float *w, float *nose, float *tail) { if (!i) { *w = 2.4f; *nose = 6; *tail = 5; } else { const Kind *k = &kinds[i - 1]; *w = k->w; *nose = k->nose; *tail = k->tail; } }
static void park_jet(void) { Jet *j = &g.jet; luna_pad(&j->to); j->state = J_PARKED; j->x = j->to.x; j->z = j->to.z; j->y = j->to.y + 1.7f; j->yaw = j->to.yaw; j->roll = j->pitch = j->boost = 0; j->gear = true; g.x = j->x; g.y = j->y; g.z = j->z; }
static void out_there(void) { float x, y, z; luna_at(0, -20, 0, &x, &y, &z); g.p.x = x; g.p.y = y; g.p.z = z; g.p.aboard = false; if (g.jet.state == J_PARKED) park_jet(); }      // for the music and the map he is simply where Luna is
static void inside(void) {
    if (g.craft == V_PEREGRINE) { fighter_leave(); g.craft = 0; } int was = hang.from - 1; g.boost = 0; rope.state = 0; if (was >= 0) { g.fleet[was].away = false; g.craft = 0; g.ride.in = false; fleet_free(was); } park_jet();       // whatever he came in is put with the others
    hang.on = 2; hang.t = 0; hang.hold = 0; hang.open = 0; hang.sel = hang.goal = -1; hang.x = hang.y = 0; hang.z = -57; hang.cx = 0; hang.cy = 5; hang.cz = -67; g.p = (Pilot){.on = true, .state = P_GROUND, .cd = 11, .up = 4.6f}; g.p.by = 1; g.mix = 1; hang_load(city_lend()); out_there(); sfx(SFX_DOOR); }
void hang_enter(void) {
    hang.from = moth() ? 1 + V_HAWKMOTH : g.p.on ? -1 : g.craft ? 1 + g.craft : 0; g.has_way = g.autop = false; if (hang.from < 0) { shut_go(0, 4, 0, .8f, inside); return; }
    float x = g.p.on ? g.p.x : g.x, y = g.p.on ? g.p.y : g.y, z = g.p.on ? g.p.z : g.z, dx = x - g.luna.x, dz = z - g.luna.z; hang.a = dx * g.luna.c - dz * g.luna.s; hang.b = dx * g.luna.s + dz * g.luna.c; hang.h = y - g.luna.y; hang.on = 1; hang.t = 0; hang.len = 1.9f + hypotf(hang.b + 110, hang.a) / 85; g.swell = 1; sfx(SFX_COO); music_note(5); }
void hang_rescue(const char *note) {                                 // whatever he was doing, he is home
    if (g.craft == V_PEREGRINE) { fighter_home(); g.craft = 0; } hang.from = g.p.on ? moth() ? 1 + V_HAWKMOTH : -1 : g.craft ? 1 + g.craft : 0; g.has_way = g.autop = false; g.ride.in = g.ride.drop = false; g.ride.chute = 0; shut_go(0, 4, 0, .8f, inside); shut.note = note; }
static void fly_in(float dt) {                                      // round behind her, under the stern and up into the light
    hang.t = mn(1, hang.t + dt / hang.len); if ((1 - hang.t) * hang.len < .3f) shut_go(0, 4, 0, .8f, inside); hang.open = mn(1, hang.open + dt * .8f); float t = hang.t, u = 1 - t, k0 = u * u * u, k1 = 3 * u * u * t, k2 = 3 * u * t * t, k3 = t * t * t, low = mn(hang.h, -46), x, y, z; luna_at((k0 + k1) * hang.a, (k0 + k1) * hang.b - 135 * k2 - 37 * k3, k0 * hang.h + k1 * low - 46 * k2 - 15 * k3, &x, &y, &z);
    float ox = g.p.on ? g.ride.x : g.x, oz = g.p.on ? g.ride.z : g.z, oy = g.p.on ? g.ride.y : g.y, D = hypotf(x - ox, z - oz), was = g.p.on ? g.ride.yaw : g.yaw, yw = t > .8f ? g.luna.yaw : D > .05f ? atan2f(x - ox, z - oz) : was, d = clampf(wrapf(yw - was), -2.6f * dt, 2.6f * dt), roll = clampf(-d / mx(dt, .01f) * .3f, -.7f, .7f), pitch = clampf((y - oy) / mx(D, .3f), -.4f, .4f);
    if (g.p.on) { Ride *r = &g.ride; r->x = g.p.x = x; r->y = g.p.y = y; r->z = g.p.z = z; r->yaw = wrapf(was + d); g.p.yaw = r->yaw; g.p.cam += wrapf(r->yaw - g.p.cam) * mn(1, dt * 3); r->roll += (roll - r->roll) * mn(1, dt * 4); r->wheel += dt * 26; r->vx = r->vz = r->vy = 0; }
    else { g.x = x; g.y = y; g.z = z; g.yaw = wrapf(was + d); g.cam += wrapf(g.yaw - g.cam) * mn(1, dt * 3); g.roll += (roll - g.roll) * mn(1, dt * 4); g.pitch += (pitch - g.pitch) * mn(1, dt * 4); g.speed = D / mx(dt, .01f); g.boost = 0; }
}
static void asleep(void) { city_back(); solids_reset(); hang.on = 0; }
#ifdef PROBE
void hang_out(void) { if (hang.on == 2) asleep(); hang.on = 0; shut.on = false; }
#endif
static void step_up(void) {                                         // up the stairs, and out behind the jet
    asleep(); Pilot *p = &g.p; float y; park_jet(); luna_at(0, -4, 0, &p->x, &y, &p->z); p->y = luna_top(p->x, p->z); p->sx = p->x; p->sy = p->y; p->sz = p->z; p->yaw = p->cam = g.luna.yaw; p->state = P_GROUND; p->vx = p->vy = p->vz = 0; p->aboard = true; }
void hang_up(void) { if (hang.on == 2 && hang.t > .3f && !shut.on) { shut_go(0, 4, 0, .6f, step_up); shut.note = "Up on deck"; } }
static int go_; static void leave_(int i); static void leave_now(void) { leave_(go_); }
static void leave(int i) { static char t[40]; const char *n = i ? kinds[i - 1].name : "Nightjar"; go_ = i; shut_go(0, 4, 0, .8f, leave_now); snprintf(t, sizeof t, i && !(kinds[i - 1].f & (K_PLANE | K_AIR)) ? "Dropping the %s" : "Out in the %s", n); shut.note = t; }
static void leave_(int i) {                                         // astern of her, clear of the hatch, going away
    float x, y, z, yaw = wrapf(g.luna.yaw + PI_F); asleep(); luna_at(0, -94, -30, &x, &y, &z); int k = i - 1; hang.open = 1; hang.hold = 1.2f; g.swell = 1; sfx(SFX_LAUNCH); Jet *j = &g.jet;
    if (i == 0 || kinds[k].f & K_PLANE) { if (i) { g.fleet[k].away = true; fleet_free(k); g.craft = k; } j->gear = false; j->to.luna = false; j->boost = 0; g.p.on = false; g.mix = 0; j->state = J_FLY; g.x = x; g.y = y; g.z = z; g.yaw = g.cam = yaw; g.speed = 46; g.pitch = -.12f; g.roll = g.roll_ = g.loop = g.dive = g.boom = 0; g.glide = g.autop = g.has_way = false; g.street = false; g.has_alt = true; g.altT = y - 14; g.cd = 24; return; }
    fleet_use(k); g.fleet[k].away = true; g.last = k; g.ride = (Ride){.kind = k, .x = x, .y = y, .z = z, .yaw = yaw}; park_jet();       // the jet waits on her back
    g.p = (Pilot){.on = true, .x = x, .y = y, .z = z, .yaw = yaw, .cam = yaw, .cd = 15, .up = 6, .tl = -.2f}; g.p.by = 1; g.mix = 1; car_in(); g.ride.vy = -12;
    if (!(kinds[k].f & K_AIR)) { g.ride.drop = true; g.ride.ave = (int)floorf(x / AVE + .5f); if (g.ride.ave > 6) g.ride.ave = 6; if (g.ride.ave < -6) g.ride.ave = -6; g.p.say = "Left and right: pick an avenue"; g.p.sayt = 4; } }
bool hang_juke(void) { return hang.on == 2 && hang.sel < 0 && hang.z > 38.5f && fabsf(hang.x - JUKE_X) < 3.5f; }        // beside the jukebox
bool hang_bar(void) { return hang.on == 2 && nt.on && hang.sel < 0 && hypotf(hang.x + 13.2f, hang.z + 61) < 5.5f; }
bool hang_door(void) { return hang.on == 2 && hang.z < -62.5f && fabsf(hang.x) < 6; }
void hang_button(void) { if (hang.on != 2 || hang.t < .3f || shut.on) return; if (hang.sel >= 0 && hang_has(hang.sel)) leave(hang.sel); else if (hang_door()) hang_up(); else if (hang_bar()) { nt.board = !nt.board; sfx(SFX_LINE); } else if (hang_juke()) { song_play((g.song + 1) % N_SONG); sfx(SFX_DOOR); } else { g.swell = 0; sfx(SFX_LINE); } }
void hang_walk(int i) { if (hang.on != 2 || i < 0 || i > N_VEH) return; hang.goal = i; hang.gt = 9; sfx(SFX_LINE); }
static void keep_off(float *x, float *z, float X, float Z, float w, float d) { float dx = *x - X, dz = *z - Z, px = w - fabsf(dx), pz = d - fabsf(dz); if (px <= 0 || pz <= 0) return; if (px < pz) *x += dx < 0 ? -px : px; else *z += dz < 0 ? -pz : pz; }
void hang_walls(float *x, float *z) {
    for (int i = 0; i <= N_VEH; i++) { if (i == 1 + V_PENNANT) continue; const float *q = hang_at[i]; float w, n, t, s = sinf(q[3]), c = cosf(q[3]), dx = *x - q[0], dz = *z - q[2]; if (fabsf(dx) > 13 || fabsf(dz) > 13) continue; hang_box(i, &w, &n, &t); w += .5f; n += .5f; t += .5f; float a = dx * c - dz * s, b = dx * s + dz * c, side = w - fabsf(a), nose = n - b, tail = b + t; if (side <= 0 || nose <= 0 || tail <= 0) continue; if (side < nose && side < tail) a += a < 0 ? -side : side; else if (nose < tail) b += nose; else b -= tail; *x = q[0] + a * c + b * s; *z = q[2] - a * s + b * c; }
    keep_off(x, z, -17.4f, -61, 2.9f, 5.7f); keep_off(x, z, -13.9f, -61, .75f, 4.3f); keep_off(x, z, 16.4f, -61, 1.4f, 3.4f); keep_off(x, z, 10.6f, -61, 1.2f, 3.1f); keep_off(x, z, 13.4f, -61, 1.1f, 1.6f); keep_off(x, z, 16.8f, -65.2f, .6f, .6f); keep_off(x, z, 16.8f, -57, .9f, .9f); keep_off(x, z, JUKE_X, JUKE_Z, 1.4f, 1); *x = clampf(*x, -18.8f, 18.8f); *z = clampf(*z, -68.8f, 42.6f); }
void hang_step(float dt, uint32_t held, uint32_t dn) {
    if (hang.on == 1) { fly_in(dt); return; } Pilot *p = &g.p; hang.t += dt; p->x = hang.x; p->y = hang.y; p->z = hang.z;
    if (held & (KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN) || (hang.gt -= dt) < 0) hang.goal = -1;
    if (hang.goal >= 0) {                                           // down the middle, then across to it
        const float *q = hang_at[hang.goal]; float tz = hang.goal ? q[2] - (q[0] ? 4 : 0) : q[2] - 10, dz = tz - p->z, tx = fabsf(dz) > 4 ? 0 : q[0] * .42f, dx = tx - p->x; if (fabsf(p->x) > 7 && fabsf(dz) > 4) dz *= .1f; if (hang.sel == hang.goal || hypotf(dx, dz) < 1) { float d = wrapf(atan2f(q[0] - p->x, q[2] - p->z) - p->cam); p->cam = wrapf(p->cam + d * mn(1, dt * 5)); p->yaw += wrapf(p->cam - p->yaw) * mn(1, dt * 8); if (fabsf(d) < .12f || !q[0]) hang.goal = -1; } else { float d = wrapf(atan2f(dx, dz) - p->cam); p->cam = wrapf(p->cam + d * mn(1, dt * 7)); if (fabsf(d) < 1) held |= KEY_UP | (fabsf(dz) > 14 ? KEY_B : 0); } }
    walk_in(dt, held, dn); hang.x = p->x; hang.y = p->y; hang.z = p->z; float bd = 5.2f; int best = -1;
    for (int i = 0; i <= N_VEH; i++) { const float *q = hang_at[i]; float w, n, t, s = sinf(q[3]), c = cosf(q[3]), dx = p->x - q[0], dz = p->z - q[2], a = dx * c - dz * s, b = dx * s + dz * c; hang_box(i, &w, &n, &t); a = mx(0, fabsf(a) - w); b = mx(0, fabsf(b - (n - t) / 2) - (n + t) / 2); float D = hypotf(a, b) + (i == 1 + V_PENNANT ? 3.4f : 0) - (i == hang.sel ? .5f : 0); if (D < bd) { bd = D; best = i; } }       // the one he is beside. Under the Pennant counts, if nothing else is close
    if (best != hang.sel) { hang.sel = best; if (best >= 0) sfx(SFX_LINE); }
    float s = sinf(p->cam), c = cosf(p->cam), k = mn(1, dt * 9), Z = clampf(p->z - c * 10, -68.6f, 41), X = clampf(p->x - s * 10, Z < -50 ? -11.5f : -18, Z < -50 ? 9.5f : 18); hang.cx += (X - hang.cx) * k; hang.cz += (Z - hang.cz) * k; hang.cy += (p->y + 5.4f - hang.cy) * mn(1, dt * 7); float hx = p->x - hang.cx, hz = p->z - hang.cz, D = hypotf(hx, hz); hang.cam = (Cam){hang.cx, hang.cy, hang.cz, D > 1 ? atan2f(hx, hz) : p->cam, clampf(atan2f(p->y + 2.6f - hang.cy, mx(D, 3)), -.8f, .4f), 0};
    if (dn & KEY_SELECT) hang_up(); out_there(); }
void hang_tick(float dt) { if (!hang.on && hang.open > 0) { if ((hang.hold -= dt) < 0) hang.open = mx(0, hang.open - dt * .6f); } }
Cam hang_cam(void) { return hang.cam; }
const char *hang_hint(void) { static char t[40]; int i = hang.sel; if (hang.on == 1) return "Flying in"; if (shut.on) return "One moment"; if (i < 0) return hang_bar() ? nt.board ? "Y: Put the list away" : "Y: Tonight's jobs" : hang_door() ? "Y: Up on deck" : hang_juke() ? "Y: Next song" : "Walk up to one"; if (!hang_has(i)) return "Not found yet"; snprintf(t, sizeof t, i && !(kinds[i - 1].f & (K_PLANE | K_AIR)) ? "Y: Drive the %s" : "Y: Fly the %s", i ? kinds[i - 1].name : "Nightjar"); return t; }

// ---------------------------------------------------------------- a car on its way down: a canopy like his own wings, and an avenue to land on
void drop_step(float dt, int ix, bool gas, bool brake) {
    Ride *r = &g.ride; Pilot *p = &g.p; static int held; r->ct += dt; if (ix && ix != held) { int d = cosf(r->yaw) >= 0 ? ix : -ix; r->ave += d; if (r->ave > 6) r->ave = 6; if (r->ave < -6) r->ave = -6; } held = ix; if (r->ct > .8f && r->chute == 0) { sfx(SFX_LAUNCH); g.swell = 1; } if (r->ct > .8f) r->chute = mn(1, r->chute + dt * 2.2f);
    float to = cosf(r->yaw) >= 0 ? 0 : PI_F, tx = r->ave * AVE + (to == 0 ? 7 : -7), off = tx - r->x, v = brake ? 6 : gas ? 38 : 20; bool lined = fabsf(off) < 3; r->yaw = wrapf(r->yaw + clampf(wrapf(to - r->yaw), -1.6f * dt, 1.6f * dt)); r->f += (v - r->f) * mn(1, dt * 2);
    r->vx += (clampf(off * 1.6f, -36, 36) - r->vx) * mn(1, dt * 3); r->vz = cosf(to) * r->f; float X = r->x + r->vx * dt, Z = r->z + r->vz * dt, bx = X, bz = Z; if (wall_push(&X, &Z, r->y, 3)) { r->lost += dt; if (fabsf(X - bx) > fabsf(Z - bz)) r->vx = 0; if (r->lost > .6f) { r->lost = 0; r->ave += off > 0 ? -1 : 1; } } r->x = X; r->z = Z;       // a tower in the way: the other side then
    float fall = r->chute < .5f ? -34 : lined || r->y > 130 ? -30 : r->y > 60 ? -9 : -3; r->vy += (fall - r->vy) * mn(1, dt * 2.5f); r->y += r->vy * dt; r->roll += (clampf(-r->vx * .012f, -.4f, .4f) - r->roll) * mn(1, dt * 3); r->pitch += (sinf(g.t * 1.7f) * .05f - r->pitch) * mn(1, dt * 3);
    if (r->y < 9 && r->ct < 14) for (int i = 0; i < N_CAR; i++) if (cars[i].on && fabsf(car_x(&cars[i]) - r->x) < 4.4f && fabsf(cars[i].z - r->z) < 12) { r->y = mx(r->y, 6); r->vy = mx(r->vy, 0); r->f = mn(r->f, 8); break; }       // it hangs there until the road under it is clear
    if (r->y <= .45f) { r->y = .45f; r->drop = false; r->chute = 0; r->vy = 0; r->vx = 0; r->pitch = r->roll = 0; r->lost = 0; r->shake = .5f; sfx(SFX_CRASH); }
    p->x = r->x; p->y = r->y; p->z = r->z; p->vx = r->vx; p->vz = r->vz; p->yaw = r->yaw; p->cam += wrapf(r->yaw - p->cam) * mn(1, dt * 3); p->sayt = mx(0, p->sayt - dt); }
