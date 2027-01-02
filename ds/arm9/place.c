// The places to play: the Roost (dirt bike), the Underspan (skateboard), Coldwing (snowboard). One riding engine for all three.
// Inside, the city sleeps: its block cache is lent to the place, and only the music, the pages and this file run. Positions here are local; x, z of the door are added for the camera and the music.
#pragma GCC optimize("Os")
#include "game.h"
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
float place_h(float x, float z) { if (hang.on == 2) return x * x + sq(z - 22) < 100 ? .5f : 0; return g.place == 1 ? moto_h(x, z) : g.place == 2 ? under_h(x, z) : cold_h(x, z); }
static int rail_list(const float (**R)[6]) { return g.place == 2 ? under_rails(R) : g.place == 3 ? cold_rails(R) : 0; }
static bool keep_in(float *x, float *z) {                           // the walls of the place. True when he touched one
    if (hang.on == 2) { hang_walls(x, z); return false; } return g.place == 1 ? moto_walls(x, z) : g.place == 2 ? under_walls(x, z) : cold_walls(x, z); }
static bool at_exit(float x, float z) { return g.place && fabsf(x) < 5.5f && z < gate_z(g.place) + 5; }        // near enough to the doors to go out

// ---------------------------------------------------------------- tricks
typedef struct { const char *name; uint8_t pose, held, pts; } Trick;
// On the board: B alone or with a direction flips it, eight ways. B again while it turns takes it round twice. Off a steep wall the same buttons are grabs (from 9)
static const Trick tricks[4][13] = {{{0}},                                     // none, up, down, left, right, with B
    {{"Whip", 1, 1, 60}, {"No-hander", 2, 1, 90}, {"Superman", 4, 1, 120}, {"Whip", 1, 1, 60}, {"Can-can", 3, 1, 80}},
    {{"Kickflip", 2, 0, 80}, {"Front shove-it", 2, 0, 70}, {"Pop shove-it", 2, 0, 70}, {"Kickflip", 2, 0, 80}, {"Heelflip", 2, 0, 90}, {"Hardflip", 2, 0, 130}, {"Inward heelflip", 2, 0, 140}, {"Varial kickflip", 2, 0, 110}, {"Varial heelflip", 2, 0, 120}, {"Nosegrab", 4, 1, 90}, {"Tailgrab", 3, 1, 90}, {"Melon", 3, 1, 100}, {"Indy", 3, 1, 100}},
    {{"Melon", 3, 1, 70}, {"Nosegrab", 4, 1, 80}, {"Tailgrab", 3, 1, 80}, {"Stalefish", 3, 1, 90}, {"Method", 4, 1, 100}}};
static const char *const twice[9] = {"Double kickflip", "360 front shove", "360 shove-it", "Double kickflip", "Double heelflip", "360 hardflip", "360 inward heel", "360 flip", "Laser flip"};
static const int8_t turns[9][2] = {{1, 0}, {0, -1}, {0, 1}, {1, 0}, {-1, 0}, {1, -1}, {-1, -1}, {1, 1}, {-1, 1}};         // flips, half turns of the board
static const char *const grinds[7] = {"50-50", "5-0", "Nosegrind", "Boardslide", "Noseslide", "Tailslide", "Crooked"};
static void say(const char *s, float t) { rd.say = s; rd.sayt = t; }
static void score(const char *name, int pts) { rd.combo += pts; rd.mult++; rd.link = 1.1f; say(name, 1.6f); if (pk.notes) music_note(1 + (rd.mult * 2 + (rd.mult >> 2)) % 8); }
static void bank(void) { if (rd.mult) { rd.last = rd.combo * rd.mult; if (rd.last > best[g.place].combo) { best[g.place].combo = rd.last; if (rd.last > 400) say("Best run!", 2.5f); } } rd.combo = 0; rd.mult = 0; }
static void crash_(const char *why) { if (rd.state == R_CRASH) return; Pilot *p = &g.p; rd.state = R_CRASH; rd.t = 0; rd.combo = 0; rd.mult = 0; rd.trick = -1; rd.wheel = false; p->x = rd.x; p->y = rd.y + 1; p->z = rd.z; p->vx = rd.vx * .5f; p->vz = rd.vz * .5f; p->vy = 9; p->flip = .85f; p->swings = 1; p->yaw = rd.yaw; say(why, 1.5f); sfx(SFX_CRASH); if (pk.notes) music_note(1); }
static void crash(void) { crash_("Off!"); }
void rider_crash(const char *s) { crash_(s); }
void rider_score(const char *s, int n) { score(s, n); }
void rider_bank(void) { bank(); }
void postcards(void) { for (int k = 0; k < 3; k++) if (mtn.took >> k & 1 && !(mtn.took >> (k + 4) & 1)) { mtn.took |= 16 << k; postcard_write(k, mtn.card + k * 6144); } }       // to the card, at a quiet moment
void rider_reset(void) {
    static const float at[4][4] = {{0}, {-2.5f, -79, 0, 0}, {5, -24, 0, 0}, {0, 0, 0, 0}}; bool on = rd.on; rd = (Rider){.on = on, .kind = g.place, .x = at[g.place][0], .z = at[g.place][1], .state = R_GROUND, .trick = -1}; if (g.place == 1) { bool back = on && trk.at > 6; if (on) moto_spot(back ? trk.at + trk.n - 2 : trk.n - 8, 0, &rd.x, &rd.z, &rd.yaw); else rd.yaw = -1.1f; if (!back) moto_reset(); } if (g.place == 3) cold_start(&rd.x, &rd.z, &rd.yaw); rd.y = place_h(rd.x, rd.z); if (on) g.p.cam = rd.yaw; }
