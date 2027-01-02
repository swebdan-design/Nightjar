// Test build only: plays like a person in a hurry, and watches every frame for things that look wrong. Not part of the game
#include "game.h"
#pragma GCC optimize("Os")
#ifdef PROBE
#include <math.h>
extern int robot; uint32_t luck = 12345; uint32_t qa_keys; static uint32_t rnd(void) { luck ^= luck << 13; luck ^= luck >> 17; luck ^= luck << 5; return luck; } static float rf(void) { return (rnd() & 0xFFFF) / 65536.0f; }
static int sg(float a) { return a > 0 ? 1 : a < 0 ? -1 : 0; }
void human(uint32_t *held, uint32_t *down, float dt) {
    static uint32_t was; static float t, wx, wz, off, mash; static int run, hold; uint32_t k = 0; if (!rd.on || rd.state == R_CRASH) { *held = *down = 0; was = 0; t = 0; return; }
    if ((t -= dt) < 0) { t = .6f + rf() * 2.4f; off = rf() * 2 - 1; hold = rnd() & 255; mash = .15f + rf() * .5f;
        if (g.place == 2) { const float (*R)[6]; int n = under_rails(&R); if (hold & 1 && n) { const float *q = R[rnd() % n]; wx = (q[0] + q[3]) / 2; wz = (q[2] + q[5]) / 2; } else { wx = -85 + rf() * 172; wz = -28 + rf() * 176; } t += 2; }
        if (g.place == 3) run = rnd() % 3; }
    float X, Z; if (g.place == 1) { float o, i = moto_at(rd.x, rd.z, &o), y; if (i < 0) i = trk.at; moto_spot(i + trk.n + 5 + fabsf(rd.f) * .12f, off * TRK_W * (hold & 32 ? 1.6f : .7f), &X, &Z, &y); }
    else if (g.place == 3) { float cx = 0; const float mids[3] = {-78, 0, 80}; float s = clampf((rd.z - 60) / 200, 0, 1) * (1 - clampf((rd.z - COLD_END + 250) / 200, 0, 1)); cx = mids[run] * s + off * 22; X = cx; Z = rd.z + 26; }
    else { X = wx; Z = wz; }
    float d = wrapf(atan2f(X - rd.x, Z - rd.z) - rd.yaw); if (fabsf(d) > .12f) k |= d > 0 ? KEY_RIGHT : KEY_LEFT;
    static float at; at += dt; if (at > 6.28f) at -= 6.28f;
    if (rd.state == R_GROUND) { if (g.place == 1) { k |= rd.f > 24 && fabsf(d) > .5f ? KEY_B : KEY_A; if (hold & 2 && fmodf(at, 1.4f) < .6f) k |= KEY_R; }
        else { k |= KEY_UP; if (fmodf(at, 1.6f) < mash) k |= KEY_A; if ((hold & 12) == 12) k |= KEY_R; if (g.place == 3 && hold & 16) k |= KEY_X; if ((hold & 0xE0) == 0xE0) k = (k & ~KEY_UP) | KEY_B; } }
    else if (rd.state == R_AIR) { k = 0; if (g.place == 1) { if (rd.vy > 0 && hold & 4) k = KEY_B | (hold & 8 ? KEY_UP : 0); else { float w = atan2f(moto_h(rd.x + rd.vx * .4f, rd.z + rd.vz * .4f) - moto_h(rd.x, rd.z), hypotf(rd.vx, rd.vz) * .4f); k = rd.pitch > w + .12f ? KEY_UP : rd.pitch < w - .12f ? KEY_DOWN : 0; } }
        else { if (hold & 1 && rd.vy < 4) k |= KEY_R; if (rd.vy > -2 && hold & 2) k |= KEY_B; if (rd.vy > 0 && hold & 4) k |= hold & 8 ? KEY_LEFT : KEY_RIGHT; if (g.place == 3 && hold & 16 && rd.vy > 2) k |= hold & 64 ? KEY_DOWN : KEY_UP; } }
    else if (rd.state == R_GRIND) { k = rd.bal > .15f ? KEY_LEFT : rd.bal < -.15f ? KEY_RIGHT : 0; if (rd.wt > 1.1f) k |= fmodf(at, .4f) < .25f ? KEY_A : 0; }
    if (rd.wheel && g.place != 3) { k &= ~(KEY_UP | KEY_DOWN); k |= rd.bal > .1f ? KEY_UP : rd.bal < -.1f ? KEY_DOWN : 0; }
    qa_keys = k; *held = k; *down = k & ~was; was = k; (void)sg; }
