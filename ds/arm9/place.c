// The places to play: the Roost (dirt bike), the Underspan (skateboard), Coldwing (snowboard). One riding engine for all three.
// Inside, the city sleeps: its block cache is lent to the place, and only the music, the pages and this file run. Positions here are local; x, z of the door are added for the camera and the music.
#pragma GCC optimize("Os")
#include "game.h"
#include "roost_bin.h"
#include "under_bin.h"
#include "bike_bin.h"
#include "skate_bin.h"
#include "snow_bin.h"
#include <stdio.h>
#define G 27.0f
Rider rd; Place pk; PlaceBest best[4];
static float mn(float a, float b) { return a < b ? a : b; }
static float mx(float a, float b) { return a > b ? a : b; }
static float sq(float a) { return a * a; }
const Door doors[4] = {{0}, {"The Roost", -550, 1275, -584, 1275, 32, 16}, {"Underspan", 650, 125, 650, 125, 0, 0}, {"Coldwing", -450, 2575, -469, 2575, 0, 0}};
static float door_z(int k, float z) { const float S = LOOP * ST; return doors[k].z + fl((z - doors[k].z) / S + .5f) * S; }
void door_at(int k, float z, float *X, float *Z) { *X = doors[k].x; *Z = door_z(k, z); }

// ---------------------------------------------------------------- the lie of the land
#define RX 44.0f
#define RZ 76.0f
static const float jumps[8][4] = {{.2f, .19f, 5.2f, .45f}, {1.02f, .08f, 3, .15f}, {1.24f, .08f, 3, .15f}, {2.62f, .15f, 6, .1f}, {3.35f, .1f, 3.4f, .15f}, {3.6f, .1f, 3.4f, .15f}, {4.25f, .14f, 4.5f, .5f}, {5.6f, .2f, 6.5f, .5f}};
static float lift(float a) { if (a < 0) a += 2 * PI_F; float h = 0; for (int i = 0; i < 8; i++) { const float *j = jumps[i]; float q = (1 - fabsf(a - j[0]) / j[1]) / (1 - j[3]); if (q > 0) h = mx(h, j[2] * mn(1, q)); } if (a > 1.95f && a < 2.4f) h = mx(h, .75f + .75f * sinf((a - 1.95f) * 70)); return h + .3f; }
static void on_track(float x, float z, float *a, float *o) {        // how far round the oval, and how far out from its middle line
    float t = atan2f(z / RZ, x / RX); for (int i = 0; i < 2; i++) { float c = cosf(t), s = sinf(t), dx = x - RX * c, dz = z - RZ * s, tx = -RX * s, tz = RZ * c, l = tx * tx + tz * tz; t += (dx * tx + dz * tz) / (l + (fabsf(dx * c / RX + dz * s / RZ) * RX * RZ)); }
    float c = cosf(t), s = sinf(t), nx = c / RX, nz = s / RZ, L = sqrtf(nx * nx + nz * nz); *a = wrapf(t); *o = ((x - RX * c) * nx + (z - RZ * s) * nz) / L; }
static float roost_h(float x, float z) { if (sq(x / (RX - 11)) + sq(z / (RZ - 11)) < .96f) return 0; float a, o; on_track(x, z, &a, &o); if (o < -10.5f || o > 11) return 0; float h = lift(a), s = clampf((fabsf(sinf(a)) - .62f) / .33f, 0, 1), t = 2.6f * s * s * (3 - 2 * s); return o < -7 ? h * (o + 10.5f) / 3.5f : o < 0 ? h : o < 7 ? h + t * o / 7 : (h + t) * (11 - o) / 4; }
static float under_h(float x, float z) {
    float dx = x - 20, dz = z - 34, r2 = dx * dx + dz * dz; if (r2 < 240) { static const float P[6][2] = {{0, 1}, {.45f, 1}, {.66f, .87f}, {.82f, .62f}, {.93f, .3f}, {1, 0}}; float r = sqrtf(r2), a = atan2f(dz, dx), q = r / (13 * (1 + .16f * cosf(2 * a + .6f))); if (q >= 1) return 0; for (int i = 0; i < 5; i++) if (q < P[i + 1][0]) return -5 * (P[i][1] + (P[i + 1][1] - P[i][1]) * (q - P[i][0]) / (P[i + 1][0] - P[i][0])); }
    if (z > 58 && x > -34 && x < 2) { float q = (z - 58) / 6.5f; return q >= .997f ? 6 : 6.5f - 6.5f * sqrtf(1 - q * q); }
    if (x > -16 && x < -4 && z > 12 && z < 34) { float h = 2.2f * mn(1, mn(mn((x + 16) / 2, (-4 - x) / 2), mn((z - 12) / 6, (34 - z) / 6))); if (x > -11 && x < -9 && z > 19 && z < 27) h = 3.3f; return h; } return 0; }
