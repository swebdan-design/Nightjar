// Flying, landing and the pilot on foot. Same rules and numbers as the browser concept.
#pragma GCC optimize("Os")
#include "game.h"
#include <string.h>
Game g;
#define GEAR 1.7f
#define TALL 2.7f
static float card_of(float yaw, bool ns) { return ns ? (cosf(yaw) >= 0 ? 0 : PI_F) : (sinf(yaw) >= 0 ? PI_F / 2 : -PI_F / 2); }
static float lowness(float y) { return clampf((55 - y) / 40, 0, 1); }
static float minf(float a, float b) { return a < b ? a : b; }
static float maxf(float a, float b) { return a > b ? a : b; }

// ---------------------------------------------------------------- the city as solid boxes, 1/32 units
#define solid city_solids()
static int solid_i;
void solids_reset(void) { if (!city_lent()) for (int i = 0; i < 4; i++) solid[i].ok = false; }
static Solid *boxes(float x, float z) {
    static struct { int cx, cz, n; bool ok; } none; if (city_lent()) return (Solid *)&none;          // indoors that memory belongs to the place
    int cx = fl(x / AVE), cz = fl(z / ST);
    for (int i = 0; i < 4; i++) if (solid[i].ok && solid[i].cx == cx && solid[i].cz == cz) return &solid[i];
    Solid *s = &solid[solid_i = (solid_i + 1) & 3]; s->ok = true; s->cx = cx; s->cz = cz; s->n = 0;
    for (int i = -1; i < 2; i++) for (int j = -1; j < 2; j++) { Cell *c = cell(cx + i, cz + j); for (int k = 0; k < c->n; k++) for (int p = 0; p < c->b[k].np && s->n < N_BOX - 16; p++) { Part w = part_of(&c->b[k], p), *q = &w; s->b[s->n++] = (Box){q->x, q->z, (q->a + q->c) / 2, (q->b + q->d) / 2, q->y0, q->y1, q->n == 4 && q->a == q->c && q->b == q->d}; } }
    int l = fl(((cz + .5f) - 2.5f) / LOOP + .5f); int bz = U((l * LOOP + 2.5f) * ST);
    for (int e = -1; e < 2; e += 2) s->b[s->n++] = (Box){U(e * 900), bz, U(220), U(5), U(22), U(25), false};
    { int e = x < 0 ? -900 : 900; if (fabsf(x - e) < 260) for (int k = -1; k < 2; k += 2) for (int m = -1; m < 2; m++) s->b[s->n++] = m == 0 ? (Box){U(e + k * 101), bz, U(3.8f), U(6), U(60), U(68), false} : (Box){U(e + k * 101), bz + m * U(4), U(3.2f), U(1.6f), 0, U(66), false}; }          // the towers of the bridge
    if (x > 640 && x < 860) { float d = dock_z(z); if (fabsf(z - d) < 90) { s->b[s->n++] = (Box){U(746), U(d), U(46), U(3), -64, U(DOCK_Y), false}; for (int e = -1; e < 2; e += 2) for (int i = 0; i < 3; i++) s->b[s->n++] = (Box){U((e > 0 ? 743 : 738) + i * (e > 0 ? 20.5f : 22)), U(d + e * 12), U(.8f), U(9.5f), -64, U(DOCK_Y), false}; } }          // the pier and its fingers
#ifdef PROBE
    if (s->n > dbg[38]) dbg[38] = s->n;
#endif
    return s;
}
static float ground(float x, float z, float feet); float ground_at(float x, float z, float feet) { return ground(x, z, feet); }
static float base_y(float x, float z) { return zone(fl(x / AVE), fl(z / ST)) == Z_RIVER ? -.6f : .45f; }
static float ground(float x, float z, float feet) {
    int best = U(base_y(x, z)), X = U(x), Z = U(z), F = U(feet + 1.2f); bool hit = false; Solid *s = boxes(x, z);
    for (int i = 0; i < s->n; i++) { Box *b = &s->b[i]; if (b->y1 > best && b->y1 <= F && abs(X - b->x) < b->a + 10 && abs(Z - b->z) < b->b + 10) { best = b->y1; hit = true; } }
    if (feet < 20 && feet > 2) { float v, h = ship_top(x, z, &v); if (h > best / 32.0f && h <= feet + 1.2f) return h; }
    if (feet > 150) { float L = luna_top(x, z); if (L > best / 32.0f && L <= feet + 1.2f) return L; } return hit ? best / 32.0f : base_y(x, z);
}
float land_y(float x, float z, float feet) { return ground(x, z, feet); }
float roof_near(float x, float z) { int h = 0; Solid *s = boxes(x, z); for (int i = 0; i < s->n; i++) { Box *b = &s->b[i]; if (b->hold && b->a > 200 && b->y1 > h && b->y1 < U(105) && abs(U(x) - b->x) < U(80) && abs(U(z) - b->z) < U(60)) h = b->y1; } return h / 32.0f; }
static bool blocked(float x, float y, float z, float r) { int X = U(x), Y = U(y), Z = U(z), R = U(r); Solid *s = boxes(x, z); for (int i = 0; i < s->n; i++) { Box *b = &s->b[i]; if (Y < b->y1 + R && Y > b->y0 - R && abs(X - b->x) < b->a + R && abs(Z - b->z) < b->b + R) return true; } return false; }
bool in_wall(float x, float y, float z, float r) { return blocked(x, y, z, r); }
static bool inside(float x, float y, float z, float r) { int X = U(x), Y = U(y), Z = U(z), R = U(r), cx = fl(x / AVE), cz = fl(z / ST); for (int j = -1; j < 2; j++) { Cell *c = cell(cx, cz + j); for (int k = 0; k < c->n; k++) { Bld *b = &c->b[k]; if (Y < b->h + R && abs(X - b->x) < b->w + R && abs(Z - b->z) < b->d + R) return true; } } return false; }

// a circle on the ground, pushed out of any building it is in
// the park's trees, four to a cell; the same list draws them
int tree_at(int i, int j, int k, float *X, float *Z) { static struct { int16_t i, j; int16_t x[4], z[4]; uint8_t h[4]; bool ok; } c[32]; int n = (i & 3) * 8 + (j & 7); if (!c[n].ok || c[n].i != i || c[n].j != j) { c[n].ok = true; c[n].i = i; c[n].j = j; for (int q = 0; q < 4; q++) { c[n].x[q] = (int)((.24f + hashf(i * 4 + q, j, 51) * .52f) * AVE * 32); c[n].z[q] = (int)(hashf(i * 4 + q, j, 52) * ST * 32); c[n].h[q] = (int)(144 + hashf(i * 4 + q, j, 53) * 111); } } *X = i * AVE + c[n].x[k] / 32.0f; *Z = j * ST + c[n].z[k] / 32.0f; return c[n].h[k]; }
bool wall_push(float *x, float *z, float y, float r) {
    if (y < 8) { int i = fl(*x / AVE), j = fl(*z / ST); if (zone(i, j) == Z_PARK) { bool hit = false; for (int e = -1; e < 2; e++) if (zone(i, j + e) == Z_PARK) for (int k = 0; k < 4; k++) { float X, Z; tree_at(i, j + e, k, &X, &Z); float dx = *x - X, dz = *z - Z, R = r + .55f; if (fabsf(dx) >= R || fabsf(dz) >= R || (g.jet.state != J_FLY && fabsf(X - g.jet.to.x) + fabsf(Z - g.jet.to.z) < 18)) continue; float D = sqrtf(dx * dx + dz * dz); if (D >= R) continue; if (D < .01f) { D = 1; dx = 1; } *x = X + dx / D * R; *z = Z + dz / D * R; hit = true; } if (hit) return true; } }
    Solid *s = boxes(*x, *z); int R = U(r), lo = U(y + .8f), hi = U(y + 2.4f); bool hit = false; for (int i = 0; i < s->n; i++) { Box *b = &s->b[i]; if (b->y1 <= lo || b->y0 >= hi) continue; int X = U(*x), Z = U(*z), px = b->a + R - abs(X - b->x), pz = b->b + R - abs(Z - b->z); if (px <= 0 || pz <= 0) continue; if (px < pz) *x += (X < b->x ? -px : px) / 32.0f; else *z += (Z < b->z ? -pz : pz) / 32.0f; hit = true; } return hit;
}
// the whole wing is solid, in the jet's own axes: x across, z towards the nose
bool jet_push(float *x, float *z, float y, float pad, float most) {
    Jet *j = &g.jet; if (j->state == J_FLY || fabsf(j->y - y) >= 14 || j->y <= y - 2) return false; if (pad > 1 && j->y > y + 6) return false;
    float s_ = sinf(j->yaw), c_ = cosf(j->yaw), dx = *x - j->x, dz = *z - j->z, lx = dx * c_ - dz * s_, lz = dx * s_ + dz * c_, side = 10.6f + pad - fabsf(lx), nose = 7.7f + pad - .65f * fabsf(lx) - lz, tail = lz + 6.3f + pad;
    if (side <= 0 || nose <= 0 || tail <= 0) return false; if (side < nose && side < tail) lx += (lx < 0 ? -1 : 1) * minf(side, most); else if (tail < nose) lz -= minf(tail, most); else lz += minf(nose, most); *x = j->x + lx * c_ + lz * s_; *z = j->z - lx * s_ + lz * c_; return true;
}

