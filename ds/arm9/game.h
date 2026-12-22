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
enum { Z_RIVER, Z_BOROUGH, Z_PARK, Z_DOWNTOWN, Z_VILLAGE, Z_MIDTOWN, Z_UPTOWN };
enum { M_WALL, M_TRIM, M_LANTERN, M_GLASS = 7 };
typedef struct { int32_t x, z; int16_t a, b, c, d, y0, y1; uint8_t n, m; } Part;       // frustum, 1/32 units
typedef struct { int32_t x, z; int16_t w, d, h; uint8_t type, np; Part p[8]; } Bld;
typedef struct { int cx, cz; uint32_t stamp; uint8_t n; Bld b[2]; } Cell;
typedef struct { float height, density, fog, rain; } Opts;
typedef struct { float x, y, z, yaw, pitch, roll; } Cam;
typedef struct { float x, y, z, yaw; bool pad; } Spot;
enum { J_FLY, J_COMING, J_PARKED };
enum { P_GROUND, P_AIR, P_GLIDE };
enum { POSE_IDLE, POSE_RUN, POSE_JUMP = 9, POSE_FALL, POSE_LAND, POSE_CALL, POSE_GLIDE };
typedef struct { int state; float x, y, z, yaw, roll, pitch, boost; bool gear; float t, a, b, c, top; float fx, fy, fz; Spot to; } Jet;
typedef struct { bool on; int state, pose; float x, y, z, vx, vy, vz, yaw, cam, ph, bank, coy, land, call, wet, cd, up, tl, gs, sink; float sx, sy, sz; } Pilot;
enum { SC_FLY, SC_SCORE, SC_SYNTH, SC_TUNE, SC_MENU, N_MENU = SC_MENU };
enum { TAB_PAD, TAB_LEAD, TAB_BASS, TAB_SONG };
typedef struct { uint8_t sound[3]; int8_t key, mode; float v[4][4]; } Synth;         // sliders 0..1, by tab; key 0..11, mode -1 is automatic
typedef struct {
    int screen, sel, tint, tab, row; Synth syn; Opts o; float x, y, z, yaw, pitch, roll, speed, throttle, t, cam, bend, swell, altT, idle, cd, M, mix;
    bool has_way, autop, touch, street, boost, has_alt; float wx, wz; Cam eye; Jet jet; Pilot p; bool mute[6];
} Game;
extern Game g;
extern volatile int32_t dbg[32];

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
Cell *cell(int cx, int cz);
void city_reset(void);
int deck_near(float x, float z, float *cx, float *cz, float *hw);     // bridge deck
// render.c
void render_init(void);
void scene(const Cam *cam, float t);
void capture_on(void);
void ink_pass(void);
void top_flip(void);
void set_tint(int i);
void top_text(int x, int y, const char *s, bool plate);
void top_plate(void);
void top_rain(float amount, float t);
extern int st_polys, st_verts;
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
// ui.c
void ui_init(void);
void ui_draw(void);
void ui_touch(int x, int y, bool first);
void synth_pick(int i, int step);
// music.c, or the private HUSH build
void music_init(void);
void music_pump(void);
void music_world(void);
void music_mute(int layer, bool m);
void music_reseed(void);
void music_try(int tab);                                        // sound one note
int music_level(int layer);                                     // 0..16
const char *music_chord(void);
const char *music_section(void);