float place_h(float x, float z) { if (hang.on == 2) return x * x + sq(z - 22) < 100 ? .5f : 0; return g.place == 1 ? roost_h(x, z) : g.place == 2 ? under_h(x, z) : cold_h(x, z); }
// what can be ground: ends of each rail
static const float rails[][6] = {{0, 1.9f, 6.5f, 0, 1.9f, 27.5f}, {-11, 3.3f, 19, -11, 3.3f, 27}, {-9, 3.3f, 19, -9, 3.3f, 27}, {-34, 6.1f, 64.4f, 2, 6.1f, 64.4f}};
static int rail_list(const float (**R)[6]) { if (g.place == 2) { *R = rails; return 4; } if (g.place == 3) return cold_rails(R); return 0; }
static bool keep_in(float *x, float *z) {                           // the walls of the place. True when he touched one
    if (hang.on == 2) { hang_walls(x, z); return false; }
    if (g.place == 1) { if (sq(*x / (RX + 15)) + sq(*z / (RZ + 15)) < .9f) return false; float a, o; on_track(*x, *z, &a, &o); if (*z < -80 && fabsf(*x) < 5) { if (*z >= -93.6f) return false; *z = -93.6f; return true; } if (o < 16.6f) return false; float c = cosf(a), s = sinf(a), nx = c / RX, nz = s / RZ, L = sqrtf(nx * nx + nz * nz); *x -= nx / L * (o - 16.6f); *z -= nz / L * (o - 16.6f); return true; }
    if (g.place == 2) { float X = clampf(*x, -44, 60), Z = clampf(*z, -32.6f, *x > -34 && *x < 2 ? 69 : 65); bool hit = X != *x || Z != *z; *x = X; *z = Z; return hit; } return cold_walls(x, z); }
static bool at_exit(float x, float z) { return g.place && fabsf(x) < 5.5f && z < gate_z(g.place) + 5; }        // near enough to the doors to go out

// ---------------------------------------------------------------- tricks
typedef struct { const char *name; uint8_t pose, held, pts; } Trick;
static const Trick tricks[4][5] = {{{0}},                                      // none, up, down, left, right, with B
    {{"Whip", 1, 1, 60}, {"No-hander", 2, 1, 90}, {"Superman", 4, 1, 120}, {"Whip", 1, 1, 60}, {"Can-can", 3, 1, 80}},
    {{"Kickflip", 2, 0, 80}, {"Nosegrab", 4, 1, 70}, {"Tailgrab", 3, 1, 70}, {"Heelflip", 2, 0, 90}, {"Shove-it", 2, 0, 70}},
    {{"Melon", 3, 1, 70}, {"Nosegrab", 4, 1, 80}, {"Tailgrab", 3, 1, 80}, {"Stalefish", 3, 1, 90}, {"Method", 4, 1, 100}}};
static void say(const char *s, float t) { rd.say = s; rd.sayt = t; }
static void score(const char *name, int pts) { rd.combo += pts; rd.mult++; rd.link = 1.1f; say(name, 1.6f); if (pk.notes) music_note(1 + (rd.mult * 2 + (rd.mult >> 2)) % 8); }
static void bank(void) { if (rd.mult) { rd.last = rd.combo * rd.mult; if (rd.last > best[g.place].combo) { best[g.place].combo = rd.last; say("Best run!", 2.5f); } } rd.combo = 0; rd.mult = 0; }
static void crash_(const char *why) { if (rd.state == R_CRASH) return; Pilot *p = &g.p; rd.state = R_CRASH; rd.t = 0; rd.combo = 0; rd.mult = 0; rd.trick = -1; rd.wheel = false; p->x = rd.x; p->y = rd.y + 1; p->z = rd.z; p->vx = rd.vx * .5f; p->vz = rd.vz * .5f; p->vy = 9; p->flip = .85f; p->swings = 1; p->yaw = rd.yaw; say(why, 1.5f); sfx(SFX_CRASH); if (pk.notes) music_note(1); }
static void crash(void) { crash_("Off!"); }
void rider_crash(const char *s) { crash_(s); }
void rider_score(const char *s, int n) { score(s, n); }
void rider_bank(void) { bank(); }
void postcards(void) { for (int k = 0; k < 3; k++) if (mtn.took >> k & 1 && !(mtn.took >> (k + 4) & 1)) { mtn.took |= 16 << k; postcard_write(k, mtn.card + k * 6144); } }       // to the card, at a quiet moment
void rider_reset(void) {
    static const float at[4][4] = {{0}, {6, -88, 0, 0}, {5, -24, 0, 0}, {0, 0, 0, 0}}; bool on = rd.on; rd = (Rider){.on = on, .kind = g.place, .x = at[g.place][0], .z = at[g.place][1], .state = R_GROUND, .trick = -1}; if (g.place == 1) { rd.x = 14; rd.z = -86; rd.yaw = PI_F / 2; } if (g.place == 3) cold_start(&rd.x, &rd.z, &rd.yaw); rd.y = place_h(rd.x, rd.z); if (on) g.p.cam = rd.yaw; }
static float slope_at(float x, float z, float s, float c, float e) { return (place_h(x + s * e, z + c * e) - place_h(x - s * e, z - c * e)) / (2 * e); }
static void wheel_end(void) { Rider *r = &rd; if (r->wheel && r->wt > .5f) score(r->kind == 1 ? "Wheelie" : r->kind == 3 ? "Butter" : "Manual", 30 + (int)(r->wt * 50)); r->wheel = false; r->link = 1.1f; }
static void leave_ground(float vy) { wheel_end(); rd.state = R_AIR; rd.vy = vy; rd.air = 0; rd.turned = rd.flipped = 0; rd.jx = rd.x; rd.jz = rd.z; rd.trick = -1; rd.flipa = rd.shove = 0; if (vy > 9) sfx(SFX_LAUNCH); }

