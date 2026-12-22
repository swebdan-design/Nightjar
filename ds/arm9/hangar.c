// Inside Luna: the hatch under her stern, the hangar with every vehicle he has found, and the drop back into the city.
#pragma GCC optimize("Os")
#include "game.h"
#include <stdio.h>
Hang hang; static float mn(float a, float b) { return a < b ? a : b; } static float mx(float a, float b) { return a > b ? a : b; }
// a point in her own axes: a across, b towards the bow, h up
void luna_at(float a, float b, float h, float *x, float *y, float *z) { const Luna *l = &g.luna; *x = l->x + a * l->c + b * l->s; *z = l->z + b * l->c - a * l->s; *y = l->y + h; }
static bool moth(void) { return g.p.on && g.p.state == P_DRIVE && g.ride.kind == V_HAWKMOTH; }
bool hatch_near(void) {                                             // beside her or below. From above, Y lands on her back as before
    if (g.place || hang.on || (!moth() && (g.p.on || g.jet.state != J_FLY))) return false; float x = g.p.on ? g.p.x : g.x, y = g.p.on ? g.p.y : g.y, z = g.p.on ? g.p.z : g.z; return y > 118 && y < g.luna.y + 17 && hypotf(g.luna.x - x, g.luna.z - z) < 142; }
bool hatch_foot(void) { return !g.place && !hang.on && g.p.on && g.p.aboard && g.p.state == P_GROUND; }
bool hang_has(int i) { return i == 0 || g.fleet[i - 1].found; }
static void inside(void) { hang.on = 2; hang.t = 0; hang.hold = 0; hang.turn = .6f; hang.lift = 1; hang.open = 0; g.boost = 0; rope.state = 0; sfx(SFX_DOOR); }
void hang_enter(void) {
    hang.from = moth() ? 1 + V_HAWKMOTH : g.p.on ? -1 : g.craft ? 1 + g.craft : 0; hang.sel = hang.from < 0 ? 0 : hang.from; g.has_way = g.autop = false; if (hang.from < 0) { shut_go(0, 4, 0, .5f, inside); return; }
    float x = g.p.on ? g.p.x : g.x, y = g.p.on ? g.p.y : g.y, z = g.p.on ? g.p.z : g.z, dx = x - g.luna.x, dz = z - g.luna.z; hang.a = dx * g.luna.c - dz * g.luna.s; hang.b = dx * g.luna.s + dz * g.luna.c; hang.h = y - g.luna.y; hang.on = 1; hang.t = 0; hang.len = 1.9f + hypotf(hang.b + 110, hang.a) / 85; g.swell = 1; sfx(SFX_COO); music_note(5); }
