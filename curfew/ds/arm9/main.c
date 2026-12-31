#include "game.h"
volatile int32_t dbg[96] __attribute__((aligned(32)));                 // read by the emulator tests
static volatile uint32_t frames; static void vbl(void) { frames++; snd_irq(); }
void kept(int i); void redraw_low(void);
#ifdef PROBE
void probe(void);
#endif
static float demo_t; static Cam demo(float dt) { demo_t += dt; float a = demo_t * .07f; Cam c = {XS[4] + 3 + fsin(a * 1.3f) * 60, 24 + fsin(a * 2) * 7, 170 + fcos(a) * 120, a + PI_F * .75f, -.12f, 0, 1.25f}; return c; }
int main(void) {
    render_init(); hud_init(); game_init(); sound_init(); irqSet(IRQ_VBLANK, vbl); irqEnable(IRQ_VBLANK); save_init(); set_ink(G.ink); cpuStartTiming(0); uint32_t last = frames; int easy = 0;
    while (1) {
        while (frames - last < 2) swiWaitForVBlank();
        uint32_t d = frames - last; last = frames; float dt = (d > 6 ? 6 : d) / 60.0f; hud_send(); present(); uint32_t a = cpuGetTiming();
        if (G.snap != -1) { static Cam still; if (photo_step(&still)) { int i = G.snap; G.snap = -1; kept(i); } G.flash = 1; }
        { int f = (int)(G.flash * G.flash * (G.snap != -1 ? 16 : 7)); int k = f ? f : G.fade > 0 ? -(int)(G.fade * 16) : 0; setBrightness(1, clampi(k, -16, 16)); if (photo_busy) REG_DISPCNT &= ~DISPLAY_BG1_ACTIVE; else REG_DISPCNT |= DISPLAY_BG1_ACTIVE; }
        scanKeys(); uint32_t held = keysHeld(), dn = keysDown(); if (held & KEY_TOUCH) { touchPosition t; touchRead(&t); touch_at(t.px, t.py, dn & KEY_TOUCH); }
#ifdef PROBE
        probe();
#endif
        if (!G.live) { if (dn & (KEY_START | KEY_TOUCH)) { G.live = true; dn = held = 0; G.flash = .6f; redraw_low(); say("HOLD A TO DRIVE. FOLLOW THE MARK", 6); } } else if (dn & KEY_START) { G.screen ^= 1; redraw_low(); dn = 0; if (!G.screen) save_now(); }
        if (G.screen) { if (dn & KEY_RIGHT) G.page = (G.page + 1) % 24, redraw_low(); if (dn & KEY_LEFT) G.page = (G.page + 23) % 24, redraw_low(); if (dn & KEY_B) G.screen = 0; } else game_step(dt, held & ~KEY_TOUCH, dn);
        sound_step(dt); uint32_t b = cpuGetTiming(); static Cam c; if (!photo_busy) { if (G.live) c = game_cam(); else c = demo(dt); } sky_move(&c); scene(&c);
#ifdef PROBE
        while (GFX_STATUS & BIT(27)); dbg[5] = GFX_POLYGON_RAM_USAGE; dbg[6] = GFX_VERTEX_RAM_USAGE;
#endif
        GFX_FLUSH = 2; uint32_t e = cpuGetTiming(); hud_draw(&c); low_draw(); uint32_t h = cpuGetTiming();
        if (d > 2) { detail -= 14; if (detail < 120) detail = 120; easy = 0; } else if (++easy > 30 && detail < 340) { detail += 3; easy = 22; }                    // when it cannot keep up it draws less, then feels its way back
        dbg[0] = d; dbg[1] = b - a; dbg[2] = e - b; dbg[3] = h - e; dbg[4] = st_quads; dbg[7]++; dbg[8] = detail; dbg[10] = P.mode; dbg[11] = P.state; dbg[12] = (int)(P.x * 10); dbg[13] = (int)(P.y * 10); dbg[14] = (int)(P.z * 10); dbg[15] = (int)(P.v * 10); dbg[16] = G.room; dbg[17] = G.done; dbg[18] = G.bells; dbg[19] = (int)(P.yaw * 1000); dbg[20] = G.aim; dbg[21] = P.land; dbg[22] = G.wrecks; dbg[23] = G.downed; dbg[24] = (int)(P.hp * 100); dbg[25] = (int)(P.life * 100); dbg[26] = G.at; dbg[27] = P.plane; dbg[28] = P.boat; dbg[29] = G.park; if (d > 2) dbg[31]++; dbg[32] = G.snap; DC_FlushRange((void *)dbg, sizeof dbg);
    }
}
#ifdef PROBE
// tests only: 40 = what, 41..45 arguments
void probe(void) { DC_InvalidateRange((void *)(dbg + 40), 32); int k = dbg[40]; if (!k) return; int32_t *q = (int32_t *)dbg + 41; float x = q[0] / 10.0f, y = q[1] / 10.0f, z = q[2] / 10.0f, w = q[3] / 1000.0f; int i = q[4]; dbg[40] = 0; DC_FlushRange((void *)(dbg + 40), 32); G.live = true; if (k == 9) { G.screen = i; redraw_low(); return; } if (k == 8) { G.tab = i / 100; call_craft(i % 100); return; } if (k == 7) { G.done = i; return; } if (k == 6) { set_ink(i); return; } P.vx = P.vy = P.vz = P.v = P.roll = P.pitch = P.look = 0; P.x = x; P.y = y; P.z = z; P.yaw = w; P.life = P.hp = 1; P.air = false; G.room = -1;
    if (k == 1) { P.mode = M_CAR; P.m = i; } if (k == 2) { P.mode = M_FOOT; P.state = S_WALK; } if (k == 3) { P.mode = M_PLANE; P.plane = i; P.land = y < 5; planes[i].hp = 1; if (!P.land) { P.v = air_[i].top * .6f; } } if (k == 4) { P.mode = M_BOAT; P.boat = i; P.y = -4; hulls[i].hp = 1; } if (k == 5) { G.room = i; G.back[0] = 104; G.back[2] = 40; G.backboat = -1; for (int p = 0; p < 16; p++) if (places[p].room == i) G.wherep = p; P.mode = M_FOOT; P.state = S_WALK; } }
#endif