static void ride_ground(float dt, int ix, int iy) {
    Rider *r = &rd; bool bike = r->kind == 1, snow = r->kind == 3; float s = sinf(r->yaw), c = cosf(r->yaw), e = .8f, sl = slope_at(r->x, r->z, s, c, e), ct = 1 / sqrtf(1 + sl * sl), st = sl * ct, top = bike ? 50 : snow ? 62 : 32, f = r->f;
    bool go = bike ? pk.held & KEY_A : iy > 0, stop = bike ? (pk.held & KEY_B) : (pk.held & KEY_B) || iy < 0; if (r->wheel) stop = false;
    f -= (snow ? 30 : G) * st * dt; if (go && f < top) f += (bike ? 34 : snow ? 9 : 17) * (1.1f - f / top) * dt; float drag = (bike ? .16f : snow ? (iy > 0 ? .09f : .16f) : .1f); f -= f * drag * dt; if (!go && !snow && fabsf(sl) < .08f) f -= clampf(f, -1, 1) * mn(fabsf(f), 2.2f * dt);
    if (stop) { if (f > .5f) f = mx(0, f - (bike ? 46 : 34) * dt); else if (bike) f = mx(-8, f - 14 * dt); else f = 0; }
    // carve: the harder the turn the more it bites
    bool w = pk.held & KEY_R; if (w && !r->wheel && fabsf(f) > (snow ? 4 : 6)) { r->wheel = true; r->bal = (H16((int)(g.t * 60), 3, 5) & 1 ? .12f : -.12f); r->wt = 0; r->spun = 0; } if (!w && r->wheel) wheel_end();
    float rate = bike ? 2.7f * (1 - .4f * clampf(f / 55, 0, 1)) : snow ? 2.0f * (1 - .3f * clampf(f / 60, 0, 1)) : 3.1f * (1 - .4f * clampf(f / 34, 0, 1)); if (r->wheel) rate *= .5f;
    r->steer += (ix - r->steer) * mn(1, dt * 7); if (!r->wheel || !snow) r->yaw = wrapf(r->yaw + r->steer * rate * clampf(f / (bike ? 7 : 3), -1, 1) * dt);
    if (snow) { r->spun = r->wheel ? r->spun + ix * 3.4f * dt : r->spun * (1 - mn(1, dt * 6)); f -= fabsf(r->steer) * f * .22f * dt; float g_ = slope_at(r->x, r->z, c, -s, 1.5f); if (!r->wheel && !ix) r->yaw = wrapf(r->yaw - clampf(g_ * 1.6f, -.8f, .8f) * dt); }          // left alone, a snowboard finds the fall line
    if (r->wheel) { r->wt += dt; float want = snow ? 0 : iy ? iy : 0, k = 1.3f + r->wt * .22f; r->bal += (r->bal * k + (snow ? ix * -.5f * (r->bal > 0 ? 1 : -1) : -want * 2.6f) + sinf(g.t * 2.3f) * .25f) * dt; if (snow && !ix) r->bal *= 1 - dt * 2.4f; r->link = 1.1f; if (r->bal > 1) { crash(); return; } if (r->bal < -1) { if (snow) { crash(); return; } wheel_end(); r->wt = -1; } }
    s = sinf(r->yaw); c = cosf(r->yaw); float X = r->x + s * f * ct * dt, Z = r->z + c * f * ct * dt; if (keep_in(&X, &Z)) { f *= .5f; r->yaw = wrapf(atan2f(X - r->x, Z - r->z)); if (hypotf(X - r->x, Z - r->z) < .02f) { r->yaw = wrapf(r->yaw + dt * 5); } }
    float back = (place_h(r->x, r->z) - place_h(r->x - s * e, r->z - c * e)) / e; if (f < 0) back = sl; float vy = f * back / sqrtf(1 + back * back), nh = place_h(X, Z), yb = r->y + vy * dt - G * dt * dt;
    if (nh - r->y > 1 + fabsf(f) * dt * 3.2f) { if (f > 20) { crash(); return; } f *= -.25f; r->f = f; return; }      // a step he cannot ride up
    r->vx = s * f * ct; r->vz = c * f * ct; r->x = X; r->z = Z; r->f = f;
    bool pop = !bike && (pk.held & KEY_A); if (!bike) { if (pop) r->crouch = mn(1, r->crouch + dt * 2.6f); else if (r->crouch > 0) { float v = mx(vy, 0) + 8.5f + r->crouch * 5.5f; r->crouch = 0; r->y = mx(nh, r->y); leave_ground(v); if (r->spun != 0) { r->turned = r->spun; r->yaw = wrapf(r->yaw + r->spun); r->spun = 0; } return; } }
    if (nh < yb - .05f && vy > 3.2f) { if (bike) vy = mn(vy, 22); r->y = yb; if (r->kind == 2 && back > 1.5f) { r->vx = -s * .9f; r->vz = -c * .9f; } leave_ground(vy); r->crouch = 0; return; } if (nh < yb - .8f) { r->y = yb; leave_ground(mx(vy, 0)); return; } r->y = nh;
    float p = atanf(sl) + (r->wheel ? (bike ? .75f : snow ? .3f : .3f) + r->bal * .22f : 0); r->pitch += wrapf(p - r->pitch) * mn(1, dt * (r->wheel ? 7 : 16)); float side = atanf(slope_at(r->x, r->z, c, -s, e)), lean = r->steer * clampf(f / 22, 0, 1) * (bike ? -.5f : -.34f); r->roll += (side + lean - r->roll) * mn(1, dt * 12);
    r->link -= dt; if (!r->wheel && r->link <= 0) bank(); else if (!r->wheel && r->mult && !r->link) bank();
}
static void land(void) {
    Rider *r = &rd; float v = hypotf(r->vx, r->vz), head = v > 1 ? atan2f(r->vx, r->vz) : r->yaw, s = sinf(head), c = cosf(head), sl = slope_at(r->x, r->z, s, c, .8f), ct = 1 / sqrtf(1 + sl * sl), f = (v + r->vy * sl) * ct; bool bike = r->kind == 1; r->y = place_h(r->x, r->z);
    if (r->trick >= 0) { const Trick *t = &tricks[r->kind][r->trick]; if (t->held ? r->tt > .12f && (pk.held & KEY_B) : r->tt < .34f) { if (r->air > .5f) { crash(); return; } r->trick = -1; } else if (!t->held) { score(t->name, t->pts); r->trick = -1; } }
    float d = wrapf(r->yaw - head); if (bike) { float gap = wrapf(r->pitch - atanf(sl * cosf(d))); if (gap < -.95f || gap > 1.35f || (fabsf(d) > 1.1f && v > 8)) { crash(); return; } if (fabsf(gap) < .3f && r->air > .7f) { f += 7; score("Flush landing", 40); } else f *= 1 - .4f * fabsf(gap); r->yaw = head; }
    else { if (v > 5 && r->air > .4f) { float q = fabsf(d); if (q > PI_F / 2) q = PI_F - q; if (q > .95f) { crash(); return; } f *= 1 - .25f * q; } if (fabsf(r->flipped) > .5f && fabsf(wrapf(r->flipped)) > .9f) { crash(); return; } r->fakie = fabsf(d) > PI_F / 2 ? !r->fakie : r->fakie; r->yaw = head; if (v < 1.5f || f < 0) { float y = r->yaw; sl = slope_at(r->x, r->z, sinf(y), cosf(y), .8f); f = r->vy * sl / sqrtf(1 + sl * sl); if (f < 0) { f = -f; r->yaw = wrapf(y + PI_F); } } }
    int half = (int)(fabsf(r->turned) / PI_F + .3f); if (half && !bike) { static const char *const n[] = {"", "180", "360", "540", "720", "900", "1080"}; score(n[half > 6 ? 6 : half], 60 * half * half); } int fl_ = (int)(fabsf(r->flipped) / (2 * PI_F) + .25f); if (fl_) score(r->flipped > 0 ? "Backflip" : "Frontflip", 250 * fl_);
    float D = hypotf(r->x - r->jx, r->z - r->jz); if (r->air > .7f && D > 8) { r->jump = D; if (D > best[r->kind].jump) { best[r->kind].jump = D; if (D > 20) { say("Longest jump!", 2); } } score("Air", (int)(D * (bike ? 1.5f : 2.5f))); } if (r->air > .3f) sfx(SFX_DOOR);
    r->pitch = bike ? r->pitch : 0; r->state = R_GROUND; r->f = mn(f, 70); r->flipped = r->turned = r->flipa = r->shove = 0; r->vy = 0; r->side = false; r->link = .75f; r->sq = mn(1, r->air); r->trick = -1;
}
static bool grind(void) {                                           // R in the air, close over a rail
    const float (*R)[6]; int n = rail_list(&R); Rider *r = &rd; if (r->vy > 6 || r->again > 0) return false;
    for (int i = 0; i < n; i++) { const float *q = R[i]; float dx = q[3] - q[0], dz = q[5] - q[2], L = sqrtf(dx * dx + dz * dz), t = ((r->x - q[0]) * dx + (r->z - q[2]) * dz) / (L * L); if (t < 0 || t > 1) continue; float x = q[0] + dx * t, z = q[2] + dz * t, y = q[1] + (q[4] - q[1]) * t; if (fabsf(r->y - y) > 1.5f || sq(r->x - x) + sq(r->z - z) > 2.6f) continue;
        float v = (r->vx * dx + r->vz * dz) / L; r->rail = i; r->rt = t * L; r->f = v < 0 ? mn(v, -11) : mx(v, 11); r->state = R_GRIND; r->bal = (r->mult & 1 ? .1f : -.1f); r->wt = 0; r->x = x; r->y = y; r->z = z; r->trick = -1; r->flipa = 0; r->side = fabsf(sinf(r->yaw - atan2f(dx, dz))) > .6f; sfx(SFX_LINE); if (r->turned > 2.6f || r->turned < -2.6f) score("Spin on", 60); return true; } return false; }