static void fly_in(float dt) {                                      // round behind her, under the stern and up into the light
    hang.t = mn(1, hang.t + dt / hang.len); if ((1 - hang.t) * hang.len < .3f) shut_go(0, 4, 0, .5f, inside); hang.open = mn(1, hang.open + dt * .8f); float t = hang.t, u = 1 - t, k0 = u * u * u, k1 = 3 * u * u * t, k2 = 3 * u * t * t, k3 = t * t * t, low = mn(hang.h, -46), x, y, z; luna_at((k0 + k1) * hang.a, (k0 + k1) * hang.b - 135 * k2 - 37 * k3, k0 * hang.h + k1 * low - 46 * k2 - 15 * k3, &x, &y, &z);
    float ox = g.p.on ? g.ride.x : g.x, oz = g.p.on ? g.ride.z : g.z, oy = g.p.on ? g.ride.y : g.y, D = hypotf(x - ox, z - oz), was = g.p.on ? g.ride.yaw : g.yaw, yw = t > .8f ? g.luna.yaw : D > .05f ? atan2f(x - ox, z - oz) : was, d = clampf(wrapf(yw - was), -2.6f * dt, 2.6f * dt), roll = clampf(-d / mx(dt, .01f) * .3f, -.7f, .7f), pitch = clampf((y - oy) / mx(D, .3f), -.4f, .4f);
    if (g.p.on) { Ride *r = &g.ride; r->x = g.p.x = x; r->y = g.p.y = y; r->z = g.p.z = z; r->yaw = wrapf(was + d); g.p.yaw = r->yaw; g.p.cam += wrapf(r->yaw - g.p.cam) * mn(1, dt * 3); r->roll += (roll - r->roll) * mn(1, dt * 4); r->wheel += dt * 26; r->vx = r->vz = r->vy = 0; }
    else { g.x = x; g.y = y; g.z = z; g.yaw = wrapf(was + d); g.cam += wrapf(g.yaw - g.cam) * mn(1, dt * 3); g.roll += (roll - g.roll) * mn(1, dt * 4); g.pitch += (pitch - g.pitch) * mn(1, dt * 4); g.speed = D / mx(dt, .01f); g.boost = 0; }
}
static int go_; static void leave_(int i); static void leave_now(void) { leave_(go_); } static void step_up(void) { hang.on = 0; g.p.vx = g.p.vz = 0; }
static void leave(int i) { go_ = i; shut_go(0, 0, 0, .15f, leave_now); }
static void leave_(int i) {
    float x, y, z; luna_at(0, -46, -21, &x, &y, &z); int k = i - 1, was = hang.from - 1; hang.on = 0; hang.open = 1; hang.hold = 1.6f; g.swell = 1; sfx(SFX_DOOR); sfx(SFX_LAUNCH);
    if (was >= 0 && was != k) g.fleet[was].away = false; if (g.craft && g.craft != k) g.fleet[g.craft].away = false; g.craft = 0; Jet *j = &g.jet; j->gear = false; j->to.luna = false; j->boost = 0; j->roll = j->pitch = 0;
    if (i == 0 || kinds[k].f & K_PLANE) { if (i) { g.fleet[k].away = true; fleet_free(k); g.craft = k; } if (was == V_HAWKMOTH) { g.fleet[was].away = false; fleet_free(was); } g.p.on = false; g.mix = 0; j->state = J_FLY; g.x = x; g.y = y; g.z = z; g.yaw = g.cam = g.luna.yaw; g.speed = 34; g.pitch = -.35f; g.roll = g.roll_ = g.loop = g.dive = 0; g.street = false; g.has_alt = true; g.altT = y - 26; g.cd = 24; return; }
    fleet_use(k); g.fleet[k].away = true; g.last = k; g.ride = (Ride){.kind = k, .x = x, .y = y, .z = z, .yaw = g.luna.yaw}; if (was == V_HAWKMOTH && k != was) g.fleet[was].away = false; luna_pad(&j->to); j->state = J_PARKED; j->x = j->to.x; j->z = j->to.z; j->y = j->to.y + 1.7f; j->yaw = j->to.yaw; j->gear = true; g.x = j->x; g.y = j->y; g.z = j->z;       // the jet waits on her back
    g.p = (Pilot){.on = true, .x = x, .y = y, .z = z, .yaw = g.luna.yaw, .cam = g.luna.yaw, .cd = 15, .up = 6, .tl = -.2f}; g.p.by = 1; g.mix = 1; car_in(); g.ride.vy = -12;
    if (!(kinds[k].f & K_AIR)) { g.ride.drop = true; g.ride.ave = (int)floorf(x / AVE + .5f); if (g.ride.ave > 6) g.ride.ave = 6; if (g.ride.ave < -6) g.ride.ave = -6; g.p.say = "Left and right: pick an avenue"; g.p.sayt = 4; } }
void hang_button(void) { if (hang.on != 2 || hang.t < .3f || shut.on) return; if (hang_has(hang.sel)) leave(hang.sel); else { g.swell = 0; sfx(SFX_LINE); } }
void hang_pick(int i) { if (hang.on != 2 || i == hang.sel || i < 0 || i > N_VEH) return; hang.sel = i; hang.lift = 1; sfx(SFX_LINE); }
void hang_step(float dt, uint32_t dn) {
    if (hang.on == 1) { fly_in(dt); return; } hang.t += dt; hang.turn += dt * .55f; hang.lift = mx(0, hang.lift - dt * 2.6f); int d = !!(dn & (KEY_DOWN | KEY_RIGHT)) - !!(dn & (KEY_UP | KEY_LEFT)); if (d) hang_pick((hang.sel + d + N_VEH + 1) % (N_VEH + 1)); float x, y, z; luna_at(0, -20, 0, &x, &y, &z); if (!g.p.on) { g.x = x; g.y = y; g.z = z; } else if (hang.from >= 0) { g.p.x = g.ride.x = x; g.p.y = g.ride.y = y; g.p.z = g.ride.z = z; }
    if (dn & KEY_A) hang_button(); else if ((dn & KEY_B) && hang.t > .3f) { if (hang.from >= 0) leave(hang.from); else shut_go(0, 0, 0, .15f, step_up); } }
