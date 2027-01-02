#pragma once
#include <nds.h>
#include <math.h>
#include <stdbool.h>
#include "art.h"
#define AVE 100
#define ST 50
#define LOOP 56
#define PI_F 3.14159265f
#define U(x) ((int)((x) * 32.0f))              // world units -> 1/32
enum { Z_FIELD = 9 }; enum { Z_RIVER, Z_BOROUGH, Z_PARK, Z_DOWNTOWN, Z_VILLAGE, Z_MIDTOWN, Z_UPTOWN };
enum { M_WALL, M_TRIM, M_LANTERN, M_GLASS = 7 };
typedef struct { int32_t x, z; int16_t a, b, c, d, y0, y1; uint8_t n, m; } Part;       // frustum, 1/32 units
typedef struct { int32_t x : 11, z : 11; uint32_t a : 10; uint32_t b : 10, c : 10, d : 10, m : 2; uint32_t y0 : 14, y1 : 14, n : 4; } Small;        // the same, packed: x and z counted from the middle of its building, glass kept as 3
typedef struct { int32_t x, z; int16_t w, d, h; uint8_t type, np; Small p[5]; } Bld;       // a landmark has more parts than five, but it is alone in its cell and runs on into the second's room
static inline Small *parts_of(const Bld *b) { return (Small *)((uintptr_t)b + __builtin_offsetof(Bld, p)); }
static inline Part part_of(const Bld *b, int k) { const Small *s = parts_of(b) + k; return (Part){b->x + s->x, b->z + s->z, s->a, s->b, s->c, s->d, s->y0, s->y1, s->n, s->m == 3 ? M_GLASS : s->m}; }
typedef struct { int cx, cz; uint32_t stamp; uint8_t n; Bld b[2]; } Cell;
typedef struct { float height, density, fog, rain; } Opts;
typedef struct { float x, y, z, yaw, pitch, roll; } Cam;
typedef struct { float x, y, z, yaw; bool pad, luna; } Spot;
enum { J_FLY, J_COMING, J_PARKED };
enum { P_GROUND, P_AIR, P_GLIDE, P_SWING, P_DRIVE, P_HANG, P_BOAT, P_SWIM };                              // hang: on a line under something that moves
#define ON_LINE(p) ((p)->state == P_SWING || (p)->state == P_HANG)
enum { V_DORHAWK, V_POORWILL, V_POTOO, V_HAWKMOTH, V_SWIFT, V_FROGMOUTH, V_OILBIRD, V_PENNANT, V_BULLBAT, N_VEH, M_LUNA = N_VEH, V_PEREGRINE, V_BOATS };        // the last lives at the airfield and is not one of the garage
enum { K_SPIN = 1, K_RAM = 2, K_THROW = 4, K_AIR = 8, K_COMES = 16, K_WING = 32, K_NITRO = 64, K_PING = 128, K_PLANE = 256 };
typedef struct { const char *name; float top, pull, brake, turn, mass, ring[3], r, w, nose, tail, mx, mz; struct { float a, b, w, h; } roof[3]; int f; float lift; } Kind;
typedef struct { float x, y, z, yaw; bool found, away; } Berth;                                       // away: not at home, he left it here
#define LUNA_V 9.0f
typedef struct { float a, x, y, z, yaw, s, c, v; } Luna;
enum { POSE_IDLE, POSE_RUN, POSE_JUMP = 9, POSE_FALL, POSE_LAND, POSE_CALL, POSE_TREAD, POSE_CRAWL, POSE_CRAWL2, POSE_RIG, POSE_GLIDE };
typedef struct { int state; float x, y, z, yaw, roll, pitch, boost; bool gear; float t, a, b, c, top; float fx, fy, fz; Spot to; } Jet;
typedef struct { bool on; int state, pose; float x, y, z, vx, vy, vz, yaw, cam, ph, bank, coy, land, call, wet, cd, up, tl, gs, sink; float sx, sy, sz; int ride, said; float sayt; const char *say; float ax, ay, az, vx_, vz_, len, want, line, again, miss, hung; int side, swings, rig; bool xwall, aboard; int hook; float bx, by, bz, ux, uy, uz, flip, up_; bool cue, clean, haul; int flow; float dash, gy, stood; } Pilot;             // b: which way his body points, sprung; u: how fast that turns
#define ROPE 10
typedef struct { int state; float t; int n[ROPE][3], o[ROPE][3]; } Rope;                              // 0 none, 1 held, 2 let go and falling. Beads in 1/256 units
extern Rope rope;      // a: where the line holds. v_: the pivot he turns about
#define N_MARK 26
typedef struct { float x, z, s, c; bool on; } Mark;
typedef struct { bool in, stop, rub; int kind, come; bool drop; int ave; float chute; float ct, lost, spin, wind, wing, hy, boost, heat, ping, vy, x, y, z, yaw, vx, vz, f, slip, steer, roll, rv, pitch, wheel, shake, ding, honk, squeal, mt; int mi; Mark mark[N_MARK]; } Ride;       // the vehicle nearest to him
typedef struct { bool on; int8_t ave, dir; uint8_t type, lane, cop; float z, v, wait, off, shove, hop; } Car;
typedef struct { float x, z, yaw, near; int type, id, frame; float y, fall; } Person;
#define N_CAR 26
#define N_FOLK 48
enum { SFX_HORN, SFX_COO = 8, SFX_STEAM, SFX_LINE, SFX_LAUNCH, SFX_DOOR, SFX_CRASH, SFX_SKID };
enum { SC_FLY, SC_SYNTH, SC_SEQ, SC_ALBUM, SC_SCORE, SC_TUNE, SC_ABOUT, SC_MENU, N_MENU = SC_MENU, N_TURN = SC_ABOUT };                    // L turns the pages before About; inside About they turn its own three
extern int about_tab;
enum { TAB_PAD, TAB_LEAD, TAB_BASS, TAB_DRUM, TAB_ARP, TAB_SONG, TAB_MOOD, N_TAB };
typedef struct { uint8_t sound[5]; int8_t key, mode; uint8_t style, drone; float v[N_TAB][4]; } Synth;  // sliders 0..1, by tab; key 0..11, mode -1 is automatic; style 0 follows the city
#define N_VOX 5
typedef struct { uint8_t on, sound, slow, bars, cur, oct, solo, n[4][16]; } Seq;                         // cells: 0 rest, 1..8 step of the scale, | 0x80 held from the cell before
#define N_SONG 14
#define N_SLOT 4
typedef struct { uint32_t used, seed; Synth syn; Seq seq; } Slot;
typedef struct { const char *name; uint32_t seed; uint8_t sound[5]; int8_t key, mode; uint8_t style, drone, v[N_TAB][4], theme[16], sound_theme, slow, has_theme; } Song;
typedef struct {
    int mode, screen, sel, tint, tab, song; Synth syn; Seq seq; float songt; bool live, roll_on, arm, picked; Spot aim; Opts o; float x, y, z, yaw, pitch, roll, speed, throttle, t, dt, aloft, cam, bend, swell, altT, idle, cd, M, mix;
    bool has_way, autop, touch, street, boost, has_alt; float wx, wz; Cam eye; Jet jet; Pilot p; Ride ride; Berth fleet[N_VEH]; Luna luna; int mine, last, place, craft; bool snow; float roll_, loop, boom, dive; bool glide; bool order; bool mute[6];
} Game;
typedef struct { int nf, nv, np, nc; int16_t *v, *ch; uint16_t *f; uint8_t *t, *id; } Mesh;           // a packed model: np poses of nv corners, nf faces, nc patches
// ---- the places to play
enum { R_GROUND, R_AIR, R_GRIND, R_CRASH };
typedef struct { float drift, push, pre, boost, pows, hot; int gk; bool vert, nollie, twice, sturdy; bool on, wheel, fakie, side, clock, seen, started; int kind, state, trick, combo, mult, last, rail; float x, y, z, vx, vy, vz, yaw, pitch, roll, f, steer, spin, turned, flipped, flipa, shove, crouch, sq, bal, wt, rt, spun, air, tt, link, again, t, jx, jz, jump, lap, lastlap, round, early, a, a0, q0, sayt; const char *say; } Rider;
typedef struct { bool ready, roof, notes; int next, shut, own; float wait, ox, oz, lx, ly, lz, cx, cy, cz; uint32_t held, down; Mesh scene, rider; int16_t *now; Cam cam; } Place;
typedef struct { int32_t combo; float lap, jump, spare; } PlaceBest;
typedef struct { const char *name; float x, z, dx, dz, w, d; } Door;
extern Rider rd; extern Place pk; extern PlaceBest best[4]; extern const Door doors[4];
extern Game g;
#ifdef PROBE
#define N_DBG 80
#else
#define N_DBG 48
#endif
extern volatile int32_t dbg[N_DBG];

