// The Dorhawk on the road: grip and slides, walls, traffic, the kerb it waits at. The model is concept/car.js.
#include "game.h"
#define ROAD_Y .45f
#define FAR_AWAY 200.0f                                             // further than this when he lands, and it comes to wait for him
static const float ring[3] = {-4.3f, -.4f, 3.4f};                   // three circles down its length
static float mn(float a, float b) { return a < b ? a : b; }
static float mx(float a, float b) { return a > b ? a : b; }

static bool room(float x, float z, float yaw) { float s = sinf(yaw), c = cosf(yaw); for (int i = 0; i < 3; i++) { float X = x + s * ring[i], Z = z + c * ring[i], a = X, b = Z; if (zone(fl(X / AVE), fl(Z / ST)) == Z_RIVER || wall_push(&a, &b, ROAD_Y, 2.2f)) return false; } return true; }
// a kerb a short walk from x, z: outside the lanes, mid-block, never where the jet stands
void car_park(float x, float z) {
    Ride *r = &g.ride; float bd = 1e9f; *r = (Ride){.x = x + 24, .y = ROAD_Y, .z = z}; Spot *to = &g.jet.to; bool jet = g.jet.state != J_FLY;
    for (int i = -1; i < 3; i++) for (int j = -2; j < 3; j++) for (int d = -1; d < 2; d += 2) { int a = fl(x / AVE) + i; if (a < -6 || a > 6) continue; float X = a * AVE + d * 10.4f, Z = (fl(z / ST) + j + .5f) * ST, D = fabsf(hypotf(X - x, Z - z) - 52); if (jet && hypotf(X - to->x, Z - to->z) < 24) continue; if (D < bd && room(X, Z, 0)) { bd = D; r->x = X; r->z = Z; r->yaw = d > 0 ? 0 : PI_F; } }
    if (bd > 1e8f) for (int k = 0; k < 24; k++) { float a = k * .785f, q = 22 + (k >> 3) * 14, X = x + sinf(a) * q, Z = z + cosf(a) * q; if (room(X, Z, 0)) { r->x = X; r->z = Z; break; } }       // across the river there are no avenues
}
void car_wait(float x, float z) { if (hypotf(g.ride.x - x, g.ride.z - z) > FAR_AWAY) car_park(x, z); }

// where a point is on the car: across, along, and the height of the body there (0 when off it)
static bool off(float x, float z) { return fabsf(x - g.ride.x) > 12 || fabsf(z - g.ride.z) > 12; }              // cheap, and nearly always true
static void local(float x, float z, float *a, float *b) { const Ride *r = &g.ride; float s = sinf(r->yaw), c = cosf(r->yaw), dx = x - r->x, dz = z - r->z; *a = dx * c - dz * s; *b = dx * s + dz * c; }
bool car_near(float x, float y, float z) { float a, b; if (off(x, z)) return false; local(x, z, &a, &b); a = mx(fabsf(a) - 1.95f, 0); b = mx(fabsf(b + .5f) - 5.6f, 0); return a * a + b * b < 4.6f * 4.6f && fabsf(y - g.ride.y) < 5; }
float car_roof(float x, float z) { float a, b; if (off(x, z)) return 0; local(x, z, &a, &b); if (fabsf(a) > 2.1f || b < -6.2f || b > 5.3f) return 0; return g.ride.y + (fabsf(a) < .9f && b < .3f && b > -3 ? 2.45f : fabsf(b + .5f) > 4.6f ? 1.2f : 1.7f); }
void car_push(float *x, float *z) {                                 // a man on foot, out by the nearest side
    float a, b; if (off(*x, *z)) return; local(*x, *z, &a, &b); float side = 2.4f - fabsf(a), nose = 5.6f - b, tail = b + 6.5f; if (side <= 0 || nose <= 0 || tail <= 0) return;
    if (side < nose && side < tail) a += a < 0 ? -side : side; else if (nose < tail) b += nose; else b -= tail; float s = sinf(g.ride.yaw), c = cosf(g.ride.yaw); *x = g.ride.x + a * c + b * s; *z = g.ride.z - a * s + b * c;
}

