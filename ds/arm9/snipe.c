// The long shot. A rifle case waits on a roof; six contracts, one after another. The street below is the real one, and the mark is known only by what he does.
// The scope is the same picture taken from close by: the camera slides down the line of sight, so nothing new has to be drawn.
#pragma GCC optimize("Os")
#include "game.h"
#include <stdio.h>
Snipe sn; static float mn(float a, float b) { return a < b ? a : b; } static float mx(float a, float b) { return a > b ? a : b; }
enum { H_TURNS, H_WAVES, H_RUNS, H_LINE, H_PACES, H_BUS };
static const struct { int8_t ave; int16_t st; int8_t side; uint8_t type, how; const char *name, *a, *b; } job[N_JOB] = {
    {0, 7, 1, 0, H_TURNS, "Magpie", "Every few steps he stops", "and looks behind him."}, {-2, 20, -1, 2, H_WAVES, "Cuckoo", "Stands still by the corner", "and throws up his hands."},
    {3, 27, 1, 1, H_RUNS, "Shrike", "Everyone else strolls.", "He runs."}, {1, 48, -1, 3, H_LINE, "Drongo", "Walks the white line, right", "down the middle of the road."},
    {-4, 30, 1, 0, H_PACES, "Rook", "Paces: a few steps up,", "a few steps back."}, {2, 12, -1, 2, H_BUS, "Kite", "Never takes a seat. Rides", "on the roof of a bus."}};
const char *snipe_name(void) { return job[sn.k].name; } const char *snipe_clue(int i) { return i ? job[sn.k].b : job[sn.k].a; }
static int next_job(void) { for (int i = 0; i < N_JOB; i++) if (!(best[0].combo >> i & 1)) return i; return (int)best[0].jump % N_JOB; }
// the roof for a contract: the first flat one along its avenue, in the copy of the city nearest to him
bool snipe_nest(Spot *s) {
    if (!g.mode || !(sn.on || night_wants_shot())) return false;      // no contracts when he only came to listen, and one a night when he did not
    static int at = -1, was_k = -1; static float ph; static Spot keep; float pz = g.p.on ? g.p.z : g.z; int k = sn.on ? sn.k : next_job(); sn.k = k; int c0 = job[k].st + LOOP * fl((pz / ST - job[k].st) / LOOP + .5f);
    if (c0 != at || k != was_k || ph != g.o.height + g.o.density * 9) { if (g.place || hang.on) return false; bool ok = false; for (int q = 0; q < 14 && !ok; q++) { int cx = job[k].ave - (job[k].side < 0), cz = c0 + q; Cell *c = cell(cx, cz); for (int i = 0; i < c->n; i++) { Bld *b = &c->b[i]; if ((b->type != 1 && b->type != 2) || b->h > U(95) || (b->x / 32 - job[k].ave * AVE) * job[k].side > 50) continue; keep = (Spot){b->x / 32.0f - job[k].side * (b->w / 32.0f - 2.2f), b->h / 32.0f, b->z / 32.0f, -job[k].side * PI_F / 2, true, false}; ok = true; break; } } if (!ok) return false; at = c0; was_k = k; ph = g.o.height + g.o.density * 9; }
    *s = keep; return true; }
bool snipe_near(void) { Spot s; Pilot *p = &g.p; return !sn.on && !g.place && !hang.on && p->on && p->state == P_GROUND && p->y > 15 && snipe_nest(&s) && fabsf(p->y - s.y) < 3 && hypotf(p->x - s.x, p->z - s.z) < 5; }
static void say(const char *s) { sn.say = s; }
void snipe_open(void) { Spot s; if (!snipe_nest(&s)) return; int k = sn.k; sn = (Snipe){.on = 1, .k = k, .rounds = night_has(UP_ROUND) ? 4 : 3, .left = 90, .breath = 1, .nx = s.x, .ny = s.y, .nz = s.z, .ax = job[k].ave * AVE - job[k].side * 10, .az = s.z + 8, .zoom = 0, .D = 38, .bus = -1, .dir = 1, .from = g.eye}; g.p.vx = g.p.vz = 0; g.p.yaw = g.p.cam = s.yaw; sfx(SFX_DOOR); }
bool snipe_button(void) { if (sn.on) { if (sn.on < 6) { sn.on = 6; sn.t = 0; sn.from = sn.cam; sfx(SFX_DOOR); } return true; } if (!snipe_near()) return false; snipe_open(); return true; }
static void end(int how, const char *t) { sn.on = how; sn.t = 0; say(t); if (how == 4) { best[0].combo |= 1 << sn.k; best[0].jump++; float took = 90 - sn.left; if (!best[0].lap || took < best[0].lap) best[0].lap = took; night_shot(true); save_now(); } }
// where the mark is this instant. The crowd is made round him
bool snipe_mark(Person *p) {
    if (!sn.on) return false; int how = job[sn.k].how; float t = g.t - sn.t0, x = job[sn.k].ave * AVE - job[sn.k].side * 15.4f, z = sn.mz, y = 0; int d = sn.dir, fr = (int)(g.t * 5) & 3; bool still = sn.stop > 0;
    if (sn.scared) fr = (int)(g.t * 11) & 3; else if (how == H_TURNS) { if (still) { fr = 1; if (sn.stop < 1.5f) d = -d; } } else if (how == H_WAVES) fr = ((int)(g.t * 1.3f)) & 1 ? 4 : 1; else if (how == H_RUNS) fr = (int)(g.t * 11) & 3; else if (how == H_BUS) fr = 1;
    if (how == H_LINE) x = job[sn.k].ave * AVE; if (how == H_BUS && sn.bus >= 0) { const Car *c = &cars[sn.bus]; x = car_x(c); y = sn.by; d = c->dir; }
    *p = (Person){.x = x, .z = z, .y = y, .type = job[sn.k].type, .id = 90000 + sn.k * 16, .yaw = d > 0 ? 0 : PI_F, .frame = sn.fall > 0 ? 1 : fr, .fall = sn.fall}; (void)t; return true; }