static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float wrapf(float a) { while (a > PI_F) a -= 2 * PI_F; while (a < -PI_F) a += 2 * PI_F; return a; }
static inline int fl(float v) { int i = (int)v; return v < i ? i - 1 : i; }
static inline int imod(int a, int n) { a %= n; return a < 0 ? a + n : a; }
static inline uint32_t hash32(int x, int z, int k) { uint32_t n = (uint32_t)x * 374761393u + (uint32_t)z * 668265263u + (uint32_t)k * 1274126177u; n = (n ^ n >> 13) * 1274126177u; return n ^ n >> 16; }
#define H16(x, z, k) ((int)(hash32(x, z, k) >> 16))          // 0..65535
#define FR(f) ((int)((f) * 65536))
static inline float hashf(int x, int z, int k) { return H16(x, z, k) * (1.0f / 65536.0f); }

// city.c
int zone(int cx, int cz);
#define BANK 719.0f                             // the river starts at the far kerb of the last avenue, and ends at 1100
static inline float shore(float x) { x = x < 0 ? -x : x; float a = x - BANK, b = 1100 - x; return a < b ? a : b; }          // how far out on the water; below 0 he is on land
Cell *cell(int cx, int cz);
void city_reset(void); bool city_tune(float height, float density);
void city_back(void);
uint8_t *city_lend(void);                                       // the block cache, while a place needs the room
int deck_near(float x, float z, float *cx, float *cz, float *hw);     // bridge deck
// street.c
extern Car cars[N_CAR]; extern Person folk[N_FOLK]; extern int n_folk;
void traffic(float dt, float px, float pz);
void crowd(float px, float pz);
float car_x(const Car *c);
typedef struct { bool on; int8_t kind, d; int i, j; float x, z, vx, vz, t; } Wreck;                // street furniture he has knocked over. kind: 0 a lamp post and its traffic light, 1 a food cart
#define N_WRECK 16
extern Wreck wreck[N_WRECK]; const Wreck *wrecked(int kind, int i, int j, int d); bool cart_at(int i, int j, int *d); int street_hit(float *x, float *z, float r, float vx, float vz);
int car_at(float x, float z, float pad, float *top);
bool light_red(int ave, int j);
bool vent(int i, int j);
float vent_lift(float x, float y, float z);
const char *chatter(const Person *p);
// The packed textures are read once, at the start (render_init). After that their 44 KB of memory is lent out: the page being drawn, then three model buffers.
extern const uint8_t tex4_bin[];
#define SPARE ((uint8_t *)(((uintptr_t)tex4_bin + 31) & ~31u))
#define SPARE_PAGE 12288
// mesh.c
void unpack(const uint8_t *s, volatile uint16_t *d, int n);
void mesh_load(Mesh *m, const uint8_t *src, int n, void *tmp, void *out);
const Mesh *mesh_vehicle(int k);
const Mesh *mesh_luna(void);
const Mesh *hang_mesh(int k); void hang_load(uint8_t *mem);        // all of them at once, while Luna has the city's memory
const Mesh *mesh_craft(int k);                                  // the plane he is flying in place of the jet
// place.c
void place_init(void);
void place_check(void);
void place_step(float dt, uint32_t held, uint32_t down);
void place_button(void);
const char *place_hint(void);
const char *place_tip(void);
// inside Luna
typedef struct { int on, sel, from, goal; float t, len, a, b, h, open, hold, x, y, z, cx, cy, cz, gt; Cam cam; } Hang;          // on: 1 flying in, 2 inside. sel: what he stands beside, 0 the jet, else kind + 1, -1 nothing. x, y, z: where he is, in the room. goal: a name he touched, and walks to
#define JUKE_X -12.2f
#define JUKE_Z 43.3f
bool hang_juke(void); bool hang_bar(void);
extern const float hang_at[N_VEH + 1][4]; void hang_walls(float *x, float *z); void hang_walk(int i); bool hang_door(void); void hang_up(void); void hang_box(int i, float *w, float *nose, float *tail); void walk_in(float dt, uint32_t held, uint32_t dn);
extern Hang hang; void luna_at(float a, float b, float h, float *x, float *y, float *z); bool hatch_near(void); bool hatch_foot(void); bool hang_has(int i); void hang_enter(void); void hang_button(void); void hang_step(float dt, uint32_t held, uint32_t dn); void hang_tick(float dt); Cam hang_cam(void); const char *hang_hint(void); void drop_step(float dt, int ix, bool gas, bool brake);
bool luna_north(void);                                        // over the mountain side of the city
float place_h(float x, float z);
// the doors between one place and the next: a real pair that slides apart, then a great pair that closes over the picture while the next place is made ready
typedef struct { bool on, done; int k, title, low; const char *note; float t, pre, hold, s, open, linger; void (*mid)(void); } Shut;        // low: strips of the loading page drawn so far. k: which venue's doors, 0 none. title: 1-3 the venues, 4 Luna, 5 the city, 0 none
extern Shut shut; void shut_go(int k, int title, float pre, float hold, void (*mid)(void)); bool shut_step(float dt, uint32_t *held, uint32_t *dn); void shut_draw(void); float gate_z(int k); int door_here(void); void door_enter(int k); bool door_out(void);
void door_at(int k, float z, float *X, float *Z);
void rider_reset(void);
// park.c
#define PLACE_ROOM 108000             // of the lent room, the ground of a place
#define TRK_W 8
#define N_STN 1080
#define N_RIVAL 3
#define RACE_LAPS 2
typedef struct { int16_t x, z, y, el, er, sl, sr; int8_t nx, nz, k; uint8_t f; } Stn;            // a station on the course, 1/32 units: el, er how far each edge is banked up, sl, sr the foot of the bank. f: a lip
typedef struct { float s, o, v, x, y, z, vy, yaw, pitch, roll, up, gy, lane; bool air; } Rival;
typedef struct { Stn *s; int16_t *h; uint8_t *tone; int n, race, lap, done, place; bool run, clock, off; float at, go, rub, t, lost; Rival r[N_RIVAL]; } Track;
extern Track trk; void moto_load(uint8_t *mem); float moto_h(float x, float z); float moto_at(float x, float z, float *off); bool moto_walls(float *x, float *z); void moto_spot(float i, float o, float *x, float *z, float *yaw); void moto_reset(void); void moto_step(float dt);
void under_load(uint8_t *mem, Mesh *m); bool under_post(float x, float y, float z, float r); void under_clear(float *x, float *z, float r); float under_h(float x, float z); bool under_walls(float *x, float *z); int under_rails(const float (**R)[6]); bool on_stairs(float x, float z); void under_map(void (*r)(float, float, float, float, int)); bool under_bowl(int k, float *x, float *z, float *r);
// snipe.c: the contracts. on: 1 raising the rifle, 2 looking, 3 a round on its way, 4 done, 5 lost, 6 putting it away
#define N_JOB 6
typedef struct { int on, k, zoom, rounds, bus, dir, hit; bool hold, gasp, scared, begun; float t, t0, left, breath, nx, ny, nz, ax, az, D, mz, by, stop, pace, fall, hitf, alarm, kick, wx, wy, ix, iy, dx, dy, sayt; const char *say; Cam from, cam, shot; } Snipe;
extern Snipe sn; bool snipe_nest(Spot *s); bool snipe_near(void); void snipe_open(void); bool snipe_button(void); bool snipe_mark(Person *p); void snipe_step(float dt, uint32_t held, uint32_t dn); Cam snipe_cam(void); const char *snipe_tip(void); const char *snipe_name(void); const char *snipe_clue(int i); void top_scope(void);
// night.c: three jobs, whoever comes looking, and the dawn
enum { JOB_TAIL, JOB_CHASE, JOB_SHOT, JOB_BOAT, JOB_DROP, JOB_RIDE, JOB_ROOF, N_KIND };
#define N_NJOB 3                                                     // of the seven, this many a night
enum { NJ_OPEN, NJ_AWAY, NJ_DONE, NJ_NONE }; enum { NP_NIGHT, NP_DAWN }; enum { UP_LINE, UP_WING, UP_NITRO, UP_ROUND, UP_SOFT, N_UP };        // away: done, but he still has to lose them
typedef struct { int state; bool ready; float x, y, z, cool; } NJob;
typedef struct { bool on, hit; float x, y, z, px, py, pz; } Beam;                                    // from a roof, and where it lands
typedef struct { bool on, hit; float x, y, z, vx, vz, yaw, px, py, pz, floor, wash; } Heli;
typedef struct { bool on, board, seen, was; int n, up, clue, phase, cur, done, layer, times, caught, choice, pick[2]; float clock, heat, hid, grip, copt, kx, kz, sayt; const char *say; NJob job[N_KIND]; int8_t slot[N_NJOB]; Beam beam[2]; Heli heli;
    float rx[8], rz[8], tx, tz, tyaw, tv, susp, far, look, pause, reach; int rn, rk;                       // the car he follows, and its way
    float qx, qy, qz, qyaw, fx, fy, fz, ex, ey, ez, fly, flen, rest, left; int rdir, leaps; bool set; float bump; } Night;      // the runner on the roofs. For the other jobs q is where to go, and left the time. set: that place is settled