// ---------------------------------------------------------------- the jet finds a place and flies there
static float at_[N_VEH][2];
static bool taken(float x, float z, float r) { for (int k = 0; k < N_VEH; k++) if (fabsf(at_[k][0] - x) < r && fabsf(at_[k][1] - z) < r) return true; return false; }        // one of his vehicles stands there
static Spot spot(float x, float y, float z, float yaw, bool roofs) {            // roofs: flying over them, so prefer them to the street
    if (y > 130) { float dx = g.luna.x - x, dz = g.luna.z - z; if (dx * dx + dz * dz < 115 * 115) { Spot s; luna_pad(&s); return s; } }
    for (int k = 0; k < N_VEH; k++) { if (k && k == g.craft) at_[k][0] = 1e9f; else fleet_at_(k, z, &at_[k][0], &at_[k][1]); }
    if (field_in(x, z)) for (int i = 0; i < 17; i++) {              // on the airfield: right there, whichever way it is pointing, with room for the wings
        float r = i ? 14 + (i - 1) / 8 * 16 : 0, a = yaw + i * PI_F / 4, X = x + sinf(a) * r, Z = z + cosf(a) * r, fx, fy, fz, fw; fighter_at(Z, &fx, &fy, &fz, &fw); if (!field_in(X, Z) || blocked(X, 3, Z, 10) || taken(X, Z, 18) || (g.craft != V_PEREGRINE && hypotf(X - fx, Z - fz) < 20) || (g.p.on && hypotf(X - g.p.x, Z - g.p.z) < 12)) continue; return (Spot){X, .45f, Z, yaw, false, false}; }
    int cx = fl(x / AVE), cz = fl(z / ST + .5f); Spot best = {x, base_y(x, z), z, yaw, false, false}; float bd = 1e9f, sy = sinf(yaw), cy = cosf(yaw);
#define TRY(SX, SY, SZ, YAW, PAD) do { float dx = (SX) - x, dz = (SZ) - z, D = sqrtf(dx * dx + dz * dz), d = D + fabsf((SY) - y) * .7f - (dx * sy + dz * cy) / (D > 0 ? D : 1) * 5; if (d < bd) { bd = d; best = (Spot){SX, SY, SZ, YAW, PAD, false}; } } while (0)
    for (int i = -7; i <= 7; i++) for (int j = -2; j <= 2; j++) { int q = zone(cx + i, cz + j); if (q == Z_RIVER || zone(cx + i, cz + j - 1) == Z_RIVER || (q == Z_FIELD && cx + i == 11)) continue;
        float a = (cx + i) * AVE + 27, b = a + AVE - 54, X = clampf(x, a, b), Z = (cz + j) * ST, s = sy >= 0 ? 1 : -1; if ((X - x) * (X - x) + (Z - z) * (Z - z) < 121) X = x + s * 13 < a || x + s * 13 > b ? x - s * 13 : x + s * 13;
        if (taken(X, Z, 18)) continue;                       // not on top of his car
        TRY(X, .45f, Z, s * PI_F / 2, false); }
    for (int i = -1; i < 2; i++) for (int j = -2; j <= 2; j++) { Cell *c = cell(cx + i, fl(z / ST) + j); for (int k = 0; k < c->n; k++) { Bld *b = &c->b[k]; if (b->type != 2 && b->type != 1) continue; if (g.craft == V_PENNANT && !g.p.on && b->w < 416 && b->d < 416) continue; float X = (b->x - (b->w >> 2)) / 32.0f, Y = b->h / 32.0f, Z = b->z / 32.0f - (b->type == 1 ? 2.5f : 0); if (taken(X, Z, 19)) continue; bool up = b->type == 1 || cy >= 0; if (roofs) bd += 60; TRY(X, Y, Z, up ? 0 : PI_F, true); if (roofs) bd -= 60; } }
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
static void step_out(void) { Jet *j = &g.jet; Pilot *p = &g.p; float a = j->yaw + PI_F; *p = (Pilot){.on = true, .state = P_AIR, .pose = POSE_JUMP, .x = j->x + sinf(a) * 7.2f, .y = j->y, .z = j->z + cosf(a) * 7.2f, .vy = 7, .yaw = j->yaw, .cam = j->yaw, .cd = 12, .up = 4.6f, .tl = -.2f}; p->by = 1; rope.state = 0; p->sx = p->x; p->sy = j->y - GEAR; p->sz = p->z; if (fabsf(j->x) < 1000) car_wait(j->x, j->z); }
void jet_down(void) { Jet *j = &g.jet; j->x = g.x; j->y = g.y; j->z = g.z; j->yaw = g.yaw; j->roll = j->pitch = j->boost = 0; j->state = J_PARKED; j->gear = g.craft != V_PEREGRINE || !ft.belly; j->to = (Spot){g.x, g.y - GEAR, g.z, g.yaw, false, false}; g.speed = 0; g.p.y = g.y; step_out(); }
void jet_away(float x, float z) { Jet *j = &g.jet; x = clampf(x, -640, 640); float y = g.y; g.y = 200; j->to = spot(x, 95, z, 0, true); g.y = y; j->x = j->to.x; j->z = j->to.z; j->y = j->to.y + GEAR; j->yaw = j->to.yaw; j->roll = j->pitch = j->boost = 0; j->state = J_PARKED; j->gear = true; }
static bool by_car(void) { Pilot *p = &g.p; return p->on && p->state != P_DRIVE && p->state != P_BOAT && g.ride.come != 2 && car_near(p->x, p->y, p->z); }
static bool close_by(void) { return hypotf(g.jet.x - g.p.x, g.jet.z - g.p.z) < 17 && fabsf(g.jet.y - g.p.y) < 7; }
bool aim_at(Spot *s) { if (g.jet.state != J_FLY || g.craft == V_PEREGRINE) return false; *s = spot(g.x + sinf(g.yaw) * 22, g.y, g.z + cosf(g.yaw) * 22, g.yaw, g.y > 24); return true; }
// a plane found on a roof: he flies it in place of the jet, which goes home until he calls
static void plane_in(void) {
    Ride r = g.ride; Jet *j = &g.jet; int k = r.kind; if (g.craft == V_PEREGRINE) { fighter_leave(); g.craft = 0; } if (g.craft && g.craft != k) { Berth *b = &g.fleet[g.craft]; b->x = j->x; b->y = j->y - GEAR; b->z = j->z; b->yaw = j->yaw; b->away = true; } fleet_found(k); g.fleet[k].away = true; fleet_free(k); g.craft = k; g.p.on = false; j->state = J_FLY; j->gear = false; j->to.luna = false; g.x = r.x; g.y = r.y + GEAR; g.z = r.z; g.yaw = r.yaw; g.speed = 8; g.pitch = g.roll = g.boost = 0; g.roll_ = g.loop = g.dive = 0; g.street = r.y < 6; g.has_alt = true; g.altT = r.y < 6 ? 8 : minf(213, r.y + 22); g.p.sayt = 0; sfx(SFX_LAUNCH); }
void pilot_button(void) {
    if (g.place) { place_button(); return; } if (shut.on) return; if (g.craft == V_PEREGRINE && !g.p.on && !hang.on && g.jet.state == J_FLY) { fighter_button(); return; } if (snipe_button()) return; if (door_here()) { door_enter(door_here()); return; } if (hang.on) { hang_button(); return; } if (hatch_near()) { hang_enter(); return; }
    Jet *j = &g.jet; Pilot *p = &g.p;
    if (!p->on) { if (j->state != J_FLY) return; if (ft.wheels) { ft.halt = true; return; } j->x = g.x; j->y = g.y; j->z = g.z; j->yaw = g.yaw; j->roll = g.roll; j->pitch = 0; j->gear = false; g.autop = g.has_way = false; Spot s; aim_at(&s); send(s, false); return; }
    if (p->state == P_DRIVE) { car_button(); return; } if (p->state == P_BOAT) { boat_button(); return; } if (p->state == P_SWIM && swim_button()) return; { int k; if (!by_car() && boat_near(&k)) { boat_in(k); return; } }
    if (p->state == P_HANG && p->hook == 1) { car_in(); return; }        // back up the line
    if (fighter_near()) { fighter_in(); return; } if (by_car()) { if (kinds[g.ride.kind].f & K_PLANE) plane_in(); else car_in(); return; } if (catch_him()) return;                                 // a few steps from the car, Y is the car. Further off it is the jet
    if (j->state == J_PARKED && close_by() && g.craft == V_PEREGRINE) { fighter_in(); return; }
    if (j->state == J_PARKED && close_by()) { p->on = false; j->state = J_FLY; j->gear = false; g.x = j->x; g.y = j->y + 1; g.z = j->z; g.yaw = j->yaw; g.speed = 6; g.pitch = g.roll = g.boost = 0; g.street = !j->to.pad; g.has_alt = true; g.altT = j->to.pad ? minf(213, j->to.y + 22) : 8; j->to.luna = false; return; }
    jet_call();
}
void jet_call(void) {
    Jet *j = &g.jet; Pilot *p = &g.p; if (j->state == J_COMING) return; if (hatch_foot()) { hang_enter(); return; } if (g.craft) { int k = g.craft; if (k == V_PEREGRINE) { fighter_leave(); g.craft = 0; } else { Berth *b = &g.fleet[k]; b->x = j->x; b->y = j->y - GEAR; b->z = j->z; b->yaw = j->yaw; b->away = true; g.craft = 0; fleet_use(k); } j->x = p->x - sinf(p->cam) * 420; j->z = p->z - cosf(p->cam) * 420; j->y = 170; }          // he left the borrowed plane: his own comes
    if (p->state == P_SWIM) { float M = p->x < 0 ? -900 : 900, x = clampf(p->x + sinf(p->cam) * 15, M - 186, M + 186), z = p->z + cosf(p->cam) * 15; for (int i = 0; i < 6 && in_wall(x, 3, z, 9); i++) { x += (M - x) * .2f; z += 8; } j->gear = false; send((Spot){x, 1.6f, z, p->cam, false, false}, true); p->say = "The jet will wait over the water"; p->sayt = 3; return; }          // no ground to land on: it comes down to him and hangs there
    if (p->state == P_GROUND) p->call = .9f; j->gear = false; float t = p->state == P_GROUND ? 0 : minf(maxf(p->y - ground(p->x, p->z, p->y), 0) / maxf(-p->vy, 5), 8);      // called in the air: meet him where he comes down
    send(spot(p->x + p->vx * t, t > 0 ? ground(p->x + p->vx * t, p->z + p->vz * t, p->y) : p->y, p->z + p->vz * t, p->cam, false), true);
}
static void let_go(Pilot *p, bool jump_);
static void open_wings(Pilot *p) { float v = hypotf(p->vx, p->vz); p->state = P_GLIDE; p->gs = maxf(17, v); p->sink = clampf(-p->vy * .6f, 2, 22); if (v > 4) p->yaw = atan2f(p->vx, p->vz); }
static void fold(Pilot *p) { if (p->state != P_GLIDE) return; p->state = P_AIR; p->vx = sinf(p->yaw) * p->gs; p->vz = cosf(p->yaw) * p->gs; p->vy = -p->sink; }
static void jump(Pilot *p) { if (p->state == P_SWING) { let_go(p, true); return; } if (p->state == P_GROUND || p->coy > 0) { p->vy = 17; p->y += .1f; p->state = P_AIR; p->coy = 0; } else if (p->state == P_AIR) open_wings(p); else fold(p); }
// ---- the line. Hold R in the air: it flies to a real wall ahead, he swings on it, and letting go on the way up throws him on
#define HAND 2.6f
static bool clear_line(Solid *s, float x, float y, float z, float ax, float ay, float az) {
    float dx = ax - x, dy = ay - y, dz = az - z, D = sqrtf(dx * dx + dy * dy + dz * dz); int n = (int)(D / 3); for (int i = 1; i < n; i++) { float t = (float)i / n; if (t * D > D - 1.2f) break; int X = U(x + dx * t), Y = U(y + dy * t), Z = U(z + dz * t); for (int k = 0; k < s->n; k++) { Box *b = &s->b[k]; if (Y < b->y1 && Y > b->y0 && abs(X - b->x) < b->a && abs(Z - b->z) < b->b) return false; } }
    return true;
}
static bool throw_line(Pilot *p, float head, int turn) {
    float s_ = sinf(head), c_ = cosf(head), bs[4] = {1e9f, 1e9f, 1e9f, 1e9f}, at[4][3]; int sd[4];                // the four best holds, and only those are checked for a clear path
    for (int far = 0; far < 2; far++) { Solid *s = boxes(p->x + s_ * (far ? 45 : 14), p->z + c_ * (far ? 45 : 14));
        for (int i = 0; i < s->n; i++) { Box *b = &s->b[i]; float x0 = (b->x - b->a) / 32.0f, x1 = (b->x + b->a) / 32.0f, z0 = (b->z - b->b) / 32.0f, z1 = (b->z + b->b) / 32.0f, top = b->y1 / 32.0f - .6f, low = b->y0 / 32.0f + .6f; if (!b->hold || top < p->y + 9 || b->a < 40) continue;
            float want = p->y + HAND + 30; if (want > top) want = top; if (want < low) want = low; if (want > p->y + 60 || want < p->y + 8) continue;
            for (int q = 0; q < 3; q++) { float r = 16 + q * 13, tx = p->x + s_ * r, tz = p->z + c_ * r, X = clampf(tx, x0 + .3f, x1 - .3f), Z = clampf(tz, z0 + .3f, z1 - .3f), l = X - x0, m = x1 - X, n = Z - z0, o = z1 - Z;
                if (X == tx && Z == tz) { float e = minf(minf(l, m), minf(n, o)); if (e == l) X = x0; else if (e == m) X = x1; else if (e == n) Z = z0; else Z = z1; } else { if (tx < x0) X = x0; else if (tx > x1) X = x1; if (tz < z0) Z = z0; else if (tz > z1) Z = z1; if (tx < x0 || tx > x1) Z = clampf(Z, z0 + .3f, z1 - .3f); }
                float dx = X - p->x, dz = Z - p->z, D = sqrtf(dx * dx + dz * dz), f = dx * s_ + dz * c_, side = dx * c_ - dz * s_; if (D > (night_has(UP_LINE) ? 84 : 66) || f < 5) continue; int sg = side > 0 ? 1 : -1;
                float score = fabsf(f - 26) + fabsf(side) * .35f + fabsf(want - p->y - 32) * .7f + (sg == p->side ? 7 : 0) - sg * turn * 16; int w = 0; for (int e = 1; e < 4; e++) if (bs[e] > bs[w]) w = e; if (score < bs[w]) { bs[w] = score; at[w][0] = X; at[w][1] = want; at[w][2] = Z; sd[w] = sg; } } } }
    for (int n = 0; n < 4; n++) { int w = 0; for (int e = 1; e < 4; e++) if (bs[e] < bs[w]) w = e; if (bs[w] > 1e8f) return false; float *a = at[w]; if (clear_line(boxes((p->x + a[0]) / 2, (p->z + a[2]) / 2), p->x, p->y + HAND, p->z, a[0], a[1], a[2])) { p->ax = a[0]; p->ay = a[1]; p->az = a[2]; p->side = sd[w]; p->xwall = false; { Solid *q = boxes(a[0], a[2]); int X = U(a[0]), Y = U(a[1]), Z = U(a[2]); for (int i = 0; i < q->n; i++) { Box *b = &q->b[i]; if (Y > b->y0 && Y < b->y1 && abs(Z - b->z) <= b->b && abs(abs(X - b->x) - b->a) < 6) p->xwall = true; } } return true; } bs[w] = 1e9f; } return false;
}
// ---- the rope itself: ten beads that keep their distance. It whips out, sags when slack, trails behind and falls away when let go
Rope rope;
void pilot_hand(float *h, float *mid) {                             // where the drawn hand and the middle of the body are
    Pilot *p = &g.p; float s_ = sinf(p->yaw), c_ = cosf(p->yaw), k = ON_LINE(p) ? p->up_ : 0, hx = p->x, hy = p->y + HAND, hz = p->z, fy = p->y + 1.45f; mid[0] = hx - p->bx * 1.42f * k; mid[1] = fy + (hy - p->by * 1.42f - fy) * k; mid[2] = hz - p->bz * 1.42f * k;
    float w = .24f * p->side; h[0] = mid[0] + p->bx * 1.42f + c_ * w; h[1] = mid[1] + p->by * 1.42f; h[2] = mid[2] + p->bz * 1.42f - s_ * w;
}
static int root(uint32_t v) { return sqrt32(v); }
static void rope_step(Pilot *p, float dt) {
    Rope *r = &rope; if (ON_LINE(p) && p->line > 0) r->state = 1; else if (r->state == 1) { r->state = 2; r->t = 0; } if (!r->state) return;
    enum { last = ROPE - 1 }; int (*n)[3] = r->n, (*o)[3] = r->o, h[3], a[3] = {p->ax * 256, p->ay * 256, p->az * 256}, seg; static int len; { float f[3], m[3]; pilot_hand(f, m); for (int k = 0; k < 3; k++) h[k] = f[k] * 256; }
    if (r->state == 1 && p->line < 1) {                             // on its way: loose curls that pull straight
        int s_ = sinf(p->yaw) * 256, c_ = cosf(p->yaw) * 256, L = p->line * 256, big = (1 - p->line * .6f) * 384; static const int16_t side[] = {0, 255, 36, -250, -72, 240, 105, -225, -137, 60}, high[] = {0, -83, -202, 213, 65, -255, 100, 189, -224, 0};
        for (int i = 0; i < ROPE; i++) { int t = L * i / last, w = side[i] * big >> 8; n[i][0] = h[0] + ((a[0] - h[0]) * t >> 8) + (c_ * w >> 8); n[i][1] = h[1] + ((a[1] - h[1]) * t >> 8) + (high[i] * big >> 9); n[i][2] = h[2] + ((a[2] - h[2]) * t >> 8) - (s_ * w >> 8); for (int k = 0; k < 3; k++) o[i][k] = n[i][k]; } return; }
    if (r->state == 1) {                                            // carried along with him, less a little drag: that is the bow
        for (int k = 0; k < 3; k++) { int d = h[k] - n[0][k]; for (int i = 0; i < last; i++) { int m = d * (last - i) * 24 >> 8; n[i][k] += m; o[i][k] += m; } }
        int x = (a[0] - h[0]) >> 3, y = (a[1] - h[1]) >> 3, z = (a[2] - h[2]) >> 3; float pull = clampf((p->vx * p->vx + p->vy * p->vy + p->vz * p->vz) / p->len / 75, 0, 1); seg = (root(x * x + y * y + z * z) * 8 / last) * (int)(269 - 10 * pull) >> 8; }
    else { if (r->t == 0) { int x = n[1][0] - n[0][0], y = n[1][1] - n[0][1], z = n[1][2] - n[0][2]; len = root(x * x + y * y + z * z); } seg = len; r->t += dt; if (r->t > 1.1f) { r->state = 0; return; } }
    int held = r->state == 1, from = held, fall = (held ? 34 : 46) * dt * dt * 256, keep = held ? 243 : 252; for (int i = from; i < last; i++) for (int k = 0; k < 3; k++) { int v = (n[i][k] - o[i][k]) * keep / 256; o[i][k] = n[i][k]; n[i][k] += v - (k == 1 ? fall : 0); }
    for (int k = 0; k < 3; k++) { if (held) o[0][k] = n[0][k] = h[k]; o[last][k] = n[last][k] = a[k]; }
    int s2 = (seg >> 1) * (seg >> 1); for (int q = 0; q < 5; q++) for (int i = 0; i < last; i++) { int *u = n[i], *v = n[i + 1], x = v[0] - u[0], y = v[1] - u[1], z = v[2] - u[2], e = div64((int64_t)s2 << 12, ((x >> 1) * (x >> 1) + (y >> 1) * (y >> 1) + (z >> 1) * (z >> 1)) + s2 + 1) - 2048;
        int eu = i >= from ? e : 0, ev = i + 1 < last ? e : 0; if (!eu) ev *= 2; if (!ev) eu *= 2; u[0] -= x * eu / 4096; u[1] -= y * eu / 4096; u[2] -= z * eu / 4096; v[0] += x * ev / 4096; v[1] += y * ev / 4096; v[2] += z * ev / 4096; }
}
// which shape he makes: from the angle of his body along the arc, then the launch, a tucked somersault and a dive
static void shape(Pilot *p, float dt) {
    float s_ = sinf(p->yaw), c_ = cosf(p->yaw), tx = 0, ty = 1, tz = 0; if (ON_LINE(p) && p->line >= 1) { float dx = p->ax - p->x, dy = p->ay - p->y - HAND, dz = p->az - p->z, D = sqrtf(dx * dx + dy * dy + dz * dz); if (D > 1) { tx = dx / D; ty = dy / D; tz = dz / D; } p->up_ = minf(1, p->up_ + dt * 6); } else if (!ON_LINE(p)) p->up_ = 0;
    float k = 95 * dt, c = 1 - minf(.9f, 9 * dt); p->ux = p->ux * c + (tx - p->bx) * k; p->uy = p->uy * c + (ty - p->by) * k; p->uz = p->uz * c + (tz - p->bz) * k; p->bx += p->ux * dt; p->by += p->uy * dt; p->bz += p->uz * dt; float L = sqrtf(p->bx * p->bx + p->by * p->by + p->bz * p->bz); if (L < .2f) { p->bx = p->bz = 0; p->by = L = 1; } p->bx /= L; p->by /= L; p->bz /= L;      // the body lags the line and swings past it
    if (ON_LINE(p)) { p->flip = 0; float a = atan2f(p->bx * s_ + p->bz * c_, p->by); p->rig = p->line < 1 ? 0 : a > .68f ? 1 : a > .32f ? 2 : a > -.05f ? 3 : a > -.4f ? 4 : a > -.76f ? 5 : 6; }
    else if (p->flip > 0) { p->flip = maxf(0, p->flip - dt); float u = 1 - p->flip / .85f; p->rig = u < .22f ? 7 : u < .86f ? 8 + ((int)((u - .22f) * 6.25f) & 3) : 7; }
    else p->rig = p->vy < -15 ? 12 : 7;
}
static float speed3(Pilot *p) { return sqrtf(p->vx * p->vx + p->vy * p->vy + p->vz * p->vz); }
// close under a wall there is nothing to swing from: the line goes straight up it and pulls him to the edge
static bool haul(Pilot *p) {
    float s_ = sinf(p->cam), c_ = cosf(p->cam); for (float r = .8f; r < 6; r += 1.2f) { float x = p->x + s_ * r, z = p->z + c_ * r; Solid *s = boxes(x, z); int X = U(x), Z = U(z); for (int i = 0; i < s->n; i++) { Box *b = &s->b[i]; if (!b->hold || abs(X - b->x) >= b->a || abs(Z - b->z) >= b->b || b->y1 < U(p->y + 9) || b->y0 > U(p->y + 9)) continue;
        bool side = b->a - abs(U(p->x) - b->x) < b->b - abs(U(p->z) - b->z); float e = side ? (p->x < b->x / 32.0f ? PI_F / 2 : -PI_F / 2) : p->z < b->z / 32.0f ? 0 : PI_F;
        p->ax = side ? (b->x + (p->x < b->x / 32.0f ? -b->a : b->a)) / 32.0f : p->x; p->az = side ? p->z : (b->z + (p->z < b->z / 32.0f ? -b->b : b->b)) / 32.0f; p->ay = minf(b->y1 / 32.0f - .3f, p->y + 60); p->vx_ = p->ax; p->vz_ = p->az; p->len = p->want = p->ay - p->y; p->vx = p->vz = 0; if (p->vy < 0) p->vy *= .5f; p->yaw = e; p->haul = true; p->state = P_SWING; p->up_ = 0; p->line = p->hung = 0; p->swings++; p->xwall = side; sfx(SFX_LINE); return true; } } return false;
}
static bool grab(Pilot *p, int ix, int iy) {
    p->haul = false;
    float v = hypotf(p->vx, p->vz), head = v > 6 ? atan2f(p->vx, p->vz) : p->cam; if (ix || iy > 0) head += wrapf(p->cam + atan2f(ix * .7f, iy > 0 ? 1 : .6f) - head) * .6f; if (!throw_line(p, head, ix)) return haul(p);
    float s_ = sinf(head), c_ = cosf(head), side = (p->ax - p->x) * c_ - (p->az - p->z) * s_, k = side * .86f; p->vx_ = p->ax - c_ * k; p->vz_ = p->az + s_ * k;                    // the wall pulls a little sideways, not into itself
    float dx = p->vx_ - p->x, dy = p->ay - p->y - HAND, dz = p->vz_ - p->z; p->len = sqrtf(dx * dx + dy * dy + dz * dz); float g0 = ground(p->x + dx, p->z + dz, p->y); p->want = clampf(p->ay - HAND - g0 - 4.5f, 7, p->len); if (p->want > 44) p->want = 44;
    if (v < 14) { p->vx = s_ * 14; p->vz = c_ * 14; } p->state = P_SWING; p->up_ = 0; p->line = p->hung = 0; p->swings++; p->yaw = head; sfx(SFX_LINE); return true;
}
static void let_go(Pilot *p, bool jump_) {
    bool clean = p->clean; p->cue = p->clean = false; float v = hypotf(p->vx, p->vz); p->state = P_AIR; p->coy = 0; p->again = .22f; if (p->vy > -6) { float k = v > 1 ? minf(1.12f, 66 / v) : 1; p->vx *= k; p->vz *= k; p->vy = minf(maxf(p->vy, 0) * 1.05f + (jump_ ? 15 : 9), 34); if (clean) { if (p->flow < 9) p->flow++; k = minf(1.09f, 78 / maxf(v, 1)); if (k > 1) { p->vx *= k; p->vz *= k; } p->vy += 2; if (g.mode && pk.notes) music_note(1 + p->flow % 8); } if (p->vy > 12 && v > 18) p->flip = .85f; sfx(SFX_LAUNCH); }
}
static void swing(Pilot *p, float dt, int ix, int iy, bool hold) {
    if (p->haul) { p->cue = p->clean = false; p->line = minf(1, p->line + dt * 6.5f); if (!hold) { p->vx = p->vz = 0; p->vy = minf(p->vy, 6); p->state = P_AIR; p->again = .3f; return; } p->vy += ((p->line < 1 ? 0 : 27) - p->vy) * minf(1, dt * 7); p->y += p->vy * dt; p->vx = sinf(p->yaw) * 9 + cosf(p->yaw) * ix * 7; p->vz = cosf(p->yaw) * 9 - sinf(p->yaw) * ix * 7; p->x += p->vx * dt; p->z += p->vz * dt; if (p->xwall) p->az = p->z; else p->ax = p->x; p->cam += wrapf(p->yaw - p->cam) * minf(1, dt * 3); p->bank *= 1 - minf(1, dt * 5); if (p->y + HAND > p->ay - 1 || (p->hung += dt) > 5) { p->state = P_AIR; p->again = .1f; } return; }
    bool bite = p->line < 1; p->line = minf(1, p->line + dt * 6.5f); { float s_ = sinf(p->yaw), c_ = cosf(p->yaw), past = (p->x - p->vx_) * s_ + (p->z - p->vz_) * c_; p->cue = p->line >= 1 && past > 0 && p->vy > 7 && hypotf(p->vx, p->vz) > 16; } if (!hold) { p->clean = p->cue; let_go(p, false); return; }        // the moment to let go: past the bottom, and rising
    if (p->line < 1) { p->vy -= 32 * dt; p->x += p->vx * dt; p->y += p->vy * dt; p->z += p->vz * dt; return; }                         // still falling free while the line is on its way
    if (bite) { float dx = p->x - p->vx_, dy = p->y + HAND - p->ay, dz = p->z - p->vz_; p->len = sqrtf(dx * dx + dy * dy + dz * dz) * 1.01f; if (p->want > p->len) p->want = p->len; }
    for (int n = 0; n < 2; n++) { float h = dt / 2, v = speed3(p), s_ = sinf(p->yaw), c_ = cosf(p->yaw); p->vy -= 40 * h; if (v < (iy > 0 ? 62 : 46) + minf(p->flow, 6) * 2) { float a = v < 26 && iy >= 0 && p->hung < .9f ? 34 : iy > 0 ? 17 : iy < 0 ? -14 : 6; p->vx += s_ * a * h; p->vz += c_ * a * h; }
        p->vx += c_ * ix * 26 * h; p->vz -= s_ * ix * 26 * h; p->vx_ += c_ * ix * 5 * h; p->vz_ -= s_ * ix * 5 * h; p->len += (p->want - p->len) * minf(1, h * 3.4f); p->x += p->vx * h; p->y += p->vy * h; p->z += p->vz * h;
        float dx = p->x - p->vx_, dy = p->y + HAND - p->ay, dz = p->z - p->vz_, D = sqrtf(dx * dx + dy * dy + dz * dz); if (D > p->len) { float k = p->len / D, r; p->x = p->vx_ + dx * k; p->y = p->ay + dy * k - HAND; p->z = p->vz_ + dz * k; dx /= D; dy /= D; dz /= D; r = p->vx * dx + p->vy * dy + p->vz * dz; if (r > 0) { float keep = speed3(p); p->vx -= dx * r; p->vy -= dy * r; p->vz -= dz * r; float now = speed3(p); if (now > 1) { k = minf(1.25f, 1 + (keep / now - 1) * .8f); p->vx *= k; p->vy *= k; p->vz *= k; } } } }      // a taut line turns speed, it hardly spends it
    if (!ix) { float c = fl(p->yaw / (PI_F / 2) + .5f) * (PI_F / 2), cc = cosf(c), off = fabsf(cc) > .5f ? fl(p->x / AVE + .5f) * AVE - p->x : fl(p->z / ST + .5f) * ST - p->z, aim = c + clampf(off * (fabsf(cc) > .5f ? cc : -sinf(c)) * .02f, -.35f, .35f), a = wrapf(aim - p->yaw); if (fabsf(a) < .6f) { a *= minf(1, dt * 2.4f); float s = sinf(a), k = cosf(a), x = p->vx; p->vx = x * k + p->vz * s; p->vz = p->vz * k - x * s; } }      // hands off the stick, he follows the street
    float v = hypotf(p->vx, p->vz), ahead = (p->x - p->vx_) * sinf(p->yaw) + (p->z - p->vz_) * cosf(p->yaw); if (v > 5) { float d = wrapf(atan2f(p->vx, p->vz) - p->yaw); if (fabsf(d) < 1.6f) p->yaw += d * minf(1, dt * 7); }
    p->bank += (clampf(((p->ax - p->x) * cosf(p->yaw) - (p->az - p->z) * sinf(p->yaw)) * .03f, -.7f, .7f) + ix * .25f - p->bank) * minf(1, dt * 5); p->cam += wrapf(p->yaw - p->cam) * minf(1, dt * 3.2f);
    if (ahead > 0 && (p->vy > 0 ? p->y + HAND > p->ay - p->len * .6f || v < 9 : v < 9)) let_go(p, false); else if ((p->hung += dt) > 2.6f) let_go(p, false);                       // top of the arc: go by itself, and a held trigger throws the next line
}
// on a line under the Hawkmoth or one of Luna's tails: a pendulum whose top keeps moving
static void dangle(Pilot *p, float dt, int ix, bool hold) {
    float ax, ay, az, vx, vy, vz; hook_at(p->hook, &ax, &ay, &az, &vx, &vy, &vz); p->line = minf(1, p->line + dt * 6.5f); if (!hold) { p->hook = 0; p->again = .3f; let_go(p, false); return; } p->ax = ax; p->ay = ay; p->az = az; p->len += clampf(p->want - p->len, -30 * dt, 14 * dt);
    for (int n = 0; n < 2; n++) { float h = dt / 2; p->vy -= 40 * h; if (p->hook > 1) { p->vx += cosf(p->yaw) * ix * 22 * h; p->vz -= sinf(p->yaw) * ix * 22 * h; } float drag = 1 - .25f * h; p->vx = vx + (p->vx - vx) * drag; p->vz = vz + (p->vz - vz) * drag; p->x += p->vx * h; p->y += p->vy * h; p->z += p->vz * h; if (p->line < 1) continue;
        float dx = p->x - ax, dy = p->y + HAND - ay, dz = p->z - az, D = sqrtf(dx * dx + dy * dy + dz * dz); if (D > p->len && D > .1f) { float k = p->len / D, r; p->x = ax + dx * k; p->y = ay + dy * k - HAND; p->z = az + dz * k; dx /= D; dy /= D; dz /= D; r = (p->vx - vx) * dx + (p->vy - vy) * dy + (p->vz - vz) * dz; if (r > 0) { p->vx -= dx * r; p->vy -= dy * r; p->vz -= dz * r; } } }
    p->yaw += wrapf((p->hook == 1 ? g.ride.yaw : g.luna.yaw) - p->yaw) * minf(1, dt * 4); p->cam += wrapf(p->yaw - p->cam) * minf(1, dt * 3); p->bank *= 1 - minf(1, dt * 4);
}
static float down(float v, float dt) { return maxf(0, v - dt); }
static uint32_t keys_, new_;
static void pilot_step(float dt, int ix, int iy, bool sprint, bool line, bool pull) {
    Pilot *p = &g.p; if (p->state == P_BOAT) { boat_step(dt, ix, iy, keys_, new_); return; } if (p->state == P_SWIM) { swim_step(dt, ix, iy, keys_, new_); return; } if (p->state == P_DRIVE && (kinds[g.ride.kind].f & K_AIR)) {
        Ride *r = &g.ride; hover_step(dt, ix, iy, keys_ & KEY_A, keys_ & KEY_B); p->x = r->x; p->y = r->y; p->z = r->z; p->vx = r->vx; p->vz = r->vz; p->vy = 0; p->yaw = r->yaw; p->pose = POSE_IDLE; p->sayt = down(p->sayt, dt); p->bank = r->roll; p->cam += wrapf(r->yaw - p->cam) * minf(1, dt * 3);
        if (pull && r->y - ground(r->x, r->z, r->y) > 5) { r->in = false; p->state = P_HANG; p->hook = 1; p->line = 1; p->len = 2.6f; p->want = 13; p->y = r->y - 2.4f; p->swings = 1; p->up_ = 0; p->ax = r->x; p->ay = r->y + 1; p->az = r->z; p->hung = 0; rope.state = 0; for (int i = 0; i < ROPE; i++) for (int k = 0; k < 3; k++) rope.n[i][k] = rope.o[i][k] = (k == 0 ? r->x : k == 1 ? r->y : r->z) * 256; sfx(SFX_LINE); } return; }
    if (p->state == P_HANG && p->hook == 1) hover_step(dt, ix, iy, keys_ & KEY_A, keys_ & KEY_B);
    if (p->state == P_DRIVE && g.ride.drop) { drop_step(dt, ix, iy > 0 || (keys_ & KEY_A), iy < 0 || (keys_ & KEY_B)); return; }
    if (p->state == P_DRIVE) { drive_step(dt, ix, iy > 0 || (keys_ & KEY_A), iy < 0 || (keys_ & KEY_B), line, new_ & KEY_X); return; }
    float was = p->y; p->call = down(p->call, dt); p->land = down(p->land, dt); p->wet = down(p->wet, dt); p->ph += dt * (p->state == P_GROUND ? hypotf(p->vx, p->vz) / 11 : 1); if (p->ph > 64) p->ph -= 64;
    p->again = down(p->again, dt); p->miss = down(p->miss, dt); if (pull && p->state == P_GROUND) { p->vy = 20; p->y += .1f; p->state = P_AIR; p->ride = 0; p->again = .3f; if (hypotf(p->vx, p->vz) < 14) { p->vx = sinf(p->yaw) * 14; p->vz = cosf(p->yaw) * 14; } }
    if (line && p->again <= 0 && (pull || p->vy < 5 || p->state == P_GLIDE) && (p->state == P_AIR || p->state == P_GLIDE)) { if (p->state == P_GLIDE) { fold(p); if (!grab(p, ix, iy) && !tail_grab(p)) { open_wings(p); p->again = .12f; if (pull) p->miss = 1.2f; } } else if (!grab(p, ix, iy) && !tail_grab(p)) { p->again = .1f; if (pull) p->miss = 1.2f; } }
    if (p->state == P_SWING) swing(p, dt, ix, iy, line); else if (p->state == P_HANG) dangle(p, dt, ix, line);
    else if (p->state == P_GLIDE) {
        float want = iy > 0 ? night_has(UP_WING) ? 54 : 42 : iy < 0 ? 15 : 27, sink = iy > 0 ? 19 : iy < 0 ? 3.2f : 6; p->gs += (want - p->gs) * dt * (iy > 0 ? 1.4f : .9f); float lift = iy < 0 ? maxf(0, p->gs - 17) * .75f : 0; p->sink += (sink - lift - p->sink) * dt * 2.6f;
        p->bank += (ix * .8f - p->bank) * minf(1, dt * 5); p->yaw += p->bank * 1.9f * dt; p->cam += wrapf(p->yaw - p->cam) * minf(1, dt * 2.6f); p->vx = sinf(p->yaw) * p->gs; p->vz = cosf(p->yaw) * p->gs; p->vy = -p->sink;
    } else {
        bool moving = ix || iy; p->dash = p->state == P_GROUND && iy > 0 ? down(p->dash, dt * 20) : 0; float top = maxf(p->dash, p->land > 0 ? 7 : sprint ? 27 : 17), a = p->cam + (moving ? atan2f(ix, iy) : 0), k = minf(1, dt * (p->state == P_GROUND ? 11 : 3)), now = hypotf(p->vx, p->vz); if (p->state == P_AIR && p->swings && now > top) top = now * (1 - .12f * dt); if (moving || p->state == P_GROUND) { p->vx += ((moving ? sinf(a) * top : 0) - p->vx) * k; p->vz += ((moving ? cosf(a) * top : 0) - p->vz) * k; }
        if (moving) { p->yaw += wrapf(a - p->yaw) * minf(1, dt * 12); float d = wrapf(p->yaw - p->cam); if (fabsf(d) < 2.4f) p->cam += d * minf(1, dt * 1.3f); } p->bank *= 1 - minf(1, dt * 8);
        if (p->state == P_AIR) { p->vy = maxf(-62, p->vy - 32 * dt); p->coy = down(p->coy, dt); }
    }
    if (!ON_LINE(p)) { p->x += p->vx * dt; p->z += p->vz * dt; if (p->state != P_GROUND) p->y += p->vy * dt; }
    int over = 0; Solid *s = boxes(p->x, p->z); for (int i = 0; i < s->n; i++) { Box *b = &s->b[i]; int X = U(p->x), Z = U(p->z); if (b->y1 <= U(was + 1.2f) || b->y0 >= U(p->y + TALL)) continue; int px = b->a + 23 - abs(X - b->x), pz = b->b + 23 - abs(Z - b->z); if (px <= 0 || pz <= 0) continue;
        if (p->state == P_SWING) { float top = b->y1 / 32.0f; if (top - p->y < 5) { p->state = P_AIR; p->vy = 13 + (top - p->y) * 2; p->again = .35f; if (p->haul) { over = 1; p->vy += 4; } } else if (p->haul) ; else { float v = hypotf(p->vx, p->vz); bool ax_ = px < pz; float a = card_of(p->yaw, ax_), k = maxf(v * .8f, 14); if (ax_) p->vz = cosf(a) * k; else p->vx = sinf(a) * k; if (p->vy < 10) p->vy += 50 * dt; } }           // over the edge, or run along the wall
        if (px < pz) { p->x += (X < b->x ? -px : px) / 32.0f; p->vx = 0; } else { p->z += (Z < b->z ? -pz : pz) / 32.0f; p->vz = 0; } if (over) { p->vx = sinf(p->yaw) * 13; p->vz = cosf(p->yaw) * 13; }
        if (p->state == P_GLIDE) { p->yaw += wrapf(card_of(p->yaw, px < pz) - p->yaw) * minf(1, dt * 6); p->gs = maxf(12, p->gs - dt * 25); } }
    Jet *j = &g.jet; if (!ix && !iy && p->state == P_GROUND && j->state == J_COMING) p->cam += wrapf(atan2f(j->to.x - p->x, j->to.z - p->z) - p->cam) * minf(1, dt * 1.6f);
    fighter_push(&p->x, &p->z); jet_push(&p->x, &p->z, p->y, 0, j->state == J_PARKED ? 99 : dt * 14);
    float f = ground(p->x, p->z, maxf(was, p->y)), top; int on = p->ride; p->ride = 0;
    if (on && cars[on - 1].on && p->state == P_GROUND) p->z += cars[on - 1].dir * cars[on - 1].v * dt;                     // riding on a roof
    if (p->y < 5) { int c = car_at(p->x, p->z, .25f, &top); if (c) { Car *k = &cars[c - 1]; if (maxf(was, p->y) >= top - .9f) { if (top > f) { f = top; p->ride = c; } }
            else if (k->v > 5) { p->vy = 15; p->y += .3f; p->state = P_AIR; p->say = "Hey! Watch it!"; p->sayt = 2; sfx(SFX_HORN); }                 // over the bonnet
            else { const CarShape *q = &car_shape[k->type]; float dx = p->x - car_x(k), dz = p->z - k->z, ox = q->W / 32.0f + .25f - fabsf(dx), oz = q->L / 32.0f + .25f - fabsf(dz); if (ox < oz) p->x += dx < 0 ? -ox : ox; else p->z += dz < 0 ? -oz : oz; } } }
    if (fabsf(p->y - g.ride.y) < 5 && p->state != P_HANG) { float h = car_roof(p->x, p->z); if (h > 0 && maxf(was, p->y) >= h - .9f) { if (h > f) f = h; } else if (p->y < g.ride.y + 2.1f && p->y > g.ride.y - 1.5f) car_push(&p->x, &p->z); }      // his own car: he can stand on it
    if (p->state == P_GROUND && p->y < 2) street_hit(&p->x, &p->z, .4f, 0, 0);
    float up = vent_lift(p->x, p->y, p->z); if (up > 0 && p->state != P_GROUND) { if (p->state == P_AIR && p->vy < 4) open_wings(p); if (p->state == P_GLIDE) { p->sink += (-24 * up - 4 - p->sink) * minf(1, dt * 5); p->vy = -p->sink; } }
    p->sayt = down(p->sayt, dt); if (p->state == P_GROUND && p->sayt <= 0) for (int i = 0; i < n_folk; i++) { Person *q = &folk[i]; if (q->near > 0 && q->near < 3.4f && q->id != p->said) { p->said = q->id; p->say = chatter(q); p->sayt = 2.8f; break; } }
    if (p->state == P_GROUND) { if (p->y - f > 1.3f) { p->state = P_AIR; p->vy = 0; p->coy = .12f; } else p->y = f; }
    else if (f < 0 && p->y <= water_h(p->x, p->z) - .6f) { swim_in(); return; }
    else if (p->y <= f) { p->y = f; p->hook = 0; p->dash = 0; if (iy > 0 && hypotf(p->vx, p->vz) > 20) { p->dash = hypotf(p->vx, p->vz); p->land = 0; } else p->land = ON_LINE(p) ? 0 : p->state == P_GLIDE || p->vy < -20 ? .28f : 0; p->state = P_GROUND; p->vy = 0; p->swings = 0; }
    else if (p->state == P_AIR && !line && p->vy < -26 && p->y - f < 13 && p->y - f > 3) open_wings(p);            // the coat catches him if you forget
    if (p->state == P_GROUND) { if (f < 0) { swim_in(); return; } else if (hypotf(p->vx, p->vz) < 30) { p->sx = p->x; p->sy = p->y; p->sz = p->z; } }
    p->gy = f; p->stood = p->state == P_GROUND ? p->stood + dt : 0; if (p->stood > .7f) p->flow = 0; shape(p, dt); rope_step(p, dt); p->pose = ON_LINE(p) || (p->state == P_AIR && p->swings) ? POSE_RIG : p->state == P_GLIDE ? POSE_GLIDE : p->state == P_AIR ? p->vy > -4 ? POSE_JUMP : POSE_FALL : p->land > .05f ? POSE_LAND : p->call > 0 ? POSE_CALL : hypotf(p->vx, p->vz) > 2 ? POSE_RUN : POSE_IDLE;
}
// with a wall at his back the eye comes in close, over his shoulder on foot and up over a vehicle; it never ends up inside the wall or loses him
static float over_him(float d, float up) { return g.p.state == P_DRIVE ? d < 7 ? up + (7 - d) * .7f : up : minf(up, 2.3f + d * .75f); }
static Cam near_cam(Pilot *p, float s, float c, float up, float tl, float roll) { float e = p->cd, y; for (int i = 0; i < 30 && e > 1.4f && blocked(p->x - s * e, p->y + over_him(e, up), p->z - c * e, .35f); i++) e -= .6f; if (e < 1.4f) e = 1.4f; if (e < p->cd - 1) p->cd = e; y = p->y + over_him(e, up); float a = .36f - atan2f(y - p->y - 1.6f, e); return (Cam){p->x - s * e, y, p->z - c * e, p->cam, minf(tl, a), roll}; }
static Cam pilot_cam(void) { Pilot *p = &g.p; if (p->state == P_BOAT) return boat_cam();
    if (p->state == P_DRIVE) { Ride *r = &g.ride; float v = clampf(fabsf(r->f) / 70, 0, 1), up = r->drop ? 9.5f : kinds[r->kind].f & K_AIR ? 6.4f : r->kind == V_POTOO ? 6.2f : 4.4f, d = (r->drop ? 21 : kinds[r->kind].f & K_AIR ? 17 : r->kind == V_POTOO || r->kind == V_OILBIRD ? 15 : r->kind == V_POORWILL ? 10.5f : 12.6f) + v * 3.4f, s = sinf(p->cam), c = cosf(p->cam), q = r->shake * sinf(g.t * 70); while (d > 3 && blocked(p->x - s * d, p->y + over_him(d, up), p->z - c * d, 1)) d -= 1; p->cd += (d - p->cd) * (d < p->cd ? .4f : .09f); p->up += (up - p->up) * .1f; p->tl += ((r->drop ? -.3f : -.13f) - p->tl) * .1f; return near_cam(p, s, c, p->up + q * .5f, p->tl + q * .012f, r->roll * -.35f); }
    bool gl = p->state == P_GLIDE || (p->state == P_AIR && p->vy < -14); bool sw = ON_LINE(p) || (p->swings && p->state == P_AIR); float up = sw ? 4.2f : gl ? 7 : 4.6f, d = sw ? 13.5f : gl ? 14 : 11, s = sinf(p->cam), c = cosf(p->cam); while (d > 2 && blocked(p->x - s * d, p->y + over_him(d, up), p->z - c * d, 1)) d -= 1; p->cd += (d - p->cd) * (d < p->cd ? .5f : .08f); p->up += (up - p->up) * .08f; p->tl += ((sw ? -.02f + clampf(p->vy, -30, 30) * .006f : gl ? -.3f : -.2f) - p->tl) * .08f; Cam q = near_cam(p, s, c, p->up, p->tl, p->bank * (sw ? -.2f : -.12f)); if (p->state == P_SWIM) { q.y = maxf(q.y, maxf(4, water_h(q.x, q.z) + 2)); q.pitch = -.16f; } return q; }
static Cam jet_cam(void) { if (g.craft == V_PEREGRINE) return fighter_cam(); float s = sinf(g.cam), c = cosf(g.cam), l = lowness(g.y), up = 10 - l * 4.6f, d = (g.craft == V_PENNANT ? 34 : g.craft ? 25 : 27) - l * 3, q = g.boom > 1 ? (g.boom - 1) * sinf(g.t * 80) : 0; while (d > 7 && inside(g.x - s * d, g.y + up, g.z - c * d, 1.5f)) d -= 2; g.cd += (d - g.cd) * (d < g.cd ? .6f : .08f); float Y = maxf(3, g.y + up + q * 1.4f); { float X, Z, w, cz = g.z - c * g.cd; if (deck_near(g.x, cz, &X, &Z, &w) && fabsf(g.x - s * g.cd - X) < w && Y > 18) { float e = fabsf(cz - Z), t = clampf((14 - e) / 6, 0, 1), to = g.y > 23.5f ? 29 : 18; if (Y < 29) Y += (to - Y) * t; } } return (Cam){g.x - s * g.cd, Y, g.z - c * g.cd, g.cam, -.18f + l * .15f + g.pitch * (g.craft == V_BULLBAT ? .19f : .35f), g.roll * -.16f}; }
// the last word on where the eye stands: nothing solid may be between it and him. It comes straight in along the line to him, so he keeps his place in the picture, and goes back out gently
static Cam clear_eye(Cam c, float x, float y, float z, float near) {          // near: with less room than this behind him, it goes up instead and looks down over him
    static float held = 1e9f, lx, lz, rise; float dx = c.x - x, dy = c.y - y, dz = c.z - z, D = sqrtf(dx * dx + dy * dy + dz * dz), t = 1; if (D < .5f) return c; if (fabsf(x - lx) + fabsf(z - lz) > 20) held = 1e9f; lx = x; lz = z;
    int x0 = U(minf(x, c.x)) - 17, x1 = U(maxf(x, c.x)) + 17, y0 = U(minf(y, c.y)) - 17, y1 = U(maxf(y, c.y)) + 17, z0 = U(minf(z, c.z)) - 17, z1 = U(maxf(z, c.z)) + 17;          // whole numbers first: nearly every box is nowhere near
    Solid *s = boxes(x, z); for (int pass = 0; pass < 2; pass++) { float R = pass ? .25f : .5f; for (int i = 0; i < s->n; i++) { Box *b = &s->b[i]; if (b->x + b->a < x0 || b->x - b->a > x1 || b->z + b->b < z0 || b->z - b->b > z1 || b->y1 < y0 || b->y0 > y1) continue; float o[3] = {x - b->x / 32.0f, y - (b->y0 + b->y1) / 64.0f, z - b->z / 32.0f}, h[3] = {b->a / 32.0f + R, (b->y1 - b->y0) / 64.0f + R, b->b / 32.0f + R}, d[3] = {dx, dy, dz}, in = -1, out = 1; bool miss = false, start = true;
        for (int k = 0; k < 3 && !miss; k++) { if (fabsf(o[k]) >= h[k]) start = false; if (fabsf(d[k]) < .001f) { if (fabsf(o[k]) >= h[k]) miss = true; continue; } float u = 1 / d[k], m = fabsf(u) * h[k], n = -o[k] * u; if (n - m > in) in = n - m; if (n + m < out) out = n + m; if (in > out) miss = true; }
        if (!miss && !start && in >= 0 && in < t) t = in; } }
    float most = D * t; if (most < held) held = most; else held += g.dt * 14; if (held < D) { t = held / D; c.x = x + dx * t; c.y = y + dy * t; c.z = z + dz * t; } else held = 1e9f;
    float h = hypotf(c.x - x, c.z - z), w = held < near ? clampf((near - held) / near * 1.8f, 0, 1) : 0, want = w * maxf(0, y + sqrtf(maxf(0, near * near - h * h)) - c.y); while (want > .5f && blocked(c.x, c.y + want, c.z, .3f)) want -= .5f; rise += (want - rise) * .3f; if (rise > .05f) { c.y += rise; c.pitch += (maxf(-1.25f, atan2f(y - .6f - c.y, maxf(h, .2f))) - c.pitch) * clampf(rise / (near * .5f), 0, 1); } return c; }
static Cam clear_view(Cam c, float m) { Pilot *p = &g.p; float up = p->state == P_DRIVE ? 2 : 1.7f; return clear_eye(c, g.x + (p->x - g.x) * m, g.y + (p->y + up - g.y) * m, g.z + (p->z - g.z) * m, m < .5f ? 9 : p->state == P_DRIVE ? 8 : 5.5f); }
Cam game_view(void) {
    if (g.place && pk.ready) return g.eye = pk.cam; if (hang.on == 2) return g.eye = hang_cam(); if (sn.on) return snipe_cam();
    if (!g.live) return (Cam){40 + sinf(g.t * .1f) * 14, 128, 540 + g.t * 4, sinf(g.t * .05f) * .2f, -.1f, 0};
    if (g.p.on) g.eye = pilot_cam(); if (g.mix > .999f) return g.eye = clear_view(g.eye, 1); Cam a = jet_cam(); if (g.mix < .01f) return clear_view(a, 0);
    Cam b = g.eye; float m = ease(g.mix);
#define L(k) (a.k + (b.k - a.k) * m)
    return clear_view((Cam){L(x), L(y), L(z), a.yaw + wrapf(b.yaw - a.yaw) * m, L(pitch), L(roll)}, m);
}
const char *hint(void) { if (g.place) return place_hint(); if (shut.on) return "One moment"; { static const char *const in[4] = {0, "Y: Enter the Roost", "Y: Enter Underspan", "Y: Enter Coldwing"}; int k = door_here(); if (k) return in[k]; } if (hang.on) return hang_hint(); if (sn.on) return "Y: Put it away"; if (snipe_near()) return "Y: Open the case"; if (!(g.craft == V_PEREGRINE && !g.p.on) && hatch_near()) return "Y: Fly into Luna"; Jet *j = &g.jet; if (!g.p.on && j->state == J_FLY && g.craft == V_PEREGRINE) return fighter_hint(); if (fighter_near()) return "Y: Fly the Peregrine"; if (!g.p.on) return ft.wheels ? ft.halt ? "Stopping" : "Y: Stop, get out" : j->state == J_FLY ? g.aim.luna && !g.autop ? "Y: Land on Luna" : g.aim.pad && !g.autop ? "Y: Land on roof" : "Y: Land, get out" : "Landing"; if (g.p.state == P_BOAT) return boat_hint(); if (g.p.state == P_SWIM) return g.jet.state == J_COMING ? "Jet on its way" : swim_hint(); if (g.p.state == P_DRIVE) return g.ride.drop ? "Going down" : g.ride.stop ? "Stopping" : "Y: Get out"; { static const char *const aboard[N_BOAT] = {"Y: Take the Grebe", "Y: The Shearwater", "Y: Take the Gannet", "Y: Take the Pelican", "Y: Take the Tern"}; int k; if (!by_car() && boat_near(&k)) return aboard[k]; } if (g.p.state == P_HANG && g.p.hook == 1) return "Y: Climb back in"; if (by_car()) return kinds[g.ride.kind].f & (K_AIR | K_PLANE) ? "Y: Fly" : "Y: Drive"; return j->state == J_COMING ? "Jet on its way" : close_by() ? "Y: Get in" : hatch_foot() ? "Y: Go below" : j->y < g.p.y - 7 && hypotf(j->x - g.p.x, j->z - g.p.z) < 42 ? "Jet is below you" : "Y: Call jet"; }
bool hint_busy(void) { if (shut.on) return true; if (hang.on) return hang.on == 1 || !(hang_bar() || hang_door() || hang_juke() || (hang.sel >= 0 && hang_has(hang.sel))); if (g.p.on && g.p.state == P_DRIVE && g.ride.drop) return true; if (g.place) return !strncmp(place_hint(), "X: ", 3); return g.p.on && g.p.state == P_DRIVE ? g.ride.stop : g.jet.state == J_COMING && !by_car(); }
const char *tip(void) { if (g.place) return place_tip(); if (sn.on) return snipe_tip(); if (hang.on) return hang.on == 1 ? "" : hang.sel >= 0 && hang_has(hang.sel) ? hang.sel ? kinds[hang.sel - 1].name : "Nightjar" : hang.sel > 0 ? "Under a dust sheet" : hang_juke() ? song_name(g.song) : "Walk up to one  B: sprint"; Pilot *p = &g.p; if (p->on && p->state == P_BOAT) return boat_tip(); return !p->on ? !g.live || g.jet.state != J_FLY || g.screen == SC_MENU ? "" : g.craft == V_PEREGRINE ? fighter_tip() : ft.sayt > 0 && ft.say ? ft.say : g.has_way ? "Flying to your mark. Pad: stop" : field_in(g.x, g.z) && g.y < 45 ? ft.wheels ? g.speed > 14 ? "Down: lift off  B: brake" : "A: power  B: brake" : "Up: down to the ground  Y: land" : g.craft == V_PENNANT ? g.glide ? "Engine off: dive for speed" : "A: boost  R: engine off" : g.craft == V_BULLBAT ? "R: loop  R and turn: roll" : g.aloft < 5 ? "A: boost  B: brake  R: turn hard" : g.aloft < 9 ? "X: to the street and back" : "" : p->aboard && luna_north() && !(p->sayt > 0 && p->say) ? "Jump now: the mountain" : p->aboard && g.luna.v > 20 ? "Luna is making for the mountain" : p->sayt > 0 && p->say ? p->say : p->state == P_DRIVE ? g.ride.kind == V_SWIFT ? g.ride.hy > .5f ? "Wings: over the traffic" : "A: go  B: brake  R: wings" : g.ride.kind == V_FROGMOUTH ? g.ride.heat > 1 ? "Too hot: it slides" : "A: go  B: brake  R: nitro" : g.ride.kind == V_OILBIRD ? g.has_way ? "It knows the way" : "R: click  Touch the map: go" : g.ride.kind == V_HAWKMOTH ? "A: up  B: down  R: line" : g.ride.kind == V_POORWILL ? "A: go  B: brake  R: spin" : g.ride.kind == V_POTOO ? fabsf(g.ride.f) < 4 ? "A: go  R: throw him up" : "A: go  B: brake" : "A: go  B: brake  R: slide" : p->aboard ? "X: send a vehicle down" : p->ride ? "Riding. A: jump off" : p->state == P_SWIM ? "X: the jet" : ON_LINE(p) ? p->haul && p->state == P_SWING ? "Hold R: up the wall" : p->cue ? "Let go now" : "Let go of R on the way up" : p->miss > 0 ? "No wall in reach" : p->state == P_GLIDE ? "A: fold wings  R: swing" : p->state == P_AIR ? "A: open wings  R: swing" : "A: jump  B: sprint  R: swing"; }

void go_street(bool on) { g.street = on; g.has_alt = true; g.altT = on ? 8 : 100; g.idle = 0; }
void game_init(void) { g = (Game){.screen = SC_MENU, .mode = 1, .o = {1, .92f, .25f, .35f}, .z = 560, .y = 100, .speed = 40, .throttle = .4f, .autop = true, .has_alt = true, .altT = 100, .cd = 27, .M = .2f, .roll_on = true, .seq = {.slow = 1, .bars = 1, .oct = 1, .solo = 1}}; city_reset(); solids_reset(); song_play(0); fleet_init(); car_park(0, 640); place_init(); }

// Play or Listen. Play has the contracts, the races and a lighter band, which leaves the machine more time for the picture; Listen has all of the music and nobody to shoot
void mode_pick(void) { g.picked = true; g.live = true; g.screen = g.mode ? SC_FLY : SC_ALBUM; best[0].spare = g.mode + 1; save_now(); if (g.mode) { night_begin(true); hang_rescue("Home, and the bar is open"); } }
void mode_swap(void) { g.mode = !g.mode; best[0].spare = g.mode + 1; if (sn.on) sn.on = 0; if (g.mode) night_begin(false); else night_stop(); if (g.place == 1) moto_reset(); }

void game_step(float dt, uint32_t held, uint32_t dn) {
    if (shut_step(dt, &held, &dn)) { g.t += dt; return; }
#ifdef PROBE
    { extern void night_play(uint32_t *, uint32_t *); night_play(&held, &dn); }
#endif
    if (city_tune(g.o.height, g.o.density)) { solids_reset(); if (!g.ride.in && !g.fleet[g.ride.kind].away) g.ride.y = ground(g.ride.x, g.ride.z, 900); }
    if (!g.place) { fleet_step(dt); place_check(); field_tick(dt); boat_tick(dt); water_step(dt); }
    g.dt = dt; g.aloft = g.p.on || !g.live ? 0 : minf(99, g.aloft + dt); g.t += dt; if (g.t > 3000) g.t -= 3000; if (!g.place) { float px = g.p.on ? g.p.x : g.x, pz = g.p.on ? g.p.z : g.z; float py = g.p.on ? g.p.y : g.y; if (sn.on) { px = sn.ax; pz = sn.nz + (sn.az - sn.nz) * .5f; py = 0; } if (py < 125) traffic(dt, px, pz); if (py < 100) crowd(px, pz); else n_folk = 0; } if (!g.touch) { g.bend *= .79f; g.swell = down(g.swell, dt * .09f); } g.mix = clampf(g.mix + (g.p.on ? dt : -dt) * 1.3f, 0, 1);
    night_step(dt, !g.live || g.screen == SC_MENU); static bool front_; album_step(dt); int was = g.screen;
    if (!g.picked) { if (best[0].spare == 1 && !g.live && !front_) g.mode = 0; front_ = true; if (dn & (KEY_UP | KEY_DOWN)) g.mode = !g.mode; if (dn & (KEY_A | KEY_START)) mode_pick(); return; }
    if (dn & KEY_SELECT) { g.tint = (g.tint + 1) % 5; set_tint(g.tint); dn &= ~KEY_SELECT; }          // one button, one job: Select is the ink, wherever he is. Y in and out, X the second thing a vehicle does, R its trick, L the page
    if (g.screen == SC_MENU && (dn & KEY_X)) { mode_swap(); return; } if (g.screen != SC_MENU && night_keys(dn)) { hang_step(dt, 0, 0); return; }
    if (dn & KEY_START) g.screen = g.screen == SC_MENU ? SC_FLY : SC_MENU;
    else if (dn & KEY_Y) { if (!g.live) g.screen = SC_FLY; g.live = true; pilot_button(); }
    else if ((dn & KEY_X) && !((g.place || hang.on || sn.on) && g.live)) { if (!g.live) g.screen = SC_FLY; g.live = true; if (g.jet.state == J_FLY && g.craft == V_PEREGRINE && !g.p.on) fighter_wheels(); else if (g.jet.state == J_FLY) { if (!ft.wheels) go_street(!g.street); } else if (g.p.on && g.p.y > 150 && luna_top(g.p.x, g.p.z) > 0) send_down(); else if (g.p.on && g.p.state != P_DRIVE && g.p.state != P_BOAT && g.p.state != P_SWIM && g.p.state != P_HANG && !whistle()) { g.p.say = "No one hears it"; g.p.sayt = 1.5f; } }
    else if (g.screen == SC_MENU) { if (dn & KEY_UP) g.sel = (g.sel + N_MENU - 1) % N_MENU; if (dn & KEY_DOWN) g.sel = (g.sel + 1) % N_MENU; if (dn & KEY_A) g.screen = g.sel; else if (dn & KEY_B) g.screen = SC_FLY; }
    else if (dn & KEY_L) { int d = 1; if (g.screen == SC_ABOUT) about_tab = (about_tab + d + 3) % 3; else g.screen = (g.screen + d + N_TURN) % N_TURN; }     // turn the page: the flight goes on above. R always belongs to the flight, so L goes round
    if (g.screen != SC_MENU) g.live = true; if (g.screen != was) { g.arm = false; save_now(); }
    if (!g.live) return; g.autop = false;          // it only flies itself behind the title
    if (g.screen == SC_MENU || was == SC_MENU) held = dn = 0; if (g.place) { place_step(dt, held, dn); return; } if (hang.on) { hang_step(dt, held, dn); return; } if (sn.on) { if (g.jet.state != J_FLY) jet_step(dt); snipe_step(dt, held, dn); return; }                                // the menu has the buttons; the jet holds its course
    keys_ = held; new_ = dn; if (g.p.on && g.p.state != P_DRIVE && g.p.state != P_BOAT && g.p.state != P_SWIM && g.p.state != P_HANG) { if (dn & KEY_A) jump(&g.p); if (dn & KEY_B) fold(&g.p); }
    int ix = !!(held & KEY_RIGHT) - !!(held & KEY_LEFT), iy = !!(held & KEY_DOWN) - !!(held & KEY_UP); float tx = ix, ty = iy;
    if (g.jet.state != J_FLY) { Jet *j = &g.jet; jet_step(dt); g.x = j->x; g.y = j->y; g.z = j->z; g.yaw = j->yaw; g.roll = j->roll; g.pitch = j->pitch; g.boost = j->boost; g.speed = 0; if (!g.p.on || g.mix > .99f) g.cam += wrapf(g.yaw - g.cam) * minf(1, dt * 2.5f); if (!g.p.on && j->state == J_PARKED) step_out(); if (g.p.on) pilot_step(dt, ix, -iy, held & KEY_B, held & KEY_R, dn & KEY_R); return; }
    if (g.craft == V_PEREGRINE) { fighter_step(dt, ix, iy, held, dn); return; } if (roll_down(dt, ix, iy, held)) return; bool field = field_in(g.x, g.z), hard = !g.craft && (held & KEY_R); float was_y = g.y;
    if (ix || iy) g.autop = g.has_way = false; if (iy) g.has_alt = false; float low = lowness(g.y);
    if (g.has_way) { float dx = g.wx - g.x, dz = g.wz - g.z; if (hypotf(dx, dz) < 22) g.has_way = false; else tx = clampf(wrapf(atan2f(dx, dz) - g.yaw) * 2, -1, 1); }
    else if (!ix && g.street) { int q = fl(g.yaw / (PI_F / 2) + .5f); float e = wrapf(q * (PI_F / 2) - g.yaw); int zn = zone(fl(g.x / AVE), fl(g.z / ST)); if (fabsf(e) < .2f && zn != Z_RIVER && zn != Z_FIELD && zn != Z_PARK) tx = clampf(e * 1.5f, -.25f, .25f); }          // let go nearly straight down a street and it settles straight. It never picks a street for him
    if (!iy && g.has_alt) ty = clampf((g.altT - g.y) / 22, -1.5f, 1);
    static const struct { float slow, more, turn, near, bank, nose, quick; } fly[3] = {{18, 55, .85f, .55f, .75f, .5f, 3}, {42, 58, .62f, .3f, .85f, .55f, 2.2f}, {26, 37, 1.55f, 1.05f, 1.15f, .85f, 5}}; int ci = g.craft == V_PENNANT ? 1 : g.craft == V_BULLBAT ? 2 : 0;
    g.boost = held & KEY_A ? 1 : 0; float want = (fly[ci].slow + g.throttle * fly[ci].more) * (g.boost ? 1.9f : held & KEY_B ? .4f : 1) * (1 - low * .3f), k = 1 - expf(-dt * fly[ci].quick); if (ci == 1) want = maxf(want, 40);
    g.glide = ci == 1 && (held & KEY_R); if (g.glide) { g.boost = 0; g.has_alt = false; g.speed = clampf(g.speed + (-sinf(g.pitch) * 34 - .6f - g.speed * g.speed * .00022f) * dt, 24, 205); } else g.speed += (want - g.speed) * k;        // engine off: a dive buys speed, a climb spends it
    g.roll += (tx * -fly[ci].bank * (hard ? 1.4f : 1) - g.roll) * k; g.pitch += (ty * fly[ci].nose - g.pitch) * k; g.yaw += tx * dt * (fly[ci].turn + low * fly[ci].near) * (hard ? 1.7f : 1); float up_ = sinf(g.pitch), on_ = 1, side_ = 0;
    if (ci == 2) { if ((dn & KEY_R) && g.roll_ == 0 && g.loop == 0) { if (ix) g.roll_ = ix * 1.0f; else if (g.y > 14) g.loop = 1; sfx(SFX_LAUNCH); }
        if (g.roll_ != 0) { float d = dt * 1.7f; side_ = g.roll_ > 0 ? 26 : -26; g.roll_ = fabsf(g.roll_) <= d ? 0 : g.roll_ - (g.roll_ > 0 ? d : -d); } if (g.loop > 0) { float a = (1 - g.loop) * 2 * PI_F; on_ = cosf(a); up_ = sinf(a) * .9f; g.speed = maxf(g.speed, 58); g.loop = maxf(0, g.loop - dt * .8f); g.has_alt = false; }
        if (g.pitch < -.32f && g.speed > 48 && g.loop == 0) g.dive += dt; else { if (g.dive > .55f && g.y < 42 && g.pitch > -.2f && g.boom <= 0) { g.boom = 1.6f; g.swell = 1; sfx(SFX_CRASH); music_note(1); g.dive = 0; } if (g.pitch > -.1f) g.dive = 0; } } g.boom = maxf(0, g.boom - dt);
    g.x += (sinf(g.yaw) * on_ * g.speed + cosf(g.yaw) * side_) * dt; g.z += (cosf(g.yaw) * on_ * g.speed - sinf(g.yaw) * side_) * dt; g.y = clampf(g.y + (up_ * g.speed - (g.glide ? 1 + maxf(0, 40 - g.speed) * .5f : 0)) * dt, field ? .45f + GEAR : minf(6, was_y + dt * 14), 219); if (field && g.y < 14) { float w_ = was_y - .45f - GEAR; g.y = maxf(g.y, was_y - (1.5f + w_ * 1.3f) * dt); wall_push(&g.x, &g.z, g.y, 5); }          // a cushion of air over the field
    if (g.y > 48 && !(g.has_alt && g.altT == 8)) g.street = false; else if (g.y < 24 && !g.has_alt && !iy && !field) { g.street = true; g.has_alt = true; g.altT = maxf(8, g.y); }
    g.M += (.2f + lowness(g.y) * .16f - g.M) * .06f; g.cam += (g.yaw - g.cam) * (1 - expf(-dt * 3.2f));
    if (g.y > 140) { float L = luna_top(g.x, g.z); if (L > 0) { float lo = 2 * g.luna.y - L - 5, hi = L + 5; if (g.y < hi && g.y > lo) g.y += g.y > g.luna.y ? minf(hi - g.y, dt * 95) : -minf(g.y - lo, dt * 95); } }        // over her or under her, not through
    if (g.y < 12) { float x = g.x, z = g.z; if (street_hit(&x, &z, 8, sinf(g.yaw) * g.speed, cosf(g.yaw) * g.speed) == 1) sfx(SFX_CRASH); }
    { float X, Z, w; if (deck_near(g.x, g.z, &X, &Z, &w) && fabsf(g.x - X) < w) { float dz = g.z - Z, pz = 10 - fabsf(dz); for (int k = -1; k < 2; k += 2) { float dx = g.x - X - k * 101, px = 8 - fabsf(dx); if (px <= 0 || pz <= 0 || g.y > 72) continue; if (px < pz) g.x += (dx < 0 ? -1 : 1) * minf(px, dt * 120); else g.z += (dz < 0 ? -1 : 1) * minf(pz, dt * 120); g.speed *= 1 - dt * .8f; }        // round the towers of the bridge,
        if (pz > 0 && g.y > 18 && g.y < 30) g.y += g.y > 23.5f ? minf(30 - g.y, dt * 95) : -minf(g.y - 18, dt * 95); } }                                         // and over the deck or under it
    int cx = fl(g.x / AVE), cz = fl(g.z / ST); for (int j = -1; j < 2; j++) { Cell *c = cell(cx, cz + j); for (int i = 0; i < c->n; i++) { Bld *b = &c->b[i]; float bx = b->x / 32.0f, bz = b->z / 32.0f, px = b->w / 32.0f + 5 - fabsf(g.x - bx), pz = b->d / 32.0f + 5 - fabsf(g.z - bz), py = b->h / 32.0f + 5 - g.y; if (px <= 0 || pz <= 0 || py <= 0) continue;
        if (py < 10 && py < minf(px, pz) + 6) { g.y += minf(py, dt * 95); continue; }
        if (px < pz) g.x += (g.x < bx ? -1 : 1) * minf(px, dt * 120); else g.z += (g.z < bz ? -1 : 1) * minf(pz, dt * 120);
        g.yaw += wrapf(card_of(g.yaw, px < pz) - g.yaw) * minf(1, dt * 2); g.speed *= 1 - dt * .8f; } }
    static float ax, az, held_; if (hypotf(g.x - ax, g.z - az) > 5) { ax = g.x; az = g.z; held_ = 0; } else if ((held_ += dt) > .9f && g.speed > 12) { g.y = minf(219, g.y + dt * 48); g.has_alt = true; g.altT = minf(210, g.y + 10); g.street = false; }       // wedged between two towers: up and over
}

#ifdef PROBE
bool qa_in(float x, float y, float z, float r) { return blocked(x, y, z, r); }
int off_wall(void) {                                                // checked against the drawn building parts, not the boxes the throw used
    int X = U(g.p.ax), Y = U(g.p.ay), Z = U(g.p.az), cx = fl(g.p.ax / AVE), cz = fl(g.p.az / ST); for (int i = -1; i < 2; i++) for (int j = -1; j < 2; j++) { Cell *c = cell(cx + i, cz + j); for (int k = 0; k < c->n; k++) for (int q = 0; q < c->b[k].np; q++) { Part w = part_of(&c->b[k], q), *b = &w; if (Y < b->y0 || Y > b->y1) continue; int a = b->a + (b->c - b->a) * (Y - b->y0) / (b->y1 - b->y0), d = b->b + (b->d - b->b) * (Y - b->y0) / (b->y1 - b->y0), ex = abs(X - b->x) - a, ez = abs(Z - b->z) - d, e = ex > ez ? ex : ez; if (e > -20 && e < 20) return 0; } } return 1; }
int car_stuck(void) { Ride *r = &g.ride; for (int i = 0; i < 3; i++) { const float *k = kinds[r->kind].ring; float X = r->x + sinf(r->yaw) * k[i], Z = r->z + cosf(r->yaw) * k[i]; if (wall_push(&X, &Z, r->y, kinds[r->kind].r - .65f) || zone(fl(X / AVE), fl(Z / ST)) == Z_RIVER) return 1; } return 0; }
int robot; void probe(int cmd, float x, float y, float z, float yaw) {
    if (cmd == 20) { extern uint32_t luck; robot = (int)x; if (y > 0) luck = (uint32_t)y * 7919; return; }
    if (cmd == 18) { g.mode = (int)x; return; } if (cmd == 19) { trk.at = x; trk.race = 0; moto_spot(x + trk.n, y, &rd.x, &rd.z, &rd.yaw); rd.y = place_h(rd.x, rd.z); rd.f = z; g.p.cam = rd.yaw; return; }
    if (hang.on && cmd != 21 && cmd != 9 && cmd != 15 && cmd != 18) { extern void hang_out(void); hang_out(); }
    if (g.place && (cmd == 1 || cmd == 10 || cmd == 3 || cmd == 5 || cmd == 7 || cmd == 8 || cmd == 14 || cmd == 15 || cmd == 16)) { extern void place_leave(void); place_leave(); shut.on = false; }
    if (cmd == 21 && x == 6) { night_begin(true); hang_rescue("Home"); return; }
    if (cmd == 21) { extern void night_probe(int, float); night_probe((int)x, y); return; }
    if (cmd == 16) { sn.on = 0; best[0].combo = (1 << (int)x) - 1; Spot s; g.z = g.p.z = 700; if (snipe_nest(&s)) { probe(3, s.x + 1, s.y + .1f, s.z - z, s.yaw); g.p.state = P_GROUND; if (y > 0) snipe_open(); } return; } if (cmd == 17) { Person p; snipe_mark(&p); sn.ax = p.x + yaw; sn.az = p.z + x; sn.zoom = (int)y; return; }
    if (cmd == 15) { if (hang.on != 2) { probe(8, 0, 0, 0, 0); hang_enter(); hang.z = -57; return; } hang.x = g.p.x = x; hang.z = g.p.z = z; g.p.yaw = g.p.cam = yaw; hang.cx = x - sinf(yaw) * 10; hang.cz = z - cosf(yaw) * 10; return; }
    if (cmd == 23) { extern int bbot; if (x < 0) { bbot = (int)y; return; } if (x == 9) { probe(3, 725 + y, DOCK_Y, dock_z(z) + yaw, 0); return; } probe(3, 730, DOCK_Y, DOCK_Z, 0); g.p.state = P_GROUND; boat_in((int)x); if (y) { bt.x = y; bt.z = z; bt.yaw = g.p.cam = yaw; bt.y = 1; } return; }          // aboard boat x, out at y, z
    if (cmd == 22) { if (x == 0) { probe(3, BAY_X - 4, .45f, BAY_Z + 9, 1.2f); g.p.state = P_GROUND; } else if (x == 1) { probe(22, 0, 0, 0, 0); fighter_in(); } else if (x == 6) { g.yaw = g.cam = y / 1000; } else if (x == 5) { extern int fbot; fbot = (int)y; } else if (x == 4) { probe(22, 1, 0, 0, 0); g.x = RUN_X; g.z = 1015; g.yaw = g.cam = yaw; } else { probe(22, 1, 0, 0, 0); ft.ground = false; ft.gear = x == 3; g.x = RUN_X + yaw; g.y = y; g.z = z; g.yaw = g.cam = 0; g.speed = x == 3 ? 70 : 110; } return; }
    if (cmd == 13) { g.x = x; g.y = y; g.z = z; g.yaw = yaw; g.has_alt = false; return; } if (cmd == 14) { cars[0] = (Car){.on = true, .ave = fl(g.ride.x / AVE + .5f), .dir = 1, .lane = 1, .z = g.ride.z + x, .v = 12}; return; }
    if (cmd == 11 || cmd == 12) goto in;
    g.screen = SC_FLY; g.live = true; g.autop = g.has_way = false; g.jet.state = J_FLY; g.craft = 0; hang.on = 0; g.p.on = false; g.mix = 0; g.x = x; g.y = y; g.z = z; g.yaw = g.cam = yaw; g.speed = 20; g.has_alt = true; g.altT = y; g.street = y < 24;
    if (cmd == 6 || cmd == 7) { int k = (int)x; float X, Z; if (y > 0) g.fleet[k].found = true; fleet_at_(k, 640, &X, &Z); probe(3, X, 0, Z, 0); g.fleet[k].away = false; fleet_use(k == g.ride.kind ? !k : k); fleet_use(k); g.fleet[k].away = cmd == 7; g.p.x = g.ride.x + sinf(g.ride.yaw + z) * 12; g.p.z = g.ride.z + cosf(g.ride.yaw + z) * 12; g.p.y = g.ride.y + .5f; g.p.yaw = g.p.cam = g.ride.yaw + z + PI_F; if (cmd == 7) { if (kinds[k].f & K_PLANE) { g.p.on = false; plane_in(); } else car_in(); } return; }
    if (cmd == 10) { g.ride.in = false; probe(3, doors[(int)x].dx - ((int)x != 2), 0, doors[(int)x].z - ((int)x == 2), 0); pk.shut = 0; g.p.state = P_GROUND; door_enter((int)x); if (y > 0) best[1].spare = y; return; }
in: if (cmd == 11) { place_button(); return; }
    if (cmd == 12) { rd.x = x; rd.z = y; rd.yaw = yaw; rd.f = z; rd.y = place_h(x, y); rd.state = R_GROUND; rd.on = true; g.p.cam = yaw; return; }
    if (cmd == 8) { if (x != 0) { g.luna.a = x / 10; luna_step(0); x = 0; } probe(3, g.luna.x - g.luna.s * 20, 215, g.luna.z - g.luna.c * 20, g.luna.yaw); for (int k = 0; k < N_VEH; k++) g.fleet[k].found = true; return; }
    if (cmd == 9) { probe(1, g.luna.x - g.luna.s * x, y, g.luna.z - g.luna.c * x, g.luna.yaw); return; }
    if (cmd == 4 || cmd == 5) { probe(3, x - cosf(yaw) * (cmd == 4 ? 14 : 4), 0, z + sinf(yaw) * (cmd == 4 ? 14 : 4), yaw); fleet_use(0); g.ride = (Ride){.x = x, .y = .45f, .z = z, .yaw = yaw}; if (cmd == 5) car_in(); return; }
    if (cmd < 11) sn.on = 0;
    if (cmd == 3) { Jet *j = &g.jet; j->to = spot(x, 95, z + 160, yaw, true); j->x = j->to.x; j->z = j->to.z; j->y = j->to.y + GEAR; j->yaw = j->to.yaw; j->state = J_PARKED; j->gear = true; step_out(); g.p.x = x; g.p.y = y; g.p.z = z; g.p.vy = 0; g.p.yaw = g.p.cam = yaw; g.mix = 1; }
    if (cmd == 2) { g.y = 200; Spot s = spot(x, 95, z, yaw, false); Jet *j = &g.jet; j->to = s; j->x = s.x; j->z = s.z; j->y = s.y + GEAR; j->yaw = s.yaw; j->state = J_PARKED; j->gear = true; g.x = j->x; g.y = j->y; g.z = j->z; step_out(); g.mix = 1; }
}
#endif