static float slope_at(float x, float z, float s, float c, float e) { return (place_h(x + s * e, z + c * e) - place_h(x - s * e, z - c * e)) / (2 * e); }
static void wheel_end(void) { Rider *r = &rd; if (r->wheel && r->wt > .5f) score(r->kind == 1 ? "Wheelie" : r->kind == 3 ? r->nollie ? "Nose press" : "Tail press" : r->nollie ? "Nose manual" : "Manual", 30 + (int)(r->wt * 50)); r->wheel = false; r->link = 1.1f; }
static void leave_ground(float vy) {
    Rider *r = &rd; wheel_end(); r->sturdy = false;
    if (r->kind == 1) { if (r->pre > .3f) { vy += r->pre * 5; r->pre = 0; } else if (fabsf(r->steer) > .6f && vy > 6 && r->f > 24) { vy *= .72f; r->sturdy = true; } }                        // loaded springs throw him higher; leaning off the lip keeps him low
    r->state = R_AIR; r->vy = vy; r->air = 0; r->turned = r->flipped = 0; r->jx = r->x; r->jz = r->z; r->trick = -1; r->flipa = r->shove = 0; r->twice = false; if (vy > 9) sfx(SFX_LAUNCH); }

// a face too sharp to roll up, within d of him that way. A curved ramp never climbs this much in so short a step
static bool face(float x, float z, float yaw, float d) { float s = sinf(yaw), c = cosf(yaw), h = place_h(x, z), X = x + s * d, Z = z + c * d; if (keep_in(&X, &Z)) return true; for (int i = 1; i < 5; i++) { float q = place_h(x + s * d * i / 4, z + c * d * i / 4); if (q - h > .95f) return true; h = q; } return false; }
static float way_out(float x, float z, float yaw) { for (int i = 1; i < 9; i++) for (int e = -1; e < 2; e += 2) { float a = yaw + e * i * PI_F / 8; if (!face(x, z, a, 1)) return a; } return yaw + PI_F; }          // the nearest way he could go instead
static void ride_ground(float dt, int ix, int iy) {
    Rider *r = &rd; bool bike = r->kind == 1, snow = r->kind == 3, R = pk.held & KEY_R; float s = sinf(r->yaw), c = cosf(r->yaw), e = .8f, sl = slope_at(r->x, r->z, s, c, e), ct = 1 / sqrtf(1 + sl * sl), st = sl * ct, f = r->f, side = slope_at(r->x, r->z, c, -s, e); bool skate = r->kind == 2, shut_ = skate && face(r->x, r->z, r->yaw, e), rear = skate && face(r->x, r->z, r->yaw + PI_F, e);
    if (shut_ || rear) { sl = side = 0; st = 0; ct = 1; }          // beside a wall the ground under him is flat, whatever the wall does
    if (shut_ && f < 20) { r->yaw = wrapf(r->yaw + clampf(wrapf(way_out(r->x, r->z, r->yaw) - r->yaw), -9 * dt, 9 * dt)); s = sinf(r->yaw); c = cosf(r->yaw); if (f > 8) f -= 20 * dt; }          // he puts a foot down and turns along it
    bool boost = snow && (pk.held & KEY_X) && r->boost > 0; if (boost) r->boost = mx(0, r->boost - dt * .3f); r->hot = boost ? 1 : mx(0, r->hot - dt * 2);
    float top = bike ? trk.off ? 30 : 56 : snow ? boost ? 84 : 64 : 34; bool wait = bike && trk.race == 1 && g.mode;
    bool go = bike ? (pk.held & KEY_A) && !wait : iy > 0, stop = bike ? (pk.held & KEY_B) : (pk.held & KEY_B) || iy < 0; if (r->wheel) stop = false;
    f -= (snow ? 30 : G) * st * dt;
    if (r->kind == 2) { r->push -= dt; if (go && !r->wheel && f < top && r->push <= 0 && !r->crouch) r->push = .62f; if (r->push > .3f && f < top) f += 36 * (1.1f - f / top) * dt; }        // one foot down, a shove, and roll
    else if (go && f < top) f += (bike ? 38 : 10) * (1.1f - f / top) * dt; if (boost && f < top) f += 34 * dt;
    float drag = bike ? trk.off ? .5f : .15f : snow ? iy > 0 ? .08f : .15f : .085f; f -= f * drag * dt; if (!go && !snow && fabsf(sl) < .08f) f -= clampf(f, -1, 1) * mn(fabsf(f), 1.8f * dt);
    if (stop) { if (f > .5f) f = mx(0, f - (bike ? 50 : 34) * dt); else if (bike) f = mx(-8, f - 14 * dt); else f = 0; }
    // R: the springs on the bike, then a wheelie; a manual on the board; a press on the snow
    if (bike) { if (R) r->pre = mn(1, r->pre + dt * 2.6f); else r->pre = mx(0, r->pre - dt * 3.2f); }
    bool w = bike ? R && r->pre >= 1 && fabsf(sl) < .16f && (pk.held & KEY_A) : R; if (w && !r->wheel && fabsf(f) > (snow ? 4 : 6)) { r->wheel = true; r->nollie = !bike && iy > 0; r->bal = (H16((int)(g.t * 60), 3, 5) & 1 ? .12f : -.12f); r->wt = 0; r->spun = 0; } if ((!(bike ? R : w) || (skate && fabsf(f) < 2.5f)) && r->wheel) wheel_end();
    float rate = bike ? 2.5f * (1 - .42f * clampf(f / 56, 0, 1)) : snow ? 2.0f * (1 - .3f * clampf(f / 64, 0, 1)) : 3.0f * (1 - .45f * clampf(f / 34, 0, 1)); if (r->wheel) rate *= .5f;
    r->steer += (ix - r->steer) * mn(1, dt * (bike ? 6 : 7));
    if (bike) { float hold = clampf(-side * r->steer * 2.2f, 0, 1); rate *= 1 + hold * .55f; f -= fabsf(r->steer) * mx(0, f - 16) * .42f * (1 - hold) * dt; float want = r->steer * clampf(f / 40, 0, 1) * (pk.held & KEY_B ? .75f : .34f) * (1 - hold * .6f); r->drift += (want - r->drift) * mn(1, dt * 5); }          // a bank holds him; flat out on the flat, the back steps out
    if (!r->wheel || !snow) r->yaw = wrapf(r->yaw + r->steer * rate * (skate && ix && fabsf(f) < 2 ? .65f : clampf(f / (bike ? 7 : 3), -1, 1)) * dt);          // stopped, a skateboard still turns on its back wheels
    if (snow) { if (r->wheel) r->spun += ix * 3.4f * dt; else if (pk.held & KEY_A) { r->pre = clampf(r->pre + ix * 2.4f * dt, -1, 1); r->spun += (r->pre * -.55f - r->spun) * mn(1, dt * 8); } else { r->spun *= 1 - mn(1, dt * 6); r->pre = 0; } f -= fabsf(r->steer) * f * .2f * dt; float g_ = slope_at(r->x, r->z, c, -s, 1.5f); if (!r->wheel && !ix) r->yaw = wrapf(r->yaw - clampf(g_ * 1.6f, -.8f, .8f) * dt); }          // left alone, a snowboard finds the fall line
    if (r->wheel) { r->wt += dt; float want = snow ? 0 : r->nollie ? -iy : iy, k = 1.3f + r->wt * .22f; r->bal += (r->bal * k + (snow ? ix * -.5f * (r->bal > 0 ? 1 : -1) : -want * 2.6f) + sinf(g.t * 2.3f) * .25f) * dt; if (snow && !ix) r->bal *= 1 - dt * 2.4f; r->link = 1.1f; if (r->bal > 1) { crash(); return; } if (r->bal < -1) { if (snow) { crash(); return; } wheel_end(); r->wt = -1; r->pre = 0; } }
    s = sinf(r->yaw); c = cosf(r->yaw); float X = r->x + s * f * ct * dt, Z = r->z + c * f * ct * dt; if (keep_in(&X, &Z) && skate) f *= 1 - mn(1, dt * 3); else if (X != r->x + s * f * ct * dt || Z != r->z + c * f * ct * dt) { f *= .5f; r->yaw = wrapf(atan2f(X - r->x, Z - r->z)); if (hypotf(X - r->x, Z - r->z) < .02f) { r->yaw = wrapf(r->yaw + dt * 5); } }
    float back = (place_h(r->x, r->z) - place_h(r->x - s * e, r->z - c * e)) / e; if (f < 0) back = sl; if (skate && face(r->x, r->z, r->yaw + PI_F, e)) back = 0; float vy = f * back / sqrtf(1 + back * back), nh = place_h(X, Z), yb = r->y + vy * dt - G * dt * dt;
    if (nh - r->y > 1 + fabsf(f) * dt * 3.2f) { if (f > 20) { crash(); return; } if (bike) { float a = wrapf(way_out(r->x, r->z, r->yaw) - r->yaw); r->yaw = wrapf(r->yaw + clampf(a, -5 * dt, 5 * dt)); } f *= skate ? .9f : -.25f; if (skate && f < 0) f = 0; r->f = f; return; }      // a step he cannot ride up
    if (r->kind == 2 && f > 3 && on_stairs(X, Z)) { crash_("The stairs!"); return; }
    r->vx = s * f * ct; r->vz = c * f * ct; r->x = X; r->z = Z; r->f = f;
    if (!bike) { bool pop = pk.held & KEY_A; if (pop) r->crouch = mn(1, r->crouch + dt * 2.6f); else if (r->crouch > 0) {
            // let go of the crouch and he pops. Best on the lip itself, where the ground is already throwing him
            float v = mx(vy, 0) + 8 + r->crouch * 5.5f, spin = snow ? r->pre * 9.5f : 0; r->nollie = r->kind == 2 && iy > 0; r->crouch = 0; r->y = mx(nh, r->y); float bu = r->spun; bool wh = r->wheel; r->vert = r->kind == 2 && back > 1.4f; if (r->vert) { r->vx = -s * .9f; r->vz = -c * .9f; } leave_ground(v); if (snow) { if (wh && bu != 0) { r->turned = bu; r->yaw = wrapf(r->yaw + bu); } r->spin = spin; r->spun = 0; r->pre = 0; } return; } }
    if (nh < yb - .05f && vy > 3.2f) { if (bike) vy = mn(vy, 21); r->y = yb; r->vert = r->kind == 2 && back > 1.4f; if (r->vert) { r->vx = -s * .9f; r->vz = -c * .9f; } leave_ground(vy); r->crouch = 0; return; } if (nh < yb - .8f) { r->y = yb; r->vert = false; leave_ground(mx(vy, 0)); return; } r->y = nh;
    float p = atanf(sl) + (r->wheel ? (bike ? .75f : r->nollie ? -.3f : .3f) + r->bal * .22f * (r->nollie ? -1 : 1) : 0); r->pitch += wrapf(p - r->pitch) * mn(1, dt * (r->wheel ? 7 : 16)); float lean = r->steer * clampf(f / 22, 0, 1) * (bike ? -.62f : snow ? -.5f : -.34f); r->roll += (atanf(side) + lean - r->roll) * mn(1, dt * 12);
    r->link -= dt; if (!r->wheel && r->link <= 0) bank();
}
static void land(void) {
    Rider *r = &rd; float v = hypotf(r->vx, r->vz), head = v > 1 ? atan2f(r->vx, r->vz) : r->yaw, s = sinf(head), c = cosf(head), sl = r->kind == 2 && (face(r->x, r->z, head, .8f) || face(r->x, r->z, head + PI_F, .8f)) ? 0 : slope_at(r->x, r->z, s, c, .8f), ct = 1 / sqrtf(1 + sl * sl), f = (v + r->vy * sl) * ct, hit = (v * sl - r->vy) * ct; bool bike = r->kind == 1; r->y = place_h(r->x, r->z);
    if (r->kind == 2 && on_stairs(r->x, r->z)) { crash_("The stairs!"); return; }
    if (r->trick >= 0) { const Trick *t = &tricks[r->kind][r->trick]; if (t->held ? r->tt > .12f && (pk.held & KEY_B) : r->tt < (r->twice ? .62f : .32f)) { if (r->air > .5f) { crash(); return; } r->trick = -1; } else if (!t->held) { score(r->twice ? twice[r->trick] : t->name, t->pts * (r->twice ? 3 : 1)); r->trick = -1; } else if (r->tt > .22f) { score(t->name, t->pts + (int)(r->tt * 120)); r->trick = -1; } }
    float d = wrapf(r->yaw - head);
    if (bike) { float gap = wrapf(r->pitch - atanf(sl * cosf(d))); if (gap < -.95f || gap > 1.35f || (fabsf(d) > 1.1f && v > 8) || hit > 31) { crash(); return; } if (fabsf(gap) < .3f && r->air > .7f && hit < 15) { f += 6; score(r->sturdy ? "Scrub" : "Flush landing", r->sturdy ? 90 : 40); } else { f *= 1 - .4f * fabsf(gap); if (hit > 17) { f *= 1 - (hit - 17) * .035f; say("Heavy", .8f); } } r->yaw = head; r->pre = 0; }          // land on the down side and the springs hardly notice; land flat and they do
    else { if (v > 5 && r->air > .4f) { float q = fabsf(d); if (q > PI_F / 2) q = PI_F - q; if (q > .95f) { crash(); return; } f *= 1 - .25f * q; } if (fabsf(r->flipped) > .5f && fabsf(wrapf(r->flipped)) > .9f) { crash(); return; } if (fabsf(d) > PI_F / 2) r->fakie = !r->fakie; r->yaw = head; if (v < 1.5f || f < 0) { float y = r->yaw; if (sl) sl = slope_at(r->x, r->z, sinf(y), cosf(y), .8f); f = r->vy * sl / sqrtf(1 + sl * sl); if (f < 0) { f = -f; r->yaw = wrapf(y + PI_F); } } }
    int half = (int)(fabsf(r->turned) / PI_F + .3f); if (half && !bike) { static const char *const n[] = {"", "180", "360", "540", "720", "900", "1080", "1260", "1440"}; score(n[half > 8 ? 8 : half], 60 * half * half); } int fl_ = (int)(fabsf(r->flipped) / (2 * PI_F) + .25f); if (fl_) score(r->flipped > 0 ? fl_ > 1 ? "Double backflip" : "Backflip" : fl_ > 1 ? "Double frontflip" : "Frontflip", 250 * fl_ * fl_);
    float D = hypotf(r->x - r->jx, r->z - r->jz); if (r->air > .7f && D > 8) { r->jump = D; if (D > best[r->kind].jump) { best[r->kind].jump = D; if (D > 20) say("Longest jump!", 2); } score("Air", (int)(D * (bike ? 1.5f : 2.5f))); } if (r->air > .3f) sfx(SFX_DOOR);
    if (r->kind == 3) r->boost = mn(1, r->boost + r->mult * .07f + r->air * .05f);
    r->pitch = bike ? r->pitch : 0; r->state = R_GROUND; r->f = mn(f, r->kind == 3 ? 84 : 66); r->flipped = r->turned = r->flipa = r->shove = 0; r->vy = 0; r->side = r->nollie = r->vert = r->twice = false; r->link = .75f; r->sq = mn(1, r->air); r->trick = -1;
}
static bool grind(void) {                                           // R in the air, close over a rail. How he comes at it, and where he leans, name it
    const float (*R)[6]; int n = rail_list(&R); Rider *r = &rd; if (r->vy > 6 || r->again > 0) return false;
    for (int i = 0; i < n; i++) { const float *q = R[i]; float dx = q[3] - q[0], dz = q[5] - q[2], L = sqrtf(dx * dx + dz * dz), t = ((r->x - q[0]) * dx + (r->z - q[2]) * dz) / (L * L); if (t < 0 || t > 1) continue; float x = q[0] + dx * t, z = q[2] + dz * t, y = q[1] + (q[4] - q[1]) * t; if (fabsf(r->y - y) > 1.5f || sq(r->x - x) + sq(r->z - z) > 2.6f) continue;
        int ix = !!(pk.held & KEY_RIGHT) - !!(pk.held & KEY_LEFT), iy = !!(pk.held & KEY_UP) - !!(pk.held & KEY_DOWN); float v = (r->vx * dx + r->vz * dz) / L; if (v == 0) v = .1f; if (r->trick >= 0 && !tricks[r->kind][r->trick].held) { if (r->tt < .3f) return false; score(tricks[r->kind][r->trick].name, tricks[r->kind][r->trick].pts); }
        r->rail = i; r->rt = t * L; r->f = v < 0 ? mn(v, -11) : mx(v, 11); r->state = R_GRIND; r->bal = (r->mult & 1 ? .1f : -.1f); r->wt = 0; r->x = x; r->y = y; r->z = z; r->trick = -1; r->flipa = 0; r->side = fabsf(sinf(r->yaw - atan2f(dx, dz))) > .5f; r->gk = r->side ? iy > 0 ? 4 : iy < 0 ? 5 : 3 : iy > 0 ? 2 : iy < 0 ? 1 : ix ? 6 : 0; say(grinds[r->gk], 1); sfx(SFX_LINE); if (fabsf(r->turned) > 2.6f) score("Spin on", 60); return true; } return false; }