void hang_tick(float dt) { if (!hang.on && hang.open > 0) { if ((hang.hold -= dt) < 0) hang.open = mx(0, hang.open - dt * .6f); } }
Cam hang_cam(void) { float s = sinf(g.t * .22f) * .13f; return (Cam){sinf(s) * -21, 7.4f, cosf(s) * -21, s, -.13f, 0}; }
const char *hang_hint(void) { return hang.on == 1 ? "Flying in" : !hang_has(hang.sel) ? "Not found yet" : hang.sel && !(kinds[hang.sel - 1].f & (K_PLANE | K_AIR)) ? "Y: Drop to the street" : "Y: Fly out"; }

// ---------------------------------------------------------------- a car on its way down: a canopy like his own wings, and an avenue to land on
void drop_step(float dt, int ix, bool gas, bool brake) {
    Ride *r = &g.ride; Pilot *p = &g.p; static int held; r->ct += dt; if (ix && ix != held) { int d = cosf(r->yaw) >= 0 ? ix : -ix; r->ave += d; if (r->ave > 6) r->ave = 6; if (r->ave < -6) r->ave = -6; } held = ix; if (r->ct > .8f && r->chute == 0) { sfx(SFX_LAUNCH); g.swell = 1; } if (r->ct > .8f) r->chute = mn(1, r->chute + dt * 2.2f);
    float to = cosf(r->yaw) >= 0 ? 0 : PI_F, tx = r->ave * AVE + (to == 0 ? 7 : -7), off = tx - r->x, v = brake ? 6 : gas ? 38 : 20; bool lined = fabsf(off) < 3; r->yaw = wrapf(r->yaw + clampf(wrapf(to - r->yaw), -1.6f * dt, 1.6f * dt)); r->f += (v - r->f) * mn(1, dt * 2);
    r->vx += (clampf(off * 1.6f, -36, 36) - r->vx) * mn(1, dt * 3); r->vz = cosf(to) * r->f; float X = r->x + r->vx * dt, Z = r->z + r->vz * dt, bx = X, bz = Z; if (wall_push(&X, &Z, r->y, 3)) { r->lost += dt; if (fabsf(X - bx) > fabsf(Z - bz)) r->vx = 0; if (r->lost > .6f) { r->lost = 0; r->ave += off > 0 ? -1 : 1; } } r->x = X; r->z = Z;       // a tower in the way: the other side then
    float fall = r->chute < .5f ? -34 : lined || r->y > 130 ? -30 : r->y > 60 ? -9 : -3; r->vy += (fall - r->vy) * mn(1, dt * 2.5f); r->y += r->vy * dt; r->roll += (clampf(-r->vx * .012f, -.4f, .4f) - r->roll) * mn(1, dt * 3); r->pitch += (sinf(g.t * 1.7f) * .05f - r->pitch) * mn(1, dt * 3);
    if (r->y < 45 && r->y > 34) for (int i = 0; i < N_CAR; i++) if (cars[i].on && fabsf(car_x(&cars[i]) - r->x) < 6 && fabsf(cars[i].z - r->z) < 26) cars[i].on = false;       // the road clears
    if (r->y <= .45f) { r->y = .45f; r->drop = false; r->chute = 0; r->vy = 0; r->vx = 0; r->pitch = r->roll = 0; r->lost = 0; r->shake = .5f; sfx(SFX_CRASH); }
    p->x = r->x; p->y = r->y; p->z = r->z; p->vx = r->vx; p->vz = r->vz; p->yaw = r->yaw; p->cam += wrapf(r->yaw - p->cam) * mn(1, dt * 3); p->sayt = mx(0, p->sayt - dt); }