static void ride_grind(float dt, int ix) {
    Rider *r = &rd; const float (*R)[6]; rail_list(&R); const float *q = R[r->rail]; float dx = q[3] - q[0], dz = q[5] - q[2], L = sqrtf(dx * dx + dz * dz); r->rt += r->f * dt; r->f -= G * (q[4] - q[1]) / L * dt; r->wt += dt; r->link = 1.1f; r->bal += (r->bal * (1.5f + r->wt * .4f) + ix * 2.4f + sinf(g.t * 3.1f) * .3f) * dt; r->vx = dx / L * r->f; r->vz = dz / L * r->f; float t = r->rt / L; r->x = q[0] + dx * t; r->z = q[2] + dz * t; r->y = q[1] + (q[4] - q[1]) * t; r->yaw = atan2f(r->vx, r->vz) + (r->side ? PI_F / 2 : 0); r->pitch = 0; r->roll = r->bal * -.4f;
    bool hop = !(pk.held & KEY_A) && r->crouch > 0; r->crouch = pk.held & KEY_A ? mn(1, r->crouch + dt * 3) : 0; if (fabsf(r->bal) > 1) { crash(); return; } if (t < 0 || t > 1 || hop) { score(r->side ? "Slide" : "Grind", 40 + (int)(r->wt * 90)); r->again = .35f; leave_ground(hop ? 11 : 3); r->wt = 0; } }