extern Night nt; void night_begin(bool fresh); void night_stop(void); void night_step(float dt, bool paused); bool night_keys(uint32_t dn); void night_choose(int i); bool night_has(int up); bool night_wants_shot(void); bool night_mark(int k, float *x, float *y, float *z); void night_noise(float much); void night_shot(bool hit); bool night_locks(int l); void night_layer(int l); void night_dawn(void);
void night_time(char *t, int n); const char *night_title(int k); const char *night_line(int k); const char *night_up(int i, int line); void hang_rescue(const char *note); void night_hud(void);
// mtn.c
#define COLD_S 6.0f
#define COLD_X 49
#define COLD_Z 337
#define N_TREE 640
#define N_LOG 8
#define COLD_END 1920
#define DROP_END (COLD_END * .34f)
#define BELL_X -13.0f
#define BELL_Z 1.0f
typedef struct { int16_t x, z, y; uint8_t s, white; } Tree;         // x and y in 1/32, z in 1/16
typedef struct { bool ready, rung, buried; int n, tricks, took, shoot, flash; int16_t *h; uint8_t *t, *card; Tree *tree; float front, speed, wait, low, owl[3][3], kick[10][2]; } Cold;
extern Cold mtn;
const float *cold_log(int k);
void rider_crash(const char *s);
void rider_score(const char *s, int pts);
void rider_bank(void);
void postcards(void);
void postcard_write(int k, const uint8_t *bits);
void cold_photo(void);
bool cold_tree(float x, float y, float z);
void cold_clear(float *x, float z);
bool cold_ready(void);
float cold_h(float x, float z);
int cold_rails(const float (**R)[6]);
bool cold_walls(float *x, float *z);

