// On the road: grip and slides, walls, traffic, the kerb a car waits at. What differs between the cars is in the table in fleet.c.
#pragma GCC optimize("Os")
#include "game.h"
#define ROAD_Y .45f
#define FAR_AWAY 200.0f                                             // further than this when he lands, and it comes to wait for him
#define KD (&kinds[g.ride.kind])                                    // three circles down its length are what hits things
static float mn(float a, float b) { return a < b ? a : b; }
static float mx(float a, float b) { return a > b ? a : b; }

static bool room(float x, float z, float yaw) { const float *ring = KD->ring; float s = sinf(yaw), c = cosf(yaw); for (int i = 0; i < 3; i++) { float X = x + s * ring[i], Z = z + c * ring[i], a = X, b = Z; if (shore(X) > -KD->r || wall_push(&a, &b, ROAD_Y, KD->r + .35f)) return false; } return true; }
// a kerb a short walk from x, z: outside the lanes, mid-block, never where the jet stands
void car_park(float x, float z) {
    Ride *r = &g.ride; float bd = 1e9f; *r = (Ride){.kind = r->kind, .come = r->come, .ct = r->ct, .x = x + 24, .y = ROAD_Y, .z = z}; Spot *to = &g.jet.to; bool jet = g.jet.state != J_FLY, air = KD->f & K_AIR; g.fleet[r->kind].away = true;
    if (!air) for (int i = -1; i < 3; i++) for (int j = -2; j < 3; j++) for (int d = -1; d < 2; d += 2) { int a = fl(x / AVE) + i; if (a < -6 || a > 6) continue; float X = a * AVE + d * 10.4f, Z = (fl(z / ST) + j + .5f) * ST, D = fabsf(hypotf(X - x, Z - z) - 52); if (jet && hypotf(X - to->x, Z - to->z) < 24) continue; if (D < bd && room(X, Z, 0)) { bd = D; r->x = X; r->z = Z; r->yaw = d > 0 ? 0 : PI_F; } }
    if (bd > 1e8f) for (int k = 0; k < 24; k++) { float a = k * .785f, q = 22 + (k >> 3) * 14, X = x + sinf(a) * q, Z = z + cosf(a) * q; if (room(X, Z, 0)) { r->x = X; r->z = Z; break; } }       // across the river there are no avenues
}
void car_wait(float x, float z) { if (g.jet.to.luna) return; float X, Z; fleet_at_(g.mine, z, &X, &Z); if (!g.order && hypotf(X - x, Z - z) <= FAR_AWAY) return; g.order = false; fleet_use(g.mine); car_park(x, z); }      // the one he chose on Luna, or the Dorhawk

// where a point is on the car: across, along, and the height of the body there (0 when off it)
static bool off(float x, float z) { return fabsf(x - g.ride.x) > 12 || fabsf(z - g.ride.z) > 12; }              // cheap, and nearly always true
static void local(float x, float z, float *a, float *b) { const Ride *r = &g.ride; float s = sinf(r->yaw), c = cosf(r->yaw), dx = x - r->x, dz = z - r->z; *a = dx * c - dz * s; *b = dx * s + dz * c; }
bool car_near(float x, float y, float z) { float a, b; if (off(x, z)) return false; local(x, z, &a, &b); const Kind *k = KD; a = mx(fabsf(a) - k->w + .45f, 0); b = mx(fabsf(b - (k->nose - k->tail) / 2) - (k->nose + k->tail) / 2 + .45f, 0); return a * a + b * b < 4.6f * 4.6f && fabsf(y - g.ride.y) < 5; }
float car_roof(float x, float z) { float a, b; if (off(x, z)) return 0; local(x, z, &a, &b); const Kind *k = KD; for (int i = 0; i < 3; i++) if (fabsf(a) < k->roof[i].w && b > k->roof[i].a && b < k->roof[i].b) return g.ride.y + k->roof[i].h; return 0; }
void car_push(float *x, float *z) {                                 // a man on foot, out by the nearest side
    float a, b; if (off(*x, *z)) return; local(*x, *z, &a, &b); float side = KD->w - fabsf(a), nose = KD->nose - b, tail = b + KD->tail; if (side <= 0 || nose <= 0 || tail <= 0) return;
    if (side < nose && side < tail) a += a < 0 ? -side : side; else if (nose < tail) b += nose; else b -= tail; float s = sinf(g.ride.yaw), c = cosf(g.ride.yaw); *x = g.ride.x + a * c + b * s; *z = g.ride.z - a * s + b * c;
}