static void ride_grind(float dt, int ix) {
    Rider *r = &rd; const float (*R)[6]; int n = rail_list(&R); const float *q = R[r->rail]; float dx = q[3] - q[0], dz = q[5] - q[2], L = sqrtf(dx * dx + dz * dz); r->rt += r->f * dt; r->f -= (G * (q[4] - q[1]) / L + (r->side ? 2.2f : .8f) * (r->f > 0 ? 1 : -1)) * dt; r->wt += dt; r->link = 1.1f; r->bal += (r->bal * (1.5f + r->wt * .4f) + ix * 2.4f + sinf(g.t * 3.1f) * .3f) * dt; r->vx = dx / L * r->f; r->vz = dz / L * r->f; float t = r->rt / L; r->x = q[0] + dx * t; r->z = q[2] + dz * t; r->y = q[1] + (q[4] - q[1]) * t; r->yaw = atan2f(r->vx, r->vz) + (r->side ? PI_F / 2 : r->gk == 6 ? .4f : 0); r->pitch = r->gk == 1 || r->gk == 5 ? .24f : r->gk == 2 || r->gk == 4 || r->gk == 6 ? -.24f : 0; r->roll = r->bal * -.4f;
    bool hop = !(pk.held & KEY_A) && r->crouch > 0; r->crouch = pk.held & KEY_A ? mn(1, r->crouch + dt * 3) : 0; if (fabsf(r->bal) > 1) { crash(); return; }
    if ((t < 0 || t > 1) && !hop && g.place == 2) for (int i = 0; i < n; i++) if (i != r->rail) for (int k = 0; k < 2; k++) { const float *o = R[i] + k * 3, *w = R[i] + 3 - k * 3; float d = sq(o[0] - r->x) + sq(o[1] - r->y) + sq(o[2] - r->z); if (d > 3) continue; float ux = w[0] - o[0], uz = w[2] - o[2], M = hypotf(ux, uz); if ((ux * r->vx + uz * r->vz) / M < fabsf(r->f) * .5f) continue; r->rail = i; r->rt = k ? M - .02f : .02f; r->f = k ? -fabsf(r->f) : fabsf(r->f); return; }          // round the bowl: one length of coping leads to the next
    if (t < 0 || t > 1 || hop) { score(r->kind == 3 ? r->side ? "Rail slide" : "Rail" : grinds[r->gk], 40 + r->gk * 8 + (int)(r->wt * 90)); if (r->kind == 3) r->boost = mn(1, r->boost + r->wt * .2f); r->again = .35f; r->vert = false; r->side = false; leave_ground(hop ? 11 : 3); r->wt = 0; } }