void car_in(void) { Ride *r = &g.ride; Pilot *p = &g.p; r->in = true; r->stop = false; r->vx = r->vz = r->slip = 0; r->steer = 0; p->state = P_DRIVE; p->ride = p->swings = 0; p->flip = 0; p->vy = 0; p->say = 0; p->sayt = 0; p->line = 0; rope.state = 0; sfx(SFX_DOOR); }
static void car_out(void) {
    Ride *r = &g.ride; Pilot *p = &g.p; float s = sinf(r->yaw), c = cosf(r->yaw), X = r->x, Z = r->z, Y = r->y + 2.6f; r->in = r->stop = false; r->vx = r->vz = 0;                                          // the driver's side first, then the other, then the roof
    for (int k = 0; k < 4; k++) { float d = k & 1 ? 3.3f : -3.3f, l = k < 2 ? .2f : -4, x = r->x + c * d + s * l, z = r->z - s * d + c * l, a = x, b = z, top; if (zone(fl(x / AVE), fl(z / ST)) == Z_RIVER || wall_push(&a, &b, ROAD_Y, .8f) || jet_push(&a, &b, ROAD_Y, .5f, 99) || car_at(x, z, .6f, &top)) continue; X = x; Z = z; Y = ROAD_Y; break; }
    p->x = p->sx = X; p->z = p->sz = Z; p->y = Y; p->sy = ROAD_Y; p->vx = p->vz = p->vy = 0; p->yaw = r->yaw; p->state = Y > ROAD_Y ? P_AIR : P_GROUND; p->pose = POSE_IDLE; p->by = 1; p->bx = p->bz = 0; sfx(SFX_DOOR);
}
void car_button(void) { g.ride.stop = !g.ride.stop; }              // brakes to a stand, then he gets out