static void walk(float dt) {
    int how = job[sn.k].how; if (sn.fall > 0) { sn.fall = mn(1, sn.fall + dt * 2.6f); if (how == H_BUS && sn.bus >= 0) sn.mz = cars[sn.bus].z; return; } float v = how == H_RUNS ? 7.5f : how == H_WAVES ? 0 : how == H_PACES ? 2.6f : 2, far = how == H_PACES ? 4 : 46, mid = sn.nz + (how == H_PACES ? 17 : how == H_WAVES ? -21 : 0);
    if (!sn.begun) { sn.begun = true; sn.mz = mid + (how == H_PACES || how == H_WAVES ? 0 : -24); }
    if (how == H_BUS) {                                             // the first bus in sight; if there is none, one turns up
        Car *c = sn.bus >= 0 ? &cars[sn.bus] : 0; if (!c || !c->on || c->type != 3 || c->ave != job[sn.k].ave || fabsf(c->z - sn.nz) > 78) { int b = -1; for (int i = 0; i < N_CAR; i++) if (cars[i].on && cars[i].type == 3 && cars[i].ave == job[sn.k].ave && fabsf(cars[i].z - sn.nz) < 50) b = i; if (b < 0) { b = 0; for (int i = 1; i < N_CAR; i++) if (cars[i].on && cars[i].ave == job[sn.k].ave && fabsf(cars[i].z - sn.nz + 72) < 13 && cars[i].dir > 0) cars[i].on = false; cars[0] = (Car){.on = true, .ave = job[sn.k].ave, .dir = 1, .type = 3, .lane = 1, .z = sn.nz - 72, .v = 9}; } sn.bus = b; c = &cars[b]; } float top; sn.mz = c->z; if (car_at(car_x(c), c->z, 0, &top)) sn.by = top; return; }
    if (sn.scared) { sn.mz += sn.dir * 8.5f * dt; if (fabsf(sn.mz - sn.nz) > 70 && sn.on < 4) end(5, "He got away"); return; }
    if (sn.stop > 0) { sn.stop -= dt; return; } sn.mz += sn.dir * v * dt; if ((sn.mz - mid) * sn.dir > far) sn.dir = -sn.dir; if (how == H_TURNS && (sn.pace += dt) > 3.6f) { sn.pace = 0; sn.stop = 2.2f; } }
static void look(void) {                                            // the eye, on the line from the rifle to the point aimed at, but never back inside his own building
    static const float dist[3] = {38, 22, 10}; sn.D += (dist[sn.zoom] - sn.D) * .22f; float dx = sn.nx - sn.ax, dz = sn.nz - sn.az, h = hypotf(dx, dz), el = mn(atan2f(sn.ny + 2 - 2, h), .56f), H = sn.D * cosf(el), room = (fabsf(dx) - 3.5f) / mx(.05f, fabsf(dx) / h); if (room < 2) room = 2; if (H > room) H = room; float up = sqrtf(mx(1, sn.D * sn.D - H * H)); dx /= h; dz /= h;
    float a = .021f * (sn.hold ? .12f : sn.breath <= 0 ? 1.7f : 1), sx = (sinf(g.t * 1.1f) + .5f * sinf(g.t * 2.3f + 1)) * a, sy = (sinf(g.t * 1.7f + 2) + .4f * sinf(g.t * .7f)) * a * .8f; sn.wx += (sx - sn.wx) * .3f; sn.wy += (sy - sn.wy) * .3f;
    sn.cam = (Cam){sn.ax + dx * H, 2 + up, sn.az + dz * H, atan2f(-dx, -dz) + sn.wx, -atan2f(up, H) + sn.wy + sn.kick, 0}; }