void car_in(void) { Ride *r = &g.ride; Pilot *p = &g.p; g.fleet[r->kind].away = true; r->come = 0; r->spin = r->wind = 0; r->in = true; r->stop = false; r->vx = r->vz = r->slip = 0; r->steer = 0; p->state = P_DRIVE; p->ride = p->swings = 0; p->flip = 0; p->vy = 0; p->say = 0; p->sayt = 0; p->line = 0; p->hook = 0; rope.state = 0; sfx(SFX_DOOR); fleet_found(r->kind); }
void car_out(void) {
    Ride *r = &g.ride; Pilot *p = &g.p; float s = sinf(r->yaw), c = cosf(r->yaw), X = r->x, Z = r->z, G = r->y, Y = G + KD->roof[0].h + .2f, side = KD->w + .9f; bool air = KD->f & K_AIR; if (air) side = 3; r->in = r->stop = false; float wx = r->vx, wz = r->vz; r->vx = r->vz = r->vy = 0;                                          // the driver's side first, then the other, then the roof
    for (int k = 0; k < 4; k++) { float d = k & 1 ? side : -side, l = k < 2 ? .2f : -4, x = r->x + c * d + s * l, z = r->z - s * d + c * l, a = x, b = z, top; if ((!air && shore(x) > -.8f) || wall_push(&a, &b, G, .8f) || jet_push(&a, &b, G, .5f, 99) || (G < 3 && car_at(x, z, .6f, &top))) continue; X = x; Z = z; Y = G; break; }
    float f = land_y(X, Z, Y); p->x = X; p->z = Z; p->y = Y; if (f > 0) { p->sx = X; p->sz = Z; p->sy = f; } p->vx = p->vz = p->vy = 0; p->yaw = r->yaw; p->state = Y > f + .5f ? P_AIR : P_GROUND; if (air && p->state == P_AIR) { p->vx = wx; p->vz = wz; p->vy = 5; } p->pose = POSE_IDLE; p->by = 1; p->bx = p->bz = 0; sfx(SFX_DOOR);
}
void car_button(void) { if (g.ride.drop) return; if (KD->f & K_AIR) car_out(); else g.ride.stop = !g.ride.stop; }              // brakes to a stand, then he gets out