static void ride_air(float dt, int ix, int iy) {
    Rider *r = &rd; bool bike = r->kind == 1; r->air += dt; r->again -= dt; r->vy -= G * dt; bool B = pk.held & KEY_B;
    if (r->side && !ix) r->yaw = wrapf(r->yaw + wrapf(atan2f(r->vx, r->vz) - r->yaw) * mn(1, dt * 10));
    r->early -= dt; if (r->trick < 0 && r->early > 0 && r->air > .05f) { r->early = 0; r->trick = iy > 0 ? 1 : iy < 0 ? 2 : ix < 0 ? 3 : ix > 0 ? 4 : 0; r->tt = 0; }
    if (r->trick >= 0) { const Trick *t = &tricks[r->kind][r->trick]; r->tt += dt; if (t->held) { if (!B) { if (r->tt > .22f) score(t->name, t->pts + (int)(r->tt * 120)); r->trick = -1; } } else { float u = mn(1, r->tt / .42f); if (r->trick == 4) r->shove = u * PI_F * 2; else r->flipa = u * 2 * PI_F * (r->trick == 3 ? -1 : 1); if (r->tt >= .42f) { score(t->name, t->pts); r->trick = -1; r->flipa = r->shove = 0; } } }
    else if (bike) { r->pitch += -iy * 2.7f * dt; r->flipped += -iy * 2.7f * dt; if (!iy) { float want = atan2f(r->vy, mx(6, hypotf(r->vx, r->vz))) * .7f; float d = wrapf(want - r->pitch) * mn(1, dt * 1.1f); r->pitch += d; } r->pitch = wrapf(r->pitch); }
    else if (r->kind == 3 && iy) { r->pitch = wrapf(r->pitch - iy * 5.2f * dt); r->flipped -= iy * 5.2f * dt; } else r->pitch += wrapf(-r->pitch) * mn(1, dt * 2);
    if (!(r->trick >= 0 && ix)) { float w = bike ? 1.1f : 6.4f; r->spin += (ix * w - r->spin) * mn(1, dt * 7); } r->yaw = wrapf(r->yaw + r->spin * dt); r->turned += r->spin * dt; if (bike) { float s = r->spin * .35f * dt, x = r->vx; r->vx = x + r->vz * s; r->vz -= x * s; } float whip = bike && r->trick >= 0 && (r->trick == 0 || r->trick == 3) ? (r->trick == 3 ? .9f : -.9f) : 0; r->shove += bike ? (whip - r->shove) * mn(1, dt * 7) : 0; r->roll += ((bike ? r->shove * -.7f - ix * .2f : 0) - r->roll) * mn(1, dt * 5);
    float X = r->x + r->vx * dt, Z = r->z + r->vz * dt; if (keep_in(&X, &Z)) { r->vx *= -.2f; r->vz *= -.2f; } r->x = X; r->z = Z; r->y += r->vy * dt; if (pk.held & KEY_R && !bike && grind()) return; float h = place_h(r->x, r->z); if (h > r->y + 2.2f && r->vy > -2) { r->x -= r->vx * dt * 2; r->z -= r->vz * dt * 2; r->vx *= -.2f; r->vz *= -.2f; return; } if (r->y <= h) land();
}
static void lap(float dt) {                                         // only the gate starts the clock
    Rider *r = &rd; if (r->kind != 1) return; float a, o; on_track(r->x, r->z, &a, &o); r->a = a; if (r->clock) r->lap += dt; float d = wrapf(a - r->a0); if (!r->seen) { r->a0 = a; r->seen = true; return; } r->a0 = a; if (fabsf(d) < 1 && fabsf(o) < 12) r->round += d; float q = wrapf(a + PI_F / 2);
    bool over = r->q0 != 0 && fabsf(q) < .5f && fabsf(r->q0) < .5f && (q > 0) != (r->q0 > 0) && fabsf(o) < 11; r->q0 = q == 0 ? .001f : q; if (!over) return; if (r->clock && fabsf(r->round) > 5) { r->lastlap = r->lap; if (!best[1].lap || r->lap < best[1].lap) { best[1].lap = r->lap; say("Best lap!", 2.5f); } else say("Lap", 2); } if (!r->clock || fabsf(r->round) > 5) { r->clock = true; r->lap = 0; r->round = 0; } }

// ---------------------------------------------------------------- on foot inside
static void walk(float dt, int ix, int iy) {
    Pilot *p = &g.p; bool ground = p->state == P_GROUND; p->ph += dt * (ground ? hypotf(p->vx, p->vz) / 11 : 1); if (p->ph > 64) p->ph -= 64; p->land = mx(0, p->land - dt); p->sayt = mx(0, p->sayt - dt);
    bool mv = ix || iy; float top = pk.held & KEY_B ? 24 : 15, a = p->cam + atan2f(ix, iy), k = mn(1, dt * (ground ? 11 : 3)); p->vx += ((mv ? sinf(a) * top : 0) - p->vx) * k; p->vz += ((mv ? cosf(a) * top : 0) - p->vz) * k; if (mv) { p->yaw += wrapf(a - p->yaw) * mn(1, dt * 12); float d = wrapf(p->yaw - p->cam); if (fabsf(d) < 2.4f) p->cam += d * mn(1, dt * 1.3f); }
    if (ground && (pk.down & KEY_A)) { p->vy = 15; p->state = P_AIR; ground = false; } float X = p->x + p->vx * dt, Z = p->z + p->vz * dt; keep_in(&X, &Z); float h = place_h(X, Z); if (h > p->y + 1.3f) { X = p->x; Z = p->z; h = place_h(X, Z); } p->x = X; p->z = Z; if (ground) { if (p->y - h > 1.2f) { p->state = P_AIR; p->vy = 0; } else p->y = h; } else { p->vy -= 32 * dt; p->y += p->vy * dt; if (p->y <= h) { p->y = h; p->state = P_GROUND; p->land = p->vy < -20 ? .28f : 0; p->vy = 0; } }
    p->pose = p->state == P_AIR ? p->vy > -4 ? POSE_JUMP : POSE_FALL : p->land > .05f ? POSE_LAND : hypotf(p->vx, p->vz) > 2 ? POSE_RUN : POSE_IDLE; }
