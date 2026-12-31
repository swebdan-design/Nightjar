// Nightjar Curfew for Nintendo DS. An original game: Hallowmere, the Sexton, and everything that drives, floats or flies there
#pragma once
#include <nds.h>
#include <math.h>
#include <stdbool.h>
#include <string.h>
#include "world.h"
#define PI_F 3.14159265f
#define ROAD_ 7.0f
#define KM(v) ((int)((v) * 3.6f))
enum { T_TENEMENT, T_EXCHANGE, T_MINSTER, T_MILL, T_SHOPS, T_WAREHOUSE, T_ROOF, T_ROAD, T_PAVE, T_GRASS, T_IRON, T_PROPS, T_FOLK, T_SKIN, T_SIGNS, T_LANDMARK, T_DELVE };
typedef struct { int16_t cx, cy, cz; uint16_t r; int8_t nx, ny, nz; uint8_t fl; uint16_t reach; uint8_t sheet, pal; } QA;      // what decides whether a quad is drawn
typedef struct { int16_t u, v, x, y, z; uint16_t c; } QV; typedef struct { QV v[4]; } QB;                                        // and what is sent if it is
typedef struct { int16_t x, z; uint16_t r, hi, q0, n, p0, np; uint8_t d, face; int16_t lim; } Chunk;
typedef struct { int16_t x, y, z; uint8_t k, s; uint16_t far, lamp; } PropQ;
typedef struct { int16_t x, z, id; } Lamp;
typedef struct { int16_t x0, z0, x1, z1, y, y0, g, fl; } Solid;                                                                    // sixteenths of a metre
typedef struct { float x, y, z, yaw, pitch, roll, f; } Cam;
enum { M_FOOT, M_CAR, M_PLANE, M_BOAT };
enum { S_WALK, S_AIR, S_GLIDE, S_REEL };
typedef struct { int k; float x, y, z, yaw, hp; bool away; } Craft;                                                               // a plane or boat, where it stands
typedef struct { int mode, m, state, plane, boat; float x, y, z, yaw, vx, vy, vz, v, steer, hp, toll, trick, active, swing, look, ph, roll, pitch, bump, life, cool, fire, gas, boost, loop, spin, way, lift, up, nag, hop, foil, stroke; int stage; bool air, land; } Player;
typedef struct { uint8_t kind; bool stopd; int8_t ai, aj, bi, bj; float x, z, yaw, v, top, stun, hp, dead, slow; bool hunt; } Auto;
enum { A_SALOON, A_BUS, A_DOUSER, A_ENGINE };
typedef struct { float x, z, lo, hi, ph; int8_t dx, dz; uint8_t w; } Folk;
typedef struct { float x, y, z, vx, vy, vz, t; uint8_t kind; } Shot;                                                              // 0 his, 1 theirs, 2 flare
typedef struct { float x, y, z, vx, vy, vz, t; } Spark;
typedef struct { float ox, oy, oz, x, y, z, cool, ph, dead; int hp; } Snuff;
typedef struct { float x, z, v, s, ph; int8_t dir; uint8_t mesh; } Float_;
typedef struct { bool on, hard; float x, y, z, r, size; uint64_t hit; } Ring;
#define N_AUTO 44
#define N_FOLK 36
#define N_SHOT 24
#define N_SPARK 48
#define N_SNUFF 12
#define N_FLOAT 14
typedef struct { bool live; int ink, room, bells, wrecks, downed, at, screen, tab, page; float t, flash, hurt, dawn, msgT; char msg[48]; uint8_t rung[7]; float power[8], swing[7]; bool park, mark, line; float px, pz, pyaw, pfall; int pm; float mx, mz; const char *mname; float lx, ly, lz; bool aim; float ax, ay, az; float train, rain, fade, back[4]; int backboat, card; float cardT, wait; uint32_t done, seen[3]; int snap; float where; int wherep; } World;
extern Player P; extern World G; extern Auto autos[N_AUTO]; extern Folk folk[N_FOLK]; extern Shot shots[N_SHOT]; extern Spark sparks[N_SPARK]; extern Snuff snuffs[N_SNUFF]; extern Float_ floats[N_FLOAT]; extern Craft planes[12], hulls[5]; extern Ring ring;
extern uint8_t lamp_on[]; extern const Lamp *const lamps; extern const Solid *const solids; extern volatile int32_t dbg[96];
// --- sums
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; } static inline float mixf(float a, float b, float t) { return a + (b - a) * t; } static inline float minf(float a, float b) { return a < b ? a : b; } static inline float maxf(float a, float b) { return a > b ? a : b; }
static inline int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static inline float fsin(float a) { return sinLerp((int)(a * 5215.189f)) * (1 / 4096.0f); } static inline float fcos(float a) { return cosLerp((int)(a * 5215.189f)) * (1 / 4096.0f); }
static inline float wrapf(float a) { while (a > PI_F) a -= 2 * PI_F; while (a < -PI_F) a += 2 * PI_F; return a; }
static inline float root64(int64_t v) { REG_SQRTCNT = SQRT_64; REG_SQRT_PARAM = v; while (REG_SQRTCNT & SQRT_BUSY); return (int)REG_SQRT_RESULT * (1 / 256.0f); }      // the hardware's own square root
static inline float hyp(float x, float z) { int a = (int)(x * 256), c = (int)(z * 256); return root64((int64_t)a * a + (int64_t)c * c); } static inline float hyp3(float x, float y, float z) { int a = (int)(x * 256), b = (int)(y * 256), c = (int)(z * 256); return root64((int64_t)a * a + (int64_t)b * b + (int64_t)c * c); }
static inline float decay(float k, float dt) { float e = 1 - k * dt * .5f; if (e < 0) return 0; return e / (1 + k * dt * .5f); }                 // close to exp(-k dt), and cheap
static inline int signi(float a) { return a > 0 ? 1 : a < 0 ? -1 : 0; }
float rnd(void); int rndi(int n);
// --- walls.c
bool on_field(float x, float z); bool on_runway(float x, float z); bool in_river(float x, float z); float floor_at(float x, float z, float feet); bool wall_at(float *x, float *z, float y, float r, float tall); int parish_at(float x, float z); bool under_roof(float x, float y, float z); float top_at(float x, float z, bool *bell); bool bank_at(float *x, float *z, float r);
// --- render.c
void render_init(void); void set_ink(int n); void scene(const Cam *c); void present(void); void need_sheet(int s); extern int st_quads, detail; extern uint16_t *photo[24]; extern bool photo_busy; bool photo_step(const Cam *c); void sky_move(const Cam *c);
typedef struct { int mesh; float x, y, z, yaw, pitch, roll, k; } Thing; void put_thing(int mesh, float x, float y, float z, float yaw, float pitch, float roll, float k);
void put_sprite(int sheet, int pal, const uint8_t *uv, float x, float y, float z, float w, float h, int light);
// --- hud.c
extern uint32_t ov[768 * 8], lo[768 * 8]; void hud_init(void); void hud_draw(const Cam *c); void low_draw(void); void touch_at(int x, int y, bool down); void box(uint32_t *fb, int x, int y, int w, int h, int c); int text(uint32_t *fb, const char *s, int x, int y, int c); int text_w(const char *s); void hud_send(void);
// --- play.c, town.c, delve.c
void game_init(void); void game_step(float dt, uint32_t held, uint32_t down); Cam game_cam(void); void game_things(void); void say(const char *s, float t); void toll(float x, float y, float z, float size, bool hard, float f); void boom(float x, float y, float z, float r); void wreck(Auto *a); void call_craft(int i); bool target(float *x, float *z); void go_boat(int k);
void town_init(void); void town_step(float dt); void town_things(void); void town_sky(void); void town_cards(void); const char *near_craft(void); bool can_land(void); void place_auto(Auto *a, float lo, float hi); void nearest_node(float x, float z, int *i, int *j); bool open_way(int ai, int aj, int bi, int bj); bool seen_by(void);
int pages_done(void); bool door_use(void); const char *door_hint(void); void shutter(void); void delve_step(float dt); void delve_things(void); int lead_place(void); void leave_room(void); extern const char *place_name(void);
extern uint32_t held_, down_;
// --- sound.c
void sound_init(void); void sound_step(float dt); void burst(float f, float dur, float vol); void bell(float f, float vol, float dur); void music_next(void); void music_event(int k); extern bool sound_on; void snd_irq(void);
// --- save.c
void save_init(void); void save_now(void);