// what is wrong, one bit each:  1 camera under the ground   2 ground cuts the bottom of the picture   4 ground hides him   8 sunk in or floating   16 stuck   32 a pillar or tree hides him   64 he is out of the picture   128 camera inside a wall   256 fallen out of the world   512 a tree fills the lens
static float solid_h(float x, float z) { return place_h(x, z); }
void qa(const Cam *c, uint32_t held) {
    if (robot == 4) return; int m = 0; static float still, ox, oz; static int wascr; if (!g.live || shut.on) { dbg[48] = 0; return; }
    if (g.place && pk.ready) { float cx = c->x - pk.ox, cz = c->z - pk.oz, x = g.p.x - pk.ox, y = g.p.y, z = g.p.z - pk.oz, h = solid_h(cx, cz); if (rd.on && rd.state != R_CRASH) { x = rd.x; y = rd.y; z = rd.z; }
        if (c->y < h + .05f) m |= 1; float s = sinf(c->yaw), k = cosf(c->yaw), cp = cosf(c->pitch), sp = sinf(c->pitch), worst = -9;
        for (int e = -1; e < 2; e++) { float n = 1.5f, u = e * n * 128 / 165, v = -n * 96 / 165, f = n * cp - v * sp, yy = c->y + n * sp + v * cp, X = cx + s * f + k * u, Z = cz + k * f - s * u, q = solid_h(X, Z) - yy; if (q > worst) worst = q; } if (worst > 0) m |= 2;
        float hid = 0; for (int i = 1; i < 12; i++) { float a = i / 12.0f, q = solid_h(cx + (x - cx) * a, cz + (z - cz) * a) - (c->y + (y + 2.6f - c->y) * a); if (q > hid) hid = q; if (g.place == 2 && under_post(cx + (x - cx) * a, c->y + (y + 2 - c->y) * a, cz + (z - cz) * a, 0)) m |= 32; if (g.place == 3 && 0 && cold_tree(cx + (x - cx) * a, c->y + (y + 2 - c->y) * a, cz + (z - cz) * a)) m |= 32; } if (hid > .15f) m |= 4;
        if (g.place == 2 && under_post(cx, c->y, cz, .6f)) m |= 128;
        if (rd.on && rd.state == R_GROUND) { float q = y - solid_h(x, z); if (q < -.35f || q > .6f) m |= 8; }
        if (rd.on && rd.state == R_AIR && y < solid_h(x, z) - .8f) m |= 8;
        if (rd.on && rd.state != R_CRASH) { if (hypotf(x - ox, z - oz) > 1.2f) { ox = x; oz = z; still = 0; } else if ((still += rd.state == R_GROUND && (g.place == 1 ? qa_keys & KEY_A : qa_keys & KEY_UP) && !(qa_keys & KEY_B) ? 1 / 30.0f : 0) > 1.3f && robot) m |= 16; } else still = 0;
        float dx = x - cx, dz = z - cz, f = (dx * s + dz * k) * cp + (y + 1.6f - c->y) * sp, l = dx * k - dz * s, u = (y + 1.6f - c->y) * cp - (dx * s + dz * k) * sp; if (f < 1.5f || fabsf(l) / f > .74f || fabsf(u) / f > .56f) m |= 64;
        if (!(y > -900 && y < 200) || !(fabsf(x) < 400)) m |= 256;
        if (rd.state == R_CRASH && wascr != R_CRASH) dbg[53]++; wascr = rd.state; dbg[49] = (int)((c->y - h) * 100); dbg[50] = (int)(worst * 100); dbg[51] = (int)(hid * 100); dbg[52] = (int)(hypotf(x - cx, z - cz) * 10); dbg[55] = rd.trick; dbg[56] = (int)(c->pitch * 1000); dbg[57] = (int)(rd.sayt * 100); }
    else { extern bool qa_in(float, float, float, float); if (c->y < .2f) m |= 1; if (!hang.on && !sn.on && qa_in(c->x, c->y, c->z, .2f)) m |= 128; if (g.p.on && g.p.state != P_HANG && !hang.on && !g.p.aboard && qa_in(g.p.x, g.p.y + 1.5f, g.p.z, -.3f)) m |= 8; if (g.p.y < -5 && g.p.on) m |= 256;
        // the night, out of doors:  2 the runner in a wall or off his roof   4 the car he follows in a wall   16 held up with the keys down   32 he is out of the picture   64 the helicopter in a wall   512 a patrol car through another car
        extern bool qa_in(float, float, float, float); static float hx, hy, hz, hs; if (!hang.on && !sn.on) {
            if (nt.on && nt.cur == JOB_CHASE) { if (qa_in(nt.qx, nt.qy + 1.5f, nt.qz, -.3f)) m |= 2; if (nt.fly <= 0 && fabsf(land_y(nt.qx, nt.qz, nt.qy + 1) - nt.qy) > .6f) m |= 2; } if (nt.on && nt.cur == JOB_TAIL && qa_in(nt.tx, 2, nt.tz, .5f)) m |= 4; if (nt.on && nt.heli.on && qa_in(nt.heli.x, nt.heli.y, nt.heli.z, 2)) m |= 64;
            for (int i = 0; i < N_CAR; i++) if (cars[i].on && cars[i].cop) for (int j = 0; j < N_CAR; j++) if (j != i && cars[j].on && fabsf(car_x(&cars[i]) - car_x(&cars[j])) < 2.6f && fabsf(cars[i].z - cars[j].z) < 5) m |= 512;
            for (int i = 0; i < N_CAR; i++) if (cars[i].on && cars[i].cop && !g.ride.drop && g.ride.y < 2 && fabsf(car_x(&cars[i]) - g.ride.x) < 2.4f && fabsf(cars[i].z - g.ride.z) < 5) m |= 512;
            float x = g.p.on ? g.p.x : g.x, y = g.p.on ? g.p.y : g.y, z = g.p.on ? g.p.z : g.z; if (!(held & (KEY_UP | KEY_A)) || hypotf(x - hx, z - hz) + fabsf(y - hy) > 2) { hx = x; hy = y; hz = z; hs = 0; } else if ((hs += 1 / 30.0f) > 5) m |= 16;
            float s = sinf(c->yaw), k = cosf(c->yaw), cp = cosf(c->pitch), sp = sinf(c->pitch), dx = x - c->x, dz = z - c->z, h = y + (g.p.on ? 1.6f : 0) - c->y, f = (dx * s + dz * k) * cp + h * sp, l = dx * k - dz * s, u = h * cp - (dx * s + dz * k) * sp; if (g.mix == 0 || g.mix == 1) if (f < 1.2f || fabsf(l) / f > .74f || fabsf(u) / f > .56f) m |= 32; } }
    if (g.place) { dbg[29] = (int)(rd.f * 100); dbg[30] = (int)(rd.yaw * 100) * 10 + rd.state; } dbg[48] = m; dbg[58] = qa_keys; if (dbg[0] > 2) dbg[59] = dbg[7]; }
#endif