void walk_in(float dt, uint32_t held, uint32_t dn) { pk.held = held; pk.down = dn; walk(dt, !!(held & KEY_RIGHT) - !!(held & KEY_LEFT), !!(held & KEY_UP) - !!(held & KEY_DOWN)); }
static bool near_ride(void) { return !rd.on && sq(g.p.x - pk.ox - rd.x) + sq(g.p.z - pk.oz - rd.z) < 30 && fabsf(g.p.y - rd.y) < 4; }
void place_enter(void); void place_leave(void); static bool door_out_near(void);
void place_button(void) {
    Pilot *p = &g.p; if (shut.on) return; if (door_out()) return; if (rd.on) { if (rd.state != R_GROUND || fabsf(rd.f) > 14) return; rd.on = false; bank(); rd.f = 0; rd.wheel = false; rd.clock = false; rd.crouch = 0; p->x = rd.x - cosf(rd.yaw) * 1.8f; p->z = rd.z + sinf(rd.yaw) * 1.8f; keep_in(&p->x, &p->z); p->y = place_h(p->x, p->z); p->x += pk.ox; p->z += pk.oz; p->vx = p->vz = p->vy = 0; p->yaw = p->cam = rd.yaw; p->state = P_GROUND; p->swings = 0; sfx(SFX_DOOR); if (g.place == 3) postcards(); save_now(); }
    else if (near_ride()) { rd.on = true; rd.state = R_GROUND; rd.f = 0; rd.pitch = rd.roll = 0; sfx(SFX_DOOR); } else { p->say = "The jet can't fit in here"; p->sayt = 2; } }
static void to_world(void) { Pilot *p = &g.p; pk.lx = p->x; pk.ly = p->y; pk.lz = p->z; p->x += pk.ox; p->z += pk.oz; }
static void to_local(void) { Pilot *p = &g.p; p->x = pk.lx; p->y = pk.ly; p->z = pk.lz; }

// ---------------------------------------------------------------- in and out, behind a short card
static bool north_(void) { float d = g.luna.z - door_z(3, g.luna.z); return fabsf(d) < 330; }
bool luna_north(void) { return north_(); }
Shut shut;
float gate_z(int k) { return k == 1 ? -95 : k == 2 ? -34 : -23; }
void shut_go(int k, int title, float pre, float hold, void (*mid)(void)) { if (shut.on) return; shut = (Shut){.on = true, .k = k, .title = title, .pre = pre, .hold = hold, .mid = mid, .open = shut.k == k ? shut.open : 0}; sfx(SFX_DOOR); }
// true while everything should stand still behind the closed doors
bool shut_step(float dt, uint32_t *held, uint32_t *dn) {
    Shut *q = &shut; Pilot *p = &g.p; bool want = q->k && (q->on || q->linger > 0); q->open = clampf(q->open + (want ? dt : -dt) * 2.4f, 0, 1); if (!q->on) { if (q->linger > 0 && (q->linger -= dt) <= 0 && q->k) sfx(SFX_DOOR); if (q->linger > .55f && q->k && !(*held & ~KEY_TOUCH)) *held |= g.place ? KEY_UP : KEY_DOWN; return false; }
    q->t += dt; if (!q->done) { *held = *dn = 0; if (q->s >= 1 && q->low >= 4) { q->done = true; q->t = 0; q->mid(); return false; } q->s = clampf((q->t - q->pre) * 3.2f, 0, 1);
        if (q->k) { *held = KEY_UP; float to = g.place ? PI_F : q->k == 2 ? 0 : PI_F / 2, e = mn(1, dt * 7), X = g.place ? pk.ox : q->k == 2 ? doors[2].dx : p->x, Z = g.place || q->k == 2 ? p->z : door_z(q->k, p->z); p->cam += wrapf(to - p->cam) * e; p->x += (X - p->x) * e; p->z += (Z - p->z) * e; } return false; }
    if (q->t < q->hold) { *held = *dn = 0; return q->t > .07f; } q->s = 1 - clampf((q->t - q->hold) * 2.8f, 0, 1); if (q->k && !pk.roof && !(*held & ~KEY_TOUCH)) *held |= g.place ? KEY_UP : KEY_DOWN; if (q->s <= 0) { q->on = false; q->linger = pk.roof ? 0 : .8f; } return false; }