static void ride_air(float dt, int ix, int iy) {
    Rider *r = &rd; bool bike = r->kind == 1, skate = r->kind == 2, B = pk.held & KEY_B; r->air += dt; r->again -= dt; r->vy -= G * dt;
    if (r->side && !ix) r->yaw = wrapf(r->yaw + wrapf(atan2f(r->vx, r->vz) - r->yaw) * mn(1, dt * 10));
    bool fresh = r->early > .2f; r->early -= dt; if (skate && r->trick >= 0 && r->trick < 9 && fresh && !r->twice && r->tt > .12f && r->tt < .36f) { r->twice = true; r->early = 0; }          // B again as it turns: round once more
    if (r->trick < 0 && r->early > 0 && r->air > .05f) { r->early = 0; int d = iy > 0 ? 1 : iy < 0 ? 2 : ix < 0 ? 3 : ix > 0 ? 4 : 0; if (skate) { if (r->vert) d = d ? 8 + d : 12; else if (iy && ix) d = iy > 0 ? ix > 0 ? 6 : 5 : ix > 0 ? 8 : 7; } r->trick = d; r->tt = 0; r->twice = false; }
    if (r->trick >= 0) { const Trick *t = &tricks[r->kind][r->trick]; r->tt += dt; if (t->held) { if (!B) { if (r->tt > .22f) score(t->name, t->pts + (int)(r->tt * 120)); r->trick = -1; } } else { float L = r->twice ? .7f : .4f, u = mn(1, r->tt / L) * (r->twice ? 2 : 1); r->flipa = u * 2 * PI_F * turns[r->trick][0]; r->shove = u * PI_F * turns[r->trick][1]; if (r->tt >= L) { score(r->twice ? twice[r->trick] : t->name, t->pts * (r->twice ? 3 : 1)); r->trick = -1; r->flipa = r->shove = 0; r->twice = false; } } }
    else if (bike) { r->pitch += -iy * 2.7f * dt; r->flipped += -iy * 2.7f * dt; if (!iy) { float want = atan2f(r->vy, mx(6, hypotf(r->vx, r->vz))) * .8f; r->pitch += wrapf(want - r->pitch) * mn(1, dt * 1.3f); } r->pitch = wrapf(r->pitch); }
    else if (r->kind == 3 && iy) { r->pitch = wrapf(r->pitch - iy * 5.4f * dt); r->flipped -= iy * 5.4f * dt; } else r->pitch += wrapf(-r->pitch) * mn(1, dt * 2);
    if (r->kind == 3 && r->trick >= 0) { r->roll += (sinf(r->tt * 3) * .5f - r->roll) * mn(1, dt * 4); }          // the longer the grab the more he pokes it
    float w = bike ? 1.1f : r->kind == 3 ? 6.8f : 6.2f, k = r->kind == 3 && !ix ? 1.2f : 7; if (!(skate && r->trick >= 0 && r->tt < .15f)) r->spin += (ix * mx(w, fabsf(r->spin)) - r->spin) * mn(1, dt * k); r->yaw = wrapf(r->yaw + r->spin * dt); r->turned += r->spin * dt; if (bike) { float s = r->spin * .35f * dt, x = r->vx; r->vx = x + r->vz * s; r->vz -= x * s; }
    if (bike) { float whip = r->trick == 0 ? ix < 0 ? 1.25f : -1.25f : r->trick == 3 ? 1.25f : 0; r->shove += (whip - r->shove) * mn(1, dt * 6); r->drift *= 1 - mn(1, dt * 4); float lay = r->sturdy && r->air < .5f ? r->steer * -1.05f : r->shove * .75f - ix * .2f; r->roll += (lay - r->roll) * mn(1, dt * 7); } else if (r->kind != 3 || r->trick < 0) r->roll += -r->roll * mn(1, dt * 5);
    float X = r->x + r->vx * dt, Z = r->z + r->vz * dt; if (keep_in(&X, &Z)) { r->vx *= -.2f; r->vz *= -.2f; } if (skate) { float q = place_h(X, Z); if (q > r->y + 1.6f && place_h(r->x, r->z) < q - 1.6f) { X = r->x; Z = r->z; r->vx *= -.2f; r->vz *= -.2f; } }          // the side of a block is not the top of it
    r->x = X; r->z = Z; r->y += r->vy * dt; if ((pk.held & KEY_R) && !bike && grind()) return; float h = place_h(r->x, r->z); if (h > r->y + 2.2f && r->vy > -2) { r->x -= r->vx * dt * 2; r->z -= r->vz * dt * 2; r->vx *= -.2f; r->vz *= -.2f; return; } if (r->y <= h) land();
}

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
    else if (near_ride()) { rd.on = true; rd.state = R_GROUND; rd.f = 0; rd.pitch = rd.roll = 0; sfx(SFX_DOOR); if (g.place == 1 && g.mode && !trk.race && rd.z < -68) say("Stop at the line to race", 5); } else { p->say = "The jet can't fit in here"; p->sayt = 2; } }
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
    if (++turn & 3 || !g.p.on || g.place || g.p.state == P_DRIVE || g.p.state == P_BOAT) return; Pilot *p = &g.p; for (int k = 1; k < 4; k++) { if (!doors[k].name || (k == 3 && !cold_ready())) continue; float z = door_z(k, p->z), dz = p->z - z, dx = p->x - doors[k].dx; bool roof = doors[k].w && p->y > 8 && p->y < 60 && p->state != P_SWING && fabsf(p->x - doors[k].x) < doors[k].w - 3 && fabsf(dz) < doors[k].d - 2 && p->y < 27;
        if (!roof) { if (pk.shut == k && sq(dx) + sq(dz) > 90) pk.shut = 0; continue; } if (pk.shut == k) continue; drop_in(k, z); return; } }