static float knock;                                                 // the hardest hit this frame
static void bump(Ride *r, float dx, float dz, float at, float turn) {                                     // pushed by dx, dz at a circle: move, turn about the middle, lose the speed into the wall
    float D = sqrtf(dx * dx + dz * dz), s = sinf(r->yaw), c = cosf(r->yaw); if (D < .001f) return; float nx = dx / D, nz = dz / D, v = r->vx * nx + r->vz * nz; r->x += dx; r->z += dz; r->yaw += clampf((dx * c - dz * s) * at / (at * at + 9) * turn, -.12f, .12f);
    if (v < 0) { if (-v > knock) knock = -v; r->vx -= nx * v * 1.18f; r->vz -= nz * v * 1.18f; r->vx *= .985f; r->vz *= .985f; }
}
static void collide(Ride *r) {
    uint32_t close = 0; int rx = U(r->x), rz = U(r->z); for (int k = 0; k < N_CAR; k++) if (cars[k].on && abs(U(cars[k].z) - rz) < U(16) && abs(cars[k].ave * U(AVE) - rx) < U(18)) close |= 1u << k;
    for (int i = 0; i < 3; i++) { float s = sinf(r->yaw), c = cosf(r->yaw), X = r->x + s * ring[i], Z = r->z + c * ring[i], x = X, z = Z;
        if (wall_push(&x, &z, r->y, 1.85f)) bump(r, x - X, z - Z, ring[i], 1); X = x = r->x + s * ring[i]; Z = z = r->z + c * ring[i];
        if (jet_push(&x, &z, r->y, 1.7f, 99)) bump(r, x - X, z - Z, ring[i], 1); X = r->x + s * ring[i]; Z = r->z + c * ring[i];
        int q = fl(X / AVE), w = zone(q, fl(Z / ST)); if (w == Z_RIVER) { float a = q < 0 ? -700 : 700, b = q < 0 ? -1100 : 1100; bump(r, fabsf(X - a) < fabsf(X - b) ? a - X : b - X, 0, ring[i], 1); }                     // the embankment
        for (int k = 0; k < N_CAR; k++) { Car *o = &cars[k]; if (!(close >> k & 1)) continue; const CarShape *q_ = &car_shape[o->type]; X = r->x + s * ring[i]; Z = r->z + c * ring[i]; float dx = X - car_x(o), dz = Z - o->z, px = q_->W / 32.0f + 1.8f - fabsf(dx), pz = q_->L / 32.0f + 1.8f - fabsf(dz); if (px <= 0 || pz <= 0) continue;
            float was = knock; if (px < pz) bump(r, dx < 0 ? -px : px, 0, ring[i], .7f); else { float v = r->vz * o->dir; o->z -= (dz < 0 ? -pz : pz) * .5f; bump(r, 0, (dz < 0 ? -pz : pz) * .5f, ring[i], .7f); o->v = dz * o->dir < 0 ? mx(o->v, clampf(v * .85f, 0, 40)) : 0; r->vz += o->dir * o->v * .15f; } if (knock > 6 && knock > was) { o->wait = -2; sfx(SFX_HORN + o->type); } } }
}
void drive_step(float dt, int ix, bool gas, bool brake, bool slide, bool horn) {
    Ride *r = &g.ride; Pilot *p = &g.p; float s = sinf(r->yaw), c = cosf(r->yaw), f = r->vx * s + r->vz * c, l = r->vx * c - r->vz * s, top = 38 + g.throttle * 60, f0 = f; if (r->stop) { gas = slide = false; brake = true; }
    if (gas && f < top) f += (f < 0 ? 60 : 36 * (1.12f - f / top)) * dt; else if (!gas || f > top) f -= clampf(f, -1, 1) * mn(fabsf(f), (3 + fabsf(f) * .22f) * dt);
    if (brake) { if (f > .5f) f = mx(0, f - 62 * dt); else if (r->stop) f = 0; else f = mx(-15, f - 20 * dt); } if (slide && fabsf(f) > 1) f -= clampf(f, -1, 1) * 11 * dt;
    r->steer += (ix - r->steer) * mn(1, dt * (ix ? 6 : 9)); float lock = clampf(f / 13, -1, 1) * (2.0f - .85f * clampf(fabsf(f) / 70, 0, 1)) * (slide ? 1.5f : 1); r->yaw = wrapf(r->yaw + r->steer * lock * dt);
    if (!ix && !slide && fabsf(f) > 8) { float a = wrapf(fl(r->yaw / (PI_F / 2) + .5f) * (PI_F / 2) - r->yaw); if (fabsf(a) < .34f) r->yaw += a * mn(1, dt * 2.6f); }                       // hands off, it runs straight down the street
    // the body turned under it: work out the new sideways speed, and let the tyres eat it
    s = sinf(r->yaw); c = cosf(r->yaw); { float os = sinf(r->yaw - r->steer * lock * dt), oc = cosf(r->yaw - r->steer * lock * dt), vx = os * f + oc * l, vz = oc * f - os * l; float nf = vx * s + vz * c; l = vx * c - vz * s; f = nf; }
    float hold = slide ? 1.5f : fabsf(l) > 9 ? 3.6f : 8; float k = expf(-hold * dt), lost = fabsf(l) * (1 - k); l *= k; if (gas) f += lost * .45f; r->vx = s * f + c * l; r->vz = c * f - s * l; r->x += r->vx * dt; r->z += r->vz * dt; r->f = f; r->slip = l;
    knock = 0; collide(r); if (knock > 0 && ix && gas && fabsf(f) < 14) r->yaw += ix * 1.3f * dt;                 // nose to a wall: steering walks it round
    r->ding = mx(0, r->ding - dt); r->shake *= 1 - mn(1, dt * 6); if (knock > 7 && r->ding <= 0) { r->ding = .35f; r->shake = mn(1, knock / 40); sfx(SFX_CRASH); }
    r->y = zone(fl(r->x / AVE), fl(r->z / ST)) == Z_PARK ? .7f : ROAD_Y; if (horn) { r->honk = 1.2f; sfx(SFX_HORN + 3); } r->honk = mx(0, r->honk - dt);
    float roll = clampf(r->steer * f * .0022f + l * .006f, -.13f, .13f), pitch = clampf((f - f0) / mx(dt, .01f) * .0011f, -.06f, .05f); r->rv += ((roll - r->roll) * 90 - r->rv * 11) * dt; r->roll += r->rv * dt; r->pitch += (pitch - r->pitch) * mn(1, dt * 7); r->wheel += f * dt * 1.4f; if (fabsf(r->wheel) > 600) r->wheel = 0;
    // rubber: a trail from the back wheels while they slide
    r->rub = fabsf(l) > 6 || (slide && fabsf(f) > 12) || (brake && f > 24); r->squeal = mx(0, r->squeal - dt); if (r->rub && r->squeal <= 0 && fabsf(l) > 7) { r->squeal = .5f; sfx(SFX_SKID); }
    r->mt += dt; if (r->mt > .05f) { r->mt = 0; Mark *m = &r->mark[r->mi = (r->mi + 1) % N_MARK]; m->on = r->rub; m->x = r->x - s * 2.7f; m->z = r->z - c * 2.7f; m->c = c; m->s = s; }
    p->x = r->x; p->z = r->z; p->y = r->y; p->vx = r->vx; p->vz = r->vz; p->yaw = r->yaw; p->ph = 0; p->pose = POSE_IDLE; p->sayt = 0; p->wet = 0; p->bank = r->roll;
    float look = r->yaw + (f < -3 ? 0 : clampf(atan2f(l, mx(f, 8)) * .55f, -.5f, .5f)) + r->steer * .1f; p->cam = wrapf(p->cam + wrapf(look - p->cam) * mn(1, dt * 4.2f));
    if (r->stop && fabsf(f) < 1.5f && fabsf(l) < 2) car_out();
}