static int to_; static float toz_; static void go_in(void) { pk.next = to_; pk.ox = doors[to_].x; pk.oz = toz_; g.place = to_; pk.ready = false; place_enter(); }
static void drop_in(int k, float z) { to_ = k; toz_ = z; pk.roof = true; shut_go(0, k, 0, .55f, go_in); }
int door_here(void) { Pilot *p = &g.p; if (!p->on || g.place || shut.on || p->state != P_GROUND || p->y > 5) return 0; for (int k = 1; k < 4; k++) if (fabsf(p->x - doors[k].dx + (k == 2 ? 0 : 6)) < (k == 2 ? 7.5f : 12) && fabsf(p->z - door_z(k, p->z) + (k == 2 ? 7 : 0)) < (k == 2 ? 11 : 7.5f) && (k < 3 || cold_ready())) return k; return 0; }
void door_enter(int k) { to_ = k; toz_ = door_z(k, g.p.z); pk.roof = false; shut_go(k, k, .5f, .8f, go_in); }
static bool door_out_near(void) { float x = rd.on ? rd.x : g.p.x - pk.ox, z = rd.on ? rd.z : g.p.z - pk.oz; return (rd.on ? rd.state == R_GROUND : g.p.state == P_GROUND) && at_exit(x, z); }
bool door_out(void) { if (!door_out_near()) return false; if (rd.on) { rd.on = false; bank(); g.p.x = rd.x + pk.ox; g.p.z = rd.z + pk.oz; g.p.y = rd.y; g.p.state = P_GROUND; g.p.vx = g.p.vz = g.p.vy = 0; g.p.swings = 0; } pk.roof = false; shut_go(g.place, 5, .5f, .6f, place_leave); return true; }
void place_check(void) {                                            // called in the city: is he at a door, or on the arena roof?
    static int turn; static float off; if (hang.on || shut.on) { off = 0; return; } if (g.p.aboard) off = 90; else if (off > 0) off--; if (off > 0 && !g.p.aboard && g.p.on && !g.place && (g.p.state == P_AIR || g.p.state == P_GLIDE) && g.p.y < g.luna.y + 4 && north_()) { off = 0; drop_in(3, door_z(3, g.p.z)); return; }
    if (++turn & 3 || !g.p.on || g.place || g.p.state == P_DRIVE) return; Pilot *p = &g.p; for (int k = 1; k < 4; k++) { if (!doors[k].name || (k == 3 && !cold_ready())) continue; float z = door_z(k, p->z), dz = p->z - z, dx = p->x - doors[k].dx; bool roof = doors[k].w && p->y > 8 && p->y < 60 && p->state != P_SWING && fabsf(p->x - doors[k].x) < doors[k].w - 3 && fabsf(dz) < doors[k].d - 2 && p->y < 27;
        if (!roof) { if (pk.shut == k && sq(dx) + sq(dz) > 90) pk.shut = 0; continue; } if (pk.shut == k) continue; drop_in(k, z); return; } }
void place_enter(void) {
    Pilot *p = &g.p; int k = g.place; uint8_t *mem = city_lend(), *tmp = mem + PLACE_BIG + 16, *rm = tmp + PLACE_BIG + 16; pk.scene.v = 0; if (k == 1) mesh_load(&pk.scene, roost_bin, ROOST_BIG, tmp, mem); else if (k == 2) mesh_load(&pk.scene, under_bin, UNDER_BIG, tmp, mem); const uint8_t *src = k == 1 ? bike_bin : k == 2 ? skate_bin : snow_bin; int n = k == 1 ? BIKE_BIG : k == 2 ? SKATE_BIG : SNOW_BIG; mesh_load(&pk.rider, src, n, tmp, rm); pk.own = k == 1 ? BIKE_OWN : k == 2 ? SKATE_OWN : SNOW_OWN; pk.now = (int16_t *)(rm + n + 16); for (int i = 0; i < pk.rider.nv * 3; i++) pk.now[i] = pk.rider.v[i]; if (k == 3) cold_load(mem);
    rd.on = false; rider_reset(); p->x = 0; p->z = gate_z(k) + 2; p->y = place_h(p->x, p->z); p->yaw = p->cam = 0; p->state = P_GROUND; if (pk.roof) { p->x = 0; p->z = -30; p->y = 30; p->state = P_AIR; if (k == 3) { rd.on = true; rd.x = 2; rd.z = 20; rd.y = 34; rd.f = 20; rd.vz = 24; rd.state = R_AIR; rd.vy = -2; rd.jx = rd.x; rd.jz = rd.z; p->x = 2; p->y = 34; p->z = 20; } } p->vx = p->vz = p->vy = 0; p->swings = p->ride = 0; p->flip = 0; p->hook = 0; p->say = 0; p->sayt = 0; p->cd = 11; p->up = 4.6f; rope.state = 0; pk.cx = p->x; pk.cy = p->y + 5; pk.cz = pk.roof ? p->z - 11 : gate_z(k) + 1; pk.shut = k; to_world(); pk.ready = true; }