void place_enter(void) {
    Pilot *p = &g.p; int k = g.place; uint8_t *mem = city_lend(), *tmp = mem, *rm = mem + PLACE_ROOM; const uint8_t *src = k == 1 ? bike_bin : k == 2 ? skate_bin : snow_bin; int n = k == 1 ? BIKE_BIG : k == 2 ? SKATE_BIG : SNOW_BIG; mesh_load(&pk.rider, src, n, tmp, rm); pk.scene = (Mesh){0}; if (k == 1) moto_load(mem); else if (k == 2) under_load(mem, &pk.scene); pk.own = k == 1 ? BIKE_OWN : k == 2 ? SKATE_OWN : SNOW_OWN; pk.now = (int16_t *)(rm + n + 16); for (int i = 0; i < pk.rider.nv * 3; i++) pk.now[i] = pk.rider.v[i]; if (k == 3) cold_load(mem);
    rd.on = false; rider_reset(); p->x = 0; p->z = gate_z(k) + 2; p->y = place_h(p->x, p->z); p->yaw = p->cam = 0; p->state = P_GROUND; if (pk.roof) { p->x = 0; p->z = k == 1 ? -80 : -28; p->y = 30; p->state = P_AIR; if (k == 3) { rd.on = true; rd.x = 2; rd.z = 20; rd.y = 34; rd.f = 20; rd.vz = 24; rd.state = R_AIR; rd.vy = -2; rd.jx = rd.x; rd.jz = rd.z; p->x = 2; p->y = 34; p->z = 20; } } p->vx = p->vz = p->vy = 0; p->swings = p->ride = 0; p->flip = 0; p->hook = 0; p->say = 0; p->sayt = 0; p->cd = 11; p->up = 4.6f; rope.state = 0; pk.cx = p->x; pk.cy = p->y + 5; pk.cz = pk.roof ? p->z - 11 : gate_z(k) + 1; pk.shut = k; to_world(); pk.ready = true; }
