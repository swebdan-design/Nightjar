#include "game.h"
#pragma GCC optimize("Os")
volatile int32_t dbg[N_DBG] __attribute__((aligned(32)));             // read by the emulator test harness
static volatile uint32_t frames; static void vbl(void) { frames++; }
static inline uint32_t ticks(void) { return cpuGetTiming(); }
uint32_t ticks_(void) { return ticks(); }
int main(void) {
    irqSet(IRQ_VBLANK, vbl); irqEnable(IRQ_VBLANK); DC_FlushAll();
    render_init(); ui_init(); game_init(); set_tint(0); music_init(); save_init(); music_start(); cpuStartTiming(0);
    uint32_t last = frames, first = ticks(); (void)first;
    while (1) {
        while (frames - last < 2) swiWaitForVBlank();
        uint32_t d = frames - last; last = frames; top_flip(); season(g.snow && !g.place); capture_on(); uint32_t a = ticks();
        scanKeys(); uint32_t held = keysHeld(), dn = keysDown(); if (held & KEY_TOUCH) { touchPosition t; touchRead(&t); ui_touch(t.px, t.py, dn & KEY_TOUCH); } else g.touch = false;
#ifdef PROBE                                                       // emulator tests only: jump to a place
        if (dbg[24]) { extern void probe(int, float, float, float, float); probe(dbg[24], dbg[25], dbg[26], dbg[27], dbg[28] / 1000.0f); dbg[24] = 0; }
#endif
#ifdef PROBE
        { extern void fighter_bot(uint32_t *, uint32_t *); fighter_bot(&held, &dn); extern void boat_bot(uint32_t *, uint32_t *); boat_bot(&held, &dn); }
#endif
        game_step((d > 6 ? 6 : d) / 60.0f, held & ~KEY_TOUCH, dn); music_world(); Cam c = game_view(); uint32_t b = ticks(); music_pump();
        scene(&c, g.t); uint32_t e = ticks(); music_pump(); if (frames == last) { while (GFX_STATUS & BIT(27)) if (GFX_VERTEX_RAM_USAGE) break; dbg[19] = GFX_VERTEX_RAM_USAGE; dbg[20] = GFX_POLYGON_RAM_USAGE; }
        uint32_t h = ticks(); ui_draw(); music_pump(); uint32_t i = ticks();
        while (frames == last) swiWaitForVBlank();                 // the capture needs one full refresh
        uint32_t f = ticks(); ink_pass(); if (g.place == 3 && pk.ready) { cold_photo(); top_snow(g.t, 70); } else if (hang.on != 2) { if (g.snow) top_snow(g.t, 24 + (int)(g.o.rain * 60)); else top_rain(g.o.rain, g.t); } if (sn.on) top_scope(); if (!g.live) top_plate(); else if (shut.on && shut.s > 0) shut_draw(); else { const char *say = tip(); if (*say) top_text(10, 178, say, true); night_hud(); fighter_hud(); }
        music_pump(); uint32_t k = ticks();
        if (!g.place && hang.on != 2) {                             // the city: how far out the buildings are drawn in full follows the work actually done, a little at a time, so nothing comes and goes
            extern int reach, packed_; static int rest; int busy = (int)((i - a) + (k - f)); bool torn = GFX_CONTROL & (BIT(12) | BIT(13)); if (torn) GFX_CONTROL |= BIT(12) | BIT(13);
#ifdef PROBE
            busy += dbg[40];
#endif
            if (busy > 1500000) {} else if (busy > 1078000 || torn || packed_) rest = 0, reach -= reach >> (d > 2 ? 5 : 7); else if (busy > 1025000) rest = 0; else if (++rest > 45) reach += busy < 950000 ? 24 : 8; if (reach < 80 * 32) reach = 80 * 32; if (reach > 260 * 32) reach = 260 * 32;
        } else { static int easy, since = 999, lim = 5300, slack; since++; bool torn = GFX_CONTROL & (BIT(12) | BIT(13)); if (torn) GFX_CONTROL |= BIT(12) | BIT(13);          // the 3D chip could not finish the last picture: that costs detail too
            if (d > 2 || torn) { if (since < 420) { lim = detail - 150; if (lim < 1900) lim = 1900; } since = slack = 0; detail -= 450; if (detail < 1900) detail = 1900; easy = 0; } else { if (++easy > 45 && detail < lim) { detail += 100; easy = 30; } if (++slack > 200 && lim < 5300) { lim += 100; slack = 0; } } }      // slow machine: draw less, then feel the way back, up to where it was slow last time and only slowly past it
#ifdef PROBE
        { extern int reach; dbg[39] = g.place ? detail : reach / 32; } if (dbg[40]) { uint32_t w = ticks(); while ((int)(ticks() - w) < dbg[40]); }
#endif
        dbg[0] = d; dbg[1] = b - a; dbg[2] = e - b; dbg[3] = k - f; dbg[4] = i - h; dbg[5] = st_polys; dbg[6] = st_verts; dbg[7]++; dbg[8] = (int)g.x; dbg[9] = (int)g.y; dbg[10] = (int)g.z; dbg[11] = g.jet.state; dbg[12] = g.p.on ? g.p.state : -1; if (d > 2) dbg[13]++; if (st_verts > dbg[14]) dbg[14] = st_verts; if ((int32_t)(e - b) > dbg[15]) dbg[15] = e - b; dbg[16] = (int)g.p.x; dbg[17] = (int)g.p.y; dbg[18] = (int)g.p.z; 
#ifdef PROBE                                                       // a play-tester's eye: is anything wrong in this frame?
        { extern void qa(const Cam *, uint32_t); qa(&c, held); }
#endif
#ifdef PROBE                                                       // frames spent inside a parked jet
        if (g.p.on && g.jet.state == J_PARKED) { float S = sinf(g.jet.yaw), C = cosf(g.jet.yaw), dx = g.p.x - g.jet.x, dz = g.p.z - g.jet.z, lx = fabsf(dx * C - dz * S), lz = dx * S + dz * C; dbg[21]++; if (lx < 10.4f && lz > -6.1f && lz < 7.5f - .65f * lx && fabsf(g.jet.y - 1.7f - g.p.y) < 2) dbg[22]++; }
#endif
#ifdef PROBE                                                       // swings thrown, frames swinging, frames where the line does not end on a wall
        { extern int off_wall(void); static int ps; if (g.p.on && g.p.state == P_SWING) { if (ps != g.p.swings) dbg[29]++; dbg[30]++; dbg[31] += off_wall(); } ps = g.p.on && g.p.state == P_SWING ? g.p.swings : 0; dbg[23] = (int)(hypotf(g.p.vx, g.p.vz) * 10); }
#endif
#ifdef PROBE                                                       // the car
        { extern int car_stuck(void); dbg[43] = (int)(g.ride.x * 10); dbg[44] = (int)(g.ride.z * 10); dbg[45] = (int)(g.ride.f * 10); if (g.place) { dbg[43] = (int)(rd.x * 10); dbg[44] = (int)(rd.z * 10); dbg[45] = (int)(rd.f * 10); dbg[47] = (int)(rd.y * 10); dbg[46] = g.place | rd.state << 4 | rd.on << 8 | rd.mult << 12 | (rd.combo & 0x7FFF) << 16; dbg[36] = (int)(rd.vy * 10); dbg[37] = (int)(rd.lap * 10); } else dbg[46] = g.ride.in | g.ride.stop << 1 | g.ride.kind << 4 | g.ride.come << 8 | g.p.aboard << 12; if (!g.place) dbg[46] |= (int)g.ride.y << 16; if (!g.place && g.ride.in && !(kinds[g.ride.kind].f & K_AIR)) dbg[47] += car_stuck(); }
#endif
#ifdef PROBE
        if (g.craft == V_PEREGRINE) { dbg[43] = (int)(g.speed * 10); dbg[44] = (int)(ft.path * 1000); dbg[45] = (int)(ft.load * 10); dbg[36] = (int)(g.yaw * 1000); dbg[37] = (int)(g.roll * 1000); dbg[30] = (int)(ft.lit * 1000); dbg[31] = (int)(g.boost * 1000); dbg[27] = held; dbg[47] = ft.gear | ft.ground << 1 | ft.warn << 2 | (int)(ft.stall * 100) << 4; }
#endif
        DC_FlushRange((void *)dbg, sizeof dbg);
    }
}