void cold_start(float *x, float *z, float *yaw);

void cold_load(void *mem);
void cold_step(float dt);
void cold_map(void (*line)(int, int, int, int, int), int light, int hot, int dim);
// fleet.c
extern const Kind kinds[N_VEH];
void fleet_init(void);
void fleet_step(float dt);
void fleet_use(int k);
void fleet_found(int k);
void fleet_at_(int k, float z, float *X, float *Z);
bool whistle(void);
void steer_to(float tx, float tz, bool see, int *ix, bool *gas, bool *brake);
void way_street(float x, float z);                            // where the Oilbird is to go: the nearest street to the point touched
void fleet_free(int k);                                       // k is in the air: let another vehicle wake
bool catch_him(void);
void hover_step(float dt, int ix, int iy, bool up, bool dn);
void hook_at(int h, float *x, float *y, float *z, float *vx, float *vy, float *vz);
bool tail_grab(Pilot *p);
void luna_step(float dt);
void luna_pad(Spot *s);
float luna_top(float x, float z);
bool send_down(void); extern Ride other;                         // the next nearest vehicle: only drawn
// drive.c
void car_move(float dt, int ix, bool gas, bool brake, bool slide);
void car_out(void);
void car_park(float x, float z);
void car_wait(float x, float z);
bool car_near(float x, float y, float z);
float car_roof(float x, float z);
void car_push(float *x, float *z);
void car_in(void);
void car_button(void);
void drive_step(float dt, int ix, bool gas, bool brake, bool slide, bool horn);
// play.c
void solids_reset(void);
float land_y(float x, float z, float feet);
float roof_near(float x, float z);
int tree_at(int i, int j, int k, float *X, float *Z);        // height in sixteenths
bool wall_push(float *x, float *z, float y, float r);
bool jet_push(float *x, float *z, float y, float pad, float most);
void pilot_hand(float *h, float *mid);
// render.c
void render_init(void);
void scene(const Cam *cam, float t);
void capture_on(void);
void ink_pass(void);
void top_flip(void);
void set_tint(int i);
void top_text(int x, int y, const char *s, bool plate);
void top_plate(void);