void place_leave(void) { Pilot *p = &g.p; int k = g.place; if (k == 3) postcards();  g.place = 0; city_back(); solids_reset(); p->x = doors[k].dx + (k == 2 ? 0 : -1); p->z = pk.oz; if (k == 2) p->z -= 1; p->y = land_y(p->x, p->z, 2); p->yaw = k == 2 ? PI_F : -PI_F / 2; p->cam = k == 2 ? 0 : PI_F / 2; p->state = P_GROUND; p->vx = p->vz = p->vy = 0; p->swings = 0; pk.shut = k; rd.on = false; save_now(); if (!p->on) p->on = true; }
// how high to stand at X, Z to see him past the ground between
static float over_ridge(float X, float Z, float x, float y, float z) { float up = place_h(X, Z) + 1.9f; const float st = g.place == 2 ? .15f : .22f; for (float a = st; a < .91f; a += st) { float h = place_h(X + (x - X) * a, Z + (z - Z) * a) + .5f; up = mx(up, (h - (y + 2.2f) * a) / (1 - a)); } return up; }
// where to stand behind him at this angle: as far back as it can while still seeing him. False if it cannot
static bool seen_from(float yaw, float d, float x, float y, float z, float *X, float *Z, float *Y) {
    float s = sinf(yaw), c = cosf(yaw), high = y + (g.place == 2 ? 6 : 8); for (;; d -= 1.1f) { float tx = x - s * d, tz = z - c * d; if (fabsf(tx) < 60) tz = mx(tz, gate_z(g.place) + 1); bool leg = false; if (g.place == 2) for (int i = 0; i < 7 && !leg; i++) { float a = i / 8.0f; leg = under_post(tx + (x - tx) * a, 0, tz + (z - tz) * a, .5f); }
        *X = tx; *Z = tz; *Y = over_ridge(tx, tz, x, y, z); if (!leg && *Y < high) return true; if (d < 5.4f) return false; } }