static float knock;                                                 // the hardest hit this frame
static void bump(Ride *r, float dx, float dz, float at, float turn) {                                     // pushed by dx, dz at a circle: move, turn about the middle, lose the speed into the wall
    float D = sqrtf(dx * dx + dz * dz), s = sinf(r->yaw), c = cosf(r->yaw); if (D < .001f) return; float nx = dx / D, nz = dz / D, v = r->vx * nx + r->vz * nz; r->x += dx; r->z += dz; r->yaw += clampf((dx * c - dz * s) * at / (at * at + 9) * turn, -.12f, .12f);
    if (v < 0) { if (-v > knock) knock = -v; r->vx -= nx * v * 1.18f; r->vz -= nz * v * 1.18f; r->vx *= .985f; r->vz *= .985f; }
}
static void collide(Ride *r) {
    const Kind *K = KD; const float *ring = K->ring; float slim = K->r - 1.85f;
    uint32_t close = 0; int rx = U(r->x), rz = U(r->z); for (int k = 0; k < N_CAR; k++) if (r->hy < 2.4f && cars[k].on && cars[k].hop <= 0 && abs(U(cars[k].z) - rz) < U(16) && abs(cars[k].ave * U(AVE) - rx) < U(18)) close |= 1u << k;
    for (int i = 0; i < 3; i++) { float s = sinf(r->yaw), c = cosf(r->yaw), X = r->x + s * ring[i], Z = r->z + c * ring[i], x = X, z = Z;
        if (wall_push(&x, &z, r->y, K->r)) bump(r, x - X, z - Z, ring[i], 1); X = x = r->x + s * ring[i]; Z = z = r->z + c * ring[i];
        if (jet_push(&x, &z, r->y, 1.7f + slim, 99)) bump(r, x - X, z - Z, ring[i], 1); X = r->x + s * ring[i]; Z = r->z + c * ring[i];
        if (r->y < 9 && r->hy < 5) { x = X; z = Z; int h = street_hit(&x, &z, K->r, r->vx, r->vz); if (h == 1) { float k = 1 - .07f / K->mass; r->vx *= k; r->vz *= k; r->shake = mx(r->shake, .3f); sfx(SFX_CRASH); } else if (h == 2) bump(r, x - X, z - Z, ring[i], 1); X = r->x + s * ring[i]; Z = r->z + c * ring[i]; }        // posts and carts go over
        { float w = shore(X) + K->r; if (w > 0) bump(r, (X < 0 ? w : -w) * (fabsf(X) > 900 ? -1 : 1), 0, ring[i], 1); }                     // the embankment
        for (int k = 0; k < N_CAR; k++) { Car *o = &cars[k]; if (!(close >> k & 1)) continue; const CarShape *q_ = &car_shape[o->type]; X = r->x + s * ring[i]; Z = r->z + c * ring[i]; float dx = X - car_x(o), dz = Z - o->z, px = q_->W / 32.0f + 1.8f + slim - fabsf(dx), pz = q_->L / 32.0f + 1.8f + slim - fabsf(dz); if (px <= 0 || pz <= 0) continue;
            if (K->f & K_NITRO && i == 2 && (r->boost > 0 || fabsf(r->f) > 55)) { o->hop = 1; o->v = 0; o->off = 0; o->shove = 0; r->vx *= .96f; r->vz *= .96f; r->shake = .3f; sfx(SFX_CRASH); close &= ~(1u << k); continue; }                    // up the jaw and over the back
            if (K->f & K_RAM) { float v = hypotf(r->vx, r->vz), side = fabsf(dx) > .3f ? (dx < 0 ? 1 : -1) : o->lane ? o->dir : -o->dir, c0 = car_x(o) - o->ave * AVE; if (fabsf(c0 + side * px) > 12.2f) { o->z -= (dz < 0 ? -pz : pz); o->v = 0; r->vx *= .97f; r->vz *= .97f; } else { o->off += side * px; o->shove = side * clampf(v * .5f, 4, 18); o->v *= .5f; } r->vx *= 1 - .4f / K->mass; r->vz *= 1 - .4f / K->mass; if (v > 5 && o->wait > -1) { o->wait = -2; r->shake = .3f; sfx(SFX_CRASH); } continue; }      // the plough: they go aside, it hardly slows
            float was = knock; if (px < pz) bump(r, dx < 0 ? -px : px, 0, ring[i], .7f); else { float v = r->vz * o->dir; o->z -= (dz < 0 ? -pz : pz) * .5f; bump(r, 0, (dz < 0 ? -pz : pz) * .5f, ring[i], .7f); o->v = dz * o->dir < 0 ? mx(o->v, clampf(v * .85f, 0, 40)) : 0; r->vz += o->dir * o->v * .15f * 1.4f / K->mass; } if (knock > 6 && knock > was) { o->wait = -2; sfx(SFX_HORN + o->type); } } }
}
void car_move(float dt, int ix, bool gas, bool brake, bool slide) {
    Ride *r = &g.ride; const Kind *k_ = KD; float s = sinf(r->yaw), c = cosf(r->yaw), f = r->vx * s + r->vz * c, l = r->vx * c - r->vz * s, top = k_->top * (.388f + .612f * g.throttle), f0 = f; if (r->boost > 0) top = k_->top * 1.3f; if (r->come) top = 34; if (r->stop) { gas = slide = false; brake = true; }
    if (gas && f < top) f += (f < 0 ? 60 : k_->pull * (r->boost > 0 ? 2.2f : 1) * (1.12f - f / top)) * dt; else if (!gas || f > top) f -= clampf(f, -1, 1) * mn(fabsf(f), (3 + fabsf(f) * .22f) * dt);
    float ice = g.snow ? .5f : 1; if (brake) { if (f > .5f) f = mx(0, f - k_->brake * (.4f + .6f * ice) * dt); else if (r->stop) f = 0; else f = mx(-15, f - 20 * dt); } if (slide && fabsf(f) > 1) f -= clampf(f, -1, 1) * 11 * dt;
    r->steer += (ix - r->steer) * mn(1, dt * (ix ? 6 : 9)); float lock = clampf(f / 13, -1, 1) * k_->turn * (1 - .425f * clampf(fabsf(f) / 70, 0, 1)) * (slide ? 1.5f : 1); r->yaw = wrapf(r->yaw + r->steer * lock * dt);
    if (r->spin != 0) { float a = clampf(r->spin, -8.5f * dt, 8.5f * dt), b = clampf(f, -1, 1); r->spin = fabsf(r->spin - a) < .01f ? 0 : r->spin - a; r->yaw = wrapf(r->yaw + a); s = sinf(r->yaw); c = cosf(r->yaw); l = 0; r->vx = s * f; r->vz = c * f; ix = 0; (void)b; }                   // right round in its own length, the speed goes with it
    if (!ix && !slide && fabsf(f) > 8) { float a = wrapf(fl(r->yaw / (PI_F / 2) + .5f) * (PI_F / 2) - r->yaw); if (fabsf(a) < .34f) r->yaw += a * mn(1, dt * 2.6f); }                       // hands off, it runs straight down the street
    // the body turned under it: work out the new sideways speed, and let the tyres eat it
    s = sinf(r->yaw); c = cosf(r->yaw); { float os = sinf(r->yaw - r->steer * lock * dt), oc = cosf(r->yaw - r->steer * lock * dt), vx = os * f + oc * l, vz = oc * f - os * l; float nf = vx * s + vz * c; l = vx * c - vz * s; f = nf; }
    float hold = (slide ? 1.5f : fabsf(l) > 9 ? 3.6f : 8) * (r->heat > (night_has(UP_NITRO) ? 2 : 1) ? .5f : 1) * (r->hy > .4f ? .45f : 1) * ice; float k = expf(-hold * dt), lost = fabsf(l) * (1 - k); l *= k; if (gas) f += lost * .45f; r->vx = s * f + c * l; r->vz = c * f - s * l; r->x += r->vx * dt; r->z += r->vz * dt; r->f = f; r->slip = l;
    knock = 0; collide(r); if (knock > 0 && ix && gas && fabsf(f) < 14) r->yaw += ix * 1.3f * dt;                 // nose to a wall: steering walks it round
    { static float jam, jx, jz; if (!gas || hypotf(r->x - jx, r->z - jz) > 1.5f) { jam = 0; jx = r->x; jz = r->z; } else jam += dt; if (jam > .6f) for (int i = 1; i < 9; i++) { float a = 0; for (int e = -1; e < 2; e += 2) { float w = r->yaw + e * i * PI_F / 8, X = r->x + sinf(w) * 5, Z = r->z + cosf(w) * 5; if (room(X, Z, w)) { a = e; break; } } if (a) { r->yaw = wrapf(r->yaw + a * 2 * dt); r->x -= s * 2.5f * dt; r->z -= c * 2.5f * dt; break; } } }          // wedged with the power on: it backs off a little and comes round to the nearest way out
    r->ding = mx(0, r->ding - dt); r->shake *= 1 - mn(1, dt * 6); if (knock > 7 && r->ding <= 0) { r->ding = .35f; r->shake = mn(1, knock / 40); sfx(SFX_CRASH); }
    r->y = ROAD_Y + r->hy; r->honk = mx(0, r->honk - dt);
    float roll = clampf(r->steer * f * .0022f + l * .006f, -.13f, .13f), pitch = clampf((f - f0) / mx(dt, .01f) * .0011f, -.06f, .05f); r->rv += ((roll - r->roll) * 90 - r->rv * 11) * dt; r->roll += r->rv * dt; r->pitch += (pitch - r->pitch) * mn(1, dt * 7); r->wheel += f * dt * 1.4f; if (fabsf(r->wheel) > 600) r->wheel = 0;
    // rubber: a trail from the back wheels while they slide
    r->rub = r->hy > .3f ? false : fabsf(l) > 6 || (slide && fabsf(f) > 12) || (brake && f > 24); r->squeal = mx(0, r->squeal - dt); if (r->rub && r->squeal <= 0 && fabsf(l) > 7) { r->squeal = .5f; sfx(SFX_SKID); }
    r->mt += dt; if (r->mt > .05f) { r->mt = 0; Mark *m = &r->mark[r->mi = (r->mi + 1) % N_MARK]; m->on = r->rub; m->x = r->x - s * k_->mz; m->z = r->z - c * k_->mz; m->c = c; m->s = s; }
}
void drive_step(float dt, int ix, bool gas, bool brake, bool slide, bool horn) {
    Ride *r = &g.ride; Pilot *p = &g.p; const Kind *k = KD; static bool was; bool hit = slide && !was; was = slide; if (horn) { r->honk = 1.2f; sfx(SFX_HORN + (k->f & K_RAM ? 0 : 3)); }
    if (k->f & K_SPIN) { if (hit && r->spin == 0 && !r->stop) { float s = sinf(r->yaw), c = cosf(r->yaw), w[2]; for (int e = 0; e < 2; e++) { float d = e ? 9 : -9, X = r->x + c * d + s * 4, Z = r->z - s * d + c * 4, a = X, b = Z; w[e] = wall_push(&a, &b, r->y, 1.6f) ? 9 : 0; } w[1] += ix < 0 ? 2 : ix > 0 ? -2 : r->x * c - r->z * s > (fl(r->x / AVE + .5f) * AVE) * c - r->z * s ? 1 : -1; r->spin = w[1] > w[0] ? -PI_F : PI_F; sfx(SFX_SKID); } slide = false; }       // the way he steers, else towards the road, but never into a wall
    if (k->f & K_WING) {                                             // wings out: above three quarters of its speed it leaves the road and passes over the traffic
        float lim = k->top * (.388f + .612f * g.throttle) * .72f; bool up = slide && !r->stop && (r->hy > .3f ? r->f > lim * .72f : r->f > lim); r->wing += clampf((slide ? 1 : 0) - r->wing, -4 * dt, 4 * dt); if (up && r->hy < .1f) sfx(SFX_LAUNCH); r->vy += ((up ? clampf((5.4f - r->hy) * 3, -9, 11) : -22) - r->vy) * mn(1, dt * 4); r->hy += r->vy * dt; if (r->hy < 0) { if (r->vy < -9) { r->shake = .25f; sfx(SFX_DOOR); } r->hy = r->vy = 0; } slide = false; if (r->hy > .5f) brake = false; }
    if (k->f & K_NITRO) { slide = false; if (hit && r->heat <= (night_has(UP_NITRO) ? 2 : 1) && !r->stop) { r->boost = 1.3f; r->heat += 1; sfx(SFX_LAUNCH); } r->heat = mx(0, r->heat - dt * .2f); if ((r->boost -= dt) > 0) { gas = true; r->shake = mx(r->shake, .12f); } else r->boost = 0; }
    if (k->f & K_PING) {                                             // the click, the horn, and driving itself
        slide = false; if (hit && r->ping <= 2) { r->ping = 6; sfx(SFX_LINE); music_note(8); } r->ping = mx(0, r->ping - dt); if (horn) for (int i = 0; i < N_CAR; i++) { Car *o = &cars[i]; if (!o->on) continue; float a, b; local(car_x(o), o->z, &a, &b); if (b < 0 || b > 85 || fabsf(a) > 9) continue; float mid = car_x(o) - o->ave * AVE; o->shove = (mid > 0 ? 1 : -1) * 15; }
        if (ix || gas || brake || r->stop) g.has_way = false; if (g.has_way) { float D = hypotf(g.wx - r->x, g.wz - r->z), ox_ = r->x, oz_ = r->z; bool stop = false; steer_to(g.wx, g.wz, D < 60 && fabsf(g.wx - r->x) < 9, &ix, &gas, &brake); if (r->f > 44) gas = false; for (int i = 0; i < N_CAR; i++) { Car *o = &cars[i]; float a, b; if (!o->on || fabsf(o->z - r->z) > 34) continue; local(car_x(o), o->z, &a, &b); if (b > 0 && b < 15 + r->f * .4f && fabsf(a) < 3.6f) stop = true; } if (stop) { gas = false; brake = r->f > 1; }
            static float still; still = fabsf(r->f) < 2 && !stop ? still + dt : 0; if (D < 11 || (D < 22 && fabsf(wrapf(atan2f(g.wx - r->x, g.wz - r->z) - r->yaw)) > 1.3f) || still > 3 || (fabsf(g.wx) > 660)) { g.has_way = false; still = 0; p->say = D < 14 ? "Here we are" : "No way through"; p->sayt = 2; } (void)ox_; (void)oz_; } }
    if (k->f & K_THROW) { slide = false; if (hit && r->wind <= 0 && fabsf(r->f) < 4) { r->wind = .75f; sfx(SFX_LINE); } if (r->wind > 0) { gas = false; brake = r->f > .5f; ix = 0; r->shake = .25f; r->wind -= dt; if (r->wind <= 0) { float h = roof_near(r->x, r->z) + 14 - r->y; r->wind = 0; r->vx = r->vz = r->f = 0; car_out(); p->x = r->x - sinf(r->yaw) * 2; p->z = r->z - cosf(r->yaw) * 2; p->y = r->y + k->roof[0].h + 1; p->vy = sqrtf(64 * clampf(h, 45, 115)); p->state = P_AIR; p->swings = 1; p->flip = .85f; sfx(SFX_LAUNCH); return; } } }        // the tower winds up, and up he goes
    car_move(dt, ix, gas, brake, slide); float f = r->f, l = r->slip;
    if (k->f & K_WING && knock > 38) {                               // it stops dead, he does not: up, and into a glide
        float s = sinf(r->yaw), c = cosf(r->yaw); car_out(); p->x = r->x - s * 2; p->z = r->z - c * 2; p->y = r->y + 3; p->vx = -s * 5; p->vz = -c * 5; p->vy = 44; p->state = P_AIR; p->swings = 1; p->flip = .85f; p->say = "Thrown clear! A: open wings"; p->sayt = 2; r->hy = r->vy = 0; sfx(SFX_LAUNCH); return; }
    p->x = r->x; p->z = r->z; p->y = r->y; p->vx = r->vx; p->vz = r->vz; p->yaw = r->yaw; p->ph = 0; p->pose = POSE_IDLE; p->sayt = mx(0, p->sayt - dt); p->wet = 0; p->bank = r->roll;
    float look = r->yaw + (f < -3 ? 0 : clampf(atan2f(l, mx(f, 8)) * .55f, -.5f, .5f)) + r->steer * .1f; p->cam = wrapf(p->cam + wrapf(look - p->cam) * mn(1, dt * 4.2f));
    if (r->stop && fabsf(f) < 1.5f && fabsf(l) < 2) car_out();
}