void place_leave(void) { Pilot *p = &g.p; int k = g.place; if (k == 3) postcards();  g.place = 0; city_back(); solids_reset(); p->x = doors[k].dx + (k == 2 ? 0 : -1); p->z = pk.oz; if (k == 2) p->z -= 1; p->y = land_y(p->x, p->z, 2); p->yaw = k == 2 ? PI_F : -PI_F / 2; p->cam = k == 2 ? 0 : PI_F / 2; p->state = P_GROUND; p->vx = p->vz = p->vy = 0; p->swings = 0; pk.shut = k; rd.on = false; save_now(); if (!p->on) p->on = true; }
void place_step(float dt, uint32_t held, uint32_t down) {
    Pilot *p = &g.p; pk.held = held; pk.down = down;
    to_local(); int ix = !!(held & KEY_RIGHT) - !!(held & KEY_LEFT), iy = !!(held & KEY_UP) - !!(held & KEY_DOWN); rd.sayt = mx(0, rd.sayt - dt); float x, z, y;
    if (down & KEY_SELECT) { bool on = rd.on; rider_reset(); rd.on = on; if (!on) { p->x = rd.x - 3; p->z = rd.z; p->y = place_h(p->x, p->z); p->state = P_GROUND; p->vx = p->vz = 0; } }
    if (down & KEY_B) rd.early = .22f; if (g.place == 3) cold_step(dt);
    if (rd.on) { if (rd.state == R_CRASH) { rd.t += dt; p->vy -= 30 * dt; p->x += p->vx * dt; p->z += p->vz * dt; keep_in(&p->x, &p->z); p->y += p->vy * dt; float h = place_h(p->x, p->z); if (p->y < h) { p->y = h; p->vy = 0; p->vx *= 1 - mn(1, dt * 5); p->vz *= 1 - mn(1, dt * 5); } p->flip = mx(0, p->flip - dt); p->pose = p->flip > 0 ? POSE_RIG : POSE_LAND; p->rig = 8 + ((int)(rd.t * 8) & 3); rd.f *= 1 - mn(1, dt * 3); rd.x += rd.vx * .4f * dt; rd.z += rd.vz * .4f * dt; rd.vx *= 1 - mn(1, dt * 3); rd.vz *= 1 - mn(1, dt * 3); keep_in(&rd.x, &rd.z); rd.y = place_h(rd.x, rd.z); rd.roll += (1.3f - rd.roll) * mn(1, dt * 8); rd.pitch *= 1 - mn(1, dt * 8);
            if (rd.t > 1.35f) { float yaw = rd.yaw; rd.x = p->x; rd.z = p->z; if (g.place == 3) { yaw = 0; cold_clear(&rd.x, rd.z); } rd.y = place_h(rd.x, rd.z); rd.state = R_GROUND; rd.f = 0; rd.roll = rd.pitch = 0; rd.yaw = yaw; rd.vx = rd.vz = rd.vy = 0; rd.flipped = rd.flipa = rd.shove = rd.spin = 0; p->flip = 0; p->swings = 0; } }                    // it rights itself beside him, and he is back on
        else { int n = dt > .025f ? 2 : 1; for (int i = 0; i < n && rd.state != R_CRASH; i++) { float h = dt / n; if (rd.state == R_GROUND) ride_ground(h, ix, iy); else if (rd.state == R_GRIND) ride_grind(h, ix); else ride_air(h, ix, iy); pk.down = 0; } lap(dt); }
        rd.sq = mx(0, rd.sq - dt * 3); if (rd.state != R_CRASH) { p->x = rd.x; p->y = rd.y; p->z = rd.z; p->vx = rd.vx; p->vy = rd.vy; p->vz = rd.vz; p->yaw = rd.yaw; } x = p->x; y = p->y; z = p->z; float v = hypotf(rd.vx, rd.vz); if (v > 2.5f && rd.state != R_CRASH) p->cam = wrapf(p->cam + wrapf(atan2f(rd.vx, rd.vz) - p->cam) * mn(1, dt * (rd.state == R_AIR ? 2 : 4)));
        // he moves from pose to pose, corner by corner
        int pose = rd.state == R_AIR ? rd.trick >= 0 ? tricks[rd.kind][rd.trick].pose : rd.kind == 1 ? 1 : rd.vy > 0 ? 2 : 0 : rd.state == R_GRIND ? (rd.kind == 2 ? 5 : 0) : rd.crouch > 0 || rd.sq > .3f ? 1 : rd.wheel && rd.kind == 3 ? 5 : rd.kind == 1 && rd.f > 30 ? 1 : 0; const int16_t *to = pk.rider.v + pose * pk.rider.nv * 3; int k = (int)(mn(1, dt * 11) * 256); for (int i = 0; i < pk.rider.nv * 3; i++) pk.now[i] += (to[i] - pk.now[i]) * k >> 8; }
    else { walk(dt, ix, iy); x = p->x; y = p->y; z = p->z; }
    // the camera: behind the way he is going, never inside a hill
    float d = rd.on ? 8.6f + clampf(hypotf(rd.vx, rd.vz) * .05f, 0, 3) : 9.5f, up = rd.on ? 3.6f : 4.4f, s = sinf(p->cam), c = cosf(p->cam), tx = x - s * d, tz = z - c * d, ty = y + up, k = mn(1, dt * 9); if (g.place == 1) { keep_in(&tx, &tz); } if (fabsf(tx) < 60) tz = mx(tz, gate_z(g.place) + 1); pk.cx += (tx - pk.cx) * k; pk.cz += (tz - pk.cz) * k; pk.cy += (ty - pk.cy) * mn(1, dt * 7); float h = place_h(pk.cx, pk.cz) + 1.3f; if (pk.cy < h) pk.cy = h;
    float hx = x - pk.cx, hz = z - pk.cz, D = hypotf(hx, hz); pk.cam = (Cam){pk.cx + pk.ox, pk.cy, pk.cz + pk.oz, D > 1 ? atan2f(hx, hz) : p->cam, clampf(atan2f(y + 1.9f - pk.cy, mx(D, 3)), -.9f, .5f), rd.on ? rd.steer * -.05f : 0};
    to_world();
}
const char *place_hint(void) { return shut.on ? "One moment" : door_out_near() ? "Y: Go out" : rd.on ? "Y: Get off" : near_ride() ? rd.kind == 1 ? "Y: Ride the Pauraque" : rd.kind == 2 ? "Y: Ride the Pipistrelle" : "Y: Ride the Noctule" : "Jet: outside only"; }
const char *place_tip(void) { static char t[40]; if (shut.on) return ""; if (rd.on) { if (rd.sayt > 0) { if (rd.mult > 1) { snprintf(t, sizeof t, "%s x%d", rd.say, rd.mult); return t; } return rd.say; } if (rd.state == R_GRIND || rd.wheel) return rd.kind == 3 ? "Left, right: turn slowly" : rd.state == R_GRIND ? "Left, right: balance" : "Up, down: balance"; if (rd.state == R_AIR) return rd.kind == 1 ? "Up, down: tip  B: trick" : "Turn: spin  B: trick  R: rail"; return rd.kind == 1 ? "A: go  B: brake  R: wheelie" : rd.kind == 2 ? "Up: push  A: jump  R: manual" : "A: jump  B: brake  R: butter"; } return g.p.sayt > 0 && g.p.say ? g.p.say : "A: jump  B: sprint"; }
void place_init(void) { pk.notes = true; }