void place_step(float dt, uint32_t held, uint32_t down) {
#ifdef PROBE                                                       // a tireless rider, to try the course and the slopes
    extern int robot; extern void human(uint32_t *, uint32_t *, float); if (robot > 2) human(&held, &down, dt); else
    if (robot && rd.on && rd.state != R_CRASH) { static int fr; fr++; if (g.place == 1) { float x, z, y, o, i = moto_at(rd.x, rd.z, &o); moto_spot(i + trk.n + 5 + fabsf(rd.f) * .12f, 0, &x, &z, &y); float d = wrapf(atan2f(x - rd.x, z - rd.z) - rd.yaw); held = (rd.f > 26 && fabsf(d) > .45f ? KEY_B : KEY_A) | (d > .07f ? KEY_RIGHT : d < -.07f ? KEY_LEFT : 0); if (rd.state == R_AIR) { float w = atan2f(moto_h(rd.x + rd.vx * .4f, rd.z + rd.vz * .4f) - moto_h(rd.x, rd.z), hypotf(rd.vx, rd.vz) * .4f); held = robot > 1 && rd.vy > 0 ? KEY_B : rd.pitch > w + .12f ? KEY_UP : rd.pitch < w - .12f ? KEY_DOWN : 0; } down = fr & 31 ? 0 : held & KEY_B; }
        else { float a = 0; held = KEY_UP | (robot > 1 ? KEY_X : 0) | (fr % 90 < 40 ? KEY_A : 0); if (rd.state == R_AIR) held = fr % 180 < 90 ? KEY_RIGHT | KEY_B : KEY_DOWN; if (rd.state == R_AIR && rd.vy < 0) held = 0; down = fr % 45 ? 0 : held & KEY_B; (void)a; } }
#endif
    Pilot *p = &g.p; pk.held = held; pk.down = down;
    to_local(); int ix = !!(held & KEY_RIGHT) - !!(held & KEY_LEFT), iy = !!(held & KEY_UP) - !!(held & KEY_DOWN); rd.sayt = mx(0, rd.sayt - dt); float x, z, y;
    if (down & KEY_X && !(rd.on && rd.kind == 3 && (fabsf(rd.f) > 4 || rd.state != R_GROUND))) { bool on = rd.on; rider_reset(); rd.on = on; if (!on) { p->x = rd.x - 3; p->z = rd.z; p->y = place_h(p->x, p->z); p->state = P_GROUND; p->vx = p->vz = 0; } }
    if (down & KEY_B) rd.early = .22f; if (g.place == 3) cold_step(dt); if (g.place == 1) moto_step(dt);
    if (rd.on) { if (rd.state == R_CRASH) { rd.t += dt; p->vy -= 30 * dt; p->x += p->vx * dt; p->z += p->vz * dt; keep_in(&p->x, &p->z); p->y += p->vy * dt; float h = place_h(p->x, p->z); if (p->y < h) { p->y = h; p->vy = 0; p->vx *= 1 - mn(1, dt * 5); p->vz *= 1 - mn(1, dt * 5); } p->flip = mx(0, p->flip - dt); p->pose = p->flip > 0 ? POSE_RIG : POSE_LAND; p->rig = 8 + ((int)(rd.t * 8) & 3); rd.f *= 1 - mn(1, dt * 3); rd.x += rd.vx * .4f * dt; rd.z += rd.vz * .4f * dt; rd.vx *= 1 - mn(1, dt * 3); rd.vz *= 1 - mn(1, dt * 3); keep_in(&rd.x, &rd.z); rd.y = place_h(rd.x, rd.z); rd.roll += (1.3f - rd.roll) * mn(1, dt * 8); rd.pitch *= 1 - mn(1, dt * 8);
            if (rd.t > 1.35f) { float yaw = rd.yaw; rd.x = p->x; rd.z = p->z; if (g.place == 3) { yaw = 0; cold_clear(&rd.x, rd.z); } if (g.place == 2 && on_stairs(rd.x, rd.z)) { rd.x = -43; yaw = PI_F / 2; } rd.y = place_h(rd.x, rd.z); rd.state = R_GROUND; rd.f = 0; rd.roll = rd.pitch = 0; rd.yaw = yaw; rd.vx = rd.vz = rd.vy = 0; rd.flipped = rd.flipa = rd.shove = rd.spin = 0; p->flip = 0; p->swings = 0; } }                    // it rights itself beside him, and he is back on
        else { int n = dt > .025f ? 2 : 1; for (int i = 0; i < n && rd.state != R_CRASH; i++) { float h = dt / n; if (rd.state == R_GROUND) ride_ground(h, ix, iy); else if (rd.state == R_GRIND) ride_grind(h, ix); else ride_air(h, ix, iy); pk.down = 0; } if (g.place != 1) (void)0; }
        rd.sq = mx(0, rd.sq - dt * 3); if (rd.state != R_CRASH) { p->x = rd.x; p->y = rd.y; p->z = rd.z; p->vx = rd.vx; p->vy = rd.vy; p->vz = rd.vz; p->yaw = rd.yaw; } x = p->x; y = p->y; z = p->z; float v = hypotf(rd.vx, rd.vz); if (v > 2.5f && rd.state != R_CRASH) p->cam = wrapf(p->cam + wrapf(atan2f(rd.vx, rd.vz) - p->cam) * mn(1, dt * (rd.state == R_AIR ? 2 : 4)));
        // he moves from pose to pose, corner by corner
        int pose = rd.kind == 2 && rd.state == R_GROUND && rd.push > .3f ? 1 : rd.kind == 1 && rd.state == R_GROUND && rd.pre > .2f && !rd.wheel ? 1 : rd.state == R_AIR ? rd.trick >= 0 ? tricks[rd.kind][rd.trick].pose : rd.kind == 1 ? 1 : rd.vy > 0 ? 2 : 0 : rd.state == R_GRIND ? (rd.kind == 2 ? 5 : 0) : rd.crouch > 0 || rd.sq > .3f ? 1 : rd.wheel && rd.kind == 3 ? 5 : rd.kind == 1 && rd.f > 30 ? 1 : 0; const int16_t *to = pk.rider.v + pose * pk.rider.nv * 3; int k = (int)(mn(1, dt * 11) * 256); for (int i = 0; i < pk.rider.nv * 3; i++) pk.now[i] += (to[i] - pk.now[i]) * k >> 8; }
    else { walk(dt, ix, iy); x = p->x; y = p->y; z = p->z; }
    // the camera: behind the way he is going, over any ridge between, and never in the ground
    float up = rd.on ? 3.6f : 4.4f, far_ = rd.on ? 8.6f + clampf(hypotf(rd.vx, rd.vz) * .05f, 0, 3) : 9.5f, tx, tz, ty, k = mn(1, dt * 9); static float swing, to; static int turn;
    static const float round_[] = {.6f, -.6f, 1.2f, -1.2f, 1.9f, -1.9f}; if (seen_from(p->cam, far_, x, y, z, &tx, &tz, &ty)) to = 0; else if (!(++turn & 3) || to == 0) for (int i = 0; i < 6; i++) { float X, Z, Y; if (seen_from(p->cam + round_[i], far_, x, y, z, &X, &Z, &Y)) { to = round_[i]; break; } }          // something right behind him: look from the side
    swing += (to - swing) * mn(1, dt * 9); if (fabsf(swing) < .01f) swing = 0; else seen_from(p->cam + swing, far_, x, y, z, &tx, &tz, &ty);
    static float lost; if (over_ridge(pk.cx, pk.cz, x, y, z) > pk.cy + 1.2f) { k = mn(1, dt * 20); if ((lost += dt) > .04f) { lost = 0; swing = to; seen_from(p->cam + swing, far_, x, y, z, &tx, &tz, &ty); k = 1; pk.cy = mx(y + up, mn(ty, y + 9)); } } else lost = 0;          // he is out of sight now: be quick, and if that is not enough, cut
    ty = mx(y + up, mn(ty, y + 9)); pk.cx += (tx - pk.cx) * k; pk.cz += (tz - pk.cz) * k; pk.cy += (ty - pk.cy) * mn(1, dt * (ty > pk.cy ? 12 : 6));
    if (g.place == 2) under_clear(&pk.cx, &pk.cz, 1.7f);
    { float X = x - pk.cx, Z = z - pk.cz, D = mx(1, hypotf(X, Z)), h = -900; X *= 1.7f / D; Z *= 1.7f / D; h = place_h(pk.cx, pk.cz); for (int i = -1; i < 2; i++) h = mx(h, place_h(pk.cx + X + Z * i * .75f, pk.cz + Z - X * i * .75f)); pk.cy = mx(pk.cy, h + (g.place == 2 ? 1.9f : 2.4f)); }          // the ground just ahead of the lens, across the width of the picture
    float hx = x - pk.cx, hz = z - pk.cz, D = hypotf(hx, hz); pk.cam = (Cam){pk.cx + pk.ox, pk.cy, pk.cz + pk.oz, D > 1 ? atan2f(hx, hz) : p->cam, clampf(atan2f(y + 1.9f - pk.cy, mx(D, 2)), -1.1f, .5f), rd.on ? rd.steer * -.05f : 0};
    to_world();
}
const char *place_hint(void) { return shut.on ? "One moment" : door_out_near() ? "Y: Go out" : rd.on ? "Y: Get off" : near_ride() ? rd.kind == 1 ? "Y: Ride the Pauraque" : rd.kind == 2 ? "Y: Ride the Pipistrelle" : "Y: Ride the Noctule" : rd.kind == 1 ? "X: to the bike" : "X: to the board"; }
const char *place_tip(void) { static char t[40]; if (shut.on) return ""; if (rd.on) { if (rd.sayt > 0) { if (rd.mult > 1) { snprintf(t, sizeof t, "%s x%d", rd.say, rd.mult); return t; } return rd.say; } if (rd.state == R_GRIND || rd.wheel) return rd.kind == 3 ? "Left, right: turn slowly" : rd.state == R_GRIND ? "Left, right: balance" : "Up, down: balance"; if (rd.state == R_AIR) return rd.kind == 1 ? "Up, down: tip  B: trick" : "Turn: spin  B: trick  R: rail"; return rd.kind == 1 ? "A: go  B: brake  R: load springs" : rd.kind == 2 ? "Up: push  A: pop  R: manual" : rd.boost > .1f ? "X: boost  A: jump  R: press" : "A: jump  B: brake  R: press"; } return g.p.sayt > 0 && g.p.say ? g.p.say : "A: jump  B: sprint"; }
void place_init(void) { pk.notes = true; }