static void land(void) {                                            // the round arrives
    const Cam *c = &sn.shot; float s = sinf(c->yaw), k = cosf(c->yaw), tp = tanf(c->pitch), F = 1e9f; int who = -1; for (int i = 0; i < n_folk; i++) { const Person *p = &folk[i]; float dx = p->x - c->x, dz = p->z - c->z, f = dx * s + dz * k, l = dx * k - dz * s, y = c->y + f * tp - p->y; if (f < 1 || f > F || fabsf(l) > .8f || y < .2f || y > 3.9f) continue; F = f; who = i; }
    if (who >= 0) for (float q = 9; q > .8f; q -= .6f) { float f = F - q, top; if (f > 1 && car_at(c->x + s * f, c->z + k * f, 0, &top) && c->y + f * tp < top) { who = -1; sn.on = 2; say("Off the roof of a car"); break; } }
    sn.alarm = 5; sfx(SFX_CRASH); if (who >= 0 && folk[who].id >= 90000 && folk[who].id < 90200) { sn.fall = .01f; end(4, "Contract closed"); return; } if (who >= 0) { sn.hit = folk[who].id; sn.hitf = .01f; end(5, "A passer-by. Contract void"); return; }
    sn.on = 2; if (!sn.say) say("Missed"); sn.sayt = 1.6f; if (!sn.scared) { sn.scared = true; sn.stop = 0; } if (!sn.rounds) end(5, "Out of rounds"); }
void snipe_step(float dt, uint32_t held, uint32_t dn) {
    sn.t += dt; sn.alarm = mx(0, sn.alarm - dt); if (sn.hitf > 0) sn.hitf = mn(1, sn.hitf + dt * 2.6f); if ((sn.sayt -= dt) < 0 && sn.on < 4) sn.say = 0; if (sn.on > 1 && sn.on < 6) walk(dt); else if (!sn.begun) walk(0);
    if (sn.on == 1) { look(); if (sn.t > .8f) { sn.on = 2; sn.t = 0; } return; }
    if (sn.on == 6) { if (sn.t > .7f) { sn.on = 0; g.p.state = P_GROUND; } return; }
    if (sn.on > 3) { look(); if (sn.t > 3.2f) { sn.on = 6; sn.t = 0; sn.from = sn.cam; } return; }
    float ix = !!(held & KEY_RIGHT) - !!(held & KEY_LEFT), iy = !!(held & KEY_UP) - !!(held & KEY_DOWN), yaw = sn.cam.yaw, v = sn.D * .62f; sn.ix += (ix - sn.ix) * mn(1, dt * 9); sn.iy += (iy - sn.iy) * mn(1, dt * 9); float mxx = sn.ix * v * dt + sn.dx * sn.D * .0065f, my = (sn.iy * v * dt - sn.dy * sn.D * .0065f) * 1.25f; sn.dx = sn.dy = 0;
    sn.ax += cosf(yaw) * mxx + sinf(yaw) * my; sn.az += -sinf(yaw) * mxx + cosf(yaw) * my; float mid = job[sn.k].ave * AVE; sn.ax = clampf(sn.ax, mid - 19, mid + 19); if ((sn.ax - mid) * job[sn.k].side > 13) sn.ax = mid + job[sn.k].side * 13; sn.az = clampf(sn.az, sn.nz - 66, sn.nz + 66);
    if (dn & KEY_B) { sn.zoom = (sn.zoom + 1) % 3; sfx(SFX_LINE); } bool want = held & KEY_R; if (want && sn.breath > 0 && !sn.gasp) { sn.hold = true; sn.breath = mx(0, sn.breath - dt * .27f); if (sn.breath <= 0) sn.gasp = true; } else { sn.hold = false; sn.breath = mn(1, sn.breath + dt * .3f); if (sn.breath > .4f && !want) sn.gasp = false; }
    sn.kick *= 1 - mn(1, dt * 6); look(); if ((sn.left -= dt) <= 0) { sn.left = 0; end(5, "Too late. He is gone"); return; }
    if (sn.on == 3) { if (sn.t > .24f) land(); return; }
    if ((dn & KEY_A) && sn.rounds && sn.t > .5f) { sn.rounds--; sn.on = 3; sn.t = 0; sn.shot = sn.cam; sn.kick = .035f; sn.say = 0; sfx(SFX_LAUNCH); night_noise(.3f); } }
Cam snipe_cam(void) {
    if (sn.on != 1 && sn.on != 6) return sn.cam; float t = clampf(sn.t / (sn.on == 1 ? .8f : .7f), 0, 1); t = t * t * (3 - 2 * t); Cam a = sn.from, b = sn.cam; if (sn.on == 6) { float s = sinf(g.p.cam), c = cosf(g.p.cam); b = (Cam){g.p.x - s * 11, g.p.y + 4.6f, g.p.z - c * 11, g.p.cam, -.2f, 0}; }
    return (Cam){a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.yaw + wrapf(b.yaw - a.yaw) * t, a.pitch + (b.pitch - a.pitch) * t, a.roll * (1 - t)}; }
const char *snipe_tip(void) { return sn.on == 1 || sn.on == 6 ? "" : sn.say ? sn.say : sn.gasp ? "Breathe" : "A: fire  B: zoom  R: steady"; }