void top_snow(float t, int n); void season(bool snow);
void top_rain(float amount, float t);
extern int st_polys, st_verts, detail;
// play.c
void game_init(void);
void game_step(float dt, uint32_t held, uint32_t down);
Cam game_view(void);
const char *hint(void);
const char *tip(void);
bool hint_busy(void);
void rooftop(void);
void pilot_button(void);
void go_street(bool on);
bool aim_at(Spot *s);                                           // where Y would land
bool in_wall(float x, float y, float z, float r); void jet_down(void); void jet_away(float x, float z);
// field.c: the airfield across the east river, and the fighter that lives there
#define RUN_X 1300.0f
#define RUN_W 18.0f
#define RUN_A 1000.0f
#define RUN_B 1800.0f
#define BAY_X 1167.0f
#define BAY_Z 1425.0f
#define MACH 170.0f
typedef struct { bool away, gear, ground, belly, wheels, fast, warn, clear, halt; float ask, x, y, z, yaw, path, aoa, load, stall, air, vec, cone, sayt, lit; const char *say; } Fighter;       // away, x to yaw: where he left it. path: which way it is really going, up or down. wheels: the other planes, rolling
extern Fighter ft; float field_z(float z); bool field_in(float x, float z); bool paved(float x, float z); void fighter_at(float near, float *x, float *y, float *z, float *yaw); bool fighter_near(void); void fighter_in(void); void fighter_leave(void); void fighter_home(void); void fighter_button(void); void fighter_eject(const char *why); void fighter_step(float dt, int ix, int iy, uint32_t held, uint32_t dn); Cam fighter_cam(void); const char *fighter_tip(void); const char *fighter_hint(void); void field_tick(float dt); int roll_down(float dt, int ix, int iy, uint32_t held); void fighter_wheels(void); bool on_approach(float *dist, int *lamps); void fighter_hud(void); void fighter_push(float *x, float *z);
typedef struct { int x, z; int16_t a, b, y0, y1; bool hold; } Box;                              // a solid box. hold: straight walls, so a line can end on them
#define N_BOX 222
typedef struct { int cx, cz, n; bool ok; Box b[N_BOX]; } Solid;
#define BOAT_ROOM 1640
bool city_lent(void); Solid *city_solids(void); uint32_t *city_boats(void);
#ifdef PROBE
uint32_t ticks_(void);
#define TIMED(i, x) do { uint32_t T_ = ticks_(); x; dbg[i] = ticks_() - T_; } while (0)
#else
#define TIMED(i, x) x
#endif
// boat.c: the marina, the boats and the moving water
enum { B_GREBE, B_SHEARWATER, B_GANNET, B_PELICAN, B_TERN, N_BOAT };
#define DOCK_Z 1425.0f
#define DOCK_Y 1.45f
#define DOCK_X1 792.0f
#define N_SHIP 4
#define N_TRAIL 44
#define N_DROP 40
#define WAVE_N 22
#define WAVE_S 6
typedef struct { const char *name; float top, pull, hump, turn, grip, jet, mass, wake, w, nose, tail, stand, deck; const char *tip; } Hull;      // hump: the speed it planes at. jet: how much of the steering is the engine pushing
typedef struct { int x, z, age; int16_t s, c, w, a; } Trail;          // where, in 32nds. age: 256ths of a second. s, c: which way, of 256. w: half width, a: how high, in 32nds
typedef struct { float x, y, z, vx, vy, vz, t; } Drop;
typedef struct { bool in, luff, jet, done; int kind, spin, way, ti; float x, y, z, yaw, vx, vz, vy, f, steer, plane, pitch, roll, w, air, best, wet, heat, nitro, trim, foil, heel, side, turned, shake, ding, far, eye, time; Trail trail[N_TRAIL]; } Boat;
typedef struct { bool on; int x0, z0, di; float t; int16_t h[WAVE_N][WAVE_N]; Drop drop[N_DROP]; } Water;
extern const Hull hulls[N_BOAT]; extern Boat bt; extern Water wt; float dock_z(float z); void boat_at(int k, float near, float *x, float *z, float *yaw); bool boat_left(int k); void ship_at(int i, float near, float *x, float *z, float *v); int ship_kind(int i); float ship_top(float x, float z, float *v); float water_h(float x, float z); void water_step(float dt); bool boat_near(int *which); void boat_in(int k); void boat_button(void); void swim_in(void); void swim_step(float dt, int ix, int iy, uint32_t held, uint32_t dn); bool swim_button(void); const char *swim_hint(void); void jet_call(void); float ground_at(float x, float z, float feet); const char *boat_hint(void); const char *boat_tip(void); float wind_dir(void); void boat_step(float dt, int ix, int iy, uint32_t held, uint32_t dn); void boat_tick(float dt); Cam boat_cam(void); const Mesh *mesh_boat(int k);
// album.c
const char *song_name(int i);
const uint8_t *song_theme(void);
int song_theme_sound(void);
bool song_theme_slow(void);
void song_play(int i);
void album_step(float dt);
void save_init(void);
void save_now(void); void mode_swap(void); void mode_pick(void);
bool slot_used(int i);
void slot_save(int i);
void slot_load(int i);
// ui.c
void ui_init(void);
void ui_draw(void);
void ui_touch(int x, int y, bool first);
// music.c, or the private HUSH build
void music_init(void);
void sfx(int kind);
void music_pump(void);
void music_start(void);                                         // once everything is loaded
void music_world(void);
void music_mute(int layer, bool m);
void music_reseed(void);
uint32_t music_seed(void);
void music_set_seed(uint32_t s);
void music_next_part(void);
void music_note(int step);                                      // sound a melody note, 1..8
int music_pos(void);                                            // melody cell playing, or -1
const char *music_step_name(int step);
void music_try(int tab);                                        // sound one note
int music_level(int layer);                                     // 0..16
const char *music_chord(void);
const char *music_section(void);
