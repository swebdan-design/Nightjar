// 3D in greys -> captured to VRAM bank B -> turned to ink and paper by the CPU -> shown as an 8-bit bitmap in bank A
#include "game.h"
#include <string.h>
#include "tex16_bin.h"
#include "tex4_bin.h"
#define FOCAL 165
int st_polys, st_verts;
static int ox, oz;                                                // whole-unit origin, 1/32
static int camx, camy, camz;                                     // 1/32
static int fogfar, near_id, far_id;

int detail = 5300;                                                // vertices a frame may use. main.c lowers it when frames run long
static int spare;                                                  // kept back for his car, which is drawn last and in full

// ---------------------------------------------------------------- set-up
#pragma GCC push_options
#pragma GCC optimize("Os")
#define FOGS 32                                                  // haze in small steps, so nothing changes shade at a jump
#define PAL16_N (FOGS * 3 * 2)
#define texpal ((uint16_t *)SPARE)                                // only needed while starting, so it is built in lent memory
static inline int fogged(int v, float fg) { return (int)(v + (220 - v) * fg); }
static uint16_t g5(float v) { int i = v < 0 ? 0 : v > 255 ? 31 : (int)v >> 3; return i | i << 5 | i << 10; }
static float fogat(int step) { float z = (step + .5f) / FOGS; return z * (1.3f - .3f * z); }
static uint8_t flatfog[FOGS];                                      // 0..255 fog amount per step
static uint32_t inkadd[4]; static int inked = -1;
static u16 *page; static int shown, bg;
#define TAG 0x4000                                                  // whoever is being played is drawn with his blue turned over. Only the red is ever inked, so nobody sees it but focus()
static int tag_;

void unpack(const uint8_t *s, volatile uint16_t *d, int n) {              // video memory takes no single bytes, so they go in pairs
    int at = 0, half = 0; for (int f = 0, bits = 0; at < n; bits--) { if (!bits) { f = *s++; bits = 8; } int len = 1, back = 0, v = 0; if (f >> (bits - 1) & 1) { len = (*s >> 4) + 3; back = ((s[0] & 15) << 8 | s[1]) + 1; s += 2; } else v = *s++;
        for (; len; len--, at++) { if (back) { int q = at - back; v = (at & 1) && q == at - 1 ? half : d[q >> 1] >> ((q & 1) * 8) & 255; } if (at & 1) d[at >> 1] = half | v << 8; else half = v; } }
}
// how many dots in sixteen each grey gets. Outdoors there are only three patterns, far apart, and near things are plain ink or plain paper
static void ink_set(int w) {
    if (inked == w) return; inked = w; static const uint8_t bayer[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5}, K[2][32] = {{0, 0, 0, 0, 0, 2, 2, 2, 4, 4, 4, 4, 4, 8, 8, 8, 8, 8, 8, 8, 12, 12, 12, 12, 12, 12, 16, 16, 16, 16, 16, 16}, {0, 0, 0, 0, 0, 0, 0, 0, 4, 4, 4, 4, 4, 4, 8, 8, 8, 8, 8, 8, 8, 12, 12, 12, 12, 16, 16, 16, 16, 16, 16, 16}};
    for (int y = 0; y < 4; y++) { static const uint8_t at[4] = {0, 16, 8, 24}; uint32_t d = 0; for (int x = 0; x < 4; x++) { int v = 0; while (v < 32 && K[w][v] <= bayer[y * 4 + x]) v++; d |= (uint32_t)(32 - v) << at[x]; } inkadd[y] = d; }          // what to add to a grey so that bit 5 comes up when it is paper
}
void render_init(void) {
    videoSetMode(MODE_5_3D);
    vramSetBankA(VRAM_A_MAIN_BG_0x06000000); vramSetBankB(VRAM_B_LCD);
    vramSetBankC(VRAM_C_LCD); vramSetBankD(VRAM_D_LCD); vramSetBankE(VRAM_E_LCD);
    unpack(tex16_bin, VRAM_C, TEX16_BYTES); unpack(tex4_bin, VRAM_C + 0x2800, TEX4_SIZE); _Static_assert(TEX16_BYTES <= 0x5000 && 0x5000 + TEX4_SIZE <= 0x40000, "too many pictures");
    // one 16-colour palette for every step of fog, height band and window state
    for (int f = 0; f < FOGS; f++) { float fg = 0; flatfog[f] = (uint8_t)(fogat(f) * 255);
        for (int l = 0; l < 3; l++) for (int s = 0; s < 2; s++) {
            uint16_t *p = &texpal[(f * 6 + l * 2 + s) * 16]; float k = l == 0 ? .05f : l == 1 ? .22f : .75f; float out = f < 5 ? 0 : f > 12 ? 1 : (f - 5) / 8.0f;
            float win = 255 + (220 - 255) * fg * .45f, dark = fogged((int)(72 * fmaxf(0, k - .05f)), fg); win += (dark - win) * out;       // far windows fade away
            p[0] = g5(fogged(72 * k, fg)); p[1] = p[0]; p[2] = g5(win); p[3] = g5(dark); p[4] = g5(s ? win : dark);
            p[5] = g5(l == 0 ? 20 : 250); p[6] = g5(fogged(0, fg)); p[7] = g5(fogged(110, fg * .4f));
            static const float road[] = {.05f, .2f, .2f, 1, 1, 1}; for (int i = 0; i < 6; i++) p[8 + i] = g5(fogged((int)(220 * road[i]), fg));
        } }
    uint16_t *q = &texpal[PAL16_N * 16]; q[0] = 0; q[1] = 0; q[2] = 0x7FFF; q[3] = 13 * 0x421; for (int i = 0; i < 4; i++) q[4 + i] = q[i] ^ TAG;
    dmaCopyHalfWords(3, texpal, VRAM_E, (PAL16_N * 16 + 16) * 2);
    vramSetBankC(VRAM_C_TEXTURE_SLOT0); vramSetBankD(VRAM_D_TEXTURE_SLOT1); vramSetBankE(VRAM_E_TEX_PALETTE);
    glInit();
    GFX_CONTROL = GL_TEXTURE_2D | GL_OUTLINE | GL_BLEND | BIT(1); for (int i = 0; i < 32; i++) { int k = (31 - i) * 27 / 31; ((vu16 *)0x04000380)[i] = k * 0x421; }          // BIT(1): a corner's shade mixes the picture with the haze, so haze runs smoothly over a whole wall
    glClearColor(12, 12, 12, 31); glClearPolyID(63); glClearDepth(0x7FFF); glViewport(0, 0, 255, 191);
    GFX_ALPHA_TEST = 0;
    const uint16_t edge[8] = {0, 0x7FFF, 0x7FFF, 0x7FFF, 0, 0, 0, 0x7FFF}; for (int i = 0; i < 8; i++) GFX_EDGE_TABLE[i] = edge[i];
    // projection: 165 pixels to the radian-ish, near 1.5 units, far 1000; eye space is 1/16 of a unit
    float n = 1.5f / 16, f = 1000.0f / 16; MATRIX_CONTROL = GL_PROJECTION;
    int32_t m[16] = {(int)(FOCAL / 128.0f * 4096), 0, 0, 0, 0, (int)(FOCAL / 96.0f * 4096), 0, 0, 0, 0, (int)(-(f + n) / (f - n) * 4096), -4096, 0, 0, (int)(-2 * f * n / (f - n) * 4096), 0};
    for (int i = 0; i < 16; i++) MATRIX_LOAD4x4 = m[i];
    MATRIX_CONTROL = GL_MODELVIEW;
    ink_set(0);
    bg = bgInit(2, BgType_Bmp8, BgSize_B8_256x256, 0, 0); REG_DISPCNT &= ~DISPLAY_BG0_ACTIVE;         // the 3D layer itself is never shown
    dmaFillWords(0x01010101, BG_GFX, 0x20000); shown = 0; page = (u16 *)BG_GFX + 0x8000; set_tint(0);
}
static const uint16_t tints[][2] = {{RGB15(3, 3, 3), RGB15(28, 27, 25)}, {RGB15(4, 1, 1), RGB15(31, 19, 9)}, {RGB15(1, 2, 7), RGB15(22, 28, 31)}, {RGB15(1, 4, 3), RGB15(20, 30, 22)}, {RGB15(28, 27, 25), RGB15(3, 3, 3)}};
// snow lies: the road's own colours change in every step of the haze, and the plain ground, the lawns and the roofs follow
static int ROOF = 28; static bool white;
void season(bool on) { if (on == white) return; white = on; ROOF = on ? 208 : 28; static const float road[2][6] = {{.05f, .2f, .2f, 1, 1, 1}, {.84f, 1, 1, .1f, .2f, .3f}}; vramSetBankE(VRAM_E_LCD); for (int f = 0; f < FOGS; f++) for (int k = 0; k < 6; k++) for (int i = 0; i < 6; i++) VRAM_E[(f * 6 + k) * 16 + 8 + i] = g5(fogged((int)(220 * road[on][i]), fogat(f))); vramSetBankE(VRAM_E_TEX_PALETTE); }
void set_tint(int i) { BG_PALETTE[0] = BG_PALETTE[1] = BG_PALETTE_SUB[0] = BG_PALETTE_SUB[1] = tints[i][0]; BG_PALETTE[2] = BG_PALETTE_SUB[2] = tints[i][1]; }
void capture_on(void) { REG_DISPCAPCNT = DCAP_BANK(DCAP_BANK_VRAM_B) | DCAP_SIZE(DCAP_SIZE_256x192) | DCAP_MODE(DCAP_MODE_A) | DCAP_SRC_A(DCAP_SRC_A_3DONLY) | DCAP_ENABLE; }
void cold_photo(void) {                                             // the owl's picture, one bit a dot. Then the flash
    if (mtn.flash > 0) { for (int i = 0; i < 128 * 192; i++) if (mtn.flash > 3 || !(i & 1)) page[i] = 0x0202; } if (!mtn.shoot) return; uint8_t *d = mtn.card + (mtn.shoot - 1) * 6144; for (int i = 0; i < 6144; i++) { int b = 0; for (int k = 0; k < 4; k++) { int v = page[i * 4 + k]; b = b << 2 | ((v & 255) == 2) << 1 | (v >> 8 == 2); } d[i] = b; } mtn.shoot = 0; mtn.flash = 6; }
void top_flip(void) { bgSetMapBase(bg, shown ? 0 : 4); shown ^= 1; page = (u16 *)BG_GFX + (shown ? 0 : 0x8000); }

ITCM_CODE __attribute__((target("arm"), noinline, optimize("O3"))) static void ink_rows(const uint32_t *s, uint32_t *d, int y, int n) {
    register const uint32_t *in __asm__("r0") = s; register uint32_t *out __asm__("r1") = d;                    // video memory is quickest read four words at a breath
    const uint32_t M = 0x001F001F, B5 = 0x20202020, one = 0x01010101;
    for (; n--; y++) { const uint32_t add = inkadd[y & 3];               // four dots to a word: dots 0, 2, 1, 3 in its bytes, all four compared with one addition, then the middle two change places
        for (int x = 32; x--;) { register uint32_t a __asm__("r4"), b __asm__("r5"), c __asm__("r6"), e __asm__("r7"); __asm__ volatile("ldmia %0!, {r4-r7}" : "+r"(in), "=r"(a), "=r"(b), "=r"(c), "=r"(e) : : "memory");
            uint32_t p = (((a & M) | (b & M) << 8) + add) & B5, q = (((c & M) | (e & M) << 8) + add) & B5, t = (p ^ p >> 8) & 0x2000; p ^= t; p ^= t << 8; t = (q ^ q >> 8) & 0x2000; q ^= t; q ^= t << 8;
            register uint32_t p_ __asm__("r4") = one + (p >> 5), q_ __asm__("r5") = one + (q >> 5); __asm__ volatile("stmia %0!, {r4, r5}" : "+r"(out) : "r"(p_), "r"(q_) : "memory"); } }
}
// Whoever is being played stands clear of the picture behind: a paper line round him, an ink line round that, and no dots on him when he is small.
// A look at every fourth dot, near where he was, finds him; then one bit a dot, and the lines are whole rows shifted and combined
ITCM_CODE __attribute__((target("arm"), noinline, optimize("O3"))) static void focus(void) {
    const uint16_t *src = VRAM_B; int x0 = 999, x1 = -1, y0 = 999, y1 = -1; static int bx0, bx1 = 255, by0, by1 = 191;       // where he was last time, and room to move
    for (int y = (by0 & ~3) + 2; y <= by1; y += 4) { const uint16_t *s = src + y * 256; for (int x = (bx0 & ~3) + (y >> 1 & 2); x <= bx1; x += 4) { uint32_t v = s[x]; if (((v >> 10 ^ v) & 31) == 16) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; y1 = y; } } }
    if (x1 < 0) { bx0 = by0 = 0; bx1 = 255; by1 = 191; return; } bx0 = x0 < 28 ? 0 : x0 - 28; bx1 = x1 > 227 ? 255 : x1 + 28; by0 = y0 < 28 ? 0 : y0 - 28; by1 = y1 > 163 ? 191 : y1 + 28; x0 = (x0 - 8) & ~31; if (x0 < 0) x0 = 0; x1 += 8; if (x1 > 255) x1 = 255; y0 = y0 < 8 ? 0 : y0 - 8; y1 = y1 > 183 ? 191 : y1 + 8;
    int n = ((x1 - x0) >> 5) + 1; bool small = y1 - y0 < 84; static uint32_t m[5][10] __attribute__((section(".dtcm"))); for (int i = 0; i < 5; i++) for (int k = 0; k < 10; k++) m[i][k] = 0;       // five rows of him, the middle one is being drawn
    for (int y = y0 - 2; y <= y1; y++) { uint32_t *r = m[(y + 2) % 5]; const uint16_t *s = src + (y + 2) * 256 + x0; if (y + 2 > 191) for (int k = 1; k <= n; k++) r[k] = 0;
        else for (int k = 1; k <= n; k++) { uint32_t b = 0; for (int i = 4; i--;) { register uint32_t a0 __asm__("r4"), a1 __asm__("r5"), a2 __asm__("r6"), a3 __asm__("r7"); __asm__ volatile("ldmia %0!, {r4-r7}" : "+r"(s), "=r"(a0), "=r"(a1), "=r"(a2), "=r"(a3) : : "memory");
#define HIM(a) a = (((a ^ a >> 10) & 0x001F001F) ^ 0x00100010) + 0x001F001F, b = b >> 2 | (a & 0x20) << 25 | (a & 0x200000) << 10
            HIM(a0); HIM(a1); HIM(a2); HIM(a3); } r[k] = ~b; }
        if (y < y0) continue; const uint32_t *A = m[(y + 3) % 5], *B = m[(y + 4) % 5], *C = m[y % 5], *D = m[(y + 1) % 5], *E = r;                 // two above, one above, this, one below, two below
        for (int k = 1; k <= n; k++) { uint32_t c = C[k], any = A[k] | B[k] | c | D[k] | E[k] | C[k - 1] >> 30 | C[k + 1] << 30; if (!any) continue;
#define LF(R) (R[k] << 1 | R[k - 1] >> 31)
#define RT(R) (R[k] >> 1 | R[k + 1] << 31)
#define L2(R) (R[k] << 2 | R[k - 1] >> 30)
#define R2(R) (R[k] >> 2 | R[k + 1] << 30)
            uint32_t l = LF(C), t = RT(C), one = l | t | B[k] | D[k], in = (l & t) | (B[k] & D[k]), two = L2(C) | R2(C) | A[k] | E[k] | LF(B) | RT(B) | LF(D) | RT(D), line = one & ~c & ~in, edge = two & ~one & ~c, all = line | edge | (small ? c : 0); if (!all) continue;
            const uint16_t *q = src + y * 256 + x0 + (k - 1) * 32; u16 *p = page + y * 128 + (x0 >> 1) + (k - 1) * 16;
            for (int i = 0; i < 16; i++, all >>= 2, line >>= 2, edge >>= 2) { if (!(all & 3)) continue; uint32_t v = p[i]; if (all & 1) v = (v & 0xFF00) | (line & 1 || (!(edge & 1) && (q[i * 2] & 31) > 11) ? 2 : 1); if (all & 2) v = (v & 0xFF) | (line & 2 || (!(edge & 2) && (q[i * 2 + 1] & 31) > 11) ? 0x200 : 0x100); p[i] = v; } } }
}
void ink_pass(void) { ink_set(1); for (int y = 0; y < 192; y += 32) { ink_rows((uint32_t *)VRAM_B + y * 128, (uint32_t *)page + y * 64, y, 32); music_pump(); } focus(); }

// ---------------------------------------------------------------- 2D over the finished picture
#pragma GCC push_options
#pragma GCC optimize("O2")
static inline void px(int x, int y, int c) { if ((unsigned)x > 255 || (unsigned)y > 191) return; u16 *p = page + y * 128 + (x >> 1); *p = x & 1 ? (*p & 0xFF) | c << 8 : (*p & 0xFF00) | c; }
static void slab_(int x0, int y0, int x1, int y1) { x0 = x0 < 0 ? 0 : x0 >> 1; x1 = x1 > 255 ? 128 : (x1 + 1) >> 1; if (y0 < 0) y0 = 0; if (y1 > 192) y1 = 192; for (int y = y0; y < y1; y++) { u16 *p = page + y * 128; for (int x = x0; x < x1; x++) p[x] = 0x0101; } }       // two dots at a time, nothing read back
void top_text(int x, int y, const char *s, bool plate) {
    if (plate) { int w = 0; while (s[w]) w++; slab_(x - 4, y - 3, x + w * 6 + 3, y + 10); }
    for (; *s; s++, x += 6) { int c = *s; if (c >= 'a' && c <= 'z') c -= 32; if (c < 32 || c > 127) continue; for (int i = 0; i < 5; i++) for (int j = 0; j < 7; j++) if (font[c - 32][i] >> j & 1) px(x + i, y + j, 2); }
}
#pragma GCC pop_options
static void ln(int x0, int y0, int x1, int y1) { int n = abs(x1 - x0) > abs(y1 - y0) ? abs(x1 - x0) : abs(y1 - y0); if (!n) n = 1; for (int i = 0; i <= n; i++) { int x = x0 + ((x1 - x0) * i * 2 + n * (x1 < x0 ? -1 : 1)) / (2 * n), y = y0 + ((y1 - y0) * i * 2 + n * (y1 < y0 ? -1 : 1)) / (2 * n); for (int k = 0; k < 3; k++) px(x + k, y, 2); } }
void top_plate(void) {
    for (int y = 12; y < 99; y++) for (int x = 6; x < 124; x++) page[y * 128 + x] = 0x0101;
    for (int i = 0; i < WORD_LINES; i++) ln(24 + wordmark[i][0], 20 + wordmark[i][1], 24 + wordmark[i][2], 20 + wordmark[i][3]);
    ln(24, 72, 72, 72); ln(180, 72, 228, 72); ln(24, 75, 72, 75); ln(180, 75, 228, 75); top_text(89, 70, "City at night", false); top_text(80, 85, "by Synth Centric", false);
}
void top_snow(float t, int n) { int T = (int)(t * 64); for (int i = 0; i < n; i++) { int v = 34 + (H16(i, 2, 7) * 40 >> 16), y = ((H16(i, 1, 7) * 200 >> 16) + (T * v >> 6)) % 200 - 4, x = ((H16(i, 3, 7) * 290 >> 16) + (((i & 1 ? y : -y) + (H16(i, 4, 7) >> 10)) >> 2) + 580) % 290 - 10; px(x, y, 2); if (i % 3 == 0) { px(x + 1, y, 2); px(x, y + 1, 2); px(x + 1, y + 1, 2); } } }
// the scope: everything outside the glass is black; hairs with an edge, so they show on light and on dark
void top_scope(void) {
    static uint8_t half[192]; static int made; float q = sn.on == 1 ? clampf(sn.t / .8f, 0, 1) : sn.on == 6 ? 1 - clampf(sn.t / .5f, 0, 1) : 1; if (q <= 0) return; int R = 93 + (int)((1 - q) * 72); if (made != R) { made = R; for (int y = 0; y < 192; y++) { int d = R * R - (y - 95) * (y - 95); half[y] = d <= 0 ? 0 : d >= 128 * 128 ? 128 : (int)sqrtf(d); } }
    for (int y = 0; y < 192; y++) { int h = half[y] >> 1; u16 *p = page + y * 128; for (int x = 0; x < 64 - h; x++) p[x] = p[127 - x] = 0x0101; if (h && h < 64) { p[64 - h] = 0x0201; p[63 + h] = 0x0102; } }
    if (sn.on == 1 || sn.on == 6) return; int k = (int)(sn.kick * 400);
    for (int e = -1; e < 2; e += 2) { for (int i = 13 + k; i < 90; i++) for (int w = -1; w < 2; w++) { int c = w || i < 14 ? 1 : 2; px(128 + e * i, 95 + w, c); px(128 + w, 95 + e * i, c); } for (int m = 1; m < 5; m++) for (int w = -3; w < 4; w++) { px(128 + e * (9 + m * 14), 95 + w, 2); px(128 + w, 95 + e * (9 + m * 14), 2); } for (int i = 54; i < 90; i++) for (int w = -2; w < 3; w++) { int c = abs(w) == 2 ? 1 : 2; px(128 + e * i, 95 + w, c); px(128 + w, 95 + e * i, c); } }
    for (int y = -2; y < 3; y++) for (int x = -2; x < 3; x++) { int d = x * x + y * y; if (d < 6) px(128 + x, 95 + y, d < 2 ? 2 : 1); }
    if (sn.on == 3) { int r = 3 + (int)((1 - sn.t / .24f) * 26); for (int i = 0; i < 40; i++) { float a = i * PI_F / 20; px(128 + (int)(cosf(a) * r), 95 + (int)(sinf(a) * r), i & 1 ? 1 : 2); } }
}
void top_rain(float amount, float t) { int n = (int)(amount * 60), T = (int)(t * 64); for (int i = 0; i < n; i++) { int v = 150 + H16(i, 2, 7) * 130 / 65536, y = ((H16(i, 1, 7) * 230 >> 16) + (T * v >> 6)) % 230 - 20, x = ((H16(i, 3, 7) * 290 >> 16) - (y * 10 >> 6) + 290) % 290; for (int k = 0; k < 8; k++) if ((y + k) & 1) px(x - (k >> 2), y + k, 2); } }

#pragma GCC pop_options
// ---------------------------------------------------------------- polygons
static inline void V(int x, int y, int z) { x -= ox; z -= oz; GFX_VERTEX16 = (uint32_t)y << 16 | (x & 0xFFFF); GFX_VERTEX16 = z & 0xFFFF; }
static inline void T(int u, int v) { GFX_TEX_COORD = (uint32_t)v << 16 | (u & 0xFFFF); }     // sixteenths of a texel
static uint32_t fmt_; static inline void poly_id(int id, int alpha) { GFX_POLY_FORMAT = fmt_ = POLY_ALPHA(alpha) | POLY_CULL_NONE | POLY_ID(id) | BIT(12) | BIT(13); GFX_BEGIN = GL_QUADS; }
static inline void hazed(bool on) { GFX_POLY_FORMAT = on ? fmt_ | 2 << 4 : fmt_; GFX_BEGIN = GL_QUADS; }          // pictures take their haze from the corners
static inline void notex(int grey) { GFX_TEX_FORMAT = 0; int c = grey >> 3; GFX_COLOR = (c | c << 5 | c << 10) ^ tag_; }
static int lit_;                                                  // 1 when a boom has woken the street: every window on
static inline void tex(int off, int sx, int sy, int pal) { pal |= lit_; GFX_TEX_FORMAT = (off >> 3) | sx << 20 | sy << 23 | GL_RGB16 << 26 | BIT(16) | BIT(17); GFX_PAL_FORMAT = pal * 2; GFX_COLOR = 0x7FFF; }   // 16-colour palettes sit 32 bytes apart
static inline void tex2(int off, int sx, int sy) { GFX_TEX_FORMAT = ((0x5000 + off) >> 3) | sx << 20 | sy << 23 | GL_RGB4 << 26 | BIT(29); GFX_PAL_FORMAT = PAL16_N * 4 + (tag_ ? 1 : 0); GFX_COLOR = 0x7FFF; }
#define FOGPAL(f, l) (((f) * 3 + (l)) * 2 + lit)
static int lit;
static inline int fl8(int v, int f) { return v + ((220 - v) * flatfog[f] >> 8); }
#define COUNT(n) (st_polys += (n), st_verts += 4 * (n))

static int next_id(int dist) { if (dist < U(212)) { near_id = near_id >= 31 ? 8 : near_id + 1; return near_id; } far_id = far_id >= 45 ? 32 : far_id + 1; return far_id; }

// haze at a point, 0 clear to 255 gone. Worked out at the corners of things, so a band of dots lies at one distance across the whole street and nothing changes all at once
#define HAZE_AT U(115)
static bool air_; static uint8_t hazetab[162]; static int rx, rz, fx, fz;
static void haze_set(void) { static int far; if (far == fogfar) return; far = fogfar; for (int i = 0; i < 162; i++) { float z = (float)(i * 128 - HAZE_AT) / (far - HAZE_AT); z = z < 0 ? 0 : z > 1 ? 1 : z; hazetab[i] = (uint8_t)(z * (1.3f - .3f * z) * 255); } }
ITCM_CODE __attribute__((noinline)) static int haze(int x, int z) { if (!air_) return 0; int f = ((x - camx) * fx + (z - camz) * fz) >> 19; return hazetab[f < 0 ? 0 : f > 161 ? 161 : f]; }
static inline void HC(int h) { GFX_COLOR = (31 - (h >> 3)) * 0x421; }                 // over a picture
static inline void GC(int v, int h) { GFX_COLOR = ((v + ((220 - v) * h >> 8)) >> 3) * 0x421 ^ tag_; }          // over a plain colour

// an upright box: only the sides facing the camera are sent
static void box(int x, int z, int a, int b, int y0, int y1, int mat, int f, int light, int grey) {
    bool xp = camx > x + a, xn = camx < x - a, zp = camz > z + b, zn = camz < z - b;
    int u, v0 = -(y0 * 29 >> 6), v1 = -(y1 * 29 >> 6);              // .9 texels a unit
    bool tx = mat == M_WALL || mat == M_GLASS; int h0 = haze(x - a, z - b), h1 = haze(x + a, z - b), h2 = haze(x - a, z + b), h3 = haze(x + a, z + b), gy; if (tx) hazed(true);
#define HZ(X, Z) ((X) > x ? (Z) > z ? h3 : h1 : (Z) > z ? h2 : h0)
#define SIDE(X0, Z0, X1, Z1, W, S) do { if (tx) { tex(mat ? T_GLASS : T_WALL, 2, 2, FOGPAL(f, light ? light : S)); u = (W) * 77 >> 6; HC(HZ(X0, Z0)); T(0, v0); V(X0, y0, Z0); T(0, v1); V(X0, y1, Z0); HC(HZ(X1, Z1)); T(u, v1); V(X1, y1, Z1); T(u, v0); V(X1, y0, Z1); } \
        else { GFX_TEX_FORMAT = 0; gy = air_ ? grey + (S) * 14 : fl8(grey + (S) * 14, f); GC(gy, HZ(X0, Z0)); V(X0, y0, Z0); V(X0, y1, Z0); GC(gy, HZ(X1, Z1)); V(X1, y1, Z1); V(X1, y0, Z1); } COUNT(1); } while (0)
    if (xp) SIDE(x + a, z - b, x + a, z + b, b, 0);
    if (xn) SIDE(x - a, z + b, x - a, z - b, b, 1);
    if (zp) SIDE(x + a, z + b, x - a, z + b, a, 1);
    if (zn) SIDE(x - a, z - b, x + a, z - b, a, 0);
    if (tx) hazed(false); if (camy > y1) { GFX_TEX_FORMAT = 0; gy = mat == 3 ? grey : air_ ? ROOF : 28; if (!air_) gy = fl8(gy, f); GC(gy, h0); V(x - a, y1, z - b); GC(gy, h2); V(x - a, y1, z + b); GC(gy, h3); V(x + a, y1, z + b); GC(gy, h1); V(x + a, y1, z - b); COUNT(1); }
    else if (camy < y0 && y0 > 64 && mat == M_TRIM) { notex(0); V(x - a, y0, z - b); V(x - a, y0, z + b); V(x + a, y0, z + b); V(x + a, y0, z - b); COUNT(1); }
}
static const int8_t oct[8][2] = {{64, 27}, {27, 64}, {-27, 64}, {-64, 27}, {-64, -27}, {-27, -64}, {27, -64}, {64, -27}}, tri3[3][2] = {{64, 110}, {-127, 0}, {64, -110}}, sq[4][2] = {{64, 64}, {-64, 64}, {-64, -64}, {64, -64}};
static void frustum(const Part *p, int f, int light) {
    int grey = p->m == M_LANTERN ? 255 : 26;
    if (p->n == 4 && p->a == p->c) { if (p->m == M_LANTERN) { notex(250); } box(p->x, p->z, p->a, p->b, p->y0, p->y1, p->m, p->m == M_LANTERN ? 0 : f, light, grey); return; }
    const int8_t (*u)[2] = p->n == 8 ? oct : p->n == 3 ? tri3 : sq; int n = p->n;
    for (int i = 0; i < n; i++) { const int8_t *A = u[i], *B = u[(i + 1) % n];
        int ax = p->x + (A[0] * p->a >> 6), az = p->z + (A[1] * p->b >> 6), bx = p->x + (B[0] * p->a >> 6), bz = p->z + (B[1] * p->b >> 6), cx = p->x + (B[0] * p->c >> 6), cz = p->z + (B[1] * p->d >> 6), dx = p->x + (A[0] * p->c >> 6), dz = p->z + (A[1] * p->d >> 6);
        int nx = A[0] + B[0], nz = A[1] + B[1]; if (p->a == p->c && ((camx - ax) >> 4) * nx + ((camz - az) >> 4) * nz <= 0) continue;
        int ha = haze(ax, az), hb = haze(bx, bz), gy = grey + (nx < 0) * 16; if (p->m == M_WALL) { hazed(true); tex(T_WALL, 2, 2, FOGPAL(f, light ? light : nx < 0)); int w = 30 * 16, v0 = -(p->y0 * 29 >> 6), v1 = -(p->y1 * 29 >> 6); HC(ha); T(0, v0); V(ax, p->y0, az); T(0, v1); V(dx, p->y1, dz); HC(hb); T(w, v1); V(cx, p->y1, cz); T(w, v0); V(bx, p->y0, bz); hazed(false); }
        else { GFX_TEX_FORMAT = 0; if (p->m == M_LANTERN) ha = hb = 0, gy = 250; GC(gy, ha); V(ax, p->y0, az); V(dx, p->y1, dz); GC(gy, hb); V(cx, p->y1, cz); V(bx, p->y0, bz); } COUNT(1); }
    if (p->c > 16 && camy > p->y1) { notex(fl8(air_ ? ROOF : 28, f)); if (n == 4) { for (int i = 0; i < 4; i++) V(p->x + (sq[i][0] * p->c >> 6), p->y1, p->z + (sq[i][1] * p->d >> 6)); COUNT(1); } else if (n == 8) for (int k = 0; k < 6; k += 2) { int e[4] = {0, k + 1, k + 2, (k + 3) & 7}; for (int i = 0; i < 4; i++) V(p->x + (oct[e[i]][0] * p->c >> 6), p->y1, p->z + (oct[e[i]][1] * p->d >> 6)); COUNT(1); } else { for (int i = 0; i < 4; i++) { const int8_t *A = tri3[i % 3 == 0 ? 0 : i]; if (i == 3) A = tri3[2]; V(p->x + (A[0] * p->c >> 6), p->y1, p->z + (A[1] * p->d >> 6)); } COUNT(1); } }
}
// a fir: the trunk is one upright strip, and only the sides of the cone that face the camera are sent
__attribute__((noinline, optimize("O2"))) static void fir(int x, int z, int hh, bool trunk) {
    int h = haze(x, z), y0 = hh * 3 / 10, a = U(3.4f), c = U(.6f), w = a + (c - a) * (camy - y0) / (hh - y0), dx = camx - x, dz = camz - z; GFX_TEX_FORMAT = 0;
    if (trunk) { int p = rx * 17 >> 12, q = rz * 17 >> 12, t = hh * 2 / 5; GC(26, h); V(x - p, 0, z - q); V(x - p, t, z - q); V(x + p, t, z + q); V(x + p, 0, z + q); COUNT(1); }
#define FIR(X0, Z0, X1, Z1, g_) do { GC(g_, h); V(x + (X0) * a, y0, z + (Z0) * a); V(x + (X0) * c, hh, z + (Z0) * c); V(x + (X1) * c, hh, z + (Z1) * c); V(x + (X1) * a, y0, z + (Z1) * a); COUNT(1); } while (0)
    if (dx > w) FIR(1, -1, 1, 1, 26); if (dx < -w) FIR(-1, 1, -1, -1, 42); if (dz > w) FIR(1, 1, -1, 1, 26); if (dz < -w) FIR(-1, -1, 1, -1, 26); }
static void flatq(int x0, int x1, int z0, int z1, int y) { V(x0, y, z0); V(x0, y, z1); V(x1, y, z1); V(x1, y, z0); COUNT(1); }

// upright picture facing the camera. right vector of the camera in 1/4096
static void bill(int x, int y, int z, int w, int h, int tu, int tv) { int dx = rx * w >> 13, dz = rz * w >> 13; T(0, tv * 16); V(x - dx, y, z - dz); T(0, 0); V(x - dx, y + h, z - dz); T(tu * 16, 0); V(x + dx, y + h, z + dz); T(tu * 16, tv * 16); V(x + dx, y, z + dz); COUNT(1); }
static void block(int x, int y, int z, int w, int h, int grey) { notex(grey); int dx = rx * w >> 13, dz = rz * w >> 13; V(x - dx, y, z - dz); V(x - dx, y + h, z - dz); V(x + dx, y + h, z + dz); V(x + dx, y, z + dz); COUNT(1); }
// distance ahead of the camera, or -1 when off to the side. all 1/32
static inline int see(int x, int z, int r) { int dx = x - camx, dz = z - camz, f = (int)(((int64_t)dx * fx + (int64_t)dz * fz) >> 12); if (f < -r || f > fogfar) return -1; int s = (int)(((int64_t)dx * rx + (int64_t)dz * rz) >> 12); if (s < 0) s = -s; return s < ((f > 0 ? f : 0) * 200 >> 8) + r + 256 ? (f > 0 ? f : 0) : -1; }
static inline int step_of(int f) { f -= HAZE_AT; if (f < 0) return 0; int s = f * FOGS / (fogfar - HAZE_AT); return s >= FOGS ? FOGS - 1 : s; }

__attribute__((noinline, optimize("Os"))) static void sky(const Cam *c) {
    float cr = cosf(c->roll), sr = sinf(c->roll); int32_t k = 16 * 4096, C = (int)(cr * k), S = (int)(sr * k);
    int32_t m[12] = {C, -S, 0, S, C, 0, 0, 0, k, 0, 0, 0}; for (int i = 0; i < 12; i++) MATRIX_LOAD4x3 = m[i];
    const int D = 960, sc = 4096 * D / (16 * 16 * FOCAL), zz = -4096 * D / 256;
    int hz = (int)(tanf(c->pitch) * FOCAL);                        // pixels the horizon sits below centre
#define SV(X, Y) do { int xx = (X) * sc, yy = (Y) * sc; if (yy > 32000) yy = 32000; if (yy < -32000) yy = -32000; GFX_VERTEX16 = (uint32_t)yy << 16 | (xx & 0xFFFF); GFX_VERTEX16 = zv & 0xFFFF; } while (0)
    int zv = zz; poly_id(0, 31); GFX_TEX_FORMAT = 0;
    static const uint8_t base_[] = {220, 176, 132, 88, 52, 24, 16}, day_[] = {250, 232, 206, 178, 148, 120, 104}; int band[7]; float day = nt.on ? nt.clock < .1f ? (1 - nt.clock * 10) * .1f : nt.clock > .86f ? (nt.clock - .86f) * 7 : 0 : 0; if (day > 1) day = 1; for (int i = 0; i < 7; i++) band[i] = base_[i] + (int)((day_[i] - base_[i]) * day); int y = -hz;
    for (int i = 0; i < 6; i++) { int y2 = i == 5 ? 400 : y + 27, a = band[i] >> 3, b = band[i + 1] >> 3; GFX_COLOR = a * 0x421; SV(-150, y); GFX_COLOR = b * 0x421; SV(-150, y2); SV(150, y2); GFX_COLOR = a * 0x421; SV(150, y); COUNT(1); y = y2; }
    GFX_COLOR = 27 * 0x421; SV(-150, -hz); SV(150, -hz); GFX_COLOR = 7 * 0x421; SV(150, -hz - 170); SV(-150, -hz - 170); COUNT(1);
    float dy = wrapf(-c->yaw); if (fabsf(dy) < 1.1f) { int mx = (int)(tanf(dy) * FOCAL), my = -hz + 40 + (nt.on ? (int)(sinf(nt.clock * PI_F) * 30) + 6 : 0); static const int8_t co[17] = {64, 59, 45, 24, 0, -24, -45, -59, -64, -59, -45, -24, 0, 24, 45, 59, 64};
        for (int r = 0; r < 3; r++) { int R = r == 0 ? 36 : r == 1 ? 27 : 19; GFX_COLOR = (r == 0 ? 22 : r == 1 ? 27 : 31) * 0x421; zv = zz + 40 * (r + 1);
            for (int i = 0; i < 8; i += 1) { int a = i * 2, b = a + 1, d = a + 2; SV(mx, my); SV(mx + co[a] * R / 64, my + co[(a + 12) & 15] * R / 64); SV(mx + co[b] * R / 64, my + co[(b + 12) & 15] * R / 64); SV(mx + co[d] * R / 64, my + co[(d + 12) & 15] * R / 64); COUNT(1); } } }
    zv = zz + 160; for (int i = 0; i < 10; i++) { float b = wrapf(i * .6283f + .2f - c->yaw); if (fabsf(b) > .95f) continue; int x = (int)(tanf(b) * FOCAL), h = -hz + 27 + (H16(i, 3, 9) * 80 >> 16), w = 26 + (H16(i, 1, 9) * 40 >> 16); GFX_COLOR = 12 * 0x421; for (int k = 0; k < 2; k++) { int X = x + k * 12, Y = h - k * 4; SV(X, Y); SV(X, Y + 1); SV(X + w - k * 14, Y + 1); SV(X + w - k * 14, Y); COUNT(1); } }
}

static void jet(float x, float y, float z, float yaw, float pitch, float roll, float boost, bool off, bool gear) {
    if (g.craft == V_PEREGRINE) boost = off ? 0 : ft.ground ? ft.lit * .6f : ft.lit;
    if (g.craft == V_BULLBAT) { roll += g.roll_ * 2 * PI_F; pitch += g.loop > 0 ? (1 - g.loop) * 2 * PI_F : 0; }
    float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch), cr = cosf(roll), sr = sinf(roll);
    if (gear) { static const float leg[3][2] = {{0, 4.6f}, {-2.3f, -2}, {2.3f, -2}}; poly_id(56, 31); for (int i = 0; i < 3; i++) box(U(x + (leg[i][0] * cy + leg[i][1] * sy) * .8f), U(z + (leg[i][1] * cy - leg[i][0] * sy) * .8f), 9, 9, U(y - 1.7f), U(y + .3f), M_TRIM, 0, 0, 0); }
    // object to world: mesh is 1/256 units, wanted scale .8
    float s = .8f / 256 * 32 * 4096;                               // -> 1/32 unit vertex steps
    MATRIX_PUSH = 0;
    // W(p): x'=x cr - y sr, y'=x sr + y cr; Y=y' cp + z sp, Z=z cp - y' sp; world = (x' cy + Z sy, Y, Z cy - x' sy)
#define ROW(px_, py_, pz_) { float a = px_ * cr - py_ * sr, b = px_ * sr + py_ * cr, YY = b * cp + pz_ * sp, ZZ = pz_ * cp - b * sp; MATRIX_MULT4x3 = (int)((a * cy + ZZ * sy) * s); MATRIX_MULT4x3 = (int)(YY * s); MATRIX_MULT4x3 = (int)((ZZ * cy - a * sy) * s); }
    ROW(1.0f, 0.0f, 0.0f) ROW(0.0f, 1.0f, 0.0f) ROW(0.0f, 0.0f, 1.0f)
    MATRIX_MULT4x3 = U(x) - ox; MATRIX_MULT4x3 = U(y); MATRIX_MULT4x3 = U(z) - oz;
    if (g.craft) { const Mesh *M = mesh_craft(g.craft); int id = -1; for (int i = 0; i < M->nf; i++) { if (M->id[i] != id) { id = M->id[i]; poly_id(id, 31); GFX_TEX_FORMAT = 0; } GFX_COLOR = ((M->t[i] & 31) * 0x421) ^ tag_; for (int k = 0; k < 4; k++) { const int16_t *p = M->v + M->f[i * 4 + k] * 3; GFX_VERTEX16 = (uint32_t)p[1] << 16 | (p[0] & 0xFFFF); GFX_VERTEX16 = p[2] & 0xFFFF; } COUNT(1); }
        if (!off && !g.glide) { int len = 700 + (int)(boost * 5200), n = g.craft == V_PENNANT ? 1 : 2, F = g.craft == V_PEREGRINE, sag = F ? (int)(ft.vec * len * .4f) : 0; poly_id(58, 31); notex(255); for (int e = 0; e < n; e++) { int X = n == 1 ? 0 : F ? e ? 212 : -212 : e ? 330 : -330, Y = n == 1 ? 120 : F ? 30 : 60, Z = n == 1 ? -1500 : F ? -1840 : -1300, W = F ? 100 : 70; if (F) len = 260 + (int)(boost * (3300 + sinf(g.t * 60 + e) * 500)); const int16_t q[4][3] = {{X - W, Y, Z}, {X + W, Y, Z}, {X + 10, Y + sag, Z - len}, {X - 10, Y + sag, Z - len}}; for (int k = 0; k < 4; k++) { GFX_VERTEX16 = (uint32_t)q[k][1] << 16 | (q[k][0] & 0xFFFF); GFX_VERTEX16 = q[k][2] & 0xFFFF; } COUNT(1); } } MATRIX_POP = 1; return; }
    int id_ = -1; for (int i = 0; i < JET_FACES; i++) { const JetFace *f = &jet_mesh[i]; if (f->id != id_) { id_ = f->id; poly_id(20 + id_, 31); GFX_TEX_FORMAT = 0; } GFX_COLOR = f->lit * 0x421 ^ tag_; for (int k = 0; k < 4; k++) { const int16_t *p = &f->p[(k < f->n ? k : f->n - 1) * 3]; GFX_VERTEX16 = (uint32_t)p[1] << 16 | (p[0] & 0xFFFF); GFX_VERTEX16 = p[2] & 0xFFFF; } COUNT(1); }
    if (!off) { int len = 1280 + (int)(boost * 6600); poly_id(58, 31); notex(255); for (int e = -250; e <= 250; e += 500) { const int16_t q[4][3] = {{e - 60, 130, -900}, {e + 60, 130, -900}, {e + 12, 130, -900 - len}, {e - 12, 130, -900 - len}}; for (int k = 0; k < 4; k++) { GFX_VERTEX16 = (uint32_t)q[k][1] << 16 | (q[k][0] & 0xFFFF); GFX_VERTEX16 = q[k][2] & 0xFFFF; } COUNT(1); } }
    MATRIX_POP = 1;
}
// his car. Near, every face; further off, without the trim
static bool dark_;                                                  // a shape he has not found yet
__attribute__((section(".itcm"), noinline)) static void hero(int f) {
    const Ride *r = &g.ride; float cy = cosf(r->yaw), sy = sinf(r->yaw), cp = cosf(r->pitch), sp = sinf(r->pitch), cr = cosf(r->roll), sr = sinf(r->roll), s = .84f / 256 * 32 * 4096; const Kind *K = &kinds[r->kind]; const Mesh *M = mesh_vehicle(r->kind); int to = M->nf; bool spin = K->f & K_AIR; int bs = (int)(sinf(r->wheel) * 4096), bc = (int)(cosf(r->wheel) * 4096); int X = U(r->x), Z = U(r->z), sn = (int)(sy * 4096), cs = (int)(cy * 4096);
    MATRIX_PUSH = 0; ROW(1.0f, 0.0f, 0.0f) ROW(0.0f, 1.0f, 0.0f) ROW(0.0f, 0.0f, 1.0f) MATRIX_MULT4x3 = X - ox; MATRIX_MULT4x3 = U(r->y + K->lift); MATRIX_MULT4x3 = Z - oz;
    int id = -1; bool trim = f < U(75); for (int i = 0; i < to; i++) { if (!trim && M->t[i] & 64) continue; if (M->id[i] != id) { id = M->id[i]; poly_id(id, 31); GFX_TEX_FORMAT = 0; } GFX_COLOR = (dark_ ? 0 : (M->t[i] & 31) * 0x421) ^ tag_; for (int k = 0; k < 4; k++) { const int16_t *p = M->v + M->f[i * 4 + k] * 3; int x = p[0], z = p[2]; if (spin && i >= to - 4) { x = (p[0] * bc - p[2] * bs) >> 12; z = (p[0] * bs + p[2] * bc) >> 12; } GFX_VERTEX16 = (uint32_t)p[1] << 16 | (x & 0xFFFF); GFX_VERTEX16 = z & 0xFFFF; } COUNT(1); }
    MATRIX_POP = 1; if (r->chute > 0) { float o = r->chute, sw = sinf(g.t * 1.7f) * .8f; static const float P[7][2] = {{-9, 7.2f}, {-6.4f, 10.4f}, {-2.6f, 12}, {0, 11.2f}, {2.6f, 12}, {6.4f, 10.4f}, {9, 7.2f}}; int q[7][4]; for (int i = 0; i < 7; i++) { float a = P[i][0] * o + sw, y = r->y + P[i][1] * (.6f + .4f * o); q[i][0] = U(r->x + a * cy); q[i][1] = U(y); q[i][2] = U(r->z - a * sy); q[i][3] = U(i & 1 ? 3.4f : 1.2f); }
        for (int i = 0; i < 6; i++) { poly_id(50 + (i & 1), 31); notex(i & 1 ? 70 : 20); int *a = q[i], *b = q[i + 1]; V(a[0] + (sn * U(3) >> 12), a[1] - 20, a[2] + (cs * U(3) >> 12)); V(b[0] + (sn * U(3) >> 12), b[1] - 20, b[2] + (cs * U(3) >> 12)); V(b[0] - (sn * b[3] >> 12), b[1], b[2] - (cs * b[3] >> 12)); V(a[0] - (sn * a[3] >> 12), a[1], a[2] - (cs * a[3] >> 12)); COUNT(1); }
        poly_id(52, 31); notex(255); for (int i = 0; i < 7; i += 2) { int hx = X + (cs * (i < 3 ? -40 : 40) >> 12), hz = Z - (sn * (i < 3 ? -40 : 40) >> 12), hy = U(r->y + 1.8f); V(hx - 2, hy, hz); V(q[i][0] - 2, q[i][1], q[i][2]); V(q[i][0] + 2, q[i][1], q[i][2]); V(hx + 2, hy, hz); COUNT(1); } }      // his canopy: ribs of a wing, and four lines
    if (spin || K->f & K_PLANE || r->drop || dark_ || hang.on) return;
#define AT(a, b, h) V(X + (((a) * cs + (b) * sn) >> 12), h, Z + (((b) * cs - (a) * sn) >> 12))
    if (r->boost > 0) { int L_ = 260 + (H16((int)(g.t * 30), 3, 3) >> 8), h = U(r->y) + 34, b = -(int)(K->tail * 32); poly_id(47, 31); notex(255); for (int e = -1; e < 2; e += 2) { AT(e * 26 - 12, b, h); AT(e * 26 + 12, b, h); AT(e * 26 + 3, b - L_, h); AT(e * 26 - 3, b - L_, h); } COUNT(2); }
    if (r->hy > .6f) { poly_id(3, 12); notex(0); AT(-70, 150, 18); AT(70, 150, 18); AT(60, -190, 18); AT(-60, -190, 18); COUNT(1); }        // its shadow on the road
    if (r->in || r->come) { poly_id(46, K->f & K_PING ? 5 + (music_level(1) >> 1) : 9); notex(255); for (int e = -1; e < 2; e += 2) { AT(e * 40 - 14, 170, 18); AT(e * 60 - 90, 720, 18); AT(e * 60 + 90, 720, 18); AT(e * 40 + 14, 170, 18); } COUNT(2); }
    poly_id(1, 31); notex(120); for (int i = 1; i < N_MARK; i++) { const Mark *a = &r->mark[(r->mi + i) % N_MARK], *b = &r->mark[(r->mi + i + 1) % N_MARK]; if (i == N_MARK - 1 || !a->on || !b->on || fabsf(a->x - b->x) + fabsf(a->z - b->z) > 9) continue; for (int e = -1; e < 2; e += 2) { float h = e * K->mx, w = .22f; V(U(a->x + a->c * (h - w)), 19, U(a->z - a->s * (h - w))); V(U(b->x + b->c * (h - w)), 19, U(b->z - b->s * (h - w))); V(U(b->x + b->c * (h + w)), 19, U(b->z - b->s * (h + w))); V(U(a->x + a->c * (h + w)), 19, U(a->z - a->s * (h + w))); } COUNT(2); }
}
static void luna(int f) {
    const Luna *l = &g.luna; float s = 7.6f / 256 * 32 * 4096, cy = l->c, sy = l->s; MATRIX_PUSH = 0; MATRIX_MULT4x3 = (int)(cy * s); MATRIX_MULT4x3 = 0; MATRIX_MULT4x3 = (int)(-sy * s); MATRIX_MULT4x3 = 0; MATRIX_MULT4x3 = (int)s; MATRIX_MULT4x3 = 0; MATRIX_MULT4x3 = (int)(sy * s); MATRIX_MULT4x3 = 0; MATRIX_MULT4x3 = (int)(cy * s); MATRIX_MULT4x3 = U(l->x) - ox; MATRIX_MULT4x3 = U(l->y); MATRIX_MULT4x3 = U(l->z) - oz;
    const Mesh *M = mesh_luna(); int id = -1; for (int i = 0; i < M->nf; i++) { if (f > U(260) && M->t[i] & 64) continue; if (hang.open > 0) { const int16_t *p = M->v + M->f[i * 4] * 3, *q = M->v + M->f[i * 4 + 2] * 3; if (abs(p[0]) < 40 && abs(q[0]) < 40 && p[1] < 0 && q[1] < 0 && p[2] < -1000 && q[2] < -1000) continue; } if (M->id[i] != id) { id = M->id[i]; poly_id(id, 31); GFX_TEX_FORMAT = 0; } GFX_COLOR = (M->t[i] & 31) * 0x421; for (int k = 0; k < 4; k++) { const int16_t *p = M->v + M->f[i * 4 + k] * 3; GFX_VERTEX16 = (uint32_t)p[1] << 16 | (p[0] & 0xFFFF); GFX_VERTEX16 = p[2] & 0xFFFF; } COUNT(1); }
    MATRIX_POP = 1; if (hang.open > 0) {                             // the hatch under her stern: the light, the door hanging down, the beam. Her lower fin folds away with it
        float o = hang.open, e = -26 - 30 * o, m = e < -38 ? -38 : e, th = .15f + .85f * o; int v[8][3]; const float q[8][3] = {{-8, -26, -15.6f}, {8, -26, -15.6f}, {8, m, -13.6f}, {-8, m, -13.6f}, {5, e, -13.6f + (m - e) * .36f}, {-5, e, -13.6f + (m - e) * .36f}, {7, -26 - 22 * cosf(th), -15.6f - 22 * sinf(th)}, {-7, -26 - 22 * cosf(th), -15.6f - 22 * sinf(th)}}; for (int i = 0; i < 8; i++) { float X, Y, Z; luna_at(q[i][0], q[i][1], q[i][2], &X, &Y, &Z); v[i][0] = U(X); v[i][1] = U(Y); v[i][2] = U(Z); }
#define HQ(a, b, c, d) V(v[a][0], v[a][1], v[a][2]), V(v[b][0], v[b][1], v[b][2]), V(v[c][0], v[c][1], v[c][2]), V(v[d][0], v[d][1], v[d][2]), COUNT(1)
        poly_id(62, 31); notex(255); HQ(0, 1, 2, 3); HQ(3, 2, 4, 5); poly_id(61, 31); notex(30); HQ(0, 1, 6, 7); if (o > .6f) { for (int i = 6; i < 8; i++) { float X, Y, Z; luna_at(i == 6 ? 13 : -13, -86, -52, &X, &Y, &Z); v[i][0] = U(X); v[i][1] = U(Y); v[i][2] = U(Z); } poly_id(46, 7); notex(255); HQ(3, 2, 6, 7); HQ(5, 4, 6, 7); } }
    if (f > U(130) || camy < U(l->y)) return; poly_id(63, 31); notex(255);         // the landing marks and a lit walk along her back
#define LQ(a0, a1, b0, b1) do { const float q_[4][2] = {{a0, b0}, {a0, b1}, {a1, b1}, {a1, b0}}; int v_[4][3]; bool ok = true; for (int i = 0; i < 4; i++) { float X = l->x + q_[i][0] * cy + q_[i][1] * sy, Z = l->z + q_[i][1] * cy - q_[i][0] * sy, h = luna_top(X, Z); ok = ok && h > 0; v_[i][0] = U(X); v_[i][1] = U(h) + 10; v_[i][2] = U(Z); } if (ok) { for (int i = 0; i < 4; i++) V(v_[i][0], v_[i][1], v_[i][2]); COUNT(1); } } while (0)
    for (int e = -1; e < 2; e += 2) { LQ(e * 8, e * 8.8f, 6, 22); LQ(e * .6f, e * 8, 5.2f, 6); LQ(e * .6f, e * 8, 22, 22.8f); for (int i = 0; i < 6; i++) LQ(e * 4 - .3f, e * 4 + .3f, -44 + i * 8, -40 + i * 8); }
}
static void pilot(const Cam *c) {
    const Pilot *p = &g.p; int d = ((int)((p->yaw - c->yaw) / (2 * PI_F) * 8 + 800.5f)) & 7, w = 64 * 32 / MAN_K, h = 64 * 32 / MAN_K; poly_id(57, 31);
    if (p->pose == POSE_GLIDE) {                                 // wings out, rolled as far as he is banked
        int s5 = (int)floorf(wrapf(p->yaw - c->yaw) * (8 / PI_F) + 2.5f), sn = (int)(sinf(p->bank) * 4096), cn = (int)(cosf(p->bank) * 4096), X_ = U(p->x), Y_ = U(p->y) + 14, Z_ = U(p->z); s5 = s5 < 0 ? 0 : s5 > 4 ? 4 : s5;
        tex2(S_GLIDE + (s5 * 2 + ((int)(g.t * 1.6f) & 1)) * 2048, 4, 3); static const int8_t q[4][2] = {{-1, -1}, {-1, 1}, {1, 1}, {1, -1}}; for (int i = 0; i < 4; i++) { int a = q[i][0] * w, b = q[i][1] * h / 2, X = (a * cn + b * sn) >> 12, Y = (b * cn - a * sn) >> 12; T(q[i][0] > 0 ? 2048 : 0, q[i][1] > 0 ? 0 : 1024); V(X_ + (rx * X >> 12), Y_ + Y, Z_ + (rz * X >> 12)); } COUNT(1); }
    else if (p->pose == POSE_RIG) {                                 // turned with his body, and mirrored so the hand on the line is the near one
        float h_[3], m[3]; pilot_hand(h_, m); bool sw = ON_LINE(p); float side = sw ? (p->bx * rx + p->bz * rz) / 4096 : clampf(p->bank * .5f, -.5f, .5f), up = sw ? p->by : 1, L = sqrtf(side * side + up * up); if (L < .05f) L = 1; int sn = (int)(side / L * 4096), cn = (int)(up / L * 4096), r = w / 2, mx = U(m[0]), my = U(m[1]), mz = U(m[2]); bool flip = p->side < 0; int s3 = d == 0 || d == 4 ? 1 : d > 4 ? 0 : 2; if (flip) s3 = 2 - s3;
        tex2(S_RIG + (p->rig * 3 + s3) * 1024, 3, 3); static const int8_t q[4][2] = {{-1, -1}, {-1, 1}, {1, 1}, {1, -1}}; for (int i = 0; i < 4; i++) { int a = q[i][0] * r, b = q[i][1] * r, X = (a * cn + b * sn) >> 12, Y = (b * cn - a * sn) >> 12; T((q[i][0] > 0) != flip ? 1024 : 0, q[i][1] > 0 ? 0 : 1024); V(mx + (rx * X >> 12), my + Y, mz + (rz * X >> 12)); } COUNT(1); }
    else { int fr = p->pose == POSE_RUN ? 1 + ((int)(p->ph * 8) & 7) : p->pose; tex2(S_MAN + (fr * 8 + d) * 1024, 3, 3); bill(U(p->x), U(p->y) - 6, U(p->z), w, h, 64, 64); }
}

// the line, from his hand to the wall: a white cord with an ink edge, the same thickness on screen all the way
static void strand(const int *a, const int *b, int thick) { int v[4][3]; for (int e = 0; e < 2; e++) { const int *q = e ? b : a; int f = (int)(((int64_t)(q[0] - camx) * fx + (int64_t)(q[2] - camz) * fz) >> 12), w = f < 64 ? 1 : 1 + f / thick, dx = b[0] - a[0], dz = b[2] - a[2]; bool flat = abs((int)(((int64_t)dx * rx + (int64_t)dz * rz) >> 12)) > abs(b[1] - a[1]); int ex = flat ? 0 : rx * w >> 12, ez = flat ? 0 : rz * w >> 12, ey = flat ? w : w / 2; for (int k = 0; k < 2; k++) { int n = k ? 1 : -1, *o = v[e * 2 + (k ^ e)]; o[0] = q[0] + ex * n; o[1] = q[1] - ey * n; o[2] = q[2] + ez * n; } } for (int k = 0; k < 4; k++) V(v[k][0], v[k][1], v[k][2]); COUNT(1); }
static void cord(const Pilot *p) {
    int n[ROPE][3]; for (int i = 0; i < ROPE; i++) for (int k = 0; k < 3; k++) n[i][k] = rope.n[i][k] >> 3; if (rope.state == 1) { float h[3], m[3]; pilot_hand(h, m); for (int k = 0; k < 3; k++) n[0][k] = U(h[k]); }
    poly_id(48, 31); notex(255); int thick = rope.state == 2 ? 135 : 100; for (int i = 0; i < ROPE - 1; i++) strand(n[i], n[i + 1], thick);
    if (rope.state == 2 || p->line >= 1) { const int *e = n[ROPE - 1], *q = n[ROPE - 2]; int m[3]; for (int k = 0; k < 3; k++) m[k] = e[k] + (q[k] - e[k]) / 3; static const int8_t fan[4][2] = {{26, 20}, {-24, 26}, {30, -16}, {-28, -20}}; for (int i = 0; i < 4; i++) { int t[3] = {e[0] + (p->xwall ? 0 : fan[i][0]), e[1] + fan[i][1], e[2] + (p->xwall ? fan[i][0] : 0)}; strand(m, t, 190); } }       // it splits into strands where it grips the wall
}
static void folk_quad(int x, int y, int z, int w, int h, int tu, int tv, bool flip) { int dx = rx * w >> 13, dz = rz * w >> 13, a = flip ? tu * 16 : 0, b = tu * 16 - a; T(a, tv * 16); V(x - dx, y, z - dz); T(a, 0); V(x - dx, y + h, z - dz); T(b, 0); V(x + dx, y + h, z + dz); T(b, tv * 16); V(x + dx, y, z + dz); COUNT(1); }
static int person_far = U(74); static float view_yaw; static Cam eye_;
static void person(const Person *p, const Cam *c) {
    int x = U(p->x), z = U(p->z), f = see(x, z, 48); if (f < U(5) || f > person_far) return; int q = ((int)((p->yaw - c->yaw) * (2 / PI_F) + 100.5f)) & 3, d = q == 3 ? 1 : q; poly_id(60 + (p->id & 1), 31);
    if (p->fall > 0) {                                              // down he goes, about his feet
        tex2(S_FOLK + (p->type * 15 + d * 5 + p->frame) * 512, 2, 3); int sn_ = (int)(sinf(p->fall * p->fall * 1.5f) * 4096), cn = (int)(cosf(p->fall * p->fall * 1.5f) * 4096), y = U(p->y) + 14; static const int8_t q_[4][2] = {{-30, 0}, {-30, 119}, {30, 119}, {30, 0}}; for (int i = 0; i < 4; i++) { int a = q_[i][0], b = q_[i][1], X = (a * cn + b * sn_) >> 12, Y = (b * cn - a * sn_) >> 12; T(a > 0 ? 512 : 0, b ? 0 : 1024); V(x + (rx * X >> 12), y + (Y < 0 ? 0 : Y), z + (rz * X >> 12)); } COUNT(1); return; }
    tex2(S_FOLK + (p->type * 15 + d * 5 + p->frame) * 512, 2, 3); folk_quad(x, 10 + U(p->y), z, 60, 119, 32, 64, q == 3); if (g.o.rain > .05f && p->type != 4 && p->frame != 4 && (p->id & 12)) { tex2(S_BROLLY, 2, 1); folk_quad(x - (fx >> 10), 92, z - (fz >> 10), 74, 34, 32, 16, false); }
}
// a vehicle: cut-out sides, a lofted roofline, nose and tail
static void vehicle_(const Car *k, int f);
static void vehicle(const Car *k, int f) {                          // thrown over the Frogmouth: once round on the way down
    if (k->hop <= 0) { vehicle_(k, f); return; } float h = k->hop, a = (1 - h) * 2 * PI_F; int co = (int)(cosf(a) * 4096), si = (int)(sinf(a) * 4096), qz = U(k->z) - oz, qy = 60, up = (int)(h * (1 - h) * 4 * 8 * 32); MATRIX_PUSH = 0; int m[12] = {4096, 0, 0, 0, co, si, 0, -si, co, 0, qy + up - (int)(((int64_t)qy * co - (int64_t)qz * si) >> 12), qz - (int)(((int64_t)qy * si + (int64_t)qz * co) >> 12)}; for (int i = 0; i < 12; i++) MATRIX_MULT4x3 = m[i]; vehicle_(k, 0); MATRIX_POP = 1; }
__attribute__((section(".itcm"), noinline)) static void vehicle_(const Car *k, int f) {
    const CarShape *s = &car_shape[k->type]; int x = U(car_x(k)), z = U(k->z), d = k->dir, base = S_CAR + k->type * 1024, W = s->W, y0 = 12; poly_id(next_id(f), 31);
    int sd = camx > x ? 1 : -1, X = x + sd * W; tex2(base, 3, 2); T(0, 512); V(X, y0, z - d * s->L); T(0, 0); V(X, y0 + s->H, z - d * s->L); T(1024, 0); V(X, y0 + s->H, z + d * s->L); T(1024, 512); V(X, y0, z + d * s->L); COUNT(1);
    if (f < U(60)) { X = x - sd * W; tex2(base, 3, 2); T(0, 512); V(X, y0, z - d * s->L); T(0, 0); V(X, y0 + s->H, z - d * s->L); T(1024, 0); V(X, y0 + s->H, z + d * s->L); T(1024, 512); V(X, y0, z + d * s->L); COUNT(1); }
    bool nose = (camz - z) * d > 0; int ze = z + (nose ? d : -d) * s->L, h = s->p[nose ? 5 : 0][1]; tex2(base + (nose ? 512 : 768), 2, 2); T(0, 512); V(x - W, y0, ze); T(0, 0); V(x - W, y0 + h, ze); T(512, 0); V(x + W, y0 + h, ze); T(512, 512); V(x + W, y0, ze); COUNT(1);
    static const uint8_t tone[4][5] = {{230, 20, 255, 20, 235}, {96, 16, 120, 16, 104}, {170, 230, 200, 16, 235}, {70, 96, 96, 96, 90}};
    for (int i = 0; i < 5; i++) { int za = z + d * s->p[i][0], zb = z + d * s->p[i + 1][0], ya = y0 + s->p[i][1], yb = y0 + s->p[i + 1][1]; if ((int64_t)(camy - ya) * abs(zb - za) - (int64_t)(yb - ya) * ((zb > za ? camz - za : za - camz)) <= 0) continue; notex(tone[k->type][i]); V(x - W, ya, za); V(x - W, yb, zb); V(x + W, yb, zb); V(x + W, ya, za); COUNT(1); }
    if (!k->type) block(x, y0 + 70, z - d * 14, 34, 17, 255);
    if (f < U(100)) { poly_id(44 + (k->ave & 3), 9); notex(255); int n = z + d * (s->L + 8), e = n + d * U(9); V(x - W, 15, n); V(x - W - 40, 15, e); V(x + W + 40, 15, e); V(x + W, 15, n); COUNT(1); }
}
// ---------------------------------------------------------------- inside a place: its patches, nearest first, then the ride and him
static void patch(const Mesh *M, int a, int b, int X, int Z) { int id = -1; X -= ox; Z -= oz; const int16_t *vs = M->v; for (int i = a; i < b; i++) { if (M->id[i] != id) { id = M->id[i]; poly_id(id, 31); GFX_TEX_FORMAT = 0; } GFX_COLOR = (M->t[i] & 31) * 0x421; const uint16_t *f = M->f + i * 4; for (int k = 0; k < 4; k++) { const int16_t *p = vs + f[k] * 3; GFX_VERTEX16 = (uint32_t)p[1] << 16 | ((p[0] + X) & 0xFFFF); GFX_VERTEX16 = (p[2] + Z) & 0xFFFF; } } COUNT(b - a); }
static void rig(void) {
    const Rider *r = &rd; const Mesh *M = &pk.rider; float yw = r->yaw + (r->kind == 1 ? r->shove + r->drift : 0) + (r->kind == 3 ? r->spun : 0), cy = cosf(yw), sy = sinf(yw), cp = cosf(r->pitch), sp = sinf(r->pitch), cr = cosf(r->roll), sr = sinf(r->roll), s = 32 * 4096 / 256.0f; bool air = r->state == R_AIR; float up = air ? 1.5f : 0;
    float ux = sr, uy = cr * cp, uz = -cr * sp, X = r->x + pk.ox + (-(-ux) * cy * -1 + uz * sy) * -up * 0, Y = r->y; { float a = -sr, z_ = -cr * sp; float wx = a * cy + z_ * sy, wz = z_ * cy - a * sy; X = r->x + pk.ox - wx * up; Y = r->y + up - uy * up; uz = r->z + pk.oz - wz * up; }
    { int h = U(place_h(r->x, r->z)) + 5, x = U(r->x + pk.ox), z = U(r->z + pk.oz), w = 30, l = 46; if (U(r->y) > h + 20) { poly_id(3, 12); notex(0); V(x - w, h, z - l); V(x - w, h, z + l); V(x + w, h, z + l); V(x + w, h, z - l); COUNT(1); } }        // his shadow, to judge a landing by
    MATRIX_PUSH = 0; ROW(1.0f, 0.0f, 0.0f) ROW(0.0f, 1.0f, 0.0f) ROW(0.0f, 0.0f, 1.0f) MATRIX_MULT4x3 = U(X) - ox; MATRIX_MULT4x3 = U(Y); MATRIX_MULT4x3 = U(uz) - oz; const int16_t *vs = r->on ? pk.now : M->v; int to = r->on && r->state != R_CRASH ? M->nf : pk.own; bool turn = r->kind != 1 && (r->flipa != 0 || r->shove != 0);
    if (turn) { float a = r->flipa, b = r->shove, ca = cosf(a) * 4096, sa = sinf(a) * 4096, cb = cosf(b), sb = sinf(b); MATRIX_PUSH = 0; int m[12] = {(int)(ca * cb), (int)sa, (int)(-ca * sb), (int)(-sa * cb), (int)ca, (int)(sa * sb), (int)(4096 * sb), 0, (int)(4096 * cb), 0, 77, 0}; for (int i = 0; i < 12; i++) MATRIX_MULT4x3 = m[i]; }
    int id = -1; for (int i = 0; i < to; i++) { if (i == pk.own && turn) { MATRIX_POP = 1; turn = false; } if (M->id[i] != id) { id = M->id[i]; poly_id(id, 31); GFX_TEX_FORMAT = 0; } GFX_COLOR = ((M->t[i] & 31) * 0x421) ^ tag_; for (int k = 0; k < 4; k++) { const int16_t *p = vs + M->f[i * 4 + k] * 3; GFX_VERTEX16 = (uint32_t)p[1] << 16 | (p[0] & 0xFFFF); GFX_VERTEX16 = p[2] & 0xFFFF; } COUNT(1); } if (turn) MATRIX_POP = 1; MATRIX_POP = 1;
}
// the mountain: patches of 4 x 4 cells in joined strips, coarser with distance. A patch beside a coarser row bends its edge to meet it
static ITCM_CODE void snow_patch(int bi, int bj, int st, bool co_a, bool co_b, int OX, int OZ) {
    const int S_ = (int)(COLD_S * 32); for (int j = 0; j < 4; j += st) { GFX_BEGIN = GL_QUAD_STRIP; const int16_t *A = mtn.h + (bj * 4 + j) * COLD_X + bi * 4, *B = A + st * COLD_X; const uint8_t *p = mtn.t + (A - mtn.h), *q = p + st * COLD_X; int za = OZ + (bj * 4 + j) * S_, zb = za + st * S_, w = st * 2; bool ca = co_a && !j && st < 4, cb = co_b && j + st == 4 && st < 4;
        for (int i = 0; i <= 4; i += st) { int x = OX + (bi * 4 + i) * S_, ya = A[i], yb = B[i]; if (i & (w - 1)) { if (ca) ya = (A[i - st] + A[i + st]) >> 1; if (cb) yb = (B[i - st] + B[i + st]) >> 1; } GFX_COLOR = p[i] * 0x421; V(x, ya, za); GFX_COLOR = q[i] * 0x421; V(x, yb, zb); } } st_polys += 16 / st / st; st_verts += (4 / st) * (4 / st + 1) * 2; }
static void quad(int tone, int x0, int y0, int z0, int x1, int y1, int z1, int x2, int y2, int z2, int x3, int y3, int z3) { GFX_COLOR = tone * 0x421; V(x0, y0, z0); V(x1, y1, z1); V(x2, y2, z2); V(x3, y3, z3); COUNT(1); }
static void slab(int tone, int x, int y, int z, int w, int h, int d) { quad(tone, x - w, y, z - d, x + w, y, z - d, x + w, y + h, z - d, x - w, y + h, z - d); quad(tone > 3 ? tone - 3 : 0, x - w, y, z - d, x - w, y, z + d, x - w, y + h, z + d, x - w, y + h, z - d); quad(tone > 3 ? tone - 3 : 0, x + w, y, z - d, x + w, y, z + d, x + w, y + h, z + d, x + w, y + h, z - d); quad(tone, x - w, y + h, z - d, x + w, y + h, z - d, x + w, y + h, z + d, x - w, y + h, z + d); }
static void mountain(const Cam *c) {
    if (!mtn.ready) return; int OX = U(pk.ox - 144), OZ = U(pk.oz - 36), PX_ = U(pk.ox), PZ_ = U(pk.oz), cy_ = U(c->y); float fz = c->z - pk.oz; const int NB = (COLD_Z - 1) / 4, S_ = (int)(COLD_S * 128); poly_id(24, 31); GFX_TEX_FORMAT = 0;
    // the ranges beyond, always far off
    if (cosf(c->yaw) > .1f) { int Z = U(c->z + 430), b = cy_ - U(150); for (int i = -5; i < 6; i++) { int X = U(c->x) - (U(c->x - pk.ox) >> 3) + i * U(74) + (H16(i, 2, 5) >> 6), Y = cy_ - U(30) + (H16(i, 1, 5) >> 5), W = U(96) + (H16(i, 3, 5) >> 6), z = Z + (i & 1) * U(12); poly_id(56 + (i & 1), 31); quad(13, X - W, b, z, X, Y, z, X, Y, z, X + W / 8, b, z); quad(24, X, Y, z, X + W / 8, b, z, X + W, b, z, X + W, b, z); } }
    static uint8_t lod[96]; for (int j = 0; j < NB && j < 96; j++) { float d = fabsf(j * COLD_S * 4 + COLD_S * 2 - 36 - fz); lod[j] = d < 62 ? 1 : d < 160 ? 2 : d < 400 ? 4 : 0; } poly_id(24, 31); int last = OZ + NB * S_;
    for (int j = 0; j < NB; j++) if (lod[j]) for (int i = 0; i < (COLD_X - 1) / 4; i++) { if (see(OX + i * S_ + S_ / 2, OZ + j * S_ + S_ / 2, U(19)) < 0) continue; snow_patch(i, j, lod[j], j && lod[j - 1] > lod[j], j < NB - 1 && lod[j + 1] > lod[j], OX, OZ); } GFX_BEGIN = GL_QUADS; (void)last;
    for (int k = 0; k < 10; k++) { float X = mtn.kick[k][0], Z = mtn.kick[k][1]; if (see(U(X) + PX_, U(Z) + PZ_, U(12)) < 0 || fabsf(Z - fz) > 260) continue; static const float pr[4][2] = {{-11, .1f}, {-7, .5f}, {-3.5f, 1.6f}, {0, 3.4f}}; int y[4], b[4], z[4], x = U(X) + PX_, w = U(4.5f); for (int i = 0; i < 4; i++) { float q = pr[i][0]; b[i] = U(place_h(X + 4.7f, Z + q)) - 10; y[i] = U(place_h(X, Z + q - .01f)) + (i ? 0 : 4); z[i] = U(Z + q) + PZ_; } poly_id(25, 31); for (int i = 0; i < 3; i++) quad(27, x - w, y[i], z[i], x + w, y[i], z[i], x + w, y[i + 1], z[i + 1], x - w, y[i + 1], z[i + 1]); poly_id(26, 31); for (int i = 0; i < 3; i++) for (int s = -1; s < 2; s += 2) quad(9, x + s * w, y[i], z[i], x + s * w, y[i + 1], z[i + 1], x + s * w, b[i + 1] - 20, z[i + 1], x + s * w, b[i] - 20, z[i]); poly_id(27, 31); quad(0, x - w, y[3], z[3], x + w, y[3], z[3], x + w, y[3] - 8, z[3], x - w, y[3] - 8, z[3]); }
    for (int k = 0; k < N_LOG; k++) { const float *l = cold_log(k); if (fabsf(l[2] - fz) > 220 || see(U(l[0]) + PX_, U((l[2] + l[5]) / 2) + PZ_, U(16)) < 0) continue; int x = U(l[0]) + PX_, za = U(l[2]) + PZ_, zb = U(l[5]) + PZ_, a = U(l[1]) - 4, b = U(l[4]) - 4, w = 13, h = 26; poly_id(28, 31); quad(3, x - w, a, za, x + w, a, za, x + w, b, zb, x - w, b, zb); quad(0, x - w, a, za, x - w, b, zb, x - w, b - h, zb, x - w, a - h, za); quad(0, x + w, a, za, x + w, b, zb, x + w, b - h, zb, x + w, a - h, za); quad(16, x - w, a, za, x + w, a, za, x + w, a - h, za, x - w, a - h, za); }
    // trees, nearest rows first. Far ones are one flat shape
    { int a = 0, b = mtn.n, Z = (int)((fz - 40) * 16); while (a < b) { int m = (a + b) >> 1; if (mtn.tree[m].z < Z) a = m + 1; else b = m; } static const int8_t rx[5] = {56, -31, -56, 31, 56}, rz[5] = {31, 56, -31, -56, 31}; int far_ = (int)((fz + 330) * 16), near_ = 0; const float es = sinf(c->yaw), ec = cosf(c->yaw); const int ex = U(c->x), ez = U(c->z), him = U(hypotf(g.p.x - c->x, g.p.z - c->z) + 1);
        for (; a < mtn.n && mtn.tree[a].z < far_ && st_verts < detail - 900; a++) { const Tree *t = &mtn.tree[a]; int x = t->x + PX_, z = t->z * 2 + PZ_, f = see(x, z, t->s * 10); if (f < U(3)) continue; if (f < him) { int l = abs((int)((x - ex) * ec - (z - ez) * es)); if (l < f / 5 + t->s * 9) continue; } int h = t->s * 32;        poly_id(32 + a % 24, 31); if (f > U(75) || ++near_ > 22) { int w = h * 26 / 100, s = (int)(cosf(c->yaw) * 64), q = (int)(-sinf(c->yaw) * 64); quad(0, x - (w * s >> 6), t->y + h / 9, z - (w * q >> 6), x, t->y + h, z, x, t->y + h, z, x + (w * s >> 6), t->y + h / 9, z + (w * q >> 6)); continue; }
            for (int k = 0; k < 2; k++) { int r = h * (k ? 19 : 27) / 100, y0 = t->y + h * (k ? 42 : 12) / 100, y1 = t->y + (k ? h : h * 62 / 100); for (int i = 0; i < 4; i++) quad(t->white && i == 2 ? 22 : 0, x + (r * rx[i] >> 6), y0, z + (r * rz[i] >> 6), x + (r * rx[i + 1] >> 6), y0, z + (r * rz[i + 1] >> 6), x, y1, z, x, y1, z); } } }
    // the cable car, down the left
    { static int16_t top[21]; static float for_ = -1; if (for_ != pk.oz) { for_ = pk.oz; for (int i = 0; i < 21; i++) top[i] = U(place_h(-112, i * 96)) + U(24); } int x = U(-112) + PX_; poly_id(29, 31); for (int i = 0; i < 20; i++) { if (fabsf(i * 96 - fz + 48) > 330 || see(x, U(i * 96 + 48) + PZ_, U(50)) < 0) continue; int z = U(i * 96) + PZ_, z1 = z + U(96); quad(0, x, top[i], z, x, top[i + 1], z1, x, top[i + 1] - 7, z1, x, top[i] - 7, z); if (hypotf(pk.ox - 112 - c->x, pk.oz + i * 96 - c->z) > hypotf(g.p.x - c->x, g.p.z - c->z) + 1) slab(0, x, top[i] - U(26), z, 16, U(27), 16); }
        for (int k = 0; k < 4; k++) { float u = g.t * 7 + k * 480; int m = (int)(u / COLD_END); u -= m * COLD_END; float q = u / 96; int i = (int)q; int z = U(u) + PZ_, y = top[i] + (int)((top[i + 1] - top[i]) * (q - i)); if (fabsf(u - fz) > 300 || see(x, z, U(4)) < 0) continue; poly_id(30, 31); slab(5, x, y - U(8), z, U(2.4f), U(5), U(3)); poly_id(31, 31); quad(31, x - 54, y - U(6), z - U(3) - 3, x + 54, y - U(6), z - U(3) - 3, x + 54, y - U(4), z - U(3) - 3, x - 54, y - U(4), z - U(3) - 3); } }
    // the top station with its bell, and the lodge
    for (int e = 0; e < 2; e++) { int z = U(e ? COLD_END + 52 : -34) + PZ_, y = U(e ? -DROP_END : 0) - 16; if (fabsf((e ? COLD_END + 52 : -34) - fz) > 330 || see(PX_, z, U(16)) < 0) continue; int f = e ? -1 : 1; poly_id(58, 31); slab(3, PX_, y, z, U(e ? 15 : 8), U(8), U(5)); quad(26, PX_ - U(e ? 17 : 10), y + U(8), z - U(7), PX_ + U(e ? 17 : 10), y + U(8), z - U(7), PX_ + U(e ? 17 : 10), y + U(13), z, PX_ - U(e ? 17 : 10), y + U(13), z); quad(20, PX_ - U(e ? 17 : 10), y + U(8), z + U(7), PX_ + U(e ? 17 : 10), y + U(8), z + U(7), PX_ + U(e ? 17 : 10), y + U(13), z, PX_ - U(e ? 17 : 10), y + U(13), z); poly_id(59, 31); int d = z + f * U(5) + f * 4; quad(31, PX_ - U(2), y + 16, d, PX_ + U(2), y + 16, d, PX_ + U(2), y + U(5), d, PX_ - U(2), y + U(5), d); if (e) for (int k = -2; k < 3; k++) if (k) quad(31, PX_ + k * U(5) - 40, y + U(3), d, PX_ + k * U(5) + 40, y + U(3), d, PX_ + k * U(5) + 40, y + U(5.5f), d, PX_ + k * U(5) - 40, y + U(5.5f), d); }
    if (fz < 60) { int x = U(BELL_X) + PX_, z = U(BELL_Z) + PZ_, y = U(place_h(BELL_X, BELL_Z)); poly_id(60, 31); slab(0, x - 44, y - 10, z, 5, 130, 5); slab(0, x + 44, y - 10, z, 5, 130, 5); slab(0, x, y + 116, z, 54, 9, 7); poly_id(61, 31); int s = mtn.rung && mtn.wait > 0 ? (int)(sinf(g.t * 14) * 12) : 0; quad(28, x - 8 + s, y + 116, z, x + 8 + s, y + 116, z, x + 21 + s * 2, y + 76, z, x - 21 + s * 2, y + 76, z); }
    for (int k = 0; k < 3; k++) { const float *o = mtn.owl[k]; if (fabsf(o[2] - fz) > 200 || see(U(o[0]) + PX_, U(o[2]) + PZ_, U(3)) < 0) continue; int x = U(o[0]) + PX_, y = U(o[1]), z = U(o[2]) + PZ_; poly_id(62, 31); slab(0, x, y - 10, z, 6, 90, 6); poly_id(32 + k, 31); slab(20, x, y + 80, z, 17, 42, 12); poly_id(63, 31); quad(31, x - 14, y + 106, z - 14, x - 3, y + 106, z - 14, x - 3, y + 117, z - 14, x - 14, y + 117, z - 14); quad(31, x + 3, y + 106, z - 14, x + 14, y + 106, z - 14, x + 14, y + 117, z - 14, x + 3, y + 117, z - 14); quad(0, x - 7, y + 86, z - 16, x + 7, y + 86, z - 16, x + 7, y + 98, z - 16, x - 7, y + 98, z - 16); }
    // his track, and the snow he throws
    { static int16_t tr[26][3]; static int n, lz; const Rider *r = &rd; if (r->on && r->state == R_GROUND) { int z = U(r->x) + U(r->z); if (z - lz > 60 || lz - z > 60) { lz = z; n = (n + 1) % 26; tr[n][0] = U(r->x); tr[n][1] = U(r->y) + 5; tr[n][2] = (int16_t)(r->z * 16); } } else if (lz) { lz = 0; n = (n + 1) % 26; tr[n][0] = 32000; } poly_id(27, 31); for (int i = 0; i < 25; i++) { const int16_t *a = tr[(n + 26 - i) % 26], *b = tr[(n + 25 - i) % 26]; if (a[0] == 32000 || b[0] == 32000 || !b[1]) continue; int d = a[2] - b[2]; if (d > 200 || d < -200 || abs(a[0] - b[0]) > 300) continue; quad(17, a[0] - 6 + PX_, a[1], a[2] * 2 + PZ_, a[0] + 6 + PX_, a[1], a[2] * 2 + PZ_, b[0] + 6 + PX_, b[1], b[2] * 2 + PZ_, b[0] - 6 + PX_, b[1], b[2] * 2 + PZ_); }
        if (r->on && r->state == R_GROUND && (fabsf(r->steer) > .4f && r->f > 14 || r->wheel)) { poly_id(60, 31); int T_ = (int)(g.t * 30); float s = sinf(r->yaw), k_ = cosf(r->yaw), o = r->steer > 0 ? -1 : 1; for (int i = 0; i < 9; i++) { float a = (H16(i, T_, 1) & 255) / 255.0f, b = (H16(i, T_, 2) & 255) / 255.0f, u = o * (.3f + a * 2.4f), v = -b * 2.6f - .4f; int x = U(r->x + k_ * u + s * v) + PX_, z = U(r->z - s * u + k_ * v) + PZ_, y = U(r->y) + (H16(i, T_, 3) >> 10), q = 3 + (i & 3); quad(31, x - q, y, z, x + q, y, z, x + q, y + q * 2, z, x - q, y + q * 2, z); } } }
    if (mtn.rung && mtn.wait <= 0) { int T_ = (int)(g.t * 12); for (int i = 0; i < 22; i++) { float z = mtn.front - 14 + (H16(i, 1, 4) >> 11), x = -130 + i * 12.4f; if (z < fz - 40) z = fz + 2 + (H16(i, 9, T_) >> 12) - (fz - mtn.front); if (z > COLD_END || see(U(x) + PX_, U(z) + PZ_, U(9)) < 0) continue; int X = U(x) + PX_, Z = U(z) + PZ_, y = U(place_h(x, z)) - 30, w = U(3) + (H16(i, 2, T_) >> 9), h = U(5) + (H16(i, 3, T_) >> 8); poly_id(56 + (i & 3), 31); quad(27, X - w * 3 / 5, y, Z, X + w * 3 / 5, y, Z, X + w, y + h / 2, Z + 20, X - w, y + h / 2, Z + 20); quad(31, X - w, y + h / 2, Z + 20, X + w, y + h / 2, Z + 20, X + w / 2, y + h, Z + 50, X - w / 2, y + h, Z + 50); } }
}
// the course: a ribbon of earth over rolling ground, three stations at a time where it is close, six and twelve where it is not
static void bike_(const Rival *b, int n) {
    int X = U(b->x + pk.ox), Z = U(b->z + pk.oz), Y = U(b->y), f = see(X, Z, 80); if (f < 0 || f > U(300)) return; { int h = U(moto_h(b->x, b->z)) + 5; if (Y > h + 20) { poly_id(3, 12); notex(0); V(X - 30, h, Z - 46); V(X - 30, h, Z + 46); V(X + 30, h, Z + 46); V(X + 30, h, Z - 46); COUNT(1); } }
    const Mesh *M = &pk.rider; float cy = cosf(b->yaw), sy = sinf(b->yaw), cp = cosf(b->pitch), sp = sinf(b->pitch), cr = cosf(b->roll), sr = sinf(b->roll), s = 32 * 4096 / 256.0f; MATRIX_PUSH = 0; ROW(1.0f, 0.0f, 0.0f) ROW(0.0f, 1.0f, 0.0f) ROW(0.0f, 0.0f, 1.0f) MATRIX_MULT4x3 = X - ox; MATRIX_MULT4x3 = Y; MATRIX_MULT4x3 = Z - oz;
    const int16_t *vs = M->v + (b->air || b->v > 34 ? M->nv * 3 : 0); int id = -1, far_ = f > U(55), light = 8 + n * 7; for (int i = 0; i < M->nf; i++) { if (far_ && i < pk.own && i % 3 == 1) continue; if (M->id[i] != id) { id = M->id[i]; poly_id(id, 31); GFX_TEX_FORMAT = 0; } int t = M->t[i] & 31; if (i >= pk.own && t < light) t = light; GFX_COLOR = t * 0x421; for (int k = 0; k < 4; k++) { const int16_t *p = vs + M->f[i * 4 + k] * 3; GFX_VERTEX16 = (uint32_t)p[1] << 16 | (p[0] & 0xFFFF); GFX_VERTEX16 = p[2] & 0xFFFF; } COUNT(1); } MATRIX_POP = 1; }
static ITCM_CODE void course_row(const Stn *s, int e, int st, int lit, int i, int OX, int OZ, const uint8_t *base) { for (int v = 0; v < 2; v++) { int a = e + v; if (st == 4 && e == 2) a = v ? 4 : 1; int o = a == 0 ? -(TRK_W + 5) * 32 : a == 1 ? -TRK_W * 32 : a == 2 ? -83 : a == 3 ? 83 : a == 4 ? TRK_W * 32 : (TRK_W + 5) * 32, y = a == 0 ? s->sl : a == 5 ? s->sr : s->y + (a == 1 ? s->el : a == 4 ? s->er : 0), t = base[a] + (a == 0 || a == 5 ? 0 : lit) + ((i & 2) && st < 3 ? 1 : 0); GFX_COLOR = (t < 3 ? 3 : t > 30 ? 30 : t) * 0x421; V(s->x + s->nx * o / 127 + OX, y, s->z + s->nz * o / 127 + OZ); } }
static void course(const Cam *c) {
    if (!trk.n) return; int OX = U(pk.ox), OZ = U(pk.oz), n = trk.n; const int GS_ = U(12), N = 49; poly_id(24, 31); GFX_TEX_FORMAT = 0;
    // the fields, in blocks of three cells
    for (int bj = 0; bj < 16; bj++) for (int bi = 0; bi < 16; bi++) { int X = OX + bi * 3 * GS_ - U(300), Z = OZ + bj * 3 * GS_ - U(116), f = see(X + GS_ * 3 / 2, Z + GS_ * 3 / 2, U(28)); if (f < 0) continue; int st = f > U(150) ? 3 : 1; for (int j = 0; j < 3; j += st) { GFX_BEGIN = GL_QUAD_STRIP; const int16_t *A = trk.h + (bj * 3 + j) * N + bi * 3, *B = A + st * N; const uint8_t *p = trk.tone + (A - trk.h), *q = p + st * N; for (int i = 0; i <= 3; i += st) { GFX_COLOR = p[i] * 0x421; V(X + i * GS_, A[i], Z + j * GS_); GFX_COLOR = q[i] * 0x421; V(X + i * GS_, B[i], Z + (j + st) * GS_); } } st_polys += 9 / st / st; st_verts += (3 / st) * (3 / st + 1) * 2; }
    // the ribbon
    static uint8_t near_[N_STN / 12 + 1]; int m = n / 12; for (int k = 0; k < m; k++) { const Stn *s = &trk.s[k * 12 + 6]; int f = see(s->x + OX, s->z + OZ, U(27)); if (f < 0) { near_[k] = 0; continue; } int dx = (s->x + OX - camx) >> 5, dz = (s->z + OZ - camz) >> 5, d = dx * dx + dz * dz; near_[k] = d < 70 * 70 ? 1 : d < 150 * 150 ? 2 : d < 330 * 330 ? 4 : 0; }
    static const uint8_t base[6] = {8, 17, 21, 21, 17, 8}; for (int k = 0; k < m; k++) { int st = near_[k]; if (!st) continue; if (st_verts > detail - 1500 && st > 1) st = 4; int end = k == m - 1 ? n : (k + 1) * 12; for (int e = 0; e < 5; e++) { if (st == 4 && (e == 1 || e == 3)) continue; int cls = -1; for (int i = k * 12;; i += st) { if (i > end) i = end; const Stn *s = &trk.s[i >= n ? i - n : i], *q = &trk.s[i + 1 >= n ? i + 1 - n : i + 1]; int up = (q->y - s->y) >> 2, lit = up > 9 ? 9 : up < -9 ? -9 : up;
                // each face of a jump is a surface of its own, so it is drawn with an edge
                int now = e == 0 || e == 4 ? 26 : st > 2 ? 25 : up > 5 ? 23 : up < -5 ? 22 : 25; if (now != cls) { if (cls >= 0) course_row(s, e, st, lit, i, OX, OZ, base); cls = now; poly_id(now, 31); GFX_TEX_FORMAT = 0; GFX_BEGIN = GL_QUAD_STRIP; }
                course_row(s, e, st, lit, i, OX, OZ, base); st_verts += 2; if (i == end) break; st_polys++; } } GFX_BEGIN = GL_QUADS;
        // the lip of every jump in white, bales on the outside of the corners
        if (st < 4) for (int i = k * 12; i < end; i++) { const Stn *s = &trk.s[i]; if (s->f) { poly_id(27, 31); const Stn *q = &trk.s[i + 1 >= n ? 0 : i + 1]; int w = TRK_W * 32, a = s->nx * w / 127, b = s->nz * w / 127, dx = (q->x - s->x) / 5, dz = (q->z - s->z) / 5; quad(31, s->x - a + OX, s->y + 5, s->z - b + OZ, s->x + a + OX, s->y + 5, s->z + b + OZ, s->x + a + dx + OX, s->y + 5, s->z + b + dz + OZ, s->x - a + dx + OX, s->y + 5, s->z - b + dz + OZ); }
            if (!(i & 3) && abs(s->k) > 26) { int o = (TRK_W + 4) * (s->k > 0 ? -32 : 32), x = s->x + s->nx * o / 127 + OX, z = s->z + s->nz * o / 127 + OZ, y = (s->k > 0 ? s->sl : s->sr) + 8; poly_id(32 + (i >> 2 & 7), 31); slab(i & 4 ? 24 : 9, x, y, z, 30, 42, 30); } else if (!(i & 7)) for (int e = -1; e < 2; e += 2) { int o = (TRK_W + 2) * 32 * e, x = s->x + s->nx * o / 127 + OX, z = s->z + s->nz * o / 127 + OZ, y = s->y; poly_id(40, 31); quad(29, x - 3, y - 20, z, x + 3, y - 20, z, x + 3, y + 38, z, x - 3, y + 38, z); } } }
    // the start: an arch across the course, and lamps on tall poles all round
    { const Stn *s = &trk.s[0]; int x = s->x + OX, z = s->z + OZ, w = (TRK_W + 2) * 32, y = s->y; if (see(x, z, w) >= 0) { poly_id(60, 31); slab(4, x, y - 40, z - w, 12, U(8) + 40, 12); slab(4, x, y - 40, z + w, 12, U(8) + 40, 12); poly_id(61, 31); for (int e = -1; e < 2; e += 2) quad(27, x + e * 14, y + U(6), z - w, x + e * 14, y + U(6), z + w, x + e * 14, y + U(8), z + w, x + e * 14, y + U(8), z - w); poly_id(62, 31); for (int i = 0; i < 10; i++) for (int e = -1; e < 2; e += 2) quad(1, x + e * 18, y + U(6) + (i & 1) * 32, z - w + i * w / 5, x + e * 18, y + U(6) + (i & 1) * 32, z - w + (i + 1) * w / 5, x + e * 18, y + U(7) + (i & 1) * 32, z - w + (i + 1) * w / 5, x + e * 18, y + U(7) + (i & 1) * 32, z - w + i * w / 5); poly_id(28, 31); for (int i = 0; i < 8; i++) quad(i & 1 ? 31 : 3, x - 16, y + 5, z - 256 + i * 64, x + 16, y + 5, z - 256 + i * 64, x + 16, y + 5, z - 192 + i * 64, x - 16, y + 5, z - 192 + i * 64); } }
    for (int i = 0; i < 12; i++) { static const int16_t at[12][2] = {{-60, -88}, {150, -88}, {110, 0}, {-140, 20}, {120, 98}, {-10, 95}, {160, 200}, {-60, 200}, {60, 300}, {-180, 340}, {160, 398}, {-60, 390}}; int x = U(at[i][0]) + OX, z = U(at[i][1]) + OZ, f = see(x, z, U(4)); if (f < 0 || f > U(280)) continue; static int16_t y_[12]; static float mark; if (mark != pk.oz + pk.ox) { mark = pk.oz + pk.ox; for (int k = 0; k < 12; k++) y_[k] = U(moto_h(at[k][0], at[k][1])); } int y = y_[i]; poly_id(41 + (i & 3), 31); slab(2, x, y - 20, z, 8, U(17), 8); slab(2, x, y + U(16), z, 60, 44, 12); poly_id(58, 31); for (int e = -1; e < 2; e++) for (int d = -1; d < 2; d += 2) quad(31, x + e * 38 - 14, y + U(16) + 8, z + d * 15, x + e * 38 + 14, y + U(16) + 8, z + d * 15, x + e * 38 + 14, y + U(16) + 36, z + d * 15, x + e * 38 - 14, y + U(16) + 36, z + d * 15); }
    // the people along the rail at the start
    for (int i = 0; i < 26; i++) { int x = U(-74 + i * 6 + (H16(i, 1, 2) >> 14)) + OX, z = U(-80.5f - (i & 1) * 2) + OZ, f = see(x, z, 40); if (f < 0 || f > U(130) || abs(x - OX) < U(7)) continue; int y = U(moto_h((x - OX) / 32.0f, -81)) + (int)(fabsf(sinf(g.t * 5 + i * 2)) * 9), t = H16(i, 4, 4) >> 12; poly_id(32 + (i & 7), 31); quad(t, x - 17, y, z, x + 17, y, z, x + 13, y + 62, z, x - 13, y + 62, z); quad(26, x - 8, y + 64, z, x + 8, y + 64, z, x + 8, y + 84, z, x - 8, y + 84, z); }
    if (g.mode) for (int i = 0; i < N_RIVAL; i++) bike_(&trk.r[i], i);
    // earth thrown by the back wheel
    { const Rider *r = &rd; if (r->on && r->state == R_GROUND && r->f > 9 && (fabsf(r->steer) > .5f || (pk.held & KEY_A && r->f < 40))) { poly_id(60, 31); int T_ = (int)(g.t * 30); float s = sinf(r->yaw + r->drift), k_ = cosf(r->yaw + r->drift); for (int i = 0; i < 9; i++) { float a = (H16(i, T_, 1) & 255) / 255.0f - .5f, b = (H16(i, T_, 2) & 255) / 255.0f, u = a * 1.6f - r->drift * b * 3, v = -b * 4 - 1.2f; int x = U(r->x + k_ * u + s * v) + OX, z = U(r->z - s * u + k_ * v) + OZ, y = U(r->y) + (int)(b * 40) + (H16(i, T_, 3) >> 11), q = 3 + (i & 3); quad(i & 1 ? 24 : 4, x - q, y, z, x + q, y, z, x + q, y + q * 2, z, x - q, y + q * 2, z); } } } (void)c;
}
// a pair of sliding doors in a brass and iron frame. face 0: they look along z, 1: along x, and n says which way
static void gate(int x, int z, int face, int n, int hw, int h, int y, float open, int s) {
#define GQ(id, u0, u1, y0, y1, o, g) do { int a_ = (u0), b_ = (u1), c_ = y + (y0), d_ = y + (y1), o_ = (o) * n; poly_id(id, 31); notex(fl8(g, s)); if (face) { V(x + o_, c_, z + a_); V(x + o_, d_, z + a_); V(x + o_, d_, z + b_); V(x + o_, c_, z + b_); } else { V(x + a_, c_, z + o_); V(x + a_, d_, z + o_); V(x + b_, d_, z + o_); V(x + b_, c_, z + o_); } COUNT(1); } while (0)
    int fr = U(.8f), sl = (int)(hw * open * .92f); GQ(49, -hw, hw, 0, h, 0, 255); GQ(50, -hw - fr, hw + fr, 0, h + U(1.6f), -4, 24);
    for (int e = -1; e < 2; e += 2) { int in = e * (sl + 1), out = e * hw; GQ(51 + (e > 0), in, out, 0, h, 6, 44); if (open < .7f) { GQ(53, in + e * 14, out - e * 14, h * 9 / 16, h * 14 / 16, 9, 230); GQ(54, in + e * 14, out - e * 14, h / 12, h * 5 / 16, 9, 110); } GQ(55, in, in + e * 6, 0, h, 10, 250); GQ(56, e * hw, e * (hw + fr), 0, h, 14, 20); }
    GQ(57, -hw - fr, hw + fr, h, h + U(1.6f), 14, 20); GQ(58, -hw, hw, h + 12, h + 20, 17, 250); GQ(58, -hw, hw, h + 28, h + 36, 17, 250);
#undef GQ
}
static void place_scene(const Cam *c) {
    if (!pk.ready) return; fogfar = U(400); const Mesh *M = &pk.scene; int16_t next[160], heads[52]; for (int i = 0; i < 52; i++) heads[i] = -1; int OX = U(pk.ox), OZ = U(pk.oz), room = detail - 1150;
    if (M->v) { for (int i = 0; i < M->nc && i < 160; i++) { const int16_t *q = M->ch + i * 4; int f = see(q[0] + OX, q[1] + OZ, q[2]); if (f < 0) continue; f = (f - q[2]) >> 8; if (f < 0) f = 0; if (f > 51) f = 51; next[i] = heads[f]; heads[f] = i; }
        for (int h = 0; h < 52; h++) for (int i = heads[h]; i >= 0; i = next[i]) { int a = M->ch[i * 4 + 3], b = i + 1 < M->nc ? M->ch[i * 4 + 7] : M->nf; if (st_verts + (b - a) * 4 > room) goto out; patch(M, a, b, OX, OZ); } out:; }
    { int z = U(gate_z(g.place)), y = U(place_h(0, gate_z(g.place) + 1)), w = g.place == 1 ? U(5) : U(4); if (g.place != 2) { poly_id(48, 31); box(OX, OZ + z - U(5), U(7), U(4.6f), y - 60, y + U(9), M_TRIM, 0, 0, 40); } gate(OX, OZ + z, 0, 1, w, U(6.5f), y, shut.k == g.place ? shut.open : 0, 0); }
    if (g.place == 3) mountain(c); if (g.place == 1) course(c); tag_ = TAG; rig(); if (!rd.on || rd.state == R_CRASH) pilot(c); tag_ = 0;
}
void shut_draw(void) {                                              // the great doors, closing over the picture. The next place is made ready behind them
    float q = shut.s; q = q * q * (3 - 2 * q); int w = (int)(64 * q + .5f); static uint16_t col[2][64]; if (!col[0][2]) for (int e = 0; e < 64; e++) for (int o = 0; o < 2; o++) col[o][e] = e == 0 ? 0x0202 : e == 2 ? 0x0201 : e > 5 && e % 7 == 0 && o ? 0x0102 : 0x0101;      // counted from the edge that meets
    for (int y = 0; y < 192; y++) { uint16_t *l = page + y * 128 + w - 1, *r = page + y * 128 + 128 - w; const uint16_t *c = col[y & 1]; bool band = y == 14 || y == 15 || y == 18 || y == 173 || y == 176 || y == 177, mid = y > 56 && y < 138, rule = y == 56 || y == 138; for (int e = 0; e < w; e++) { uint16_t v = band || rule ? 0x0202 : mid ? w < 64 && e < 3 ? c[e] : 0x0101 : c[e]; *l-- = v; *r++ = v; } }
    if (w < 64 || !shut.title) return; int k = shut.title; if (k == 5) { for (int i = 0; i < WORD_LINES; i++) ln(24 + wordmark[i][0], 68 + wordmark[i][1], 24 + wordmark[i][2], 68 + wordmark[i][3]); }
    else for (int i = place_word_at[k - 1]; i < place_word_at[k]; i++) ln(place_word[i][0], 68 + place_word[i][1], place_word[i][2], 68 + place_word[i][3]);
    if (shut.note) { top_text(128 - (int)strlen(shut.note) * 3, 121, shut.note, false); return; } static const char *const what[] = {"The course. A dirt bike waits.", "The skate park. A board waits.", "The mountain. A board waits.", "Hangar and bar", "City at night"}; top_text(128 - (int)strlen(what[k - 1]) * 3, 121, what[k - 1], false);
}
// a lamp post he has driven into: over it goes, the way he was going, and lies there with its lamp out
static void fallen(const Wreck *w) {
    float a = g.t - w->t, v = hypotf(w->vx, w->vz), q = a < 0 || a > .5f ? 1 : a * a * 4, c = cosf(q * 1.5f), s = sinf(q * 1.5f); if (v < 1) v = 1; float dx = w->vx / v, dz = w->vz / v, k = 9 * s; int X = U(w->x), Z = U(w->z), tx = X + U(dx * k), tz = Z + U(dz * k), ty = 17 + U(9 * c), px = (int)(dz * 6), pz = (int)(dx * -6), up = q < 1 ? 0 : 6;
    poly_id(60, 31); block(X, 13, Z, 14, 26, 90); notex(q < 1 ? 110 : 60); V(X - px, 19, Z - pz); V(tx - px, ty, tz - pz); V(tx + px, ty + up, tz + pz); V(X + px, 19 + up, Z + pz); COUNT(1); bool lit = a >= 0 && a < 1.5f && H16((int)(a * 22), w->j, 5) & 1; block(tx, ty - (q < 1 ? 0 : 3), tz, 40, 20, lit ? 255 : 40);
    if (a >= 0 && a < .35f) { poly_id(61, 31); notex(255); for (int i = 0; i < 5; i++) { int h = H16(i, w->j, 9), sx = X + (int)(a * ((h & 255) - 128) * 6), sz = Z + (int)(a * ((h >> 8) - 128) * 6), sy = 30 + (int)(a * (.5f - a) * 1200 * (1 + (i & 1))); V(sx, sy, sz); V(sx + 5, sy, sz); V(sx + 5, sy + 5, sz); V(sx, sy + 5, sz); } COUNT(5); } }
// what stands behind something nearer and taller is not sent at all. The view is cut into 32 upright slices; each remembers how high the nearer walls reach in it. Always on the safe side
static int16_t wall_up[32];
ITCM_CODE __attribute__((noinline)) static bool hidden(const Bld *b, bool whole, int dist) {
    int dx = b->x - camx, dz = b->z - camz, f = (dx * fx + dz * fz) >> 12, c = (dx * rx + dz * rz) >> 12, R = b->w + b->d + (dist < U(260) ? U(4) : 24), n = f - R, m = f + R; if (n < U(3)) goto wall;          // a ring round it with everything that sticks out
    { int l = c - R, h = c + R; l = l * 21 / (l < 0 ? n : m) + 15; h = h * 21 / (h < 0 ? m : n) + 17; if (l < 0) l = 0; if (h > 31) h = 31; int up = b->h + U(9) - camy; up = (up << 10) / (up > 0 ? n : m); while (l <= h && wall_up[l] >= up) l++; if (l > h) return true; }
wall:
    if (dist > U(230)) return false; Part p; if (whole || b->type >= 4) { p = part_of(b, 0); if (p.n != 4 || p.a != p.c || p.b != p.d || p.y0 || p.m == M_TRIM) return false; } else { bool t = b->h > U(70); p = (Part){b->x, b->z, t ? b->w : b->w * 29 >> 5, t ? b->d : b->d * 29 >> 5, 0, 0, 0, t ? b->h * 21 >> 5 : b->h, 4, 0}; }
    { int f0 = 1 << 20, f1 = 0, c0 = f0, c1 = -f0; for (int i = 0; i < 4; i++) { dx = p.x - camx + (i & 1 ? p.a : -p.a); dz = p.z - camz + (i & 2 ? p.b : -p.b); f = (dx * fx + dz * fz) >> 12; if (f < U(3)) return false; c = ((dx * rx + dz * rz) >> 12) * 168 / f; if (c < c0) c0 = c; if (c > c1) c1 = c; if (f < f0) f0 = f; if (f > f1) f1 = f; }
    c0 = ((c0 + 7) >> 3) + 18; c1 = (c1 >> 3) + 14; if (c0 < 0) c0 = 0; if (c1 > 31) c1 = 31; if (c0 > c1) return false; int up = p.y1 - camy; up = (up << 10) / (up > 0 ? f1 : f0) - 24; if (up < -32000) up = -32000; if (up > 32000) up = 32000; for (int i = c0; i <= c1; i++) if (wall_up[i] < up) wall_up[i] = up; }
    return false;
}
int reach = U(170);                                                // how far out buildings are drawn in full. main.c moves it slowly
int packed_;                                                         // 1 when the 3D chip's list ran nearly full
static uint32_t full_[32];
static Bld *list[420]; static int16_t lnext[420], head[84], ldist[420];
ITCM_CODE __attribute__((noinline)) static void ground_quad(int texo, int sx, int sy, int pal, int x0, int x1, int z0, int z1, int y, int u, int v, bool turn) {
    tex(texo, sx, sy, pal); int a = haze(x0, z0), b = haze(x0, z1), c = haze(x1, z1), d = haze(x1, z0); HC(a); T(0, 0); V(x0, y, z0); if (!turn) { HC(b); T(0, v); V(x0, y, z1); HC(c); T(u, v); V(x1, y, z1); HC(d); T(u, 0); V(x1, y, z0); } else { HC(d); T(0, v); V(x1, y, z0); HC(c); T(u, v); V(x1, y, z1); HC(b); T(u, 0); V(x0, y, z1); } COUNT(1);
}

#pragma GCC push_options
#pragma GCC optimize("Os")
// ---------------------------------------------------------------- the night: whoever is out looking, whoever he is after, and where to go next
static void disc(int x, int y, int z, int r) { for (int q = 0; q < 6; q += 2) { int e[4] = {0, q + 1, q + 2, (q + 3) & 7}; for (int m = 0; m < 4; m++) V(x + (oct[e[m]][0] * r >> 6), y, z + (oct[e[m]][1] * r >> 6)); COUNT(1); } }
static void ray(float x, float y, float z, float X, float Y, float Z, float r, bool hot) {       // a searchlight: a cone of light, and the pool where it lands. When it is on him only the heart of it is drawn, or he could not see for it
    int x0 = U(x), y0 = U(y), z0 = U(z), x1 = U(X), y1 = U(Y), z1 = U(Z), a = U(.7f), b = U(r); float dx = X - x, dz = Z - z, D = hypotf(dx, dz) + .1f; int f = see((x0 + x1) / 2, (z0 + z1) / 2, U(D / 2 + r)); if (f < 0) return; int px_ = rx, pz_ = rz; if (fabsf(y - Y) < D * .3f) { px_ = (int)(dz / D * 4096); pz_ = (int)(-dx / D * 4096); }
    for (int k = hot; k < 2; k++) { int A = k ? a / 2 : a, B = k ? b / (hot ? 5 : 2) : b; poly_id(50 + k, 5); notex(255); V(x0 - (px_ * A >> 12), y0, z0 - (pz_ * A >> 12)); V(x0 + (px_ * A >> 12), y0, z0 + (pz_ * A >> 12)); V(x1 + (px_ * B >> 12), y1, z1 + (pz_ * B >> 12)); V(x1 - (px_ * B >> 12), y1, z1 - (pz_ * B >> 12)); COUNT(1); }
    poly_id(52, hot ? 9 : 12); disc(x1, y1 + 8, z1, b); poly_id(59, 31); block(x0, y0 - U(1.2f), z0, U(2.2f), U(2.4f), 255); }
static void heli(const Heli *h) {
    float s = sinf(h->yaw), c = cosf(h->yaw); int X = U(h->x), Y = U(h->y), Z = U(h->z), sn = (int)(s * 4096), cs = (int)(c * 4096); if (see(X, Z, U(14)) < 0) return;
#define HV(a, b, y) V(X + (((a) * cs + (b) * sn) >> 12), Y + (y), Z + (((b) * cs - (a) * sn) >> 12))
    static const int16_t hull[6][4] = {{150, 14, -18, -34}, {118, 46, 40, -52}, {40, 54, 74, -58}, {-60, 48, 70, -44}, {-110, 14, 44, 6}, {-300, 6, 46, 28}};        // along, half width, top, bottom: a cabin that narrows to a tail
    for (int i = 0; i < 5; i++) { const int16_t *p = hull[i], *q = hull[i + 1]; for (int e = -1; e < 2; e += 2) { poly_id(20 + (e > 0), 31); notex(i == 1 ? 210 : i == 0 ? 120 : 40); HV(e * p[1], p[0], p[3]); HV(e * p[1], p[0], p[2]); HV(e * q[1], q[0], q[2]); HV(e * q[1], q[0], q[3]); COUNT(1); } poly_id(22, 31); notex(i == 0 ? 220 : 16); HV(-p[1], p[0], p[2]); HV(p[1], p[0], p[2]); HV(q[1], q[0], q[2]); HV(-q[1], q[0], q[2]); notex(8); HV(-p[1], p[0], p[3]); HV(p[1], p[0], p[3]); HV(q[1], q[0], q[3]); HV(-q[1], q[0], q[3]); COUNT(2); }
    poly_id(23, 31); notex(200); HV(0, -300, 30); HV(0, -330, 110); HV(0, -300, 110); HV(0, -260, 44); COUNT(1); notex(60); for (int e = -1; e < 2; e += 2) { HV(e * 50 - 5, 110, -92); HV(e * 50 + 5, 110, -92); HV(e * 50 + 5, -90, -92); HV(e * 50 - 5, -90, -92); COUNT(1); }
    float a = g.t * 23; poly_id(53, 7); notex(255); { int r = U(8.5f); for (int q = 0; q < 6; q += 2) { int e[4] = {0, q + 1, q + 2, (q + 3) & 7}; for (int m = 0; m < 4; m++) V(X + (oct[e[m]][0] * r >> 6), Y + 96, Z + (oct[e[m]][1] * r >> 6)); COUNT(1); } } poly_id(24, 31); notex(16); for (int k = 0; k < 2; k++) { int u = (int)(sinf(a + k * PI_F / 2) * U(9)), v = (int)(cosf(a + k * PI_F / 2) * U(9)), pu = v >> 5, pv = -u >> 5; V(X + u + pu, Y + 98, Z + v + pv); V(X + u - pu, Y + 98, Z + v - pv); V(X - u - pu, Y + 98, Z - v - pv); V(X - u + pu, Y + 98, Z - v + pv); COUNT(1); }
    if ((int)(g.t * 3) & 1) { poly_id(25, 31); block(X, Y - 70, Z, 22, 22, 255); } }
static void beacon(float x, float y, float z, bool ring) {         // go here: the same pillar of light as over the rifle case
    int X = U(x), Z = U(z), Y = U(y), f = see(X, Z, U(6)); if (f < 0) return; poly_id(62, 31); if (f > U(9)) block(X, Y + U(6), Z, 6 + f / 160, U(15) + (int)(sinf(g.t * 3) * 40), 255); if (ring && f < U(170)) { int r = U(3.2f) + (int)(sinf(g.t * 5) * 10); poly_id(61, 31); notex(255); for (int e = -1; e < 2; e += 2) { flatq(X + e * r - 5, X + e * r + 5, Z - r, Z + r, Y + 8); flatq(X - r, X + r, Z + e * r - 5, Z + e * r + 5, Y + 8); } } }
static bool his_; static void boat(int k, float x, float z, float yaw);
static void tail_car(float x, float z, float yaw) {                // a saloon free to turn corners: the camera is put in its own axes, and it is drawn square on
    int X = U(x), Z = U(z), f = see(X, Z, U(8)); if (f < 0) return; float s = sinf(yaw), c = cosf(yaw), dx = (camx - X) * c - (camz - Z) * s, dz = (camx - X) * s + (camz - Z) * c; int kx = camx, kz = camz, co = (int)(c * 4096), si = (int)(s * 4096); Car k = {.on = true, .dir = 1, .type = 1, .off = x - 2.2f, .z = z}; camx = X + (int)dx; camz = Z + (int)dz;
    int px_ = X - ox, pz_ = Z - oz; MATRIX_PUSH = 0; int m[12] = {co, 0, -si, 0, 4096, 0, si, 0, co, px_ - (int)(((int64_t)px_ * co + (int64_t)pz_ * si) >> 12), 0, pz_ - (int)(((int64_t)pz_ * co - (int64_t)px_ * si) >> 12)}; for (int i = 0; i < 12; i++) MATRIX_MULT4x3 = m[i]; vehicle_(&k, f); MATRIX_POP = 1; camx = kx; camz = kz; }
static void cop_lights(const Car *k, int f) {                      // a white door, and a bar that turns
    const CarShape *s = &car_shape[1]; int x = U(car_x(k)), z = U(k->z), w = s->W, side = camx > x ? 1 : -1, top = 12 + s->p[2][1]; bool a = (int)(g.t * 6) & 1; poly_id(next_id(f), 31); notex(250); int X = x + side * (w + 3), h = s->H / 2 - 4; V(X, 26, z - 34); V(X, h, z - 34); V(X, h, z + 34); V(X, 26, z + 34); COUNT(1);
    for (int e = -1; e < 2; e += 2) { poly_id(26 + (e > 0), 31); bool on = (e > 0) == a; block(x + (rx * e * 15 >> 12), top, z + (rz * e * 15 >> 12), 28, on ? 26 : 18, on ? 255 : 0); } poly_id(54, a ? 9 : 5); notex(255); disc(x + (a ? 40 : -40), 16, z, U(5)); }
static bool open_(int k) { return nt.job[k].ready && nt.job[k].state == NJ_OPEN; }
static void waiting(float x, float y, float z, int type, int frame, const Cam *c) { Person q = {.x = x, .z = z, .y = y, .type = type, .id = 1, .yaw = atan2f(c->x - x, c->z - z), .frame = (int)(g.t * 2) & 1 ? frame : 1}; person_far = U(200); person(&q, c); person_far = U(74); }
static void parcel(float x, float y, float z, bool big) { int X = U(x), Z = U(z), Y = U(y), w = big ? 40 : 24; if (see(X, Z, 90) < 0) return; poly_id(28, 31); box(X, Z, w, w, Y, Y + w + 8, M_TRIM, 0, 0, 226); poly_id(29, 31); notex(0); flatq(X - w, X + w, Z - 5, Z + 5, Y + w + 10); flatq(X - 5, X + 5, Z - w, Z + w, Y + w + 10); }
static void launch(float x, float z, float yaw, float v) {         // the smuggler's: one of the marina's hulls, and the white water it leaves
    his_ = true; boat(B_SHEARWATER, x, z, yaw); his_ = false; if (v < 5 || see(U(x), U(z), U(40)) < 0) return; float s = sinf(yaw), c = cosf(yaw); int y = U(water_h(x - s * 9, z - c * 9)) + 8; poly_id(1, 31); for (int e = -1; e < 2; e++) for (int i = 0; i < 4; i++) { float a = 4 + i * 7, b = a + 6, o = e * (1.6f + a * .3f), q = e * (1.6f + b * .3f), w = e ? .5f - i * .1f : 1.2f - i * .25f; notex(244 - i * 34);
#define WQ(A, O) V(U(x - s * (A) + c * (O)), y, U(z - c * (A) - s * (O)))
        WQ(a, o - w); WQ(a, o + w); WQ(b, q + w); WQ(b, q - w); COUNT(1); } }
static void night_scene(const Cam *c) {
    const Pilot *p = &g.p; if (p->on && p->state != P_DRIVE && p->state != P_BOAT && p->state != P_HANG && p->y > p->gy + 1.2f && p->y - p->gy < 75) { float k = 1 - (p->y - p->gy) / 90; poly_id(3, 8 + (int)(k * 12)); notex(0); disc(U(p->x), U(p->gy) + 12, U(p->z), U(1.1f + (1 - k) * 1.6f)); }        // the shadow he will land on
    if (p->on && p->cue) { poly_id(62, 31); float x = p->x, y = p->y + 2, z = p->z, vy = p->vy + 6; for (int i = 0; i < 5; i++) { float dt = .13f; x += p->vx * dt; z += p->vz * dt; y += vy * dt; vy -= 34 * dt; block(U(x), U(y), U(z), 11 - i, 11 - i, 255); } }       // let go now, and this is the way he goes
    if (!nt.on || !g.live) return; if (nt.phase != NP_NIGHT) return;
    if (nt.cur == JOB_TAIL) { tail_car(nt.tx, nt.tz, nt.tyaw); if (nt.look > 0) { poly_id(55, 7); notex(255); disc(U(nt.tx), 18, U(nt.tz), U(nt.reach > 50 ? 29 * 1.75f : nt.reach)); } }
    if (nt.cur == JOB_CHASE) { Person q = {.x = nt.qx, .z = nt.qz, .y = nt.qy, .yaw = nt.qyaw, .type = 1, .id = 1, .frame = nt.fly > 0 ? 2 : nt.rest > 1.2f ? 1 : (int)(g.t * 6) & 3}; person_far = U(300); person(&q, c); person_far = U(74); }
    if (nt.cur == JOB_BOAT || (nt.cur < 0 && nt.heat < 1 && open_(JOB_BOAT))) { const NJob *J = &nt.job[JOB_BOAT]; bool go = nt.cur == JOB_BOAT; float x = go ? nt.qx : J->x, z = go ? nt.qz : J->z, w = go ? nt.qyaw : 0; launch(x, z, w, go ? nt.tv : 0); if (!go) beacon(x, 2, z, false); }
    if (nt.cur == JOB_DROP || nt.cur == JOB_RIDE || nt.cur == JOB_ROOF) { if (nt.set) { beacon(nt.qx, nt.qy, nt.qz, true); if (nt.cur == JOB_DROP) tail_car(nt.qx + 7, nt.qz, PI_F); if (nt.cur == JOB_ROOF) parcel(nt.qx, nt.qy, nt.qz, false); } }
    if (nt.cur < 0 && nt.heat < 1) { for (int k = JOB_DROP; k <= JOB_ROOF; k++) { const NJob *J = &nt.job[k]; if (!open_(k)) continue; beacon(J->x, J->y, J->z, true); if (k == JOB_RIDE) waiting(J->x, J->y, J->z, 0, 4, c); else parcel(J->x, J->y, J->z, k == JOB_DROP); } if (nt.job[JOB_TAIL].ready && nt.job[JOB_TAIL].state == NJ_OPEN) { const NJob *J = &nt.job[JOB_TAIL]; tail_car(J->x, J->z, nt.rz[1] > nt.rz[0] ? 0 : PI_F); beacon(J->x, 2, J->z, false); } if (nt.job[JOB_CHASE].ready && nt.job[JOB_CHASE].state == NJ_OPEN) { const NJob *J = &nt.job[JOB_CHASE]; Person q = {.x = J->x, .z = J->z, .y = J->y, .type = 1, .id = 1, .frame = 1}; person_far = U(200); person(&q, c); person_far = U(74); beacon(J->x, J->y, J->z, true); } }
    for (int i = 0; i < 2; i++) { const Beam *b = &nt.beam[i]; if (b->on) ray(b->x, b->y, b->z, b->px, b->py, b->pz, 8, b->hit); } if (nt.heli.on) { heli(&nt.heli); ray(nt.heli.x, nt.heli.y - 2, nt.heli.z, nt.heli.px, nt.heli.py, nt.heli.pz, 7.5f, nt.heli.hit); }
}
// over the picture: the hour, the three jobs, how badly he is wanted, and which way to go
static void bar_(int x, int y, int w, float v, bool hot) { slab_(x - 1, y - 1, x + w + 1, y + 8); int n = (int)(v * w); for (int j = 0; j < 7; j++) for (int i = 0; i < w; i++) { bool e = !j || j == 6 || !i || i == w - 1; if (e || (i < n && (!hot || (int)(g.t * 8) & 1 || j > 1))) px(x + i, y + j, 2); } }
static void pointer(float x, float y, float z, bool blink) {       // a white arrowhead with a black edge over whatever he is after, on top of everything
    const Cam *c = &eye_; float cy = cosf(c->yaw), sy = sinf(c->yaw), cp = cosf(c->pitch), sp = sinf(c->pitch), cr = cosf(c->roll), sr = sinf(c->roll), dx = x - c->x, dz = z - c->z, h = y - c->y, f = dx * sy + dz * cy, s = dx * cy - dz * sy, F = f * cp + h * sp, u = h * cp - f * sp; if (F < 3) return; int X = 128 + (int)((s * cr + u * sr) * FOCAL / F), Y = 92 - (int)((u * cr - s * sr) * FOCAL / F) + (int)(sinf(g.t * 5) * 2); if (X < 8 || X > 247) return; if (Y < 58) Y = 58; if (Y > 165) return;
    for (int j = -1; j < 9; j++) { int w = 7 - j; if (j < 0) w = 7; for (int i = -w; i <= w; i++) px(X + i, Y - 8 + j, j < 0 || abs(i) > w - 2 || j > 5 ? 1 : blink ? 1 : 2); } }
#pragma GCC push_options
#pragma GCC optimize("Os")
static void dash(int x0, int y0, int x1, int y1) { int n = abs(x1 - x0) > abs(y1 - y0) ? abs(x1 - x0) : abs(y1 - y0); for (int w = 1; w <= 2; w++) for (int i = 0; i <= n; i++) { int x = x0 + (x1 - x0) * i / (n ? n : 1), y = y0 + (y1 - y0) * i / (n ? n : 1); if (w == 1) { px(x, y - 1, 1); px(x, y + 1, 1); px(x - 1, y, 1); px(x + 1, y, 1); } else px(x, y, 2); } }        // a light line with a dark edge
static void digits(char *t, int v) { int n = 0; if (v < 0) v = 0; if (v >= 1000) t[n++] = '0' + v / 1000 % 10; if (v >= 100) t[n++] = '0' + v / 100 % 10; if (v >= 10) t[n++] = '0' + v / 10 % 10; t[n++] = '0' + v % 10; t[n] = 0; }
// what is thrown on the glass of the fighter: speed, height, how many times his weight he is pulling, the horizon, and where he is really going
void fighter_hud(void) {
    if (g.craft != V_PEREGRINE || g.p.on || !g.live || g.jet.state != J_FLY || hang.on) return; char u[16]; digits(u, (int)(g.speed * 2.2f)); top_text(14, 138, u, true); digits(u, (int)(g.y - 1.6f)); top_text(242 - (int)strlen(u) * 6, 138, u, true);
    if (g.speed > MACH * .5f) { int m = (int)(g.speed * 10 / MACH); u[0] = 'M'; u[1] = ' '; u[2] = '0' + m / 10; u[3] = '.'; u[4] = '0' + m % 10; u[5] = 0; top_text(14, 152, u, true); } if (ft.load > 1.6f) { int m = (int)(ft.load * 10); u[0] = '0' + m / 10; u[1] = '.'; u[2] = '0' + m % 10; u[3] = ' '; u[4] = 'G'; u[5] = 0; top_text(14, 124, u, true); } if (ft.gear) top_text(206, 152, "Wheels", true);
    if (ft.ground) return; float s = sinf(eye_.roll), c = cosf(eye_.roll); for (int k = -1; k < 2; k++) { float a = k * .35f - eye_.pitch; if (fabsf(a) > .5f) continue; int h = (int)(tanf(a) * FOCAL); for (int e = -1; e < 2; e += 2) { int a0 = e * (k ? 34 : 30), a1 = e * (k ? 50 : 66); dash(128 + (int)(a0 * c - h * s), 96 - (int)(a0 * s + h * c), 128 + (int)(a1 * c - h * s), 96 - (int)(a1 * s + h * c)); } }
    { float a = wrapf(g.yaw - eye_.yaw), b = ft.path - eye_.pitch; int x = 128 + (int)(tanf(clampf(a, -.6f, .6f)) * FOCAL), y = 96 - (int)(tanf(clampf(b, -.45f, .45f)) * FOCAL); for (int i = 0; i < 20; i++) { float q = i * PI_F / 10; px(x + (int)(cosf(q) * 5.4f), y + (int)(sinf(q) * 5.4f), 1); px(x + (int)(cosf(q) * 4.4f), y + (int)(sinf(q) * 4.4f), 2); } dash(x - 12, y, x - 5, y); dash(x + 5, y, x + 12, y); dash(x, y - 9, x, y - 5); }
    float d; int l; if (on_approach(&d, &l) && g.y < 130) { slab_(94, 152, 162, 172); for (int i = 0; i < 4; i++) for (int y = 0; y < 7; y++) for (int x = 0; x < 9; x++) if (i < l || !x || !y || x == 8 || y == 6) px(100 + i * 16 + x, 154 + y, 2); digits(u, (int)(d / 10) * 10); strcat(u, "m"); top_text(129 - (int)strlen(u) * 3, 163, u, false); }
}
#pragma GCC pop_options
static void clock_(char *u, float s) { int n = (int)s; u[0] = '0' + n / 60; u[1] = ':'; u[2] = '0' + n % 60 / 10; u[3] = '0' + n % 10; u[4] = 0; }
void night_hud(void) {
    if (!nt.on || nt.phase != NP_NIGHT || !g.live || g.place || hang.on || sn.on) return; char t[16]; night_time(t, sizeof t); int w = strlen(t) * 6; top_text(250 - w, 6, t, true);
    slab_(210, 17, 246, 27); for (int k = 0; k < N_NJOB; k++) { int st = nt.job[nt.slot[k]].state; bool full = st == NJ_DONE || (st == NJ_AWAY && (int)(g.t * 4) & 1); for (int j = 0; j < 7; j++) for (int i = 0; i < 7; i++) if (full || !i || !j || i == 6 || j == 6) px(212 + k * 12 + i, 18 + j, 2); }
    if (nt.sayt > 0 && nt.say) top_text(128 - (int)strlen(nt.say) * 3, 34, nt.say, true); int L = (int)nt.heat;
    if (L) { const char *q = nt.grip > .02f ? "Keep moving" : nt.seen ? "Seen" : nt.cur == JOB_RIDE ? "Drive" : "Hide"; top_text(10, 6, q, true); if (nt.cur == JOB_RIDE) { char u[12]; clock_(u, nt.left); top_text(strlen(q) * 6 + 20, 6, u, true); } slab_(8, 17, 46, 27); for (int i = 0; i < 3; i++) for (int j = 0; j < 8; j++) for (int e = 4 - j / 2; e <= 4 + j / 2; e++) if (i < L || j == 7 || e == 4 - j / 2 || e == 4 + j / 2) px(10 + i * 12 + e, 18 + j, 2); if (nt.grip > .02f) bar_(48, 18, 40, nt.grip, true); }
    else if (nt.cur == JOB_TAIL) { top_text(10, 6, nt.look > 0 ? "He is looking" : nt.far > .1f ? "Losing him" : "Suspicion", true); bar_(10, 18, 60, nt.far > nt.susp ? nt.far : nt.susp, nt.look > 0); }
    else if (nt.cur == JOB_CHASE || nt.cur > JOB_SHOT) { char u[12]; clock_(u, nt.left); top_text(10, 6, u, true); if (nt.cur == JOB_BOAT) { top_text(46, 6, "Alongside", true); bar_(10, 18, 60, nt.rest, nt.rest > .01f); } if (nt.cur == JOB_ROOF) { slab_(8, 17, 46, 27); for (int k = 0; k < 3; k++) for (int j = 0; j < 7; j++) for (int i = 0; i < 7; i++) if (k < nt.leaps || !i || !j || i == 6 || j == 6) px(10 + k * 12 + i, 18 + j, 2); } }
    if (L && nt.cur != JOB_RIDE) return; float x, y, z, X = g.p.on ? g.p.x : g.x, Z = g.p.on ? g.p.z : g.z, bd = 1e9f, bx_ = 0, by_ = 0, bz_ = 0; for (int k = 0; k < N_KIND; k++) if ((nt.cur < 0 || nt.cur == k) && night_mark(k, &x, &y, &z)) { float d = hypotf(x - X, z - Z); if (d < bd) { bd = d; bx_ = x; by_ = y; bz_ = z; } } if (bd > 1e8f) return; pointer(bx_, by_ + 5, bz_, nt.look > 0 && nt.cur == JOB_TAIL && (int)(g.t * 8) & 1); if (bd < 18) return;
    float a = wrapf(atan2f(bx_ - X, bz_ - Z) - view_yaw); int side = a > .62f ? 1 : a < -.62f ? -1 : 0; if (side) { int x0 = side > 0 ? 246 : 9, y0 = 96; for (int e = -9; e < 10; e++) for (int i = -2; i < 9; i++) { int d = 6 - abs(e) * 2 / 3; px(x0 - side * i + side * 2, y0 + e, abs(e) < 8 && i < 8 && i >= 8 - d ? 2 : 1); } }        // off to the side: a wedge at the edge of the picture
    int m = (int)(bd / 10) * 10; char u[10]; int n = 0; if (m >= 1000) u[n++] = '0' + m / 1000 % 10; if (m >= 100) u[n++] = '0' + m / 100 % 10; u[n++] = '0' + m / 10 % 10; u[n++] = '0'; u[n++] = 'm'; u[n] = 0; top_text(side > 0 ? 250 - n * 6 : side < 0 ? 8 : 128 - n * 3, side ? 110 : 6, u, true);
}
// ---------------------------------------------------------------- the hangar inside Luna: ribs, a turntable, one vehicle under the lamp, the hatch open on the sky behind it
// It is furnished as a gentleman's garage of the 1950s: chequered floor, walnut and brass, a bar, a jukebox, a leather chair under a lamp
static void bx(float x, float z, float w, float d, float y0, float y1, int grey) { box(U(x), U(z), U(w), U(d), U(y0), U(y1), M_TRIM, 0, 0, grey); }
static void wq(float x0, float y0, float x1, float y1, float z, int grey) { int a = U(x0), b = U(x1), c = U(y0), d = U(y1), Z = U(z); notex(grey); V(a, c, Z); V(a, d, Z); V(b, d, Z); V(b, c, Z); COUNT(1); }      // flat, facing him
static void w4(const float *q, float z, int grey) { notex(grey); for (int i = 0; i < 4; i++) V(U(q[i * 2]), U(q[i * 2 + 1]), U(z)); COUNT(1); }
static void lampshade(float x, float z, float a, float b, float y0, float y1, int n) { Part q = {U(x), U(z), U(a), U(a), U(b), U(b), U(y0), U(y1), n, M_TRIM}; frustum(&q, 0, 0); }
#define BACK 21
#define SHIFT(dx, dz) do { MATRIX_PUSH = 0; MATRIX_TRANSLATE = U(dx); MATRIX_TRANSLATE = 0; MATRIX_TRANSLATE = U(dz); camx -= U(dx); camz -= U(dz); } while (0)       // furnish somewhere else in the room
#define BACK_TO(dx, dz) do { MATRIX_POP = 1; camx += U(dx); camz += U(dz); } while (0)
#define FAR_END 44
#define NEAR_END -70
static void decor(void) {
    SHIFT(0, FAR_END - BACK);
    // the far wall: walnut to waist height, paper above, round the hatch
    for (int e = -1; e < 2; e += 2) { const float lo[8] = {e * 20.0f, 0, e * 28.0f, 7, e * 8.6f, 7, e * 8.6f, 0}, up[8] = {e * 28.0f, 7, e * 24.0f, 15, e * 8.6f, 15, e * 8.6f, 7}; poly_id(9, 31); w4(lo, BACK, 48); poly_id(10, 31); w4(up, BACK, 128); poly_id(11, 31); for (int k = 0; k < 5; k++) wq(e * (10.4f + k * 1.9f), .8f, e * (11.6f + k * 1.9f), 6, BACK - .1f, 84); poly_id(12, 31); wq(e * 8.6f, 6.8f, e * 27.6f, 7.3f, BACK - .15f, 240); poly_id(13, 31); wq(e * 8.6f, 0, e * 9.2f, 11, BACK - .2f, 240); }
    { static const float hd[8] = {-24, 15, -10.7f, 20.5f, 10.7f, 20.5f, 24, 15}; poly_id(14, 31); w4(hd, BACK, 72); wq(-8.6f, 10.4f, 8.6f, 15, BACK, 72); poly_id(13, 31); wq(-9.2f, 10.4f, 9.2f, 11, BACK - .2f, 240); }
    // framed: a wing, a coupe, a tower
    for (int k = 0; k < 2; k++) { float x = k ? 13.6f : -13.6f, z = BACK - .3f; poly_id(15, 31); wq(x - 2.6f, 9, x + 2.6f, 13, z, 24); poly_id(16, 31); wq(x - 2.2f, 9.4f, x + 2.2f, 12.6f, z - .1f, 236); poly_id(17, 31); if (k) { const float a[8] = {x - 1.8f, 10.2f, x - .2f, 11.7f, x + .2f, 11.7f, x + 1.8f, 10.2f}, b[8] = {x - .5f, 10.4f, x, 12.2f, x, 12.2f, x + .5f, 10.4f}; w4(a, z - .2f, 10); w4(b, z - .2f, 10); } else { const float a[8] = {x - 1.8f, 10.1f, x - 1.7f, 10.8f, x + 1.8f, 10.8f, x + 1.8f, 10.1f}, b[8] = {x - .9f, 10.8f, x - .3f, 11.5f, x + .5f, 11.5f, x + 1.1f, 10.8f}; w4(a, z - .2f, 10); w4(b, z - .2f, 10); } }
    // the starburst clock over the hatch, and it keeps time
    { static const int8_t C[12] = {0, 32, 55, 64, 55, 32, 0, -32, -55, -64, -55, -32}; int z = U(BACK - .3f), cy_ = U(15.4f); poly_id(43, 31); notex(255); for (int i = 0; i < 12; i++) { int L = i & 1 ? 76 : 118, x = C[i] * L / 64, y = C[(i + 3) % 12] * L / 64, a = C[(i + 3) % 12] * 17 / 64, b = -C[i] * 17 / 64; V(a, cy_ + b, z); V(x, cy_ + y, z); V(x + 1, cy_ + y, z); V(-a, cy_ - b, z); COUNT(1); } poly_id(44, 31); notex(8); z -= 4; for (int i = 0; i < 12; i += 2) { V(0, cy_, z); V(C[i] * 5 / 8, cy_ + C[(i + 3) % 12] * 5 / 8, z); V(C[i + 1] * 5 / 8, cy_ + C[(i + 4) % 12] * 5 / 8, z); V(C[(i + 2) % 12] * 5 / 8, cy_ + C[(i + 5) % 12] * 5 / 8, z); COUNT(1); }
        poly_id(45, 31); notex(255); z -= 4; for (int h = 0; h < 2; h++) { float a = g.t * (h ? .1f : .0084f) + 1; int L = h ? 33 : 22, x = (int)(sinf(a) * L), y = (int)(cosf(a) * L), u = (int)(cosf(a) * 4), w = (int)(-sinf(a) * 4); V(-u, cy_ - w, z); V(x - u, cy_ + y - w, z); V(x + u, cy_ + y + w, z); V(u, cy_ + w, z); COUNT(1); } }
    BACK_TO(0, FAR_END - BACK);
    // everything he could sit on, lean on or pour from is measured against him: he is 2.7 high
    // the jukebox, left of the hatch
    { const float x = JUKE_X, z = JUKE_Z; const float top[8] = {x - .95f, 2.1f, x - .55f, 2.85f, x + .55f, 2.85f, x + .95f, 2.1f}, la[8] = {x - .72f, 1.4f, x - .72f, 2.05f, x + .72f, 2.05f, x + .72f, 1.4f}, lb[8] = {x - .72f, 2.05f, x - .42f, 2.62f, x + .42f, 2.62f, x + .72f, 2.05f}; poly_id(31, 31); bx(x, z, .95f, .5f, 0, 2.1f, 20); w4(top, z - .5f, 20); poly_id(32, 31); int on = ((int)(g.t * 1.2f) & 1) ? 255 : 200; w4(la, z - .57f, on); w4(lb, z - .57f, on); poly_id(30, 31); for (int k = 0; k < 4; k++) wq(x - .62f + k * .36f, .25f, x - .46f + k * .36f, 1.2f, z - .57f, 200); }
    // the bar along the left wall: counter, brass rail, lit shelves of bottles, four stools
    { const float z = -61, x = -15.6f; poly_id(24, 31); bx(x, z, .5f, 5, 0, 1.6f, 30); poly_id(25, 31); bx(x, z, .72f, 5.2f, 1.6f, 1.78f, 240); poly_id(23, 31); bx(x + .75f, z, .05f, 5, .28f, .4f, 240);
        poly_id(26, 31); bx(-19.2f, z, .3f, 5, 0, 1.5f, 40); poly_id(20, 31); bx(-19.5f, z, .1f, 5, 1.5f, 4.4f, 225); poly_id(21, 31); bx(-19.2f, z, .3f, 5.2f, 2.85f, 2.97f, 16); bx(-19.2f, z, .3f, 5.2f, 4.4f, 4.6f, 16);
        poly_id(22, 31); for (int k = 0; k < 12; k++) { static const uint8_t h[6] = {8, 6, 9, 7, 9, 6}; float Z = z - 4.2f + (k % 6) * 1.7f, y = k < 6 ? 1.5f : 2.97f, t = y + h[(k * 5 + k / 6) % 6] * .1f; bx(-19, Z, .16f, .16f, y, t, 12); bx(-19, Z, .06f, .06f, t, t + .25f, 12); }
        for (int k = 0; k < 4; k++) { float Z = z - 3.6f + k * 2.4f; poly_id(29 + (k & 1) * 4, 31); bx(x + 1.7f, Z, .07f, .07f, 0, 1.1f, 240); bx(x + 1.7f, Z, .36f, .36f, 1.1f, 1.28f, 16); }
        for (int k = 0; k < 3; k++) { float Z = z - 3.2f + k * 3.2f; poly_id(27, 31); bx(x, Z, .03f, .03f, 4.6f, 12, 240); lampshade(x, Z, .6f, .15f, 4, 4.6f, 8); } }
    // the lounge: rug, a sofa and two club chairs round a low table, a standard lamp, a globe
    { poly_id(7, 31); notex(200); flatq(U(8.2f), U(17.6f), U(-66.4f), U(-55.6f), 6); notex(30); flatq(U(8.7f), U(17.1f), U(-65.9f), U(-56.1f), 8);
        poly_id(33, 31); bx(16.2f, -61, .8f, 2.6f, .15f, .72f, 215); poly_id(34, 31); bx(16.9f, -61, .25f, 2.6f, .72f, 1.55f, 175); poly_id(35, 31); for (int e = -1; e < 2; e += 2) bx(16.2f, -61 + e * 2.8f, .85f, .22f, .15f, 1.05f, 130);
        for (int k = 0; k < 2; k++) { float x = 10.6f, z = -62.7f + k * 3.4f; poly_id(36 + k * 4, 31); bx(x, z, .7f, .65f, .15f, .7f, 215); poly_id(37 + k * 4, 31); bx(x - .62f, z, .2f, .65f, .7f, 1.5f, 175); poly_id(38 + k * 4, 31); for (int e = -1; e < 2; e += 2) bx(x, z + e * .82f, .72f, .17f, .15f, 1, 130); }
        poly_id(39, 31); bx(13.4f, -61, .06f, .06f, 0, .5f, 240); bx(13.4f, -61, .75f, 1.3f, .5f, .62f, 215); poly_id(28, 31); bx(13.3f, -60.4f, .1f, .1f, .62f, .95f, 12); bx(13.6f, -61.6f, .22f, .16f, .62f, .7f, 12);
        poly_id(43, 31); bx(16.8f, -65.2f, .22f, .22f, 0, .08f, 240); bx(16.8f, -65.2f, .05f, .05f, .08f, 2.4f, 240); poly_id(44, 31); lampshade(16.8f, -65.2f, .55f, .3f, 2.4f, 3, 8); poly_id(46, 5); notex(255); flatq(U(15), U(18.4f), U(-67), U(-63.4f), 11);
        poly_id(45, 31); bx(16.8f, -57, .07f, .07f, 0, .8f, 240); lampshade(16.8f, -57, .3f, .6f, .8f, 1.3f, 8); lampshade(16.8f, -57, .6f, .3f, 1.3f, 1.8f, 8); }
    // the near wall, with the stairs up to her deck
    for (int e = -1; e < 2; e += 2) { const float lo[8] = {e * 20.0f, 0, e * 28.0f, 7, e * 1.7f, 7, e * 1.7f, 0}, up[8] = {e * 28.0f, 7, e * 24.0f, 15, 0, 15, 0, 7}; poly_id(9, 31); w4(lo, NEAR_END, 48); poly_id(10, 31); w4(up, NEAR_END, 128); poly_id(12, 31); wq(e * 1.7f, 6.8f, e * 27.6f, 7.3f, NEAR_END + .15f, 240); poly_id(13, 31); wq(e * 1.7f, 0, e * 2, 4.5f, NEAR_END + .2f, 240); }
    { static const float hd[8] = {-24, 15, -10.7f, 20.5f, 10.7f, 20.5f, 24, 15}; poly_id(14, 31); w4(hd, NEAR_END, 72); poly_id(13, 31); wq(-2, 4.2f, 2, 4.5f, NEAR_END + .2f, 240); poly_id(10, 31); wq(-1.7f, 4.5f, 1.7f, 7, NEAR_END, 48); poly_id(15, 31); wq(-1.7f, 0, 1.7f, 4.2f, NEAR_END + .05f, 0); for (int k = 0; k < 6; k++) wq(-1.7f, .15f + k * .62f, 1.7f, .42f + k * .62f, NEAR_END + .1f, 90 + k * 32); }
    for (int k = 0; k < 4; k++) { float z = -60 + k * 27.4f; if (k == 1 || k == 2) continue; poly_id(48, 31); lampshade(0, z, 2.6f, .5f, 14.6f, 16.4f, 8); bx(0, z, .1f, .1f, 16.4f, 20.5f, 235); }
}
// one of his vehicles, standing in the hangar. The further off, the fewer of its small faces
static void on_show(int i, int f) {
    const float *q = hang_at[i]; float w, nose, tail, sy = sinf(q[3]), cy = cosf(q[3]); hang_box(i, &w, &nose, &tail); int sn = (int)(sy * 4096), cs = (int)(cy * 4096), X = U(q[0]), Y = U(q[1]), Z = U(q[2]);
#define PT(a, b, h) V(X + (((a) * cs + (b) * sn) >> 12), Y + (h), Z + (((b) * cs - (a) * sn) >> 12))
    int W = U(w), N = U(nose), T_ = U(tail); if (i && i != 1 + V_PENNANT) { poly_id(6, 5); notex(255); PT(-W - 50, N + 50, 3); PT(W + 50, N + 50, 3); PT(W + 50, -T_ - 50, 3); PT(-W - 50, -T_ - 50, 3); COUNT(1); }
    if (i == hang.sel) { poly_id(47, 31); int a = W + 30 + (int)(sinf(g.t * 6) * 5), b = N + 30, c = T_ + 30, h = i == 1 + V_PENNANT ? U(-10.4f) : 5, t = 9; notex(255); for (int e = -1; e < 2; e += 2) { PT(e * a, b, h); PT(e * (a - t), b, h); PT(e * (a - t), -c, h); PT(e * a, -c, h); int y = e < 0 ? b : -c + t; PT(-a, y, h); PT(a, y, h); PT(a, y - t, h); PT(-a, y - t, h); COUNT(2); } }       // the one he is beside
    if (!hang_has(i)) {                                             // not found yet: a dust sheet over something
        int H = U(i == 1 + V_POTOO ? 5 : 2.9f), a = W + 14, b = N + 10, c = T_ + 10, p = W * 5 / 8, m = N * 5 / 8, n = T_ * 6 / 8, y = i == 1 + V_PENNANT ? -20 : 4; poly_id(20 + i, 31); static const uint8_t g_[5] = {150, 190, 120, 170, 225}; for (int e = -1; e < 2; e += 2) { notex(g_[e + 1]); PT(e * a, b, y); PT(e * p, m, H); PT(e * p, -n, H); PT(e * a, -c, y); notex(g_[e + 2]); int u = e < 0 ? b : -c, v = e < 0 ? m : -n; PT(-a, u, y); PT(-p, v, H); PT(p, v, H); PT(a, u, y); } notex(225); PT(-p, m, H); PT(p, m, H); PT(p, -n, H); PT(-p, -n, H); COUNT(5); return; }
#undef PT
    if (!i) { int cr = g.craft; float lp = g.loop, ro = g.roll_; g.craft = 0; g.loop = g.roll_ = 0; jet(q[0], q[1] + 1.7f, q[2], q[3], 0, 0, 0, true, true); g.craft = cr; g.loop = lp; g.roll_ = ro; return; }
    const Mesh *M = hang_mesh(i - 1); float s = .84f / 256 * 32 * 4096; MATRIX_PUSH = 0; { float m[9] = {cy, 0, -sy, 0, 1, 0, sy, 0, cy}; for (int k = 0; k < 9; k++) MATRIX_MULT4x3 = (int)(m[k] * s); } MATRIX_MULT4x3 = X - ox; MATRIX_MULT4x3 = U(q[1] + kinds[i - 1].lift + (kinds[i - 1].lift > 0 ? .2f : 0)); MATRIX_MULT4x3 = Z - oz;
    int skip = f < U(17) ? 0 : f < U(33) ? 32 : 32 | 128, id = -1, n = 0; for (int k = 0; k < M->nf; k++) { if (M->t[k] & skip) continue; if (M->id[k] != id) { id = M->id[k]; poly_id(id, 31); GFX_TEX_FORMAT = 0; } GFX_COLOR = (M->t[k] & 31) * 0x421; for (int c = 0; c < 4; c++) { const int16_t *p = M->v + M->f[k * 4 + c] * 3; GFX_VERTEX16 = (uint32_t)p[1] << 16 | (p[0] & 0xFFFF); GFX_VERTEX16 = p[2] & 0xFFFF; } n++; } COUNT(n); MATRIX_POP = 1;
    if (i == 1 + V_PENNANT) { poly_id(49, 31); for (int k = -1; k < 2; k += 2) bx(q[0] + k * 2, q[2] - k * 3, .06f, .06f, q[1] + 2.5f, 20.5f, 235); }        // on two wires
}
static void hangar(const Cam *c) {
    static const float R[8][2] = {{-20, 0}, {-28, 7}, {-24, 15}, {-10.7f, 20.5f}, {10.7f, 20.5f}, {24, 15}, {28, 7}, {20, 0}}; const int z0 = U(NEAR_END), z1 = U(FAR_END); fogfar = U(400);
    poly_id(1, 31); notex(16); flatq(U(-20), U(20), z0, z1, 0); poly_id(2, 31); notex(120); for (int j = 0; j < 28; j++) for (int i = j & 1; i < 10; i += 2) { int x = U(-20 + i * 4), z = U(-70) + j * 130; if (see(x + 64, z + 65, 96) >= 0) flatq(x, x + 128, z, z + 130, 3); }
    for (int i = 0; i < 7; i++) { static const uint8_t t[7] = {40, 110, 80, 60, 80, 110, 40}; poly_id(18 + (i % 3), 31); notex(t[i]); int xa = U(R[i][0]), ya = U(R[i][1]), xb = U(R[i + 1][0]), yb = U(R[i + 1][1]); V(xa, ya, z0); V(xb, yb, z0); V(xb, yb, z1); V(xa, ya, z1); COUNT(1); }
    for (int k = 0; k < 5; k++) { int z = U(-52 + k * 20.5f), w = 22; poly_id(8, 31); for (int i = 0; i < 7; i++) { float s = .96f; int xa = U(R[i][0]), ya = U(R[i][1]), xb = U(R[i + 1][0]), yb = U(R[i + 1][1]), xc = xa * s, yc = U(8) + (ya - U(8)) * s, xd = xb * s, yd = U(8) + (yb - U(8)) * s; int e = camz < z ? -w : w; notex(210); V(xa, ya, z + e); V(xb, yb, z + e); V(xd, yd, z + e); V(xc, yc, z + e); notex(150); V(xc, yc, z - w); V(xd, yd, z - w); V(xd, yd, z + w); V(xc, yc, z + w); COUNT(2); } }
    decor(); poly_id(3, 31); notex(230); for (int e = -1; e < 2; e += 2) for (int k = 0; k < 3; k++) flatq(U(e * 6) - 12, U(e * 6) + 12, U(34 + k * 3), U(35.6f + k * 3), 5);        // the way out
    { static const int8_t C[17] = {0, 24, 45, 59, 64, 59, 45, 24, 0, -24, -45, -59, -64, -59, -45, -24, 0}; int r = U(10), y = 16, zc = U(22); poly_id(4, 31); notex(20); for (int i = 0; i < 16; i++) { int xa = C[i] * r / 64, za = zc + C[(i + 4) & 15] * r / 64, xb = C[i + 1] * r / 64, zb = zc + C[(i + 5) & 15] * r / 64; V(xa, 0, za); V(xa, y, za); V(xb, y, zb); V(xb, 0, zb); COUNT(1); } poly_id(5, 31); notex(215); for (int i = 0; i < 16; i += 2) { V(0, y, zc); V(C[i] * r / 64, y, zc + C[(i + 4) & 15] * r / 64); V(C[i + 1] * r / 64, y, zc + C[(i + 5) & 15] * r / 64); V(C[(i + 2)] * r / 64, y, zc + C[(i + 6) & 15] * r / 64); COUNT(1); } }
    for (int i = 0; i <= N_VEH; i++) { const float *q = hang_at[i]; int f = see(U(q[0]), U(q[2]), U(i == 1 + V_PENNANT || !i ? 13 : 9)); if (f >= 0) on_show(i, f); }
    { static Pilot keep; keep = g.p; g.p.x = hang.x; g.p.y = hang.y; g.p.z = hang.z; tag_ = TAG; pilot(c); tag_ = 0; g.p = keep; }
}
#pragma GCC push_options
#pragma GCC optimize("Os")
// ---- the river when it moves: strips of water shaded by how they slope, foam on the wakes, spray, ships and boats
static void water(void) {
    if (!wt.on) return; int far = fogfar; GFX_POLY_FORMAT = POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0) | BIT(12) | BIT(13); GFX_TEX_FORMAT = 0; const int S_ = U(WAVE_S), x0 = U(wt.x0), z0 = U(wt.z0), a = U(camx < 0 ? -1100 : BANK), b = U(camx < 0 ? -BANK : 1100); int n0 = 0, n1 = WAVE_N - 1; while (n0 < n1 && x0 + (n0 + 1) * S_ <= a) n0++; while (n1 > n0 && x0 + (n1 - 1) * S_ >= b) n1--;
    for (int j = 1; j < WAVE_N - 1; j++) { int zm = z0 + j * S_; if (see((x0 + n0 * S_ + x0 + n1 * S_) / 2, zm, S_ * WAVE_N / 2) < 0) continue; GFX_BEGIN = GL_QUAD_STRIP; int m = 0, st = abs((int)(((int64_t)((x0 + S_ * WAVE_N / 2) - camx) * fx + (int64_t)(zm - camz) * fz) >> 12)) > (detail < 3200 ? U(38) : U(62)) ? 2 : 1;          // far strips are cut coarser
        for (int i = n0; i <= n1; i = i < n1 && i + st > n1 ? n1 : i + st) { int x = x0 + i * S_; x = x < a ? a : x > b ? b : x; for (int e = 0; e < 2; e++) { const int16_t *p = &wt.h[j + e][i]; int up = i < WAVE_N - 1 ? p[1] - p[-(i > 0)] : 0, wv = j + e < WAVE_N - 1 ? p[WAVE_N] - p[-WAVE_N] : 0, t = 40 + (up * 5 >> 2) - (wv * 5 >> 2) + (p[0] > 70 ? (p[0] - 70) * 2 : 0); t = t < 16 ? 16 : t > 228 ? 228 : t; GFX_COLOR = (fl8(t, 0) >> 3) * 0x421; V(x, p[0] + 1, zm + e * S_); m++; } } st_polys += m / 2 - 1; st_verts += m; }
    // the wake: churned water behind the stern, thinning to nothing, and a torn line of foam along each arm
    poly_id(1, 31); int o0[3][3], w0[3], had = 0; for (int q = 0; q < N_TRAIL - 1; q += q < 10 ? 1 : 2) { const Trail *w = &bt.trail[(bt.ti + N_TRAIL - q) % N_TRAIL]; int age = w->age >> 2; if (w->a < 3 || age > 380) { had = 0; continue; } int cx = w->x, cz = w->z, c = w->c, s = w->s, ok = see(cx, cz, 200) >= 0, now = 0;
        for (int e = -1; e < 2; e++) { int o = e ? (w->w + age * 115 / 64) * e : 0, wd = e ? 3 + w->a * 9 / 32 * (380 - age) / 380 : w->w * 3 / 4 * (130 - age) / 130; if (wd <= 0) continue; int n = (int)(w - bt.trail), rag = n * 37 + e * 11 & 31; wd = wd * (e ? 14 + rag : 20 + (rag >> 1)) >> 5; int *v0 = o0[e + 1], x = cx + (c * o >> 8), z = cz - (s * o >> 8), y = ok ? U(water_h(x / 32.0f, z / 32.0f)) + 6 : 0; now |= 1 << (e + 1);
            if (ok && had >> (e + 1) & 1 && abs(x - v0[0]) + abs(z - v0[2]) < U(18) && (!e || age < 60 || n % 5)) { int a = c * wd >> 8, b = s * wd >> 8, p = c * w0[e + 1] >> 8, r = s * w0[e + 1] >> 8, t = e ? 232 - age / 3 : (rag & 1 ? 150 : 104) - age / 2; GFX_COLOR = (fl8(t, 0) >> 3) * 0x421; V(x - a, y, z + b); V(x + a, y, z - b); V(v0[0] + p, v0[1], v0[2] - r); V(v0[0] - p, v0[1], v0[2] + r); COUNT(1); }
            v0[0] = x; v0[1] = y; v0[2] = z; w0[e + 1] = wd; } had = ok ? now : 0; }
    poly_id(58, 31); notex(250); for (int i = 0; i < N_DROP; i++) { const Drop *d = &wt.drop[i]; if (d->t <= 0) continue; int X = U(d->x), Z = U(d->z), r = 5 + (int)(d->t * 9); if (see(X, Z, 16) >= 0) block(X, U(d->y), Z, r, r, 250); } (void)far; }
static void ship(int i, float t) {
    float X, Z, v; ship_at(i, camz / 32.0f, &X, &Z, &v); int x = U(X), z = U(Z), f = see(x, z, U(26)), d = v > 0 ? 1 : -1; if (f < 0 || f > fogfar * 7 / 8) return; int s = step_of(f), y = U(water_h(X, Z) * .3f); if (ship_kind(i)) y -= 4;
#define SB(a, b0, b1, h0, h1, m, g_) do { poly_id(next_id(f), 31); box(x, z + d * (U(b0) + U(b1)) / 2, U(a), (U(b1) - U(b0)) / 2, y + U(h0), y + U(h1), m, s, 1, g_); } while (0)
    { int w = U(5.5f), q = w * 5 / 8, h = y + U(4), bz = z + d * U(17), tz = z + d * U(25); poly_id(next_id(f), 31); box(x, z - d * U(3), w, U(20), y - 20, h, M_TRIM, s, 0, 12); poly_id(next_id(f), 31); notex(fl8(24, s)); for (int e = -1; e < 2; e += 2) { V(x + e * w, y - 20, bz); V(x + e * w, h, bz); V(x, h + 24, tz); V(x, y - 10, tz - d * U(3)); COUNT(1); } notex(fl8(70, s)); V(x - w, h, bz); V(x + w, h, bz); V(x, h + 24, tz); V(x, h + 24, tz); COUNT(1); poly_id(47, 31); notex(fl8(235, s)); for (int e = -1; e < 2; e += 2) { V(x + e * (w + 3), y + U(3), z - d * U(22)); V(x + e * (w + 3), y + U(3.4f), z - d * U(22)); V(x + e * (w + 3), y + U(3.4f), bz); V(x + e * (w + 3), y + U(3), bz); COUNT(1); } (void)q; }
    if (ship_kind(i)) { SB(3.6f, 9, 15, 4, 12, M_WALL, 0); SB(4, 8.6f, 15.4f, 12, 12.8f, M_TRIM, 40); SB(.5f, 11, 12, 12.8f, 19, M_TRIM, 20); for (int k = 0; k < 3; k++) SB(4.6f, -21 + k * 9.6f, -13 + k * 9.6f, 4, 5 + (k * 7 % 3), M_TRIM, 60 + k * 50); }          // a barge, heaped
    else { SB(4.9f, -20, 15, 4, 7.6f, M_GLASS, 0); SB(5.3f, -21, 16, 7.6f, 8, M_TRIM, 60); SB(4.2f, -16, 11, 8, 11, M_GLASS, 0); SB(1.8f, 6, 10, 11, 14, M_WALL, 0); SB(1.2f, -7, -3, 11, 17, M_TRIM, 120); }          // a ferry, lit from end to end
    if ((int)(t * 1.5f) & 1) { poly_id(59, 31); block(x, y + U(20), z + d * U(ship_kind(i) ? 11.5f : 8), 16 + f / 330, 16 + f / 330, 255); }
#undef SB
}
static void boat(int k, float x, float z, float yaw) {
    int f = see(U(x), U(z), U(9)); if (f < 0 || f > U(300)) return; bool me = bt.in && k == bt.kind && !his_; float pitch, roll, y = water_h(x, z), side = 1, s = .84f / 256 * 32 * 4096; if (me) { pitch = bt.pitch; roll = bt.roll; y = bt.y; if (bt.spin == 1) roll -= bt.way * bt.turned; else if (bt.spin == 2) pitch -= bt.way * bt.turned; if (k == B_TERN) side = bt.side; } else { float S = sinf(yaw) * 3, C = cosf(yaw) * 3; pitch = (water_h(x + S, z + C) - water_h(x - S, z - C)) / 6; roll = (water_h(x + C, z - S) - water_h(x - C, z + S)) / 9 + sinf(g.t * .9f + k) * .02f; }
    float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch), cr = cosf(roll), sr = sinf(roll); const Mesh *M = mesh_boat(k); tag_ = me ? TAG : 0; MATRIX_PUSH = 0; ROW(side, 0.0f, 0.0f) ROW(0.0f, 1.0f, 0.0f) ROW(0.0f, 0.0f, 1.0f) MATRIX_MULT4x3 = U(x) - ox; MATRIX_MULT4x3 = U(y) - 6; MATRIX_MULT4x3 = U(z) - oz;
    int id = -1; bool trim = f < U(75); for (int i = 0; i < M->nf; i++) { if (!trim && M->t[i] & 64) continue; if (M->id[i] != id) { id = M->id[i]; poly_id(id, 31); GFX_TEX_FORMAT = 0; } GFX_COLOR = ((M->t[i] & 31) * 0x421) ^ tag_; for (int q = 0; q < 4; q++) { const int16_t *p = M->v + M->f[i * 4 + q] * 3; GFX_VERTEX16 = (uint32_t)p[1] << 16 | (p[0] & 0xFFFF); GFX_VERTEX16 = p[2] & 0xFFFF; } COUNT(1); } MATRIX_POP = 1; tag_ = 0; }
static void marina(const Cam *c, float t) {
    if (c->x < 0) { if (c->x < -640 && c->x > -1160) { water(); if (c->y < 95) for (int k = 0; k < N_BOAT; k++) { float x, z, y; boat_at(k, c->z, &x, &z, &y); if (x < 0) boat(k, x, z, y); } } return; } if (fabsf(c->x - 900) > 560) return; water(); for (int i = 0; i < N_SHIP; i++) ship(i, t); if (c->y < 95) for (int k = 0; k < N_BOAT; k++) { float x, z, y; boat_at(k, c->z, &x, &z, &y); boat(k, x, z, y); }
    float d = dock_z(c->z); int z = U(d), f = see(U(746), z, U(60)), top = U(DOCK_Y); if (f < 0 || f > U(380)) return; int s = step_of(f); poly_id(20, 31); box(U(755.5f), z, U(36.5f), U(3), top - 14, top, M_TRIM, s, 0, 60); poly_id(20, 31); notex(fl8(150, s)); flatq(U(BANK), U(DOCK_X1), z - U(3), z + U(3), top + 1);
    if (f < U(150)) { poly_id(21, 31); notex(fl8(96, s)); for (int i = 6; i < 30; i++) flatq(U(701.5f + i * 3), U(701.8f + i * 3), z - U(3), z + U(3), top + 3); }
    for (int e = -1; e < 2; e += 2) for (int i = 0; i < 3; i++) { int x = U((e > 0 ? 743 : 738) + i * (e > 0 ? 20.5f : 22)), zc = z + e * U(12); poly_id(22, 31); box(x, zc, U(.8f), U(9.5f), top - 12, top, M_TRIM, s, 0, 60); notex(fl8(170, s)); flatq(x - U(.8f), x + U(.8f), zc - U(9.5f), zc + U(9.5f), top + 2); if (f < U(200)) { poly_id(23, 31); box(x, z + e * U(21), 9, 9, 0, U(3.4f), M_TRIM, s, 0, 10); poly_id(59, 31); block(x, U(3.8f), z + e * U(21), 12 + f / 400, 12 + f / 400, 255); } }
    for (int i = 0; i < 4; i++) { int x = U(i ? 706 + i * 28 : 721); for (int e = -1; e < 2; e += 2) { poly_id(24, 31); box(x, z + e * U(2.8f), 8, 8, 0, U(i ? 2.6f : 8), M_TRIM, s, 0, 10); } if (!i) { poly_id(25, 31); box(x, z, 14, U(3.2f), U(7), U(9.6f), M_TRIM, s, 0, 8); poly_id(47, 31); notex(255); int q = x + (c->x > 721 ? 16 : -16), h = U(8.3f); const int A_[7][4] = {{0, -26, 0, 30}, {-20, -8, -14, -24}, {-14, -24, 14, -24}, {14, -24, 20, -8}, {-11, 14, 11, 14}, {-7, 34, 7, 34}, {0, -30, 0, -20}}; for (int n = 0; n < 7; n++) { const int *p = A_[n]; int w = p[1] == p[3] ? 0 : 3, v = 3 - w; V(q, h + p[1] - v, z + p[0] - w); V(q, h + p[1] + v, z + p[0] + w); V(q, h + p[3] + v, z + p[2] + w); V(q, h + p[3] - v, z + p[2] - w); COUNT(1); } } }          // the gate, with an anchor in lights
    for (int i = 0; i < 6; i++) { int x = U(i & 1 ? 812 : 990), zb = z + U(-150 + (i >> 1) * 150), q = see(x, zb, 64); if (q < 0 || q > U(330)) continue; int y = U(water_h(x / 32.0f, zb / 32.0f)); poly_id(26, 31); box(x, zb, 24, 24, y - 10, y + 50, M_TRIM, step_of(q), 0, i & 1 ? 12 : 200); poly_id(59, 31); if ((int)(t * 1.2f + i) & 1) block(x, y + 64, zb, 14 + q / 330, 14 + q / 330, 255); }          // buoys
}
// ---- the airfield: grass, tarmac, and lights to find it by
static void lamp_(int x, int y, int z, int f, int w, int grey) { int k = w + f / 420; block(x, y, z, k, k, grey); }
static void field(const Cam *c, float t) {
    if (fabsf(c->x - 1300) > 900) return; float b = field_z(c->z); int B = U(b), far = fogfar; if (fabsf(c->z - b - 1400) > 1150) return; int y = 14, m = 20;
#define SEG(g_, x0, x1, z0, z1, h) do { int f0 = (int)(((int64_t)(((x0) + (x1)) / 2 - camx) * fx + (int64_t)((z0) - camz) * fz) >> 12), f1 = (int)(((int64_t)(((x0) + (x1)) / 2 - camx) * fx + (int64_t)((z1) - camz) * fz) >> 12); if (f0 >= 0 || f1 >= 0) if (f0 < far || f1 < far) { int a_ = fl8(g_, step_of(f0 < 0 ? 0 : f0 > far ? far : f0)) >> 3, b_ = fl8(g_, step_of(f1 < 0 ? 0 : f1 > far ? far : f1)) >> 3; GFX_COLOR = a_ * 0x421; V(x0, h, z0); V(x1, h, z0); GFX_COLOR = b_ * 0x421; V(x1, h, z1); V(x0, h, z1); COUNT(1); } } while (0)
    const int X = U(RUN_X), W = U(RUN_W), T0 = U(1232); poly_id(2, 31); GFX_TEX_FORMAT = 0;
    for (int i = 0; i < 16; i++) { int z0 = U(RUN_A) + i * U(50) + B, z1 = z0 + U(50); if (see(X, z0 + U(25), U(40)) >= 0) SEG(12, X - W, X + W, z0, z1, y); if (see(T0, z0 + U(25), U(30)) >= 0) SEG(28, T0 - U(9), T0 + U(9), z0 + (i ? 0 : U(9)), z1 - (i < 15 ? 0 : U(9)), y); }
    for (int k = 0; k < 3; k++) { int z = U(k == 0 ? RUN_A + 20 : k == 1 ? 1425 : RUN_B - 20) + B; if (see(U(1262), z, U(40)) >= 0) SEG(28, T0 + U(9), X - W, z - U(10), z + U(10), y); } for (int k = 0; k < 4; k++) SEG(28, U(1144), T0 - U(9), U(1340) + k * U(42.5f) + B, U(1340) + (k + 1) * U(42.5f) + B, y);
    poly_id(2, 31); GFX_TEX_FORMAT = 0;                              // paint: edges, the middle, the bars at each end and the two blocks to touch down on
    for (int i = 0; i < 16; i++) { int z0 = U(RUN_A) + i * U(50) + B, f = see(X, z0 + U(25), U(40)); if (f < 0 || f > U(420)) continue; int w = 8 + f / 700; for (int e = -1; e < 2; e += 2) SEG(230, X + e * (W - 24) - w, X + e * (W - 24) + w, z0, z0 + U(50), m); if (f < U(300)) { SEG(240, X - 12, X + 12, z0 + U(6), z0 + U(20), m); SEG(240, X - 12, X + 12, z0 + U(31), z0 + U(45), m); } }
    for (int e = 0; e < 2; e++) { int z = U(e ? RUN_B - 26 : RUN_A + 6) + B, q = U(e ? RUN_B - 104 : RUN_A + 76) + B, f = see(X, z, U(30)); if (f >= 0 && f < U(420)) for (int i = 0; i < 8; i++) { int x = X + U(-14.6f + i * 3.6f + (i > 3 ? 4 : 0)); SEG(245, x - 24, x + 24, z, z + U(20), m); } if (see(X, q, U(30)) >= 0 && see(X, q, 0) < U(420)) for (int s = -1; s < 2; s += 2) SEG(245, X + s * U(7.5f) - U(2), X + s * U(7.5f) + U(2), q, q + U(28), m); }
    if (see(T0, U(1425) + B, U(200)) >= 0) for (int i = 0; i < 24; i++) { int z = U(1025 + i * 32) + B, f = see(T0, z, U(10)); if (f >= 0 && f < U(170)) SEG(210, T0 - 5, T0 + 5, z, z + U(18), m); } SEG(210, U(1190), T0, U(1425) + B - 5, U(1425) + B + 5, m);
#undef SEG
    poly_id(59, 31);                                                 // lamps down both sides, and a line of them out in front that runs towards the runway
    for (int i = 0; i <= 16; i++) for (int e = -1; e < 2; e += 2) { int x = X + e * (W + 60), z = U(RUN_A) + i * U(50) + B, f = see(x, z, U(3)); if (f >= U(3) && f < far * 15 / 16) lamp_(x, 14, z, f, 14, 255); }
    for (int e = -1; e < 2; e += 2) for (int i = 1; i < 9; i++) { int x = X, z = U(e < 0 ? RUN_A - i * 21 : RUN_B + i * 21) + B, f = see(x, z, U(3)); bool on = (8 - i) == (int)(t * 11) % 14; if (f < U(3) || f > far * 15 / 16) continue; lamp_(x, 14, z, f, on ? 40 : 16, 255); if (i == 5) for (int s = -2; s < 3; s++) if (s) lamp_(x + s * U(4), 14, z, f, 14, 255); }
    for (int e = 0; e < 2; e++) { int z = U(e ? RUN_B - 90 : RUN_A + 90) + B, f = see(X, z, U(40)); if (f < U(3) || f > U(430)) continue; float D = f / 32.0f, k = (c->y - 2) / (D + 1); int l = k > .19f ? 4 : k > .145f ? 3 : k > .095f ? 2 : k > .06f ? 1 : 0; for (int i = 0; i < 4; i++) { int x = X + (e ? 1 : -1) * U(25 + i * 4); poly_id(59, 31); lamp_(x, 14, z, f, 44, i < l ? 255 : 0); if (i >= l) { poly_id(58, 31); block(x, 10, z, 60 + f / 300, 60 + f / 300, 170); } } }
    { int x = U(1172), z = U(1275) + B, f = see(x, z, U(8)); if (f >= 0) { float a = t * 1.6f; int l = U(46), sx = (int)(sinf(a) * l), sz = (int)(cosf(a) * l), qx = sz / 12, qz = -sx / 12; if (f > U(20)) { poly_id(44, 9); notex(255); V(x, U(40), z); V(x + sx - qx, U(43), z + sz - qz); V(x + sx + qx, U(43), z + sz + qz); V(x, U(41), z); COUNT(1); } poly_id(59, 31); if ((int)(t * 2) & 1) lamp_(x, U(45), z, f, 20, 255); } }          // the beacon on the tower
    { int x = U(1165), z = U(1425) + B, f = see(x, z, U(24)); if (f >= 0 && f < U(300)) { poly_id(3, 31); notex(150); flatq(U(1147), U(1186), z - U(17), z + U(17), 18); poly_id(4, 31); notex(200); V(U(1186), 19, z - U(17)); V(U(1186), 19, z + U(17)); V(U(1200), 19, z + U(13)); V(U(1200), 19, z - U(13)); COUNT(1); poly_id(47, 31); notex(255); for (int i = -1; i < 2; i++) { int q = z + i * U(10); V(U(1152), U(12.3f), q - 20); V(U(1183), U(12.3f), q - 20); V(U(1183), U(12.3f), q + 20); V(U(1152), U(12.3f), q + 20); COUNT(1); }
        if (f < U(120)) { poly_id(20, 31); bx(1149.5f, 1412 + b, 1.2f, 3, .5f, 3, 60); poly_id(21, 31); bx(1150, 1439 + b, 1.6f, 2.4f, .5f, 4.6f, 110); poly_id(22, 31); bx(1156, 1441 + b, 2.6f, 1, .5f, 2.2f, 30); poly_id(47, 31); bx(1150.4f, 1412 + b, .5f, 2.2f, 3, 3.3f, 245); } } }          // and the hangar, lit from inside
    { static const float at[3][3] = {{1158, 1376, 1.2f}, {1190, 1488, 2.6f}, {1158, 1502, .4f}}; for (int i = 0; i < 3; i++) { int x = U(at[i][0]), z = U(at[i][1]) + B, f = see(x, z, U(12)); if (f < 0 || f > U(330) || st_verts > 5300 - spare) continue; int s = step_of(f), sn = (int)(sinf(at[i][2]) * 4096), cs = (int)(cosf(at[i][2]) * 4096);
#define OF(a, h, d) V(x + ((U(a) * cs + U(d) * sn) >> 12), U(h), z + ((U(d) * cs - U(a) * sn) >> 12))
            poly_id(24 + i, 31); static const float r[4][4] = {{5.5f, .3f, 1.2f, 1.6f}, {3, 1.1f, .7f, 2.7f}, {-1.5f, 1, .8f, 2.6f}, {-6.5f, .2f, 1.9f, 2.4f}}; for (int k = 0; k < 3; k++) { const float *p = r[k], *q = r[k + 1]; notex(fl8(150, s)); OF(-p[1], p[3], p[0]); OF(p[1], p[3], p[0]); OF(q[1], q[3], q[0]); OF(-q[1], q[3], q[0]); for (int e = -1; e < 2; e += 2) { notex(fl8(16, s)); OF(e * p[1], p[2], p[0]); OF(e * p[1], p[3], p[0]); OF(e * q[1], q[3], q[0]); OF(e * q[1], q[2], q[0]); } COUNT(3); } notex(fl8(70, s)); OF(-1.1f, .7f, 3); OF(1.1f, .7f, 3); OF(.3f, 1.2f, 5.5f); OF(-.3f, 1.2f, 5.5f); COUNT(1);
            poly_id(28 + i, 31); notex(fl8(225, s)); OF(-7, 3, 1.4f); OF(7, 3, 1.4f); OF(7, 3, -.4f); OF(-7, 3, -.4f); OF(-2.6f, 2.4f, -5); OF(2.6f, 2.4f, -5); OF(2.6f, 2.4f, -6.4f); OF(-2.6f, 2.4f, -6.4f); OF(0, 2.2f, -4.6f); OF(0, 4.3f, -6.2f); OF(0, 4.3f, -7); OF(0, 2, -6.6f); COUNT(3); for (int e = -1; e < 2; e++) { notex(8); OF(e * 1.1f, .4f, e ? .4f : 4.4f); OF(e * 1.1f + .12f, .4f, e ? .4f : 4.4f); OF(e * 1.1f + .12f, 1.1f, e ? .4f : 4.4f); OF(e * 1.1f, 1.1f, e ? .4f : 4.4f); COUNT(1); }
#undef OF
        } }          // three little club planes tied down on the grass by the apron
    { int x = U(1272), z = U(1180) + B, f = see(x, z, U(5)); if (f >= 0 && f < U(260)) { float a = .5f + sinf(t * .7f) * .3f; int sx = (int)(sinf(a) * 100), sz = (int)(cosf(a) * 100); poly_id(33, 31); block(x, 14, z, 8, U(8), 230); poly_id(34, 31); for (int i = 0; i < 4; i++) { notex(i & 1 ? 10 : 245); int d = 22 - i * 4, e = 22 - (i + 1) * 4, y0 = U(7.6f) - i * 5, y1 = U(7.6f) - (i + 1) * 5; V(x + sx * i / 4, y0 - d, z + sz * i / 4); V(x + sx * i / 4, y0 + d, z + sz * i / 4); V(x + sx * (i + 1) / 4, y1 + e, z + sz * (i + 1) / 4); V(x + sx * (i + 1) / 4, y1 - e, z + sz * (i + 1) / 4); COUNT(1); } } }          // the windsock
    if (g.craft != V_PEREGRINE) { float x, h, z, w; fighter_at(c->z, &x, &h, &z, &w); int f = see(U(x), U(z), U(9)); if (f >= 0 && f < U(260)) { if (g.craft) { poly_id(20, 31); bx(x, z, 4, 4, h, h + 2.6f, 150); } else { g.craft = V_PEREGRINE; jet(x, h + 1.7f, z, w, 0, 0, 0, true, !ft.belly); g.craft = 0; } if (g.p.on && fighter_near() && (int)(t * 3) & 1) { poly_id(47, 31); int X_ = U(x), Z_ = U(z), r = U(8.8f); notex(255); for (int e = -1; e < 2; e += 2) { flatq(X_ - r, X_ + r, Z_ + e * r - 5, Z_ + e * r + 5, 24); flatq(X_ + e * r - 5, X_ + e * r + 5, Z_ - r, Z_ + r, 24); } } } }
    else if (ft.cone > 0) { float k = ft.cone / .7f; int al = (int)(k * 14) + 1; poly_id(45, al); notex(255); float cy = cosf(g.yaw), sy = sinf(g.yaw), R0 = 1.6f, R1 = 6.5f + (1 - k) * 4, z0 = 2, z1 = -4 - (1 - k) * 5; for (int i = 0; i < 8; i++) { float a = i * PI_F / 4, b_ = a + PI_F / 4; float q[4][3] = {{cosf(a) * R0, sinf(a) * R0, z0}, {cosf(b_) * R0, sinf(b_) * R0, z0}, {cosf(b_) * R1, sinf(b_) * R1, z1}, {cosf(a) * R1, sinf(a) * R1, z1}}; for (int n = 0; n < 4; n++) V(U(g.x + q[n][0] * cy + q[n][2] * sy), U(g.y + q[n][1]), U(g.z + q[n][2] * cy - q[n][0] * sy)); COUNT(1); } }          // the cloud that jumps up round it as it goes through the sound of itself
}
#pragma GCC pop_options
#pragma GCC pop_options
__attribute__((noinline, optimize("Os"))) static void helipad(const Bld *b, int dist) { bool lo = b->type == 1; int X = b->x - (b->w >> 2), Y = b->z - (lo ? 80 : 0), y = b->h + 5, r = lo ? U(5) : U(8.6f), w = lo ? 14 : 22; poly_id(next_id(0), 31); notex(white ? 16 : 255); flatq(X - r, X - r + w, Y - r, Y + r, y); flatq(X + r - w, X + r, Y - r, Y + r, y); if (dist < U(150)) { flatq(X - r, X + r, Y - r, Y - r + w, y); flatq(X - r, X + r, Y + r - w, Y + r, y); flatq(X - 16, X + 16, Y - U(4), Y + U(4), y); } }
__attribute__((noinline, optimize("Os"))) static void signposts(float t) {          // where he would land, and where the rifle case lies
    if (g.live && !g.p.on && g.craft != V_PEREGRINE && g.jet.state == J_FLY && !g.autop && !hatch_near() && !hang.on) { static int n; if (!(n++ & 7)) aim_at(&g.aim); int X = U(g.aim.x), Z = U(g.aim.z), y = U(g.aim.y) + 12, r = U(8.5f) + (int)(sinf(t * 6) * 16), w = 20, l = U(3); if (see(X, Z, U(9)) >= 0) { poly_id(62, 31); notex(255); for (int a = -1; a < 2; a += 2) for (int b = -1; b < 2; b += 2) { int px = X + a * r, pz = Z + b * r; flatq(a < 0 ? px : px - l, a < 0 ? px + l : px, pz - w / 2, pz + w / 2, y); flatq(px - w / 2, px + w / 2, b < 0 ? pz : pz - l, b < 0 ? pz + l : pz, y); } flatq(X - 16, X + 16, Z - 16, Z + 16, y); } }
    { Spot q; if (g.live && !sn.on && snipe_nest(&q)) { int X = U(q.x), Z = U(q.z), y = U(q.y), f = see(X, Z, U(6)); if (f >= 0 && f < U(420)) { poly_id(62, 31); if (f > U(9)) block(X, y + U(2), Z, 6 + f / 160, U(15) + (int)(sinf(t * 3) * 40), 255); if (f < U(170)) { int r = U(2.4f) + (int)(sinf(t * 5) * 10); poly_id(61, 31); notex(255); for (int e = -1; e < 2; e += 2) { flatq(X + e * r - 4, X + e * r + 4, Z - r, Z + r, y + 6); flatq(X - r, X + r, Z + e * r - 4, Z + e * r + 4, y + 6); } poly_id(59, 31); box(X, Z, 11, 40, y, y + 14, M_TRIM, 0, 0, 24); } } } }
}
__attribute__((noinline, optimize("Os"))) static void bridges(const Cam *c) {
}
__attribute__((noinline, optimize("Os"))) static void doorways(const Cam *c, float t) {
    for (int k = 1; k < 4; k++) { float X, Z; door_at(k, c->z, &X, &Z); int z = U(Z), x = U(doors[k].dx), f = see(x, z, U(8)); if (f < 0 || f > U(k == 3 ? 420 : 240)) continue;
        if (k == 3) { int X_ = x + 60, y = U(18); poly_id(59, 31); notex(16); V(X_, y - 30, z - U(8)); V(X_, y + U(10), z - 20); V(X_, y + U(10), z + 20); V(X_, y - 30, z + U(8)); COUNT(1); notex(255); poly_id(60, 31); for (int e = -1; e < 2; e += 2) { V(X_ - 8, y, z + e * U(6.6f)); V(X_ - 8, y, z + e * U(5.6f)); V(X_ - 8, y + U(8.6f), z); V(X_ - 8, y + U(9.6f), z); COUNT(1); } V(X_ - 8, y + U(4.4f), z - U(3)); V(X_ - 8, y + U(8.8f), z); V(X_ - 8, y + U(4.4f), z + U(3)); V(X_ - 8, y + U(5.8f), z); COUNT(1); if (f > U(240)) continue; }        // a lit peak over Coldwing
        float op = shut.k == k ? shut.open : 0; int s = step_of(f); if (k == 2) { z += U(2); for (int e = -1; e < 2; e += 2) { poly_id(47 + (e > 0), 31); box(x + e * U(9.4f), z + 10, U(4.6f), 10, 0, U(5), M_TRIM, s, 0, 52); } gate(x, z, 0, -1, U(4), U(6.5f), 13, op, s); } else gate(x + (k == 1 ? 90 : 50), z, 1, -1, U(3.6f), U(6.4f), 13, op, s); if (k == 2) { poly_id(46, 9); notex(255); V(x - U(3), 15, z - 20); V(x + U(3), 15, z - 20); V(x + U(5), 15, z - U(10)); V(x - U(5), 15, z - U(10)); COUNT(1); continue; } x += k == 1 ? 90 : 50; poly_id(46, 9); notex(255); V(x - 8, 15, z - 100); V(x - 8, 15, z + 100); V(x - 330, 15, z + 170); V(x - 330, 15, z - 170); COUNT(1); }      // lit doorways
    (void)t;
}
__attribute__((section(".itcm"), noinline)) void scene(const Cam *c, float t) {
    st_polys = st_verts = 0; near_id = 8; far_id = 32; lit = g.swell > .3f; air_ = false;
    float cy = cosf(c->yaw), sy = sinf(c->yaw), cp = cosf(c->pitch), sp = sinf(c->pitch), cr = cosf(c->roll), sr = sinf(c->roll);
    fogfar = U(640 - g.o.fog * 320); camx = U(c->x); camy = U(c->y); camz = U(c->z); ox = camx & ~31; oz = camz & ~31;
    rx = (int)(cy * 4096); rz = (int)(-sy * 4096); fx = (int)(sy * 4096); fz = (int)(cy * 4096);
    view_yaw = c->yaw; eye_ = *c; sky(c);
    { // world -> eye. vertices are 1/128 a unit, eye space is 1/16, hence the 8
        float k = 8 * 4096, m[9] = {cy * cr - sy * sp * sr, -sy * sp * cr - cy * sr, -sy * cp, cp * sr, cp * cr, -sp, -sy * cr - cy * sp * sr, -cy * sp * cr + sy * sr, -cy * cp};
        float px = c->x - ox / 32.0f, py = c->y, pz = c->z - oz / 32.0f; int32_t q[12]; for (int i = 0; i < 9; i++) q[i] = (int)(m[i] * k); for (int i = 0; i < 3; i++) q[9 + i] = (int)(-(px * m[i] + py * m[3 + i] + pz * m[6 + i]) * 256); for (int i = 0; i < 12; i++) MATRIX_LOAD4x3 = q[i]; }
#ifdef PROBE
    dbg[78] = 0;
#endif
    if (g.place) { place_scene(c); GFX_FLUSH = GL_WBUFFERING; return; } if (hang.on == 2) { hangar(c); GFX_FLUSH = GL_WBUFFERING; return; }
    air_ = true; haze_set(); int hero_f = g.live && (c->y < 95 || c->y - g.ride.y < 70) ? see(U(g.ride.x), U(g.ride.z), U(9)) : -1; if (hero_f > U(260)) hero_f = -1; spare = hero_f < 0 ? 0 : g.ride.kind == V_OILBIRD ? 1480 : 920; int two_f = g.live && other.kind >= 0 && c->y - other.y < 95 ? see(U(other.x), U(other.z), U(9)) : -1; if (two_f > U(200)) two_f = -1; if (two_f >= 0) spare += other.kind == V_OILBIRD ? 1200 : 760; lit_ = g.boom > 0; if (g.craft) spare += 640; if (c->x > 1100 && c->x < 1900) spare += 700; else if (fabsf(c->x) > 640 && fabsf(c->x) < 1160) spare += wt.on ? 1350 : 400; int luna_f = see(U(g.luna.x), U(g.luna.z), U(140)); if (luna_f >= 0) spare += 690; if (nt.cur == JOB_BOAT) spare += 600; if (nt.on && g.live) spare += nt.heli.on ? 420 : nt.heat >= 1 ? 170 : 130;
    int cx = fl(c->x / AVE), cz = fl(c->z / ST), Rx = fogfar / U(AVE) + 1, Rz = fogfar / U(ST) + 1; bool low = c->y < 95; const int A = U(AVE), S = U(ST);
    // land and water: 100-unit tiles on a fixed grid, hazed at every corner so neighbours always match
    poly_id(0, 31); GFX_TEX_FORMAT = 0;
    { static uint8_t hz_[24][28]; int j0 = fl(c->z / 100) - 7, i0 = cx - 7;
      for (int j = 0; j < 16; j++) for (int i = 0; i < 16; i++) { hz_[j][i] = haze((i0 + i) * A, (j0 + j) * U(100)); }
#define TONE(j, i, B) do { int k = (B) + ((220 - (B)) * hz_[j][i] >> 8); GFX_COLOR = (k >> 3) * 0x421; } while (0)
      for (int j = 0; j < 15; j++) for (int i = 0; i < 15; i++) { int X = i0 + i, q = X >= -2 && X < 2 ? Z_PARK : zone(X, 0); if (q != Z_RIVER && q != Z_BOROUGH) continue; int x0 = X * A, z0 = (j0 + j) * U(100); if (see(x0 + A / 2, z0 + U(50), U(142)) < 0) continue; int B = q == Z_RIVER ? 52 : white ? 212 : X > 10 && X < 15 && zone(X, (j0 + j) * 2) == Z_FIELD ? 66 : 84;
          TONE(j, i, B); V(x0, 0, z0); TONE(j + 1, i, B); V(x0, 0, z0 + U(100)); TONE(j + 1, i + 1, B); V(x0 + A, 0, z0 + U(100)); TONE(j, i + 1, B); V(x0 + A, 0, z0); COUNT(1);
          if (q == Z_RIVER && (X == -11 || X == 10 || X == -8 || X == 7)) { int bx = X == 7 ? U(BANK) : X == -8 ? -U(BANK) : X == -11 ? x0 : x0 + A, up = X == 7 || X == -8 ? 30 : 70; TONE(j, i, 20); V(bx, 0, z0); V(bx, up, z0); TONE(j + 1, i, 20); V(bx, up, z0 + U(100)); V(bx, 0, z0 + U(100)); COUNT(1); } }        // the embankment
      // glints: short dashes that ride the swell and fade into the haze
      for (int sd = -1; sd < 2; sd += 2) if (fabsf(c->x - sd * 900) < 420) { int gz = fl(c->z / 13), n = 0; for (int q = 0; q <= 60 && n < 120; q++) { int j = q & 1 ? (q + 1) >> 1 : -(q >> 1); for (int k = 0; k < 9; k++) { int h = H16(gz + j, k + sd * 20, 71); if (h > FR(.72)) continue; int x = U(sd * 900 - 200 + k * 44) + (h & 1023); if (abs(x) < U(BANK + 2)) continue; int z = (gz + j) * 416 + (h >> 4 & 255), f = see(x, z, 128); if (f < 32 || f > U(330)) continue; float w = sinf(t * 1.4f + h * .013f) + .35f; if (w <= 0) continue;
          int L = (int)(w * (60 + (h & 63) + (f >> 6))), v = 250 - f * 40 / U(330), Zw = 5 + (f >> 8), px_ = rx * L >> 12, pz_ = rz * L >> 12, qx = fx * Zw >> 12, qz = fz * Zw >> 12; GFX_COLOR = (v >> 3) * 0x421; V(x - px_ - qx, 4, z - pz_ - qz); V(x - px_ + qx, 4, z - pz_ + qz); V(x + px_ + qx, 4, z + pz_ + qz); V(x + px_ - qx, 4, z + pz_ - qz); COUNT(1); n++; } } } }
    // the park: lawns between the avenues, never under a road, hazed corner by corner like the ground
    { static uint8_t hp[2][6]; for (int j = cz - Rz; j <= cz + Rz; j++) { int zm = imod(j, LOOP); if (zm < 34 || zm >= 46) continue; int z0 = j * S + (zm == 34 ? U(11) : 0), z1 = (j + 1) * S - (zm == 45 ? U(11) : 0);
        for (int e = 0; e < 2; e++) for (int i = 0; i < 5; i++) { int k = haze((i - 2) * A, e ? z1 : z0); hp[e][i] = (white ? 220 : 34 + (186 * k >> 8)) >> 3; }
        for (int i = -2; i < 2; i++) { if (see(i * A + A / 2, j * S + S / 2, U(60)) < 0) continue; int x0 = i * A + U(19), x1 = (i + 1) * A - U(19); GFX_TEX_FORMAT = 0; GFX_COLOR = hp[0][i + 2] * 0x421; V(x0, 14, z0); GFX_COLOR = hp[1][i + 2] * 0x421; V(x0, 14, z1); GFX_COLOR = hp[1][i + 3] * 0x421; V(x1, 14, z1); GFX_COLOR = hp[0][i + 3] * 0x421; V(x1, 14, z0); COUNT(1); } } }
    poly_id(1, 31); hazed(true);
    if (low) for (int j = cz - 5; j <= cz + 6; j++) for (int i = cx - 4; i <= cx + 4; i++) { if (i < -7 || i > 6 || (i >= -2 && i < 2 && imod(j, LOOP) > 34 && imod(j, LOOP) < 46)) continue; int f = see(i * A + A / 2, j * S, U(62)); if (f < 0) continue; ground_quad(T_STREET, 3, 5, FOGPAL(step_of(f), 0), i * A, (i + 1) * A, j * S - U(11), j * S + U(11), 7, 64 * 16, 256 * 16, true); }
    for (int i = cx - 5; i <= cx + 5; i++) if (i > -8 && i < 8) for (int j = cz - Rz; j <= cz + Rz; j++) { int f = see(i * A, j * S + S / 2, U(34)); if (f < 0) continue; int far = f > U(300) && !(j & 1) ? 2 : 1; if (f > U(300) && (j & 1) && see(i * A, (j - 1) * S + S / 2, U(34)) > U(300)) continue; ground_quad(T_AVENUE, 4, 4, FOGPAL(step_of(f), 0), i * A - U(19), i * A + U(19), j * S, (j + far) * S, 14, 128 * 16, 128 * 16 * far, false); }

    // what is close to him comes first, so a full frame can only ever cost him something far away
    if (c->y < 130) for (int far = 0; far < 2; far++) for (int i = 0; i < N_CAR; i++) if (cars[i].on) { int f = see(U(car_x(&cars[i])), U(cars[i].z), U(7)); if (f >= 0 && f < U(230) && (f >= U(80)) == far) { vehicle(&cars[i], f); if (cars[i].cop) cop_lights(&cars[i], f); } }
    if (low) {
        for (int i = 0; i < n_folk; i++) person(&folk[i], c);
        for (int i = cx - 1; i <= cx + 2; i++) if (i > -7 && i < 7) { float X = i * AVE;
            for (int j = cz - 3; j <= cz + 4; j++) for (int d = -1; d < 2; d += 2) { if (zone(d < 0 ? i - 1 : i, j) == Z_RIVER) continue; int x = U(X) + d * U(13.5f), z = j * S + U(13), f = see(x, z, U(6)); if (f < 0 || f > U(120)) continue; { const Wreck *w = wrecked(0, i, j, d); if (w) { fallen(w); continue; } } int s = step_of(f); poly_id(60, 31); block(x, 13, z, 10, U(9), fl8(110, s)); notex(fl8(110, s)); V(x, U(9), z); V(x - d * U(2.5f), U(9.6f), z); V(x - d * U(2.5f), U(9.9f), z); V(x, U(9.4f), z); COUNT(1); block(x - d * U(2.5f), U(9), z, 42, 23, 255); if (f < U(82)) { int lx = x - d * U(2.5f); poly_id(40 + (j & 3), 6); notex(255); disc(lx, 17, z, U(4.6f)); if (g.o.rain > .2f) { poly_id(34 + (j & 3), 5); int w = 14, l = U(9); V(lx - (rx * w >> 12), 18, z - (rz * w >> 12)); V(lx + (rx * w >> 12), 18, z + (rz * w >> 12)); V(lx + (rx * w * 2 >> 12) - (fx * l >> 12), 18, z + (rz * w * 2 >> 12) - (fz * l >> 12)); V(lx - (rx * w * 2 >> 12) - (fx * l >> 12), 18, z - (rz * w * 2 >> 12) - (fz * l >> 12)); COUNT(1); } }
                if (f < U(130)) { bool red = light_red(i, j); int sx = X * 32 + d * U(12), sz = z; block(sx, U(5.6f), sz, 34, 76, 24); poly_id(next_id(0), 31); block(sx, red ? U(7) : U(5.8f), sz - 3, 18, 18, 255); } }
        }
    }
    // buildings, nearest first
    for (int i = 0; i < 84; i++) head[i] = -1; int n = 0;
    for (int i = -Rx; i <= Rx; i++) for (int j = -Rz; j <= Rz; j++) { if (see((cx + i) * A + A / 2, (cz + j) * S + S / 2, U(40)) < 0) continue; Cell *q = cell(cx + i, cz + j); for (int k = 0; k < q->n && n < 420; k++) { int f = see(q->b[k].x, q->b[k].z, U(20)); if (f < 0) continue; int b = f >> 8; list[n] = &q->b[k]; ldist[n] = f; lnext[n] = head[b]; head[b] = n++; } }
    int most = 5650 - spare, gone = 0, left = n; packed_ = 0; for (int i = 0; i < 32; i++) wall_up[i] = -32767;
    for (int h = 0; h < 84; h++) for (int e = head[h]; e >= 0; e = lnext[e]) {
        left--; Bld *b = list[e]; int f = ldist[e], s = step_of(f), dx = abs(b->x - camx), dz = abs(b->z - camz), dist = dx > dz ? dx + (dz * 3 >> 3) : dz + (dx * 3 >> 3);          // as the crow flies, so turning the head changes nothing
        int key = ((b->x >> 5) * 7 + (b->z >> 5) * 13) & 1023; uint32_t bit = 1u << (key & 31), *w_ = &full_[key >> 5]; bool whole = dist < (*w_ & bit ? reach + (reach >> 3) : reach); if (whole) *w_ |= bit; else *w_ &= ~bit;          // once in full it stays so a little further out, or it would flicker at the edge
        bool full = st_verts + left * 4 > most - 100; 
        if (hidden(b, whole, full ? U(261) : dist)) continue;
        if (full) packed_ = 1; if (full || dist > U(300) + (reach - U(80)) * 3) { if (st_verts > most + 200) { gone++; continue; } int w = b->w > b->d ? b->w : b->d, X = rx * w >> 12, Z = rz * w >> 12; poly_id(next_id(dist), 31); GFX_TEX_FORMAT = 0; GC(28, haze(b->x, b->z)); V(b->x - X, 0, b->z - Z); V(b->x - X, b->h, b->z - Z); V(b->x + X, b->h, b->z + Z); V(b->x + X, 0, b->z + Z); COUNT(1); continue; }          // far off on a busy street, or no room at all: a flat shape in the same shade, so the skyline never has a hole in it
        if (b->type < 4 && !whole) { int m = dist > U(300) ? M_TRIM : M_WALL; poly_id(next_id(dist), 31); if (b->h > U(70)) { box(b->x, b->z, b->w, b->d, 0, b->h * 21 >> 5, m, s, 0, 4); box(b->x, b->z, b->w * 19 >> 5, b->d * 19 >> 5, b->h * 21 >> 5, b->h, m, s, 0, 4); } else box(b->x, b->z, b->w * 29 >> 5, b->d * 29 >> 5, 0, b->h, m, s, 0, 4); }          // the last windows have gone out by 300, so it is plain from there
        else
        for (int k = 0; k < b->np; k++) { Part p = part_of(b, k); poly_id(next_id(dist), 31);
            frustum(&p, s, 0); }
        if (b->h > U(104) && dist < U(420) && ((int)(t * 1.2f + (b->x & 7) * .3f) & 1)) { poly_id(next_id(0), 31); block(b->x, b->h + 6, b->z, 14 + f / 330, 14 + f / 330, 255); }
        if ((b->type == 2 || b->type == 1) && dist < U(b->type == 2 ? 300 : 150) && camy > b->h) helipad(b, dist);
        if (low && dist < U(255) && b->type < 6) { // shopfronts and hanging signs
            int xi = b->x >> 5, zi = (b->z + S / 2) / S, a = b->w + 10, d = b->d + 10, top = U(8), tone = H16(xi, zi, 21) >> 14, pal = FOGPAL(s, tone == 0 ? 0 : 1); poly_id(near_id, 31); hazed(true); tex(T_SHOP, 3, 3, pal);
            int ua = (a * 2) * 7 >> 1, ud = (d * 2) * 7 >> 1;
#define SH(X0, Z0, X1, Z1, W) do { HC(haze(X0, Z0)); T(0, 1024); V(X0, 0, Z0); T(0, 0); V(X0, top, Z0); HC(haze(X1, Z1)); T(W, 0); V(X1, top, Z1); T(W, 1024); V(X1, 0, Z1); COUNT(1); } while (0)
            if (camx > b->x + a) SH(b->x + a, b->z - d, b->x + a, b->z + d, ud); if (camx < b->x - a) SH(b->x - a, b->z + d, b->x - a, b->z - d, ud); if (camz > b->z + d) SH(b->x + a, b->z + d, b->x - a, b->z + d, ua); if (camz < b->z - d) SH(b->x - a, b->z - d, b->x + a, b->z - d, ua);
            if (dist < U(205) && H16(xi, zi, 22) < FR(.62)) { int side = imod(b->x, A) < A / 2 ? -1 : 1, X = b->x + side * a, id = H16(xi, zi, 23) * N_SIGN >> 16, Hh = sign_len[id] * 99, Z = b->z + ((H16(xi, zi, 24) - 32768) * d >> 16), x0 = side > 0 ? X : X - 115, x1 = x0 + 115; bool fl_ = camz >= Z; poly_id(58 + (id & 1), 31); tex2(S_SIGN + id * 256, 1, 3); int uL = fl_ ? 256 : 0, uR = 256 - uL; T(uL, 1024); V(x0, U(9), Z); T(uL, 0); V(x0, U(9) + Hh, Z); T(uR, 0); V(x1, U(9) + Hh, Z); T(uR, 1024); V(x1, U(9), Z); COUNT(1); } }
    }
#ifdef PROBE
    dbg[78] = gone; dbg[79] = n;
#else
    (void)gone;
#endif
    signposts(t);
    field(c, t); marina(c, t);
    bridges(c);
    // suspension bridges
    { float bx, bz, hw; for (int sd = -1; sd < 2; sd += 2) if (fabsf(c->x - sd * 900) < 760 && (deck_near(sd * 900, c->z, &bx, &bz, &hw), fabsf(bz - c->z) < 560) && see(U(bx), U(bz), U(260)) >= 0) { int f = U(fabsf(bz - c->z)), s = step_of(f > fogfar ? fogfar : f), id = next_id(f); poly_id(id, 31); box(U(bx), U(bz), U(220), U(5), U(22), U(25), M_TRIM, s, 0, 40);
        for (int k = -1; k < 2; k += 2) { int X = U(bx + k * 101); poly_id(next_id(f), 31); for (int e = -4; e <= 4; e += 8) box(X, U(bz) + e * 32, U(3.2f), U(1.6f), 0, U(66), M_WALL, s, 1, 0); box(X, U(bz), U(3.8f), U(6), U(60), U(68), M_TRIM, s, 0, 40); }
        poly_id(next_id(f), 31); notex(fl8(f < U(166) ? 200 : 10, s)); for (int e = -5; e <= 5; e += 10) for (int i = 0; i < 12; i++) { int P[2][2]; for (int q = 0; q < 2; q++) { float x = bx - 220 + (i + q) * 36.667f, r = fabsf(x - bx), k = r < 101 ? r / 101 : (220 - r) / 119; P[q][0] = U(x); P[q][1] = U(27 + 39 * k * k); } int Z = U(bz + e); V(P[0][0], P[0][1] - 18, Z); V(P[0][0], P[0][1] + 18, Z); V(P[1][0], P[1][1] + 18, Z); V(P[1][0], P[1][1] - 18, Z); COUNT(1); } } }

    // trees, nearest rows first so the near ones never drop out. One he is standing in, or that is over the lens, is left out
    if (c->y < 230) for (int a = 0; a < 11; a++) { int j = cz + (a & 1 ? (a + 1) >> 1 : -(a >> 1)); for (int b = 0; b < 5; b++) { int i = cx + (b & 1 ? (b + 1) >> 1 : -(b >> 1)); if (zone(i, j) != Z_PARK || see(i * A + A / 2, j * S + S / 2, U(62)) < 0) continue; for (int k = 0; k < 4; k++) { float X, Z; int hh = tree_at(i, j, k, &X, &Z) * 2, x = U(X), z = U(Z), f = see(x, z, U(6)); if (f < 0 || st_verts > 5300 - spare) continue; if (f > U(170) && k > 1) continue; if (c->y < 16 && abs(x - camx) < U(5) && abs(z - camz) < U(5)) continue; if (g.jet.state != J_FLY && fabsf(X - g.jet.to.x) + fabsf(Z - g.jet.to.z) < 18) continue;
        poly_id(next_id(f), 31); fir(x, z, hh, f < U(170)); } } }
    if (low && !g.jet.boost) doorways(c, t);
    if (low) {
        for (int i = cx; i <= cx + 1; i++) for (int j = cz - 1; j <= cz + 2; j++) if (i > -7 && i < 7) { int h = H16(i, j, 81), d = h & 1 ? 1 : -1; if (zone(d < 0 ? i - 1 : i, j) == Z_RIVER) continue;
            if (h < FR(.4)) for (int k = 0; k < 5; k++) { float bx = i * AVE + d * (15 + (h >> (k + 1) & 7) * .5f), bz = j * ST + 30 + k * 1.7f, qx = g.p.on ? g.p.x : g.x, qy = g.p.on ? g.p.y : g.y, qz = g.p.on ? g.p.z : g.z, dx = bx - qx, dz = bz - qz, R = g.p.on ? 9 : 30, D = sqrtf(dx * dx + dz * dz) + (qy > 20 ? 99 : 0), up = R - D; int fr = 2; if (up > 0) { bx += dx / (D + .1f) * up * .8f; bz += dz / (D + .1f) * up * .8f; fr = (int)(t * 12 + k) & 1; } else up = 0; int X = U(bx), Z = U(bz), f = see(X, Z, 32); if (f < 0 || f > U(70)) continue; poly_id(61, 31); tex2(S_BIRD + fr * 64, 1, 1); bill(X, 13 + U(up * 1.1f), Z, 32, 32, 16, 16); }                             // pigeons
            else if (h > FR(.86)) { int X = i * A + d * U(17.5f), Z = j * S + U(34), f = see(X, Z, 64); if (f >= 0 && f < U(110)) { poly_id(59, 31); tex2(S_CART, 2, 2); { const Wreck *w = wrecked(1, i, j, d); if (w) { float a = g.t - w->t, q; if (a < 0 || a > 1.1f) a = 1.1f; q = a * (2.2f - a) * .32f; X += U(w->vx * q); Z += U(w->vz * q); bill(X, 13 + (a < .8f ? (int)(a * (.8f - a) * 900) : 0), Z, 100, 96, 32, 32); continue; } } bill(X, 13, Z, 100, 96, 32, 32); } } }
        // steam, see-through
        for (int i = cx; i <= cx + 1; i++) for (int j = cz - 1; j <= cz + 3; j++) if (i > -7 && i < 7 && H16(i, j, 41) < FR(.45) && see(i * A + U(9), j * S + 128, 64) >= 0) for (int k = 0; k < 4; k++) { float a = t * .35f + k * .25f; a -= fl(a); int X = i * A + U(9 + sinf(k * 2.4f + t) * a * 2.5f), Y = U(2 + a * 13), Z = j * S + 128, R = U(1.2f + a * 2.6f), al = (int)(40 * a * (1 - a)); if (al < 1 || see(X, Z, 0) < U(9)) continue; poly_id(40 + k, al); notex(255);
            for (int q = 0; q < 6; q += 2) { int e[4] = {0, q + 1, q + 2, (q + 3) & 7}; for (int m = 0; m < 4; m++) { int u = oct[e[m]][0] * R >> 6; V(X + (rx * u >> 12), Y + (oct[e[m]][1] * R >> 6), Z + (rz * u >> 12)); } COUNT(1); } }        // round puffs that swell and thin out
    }
    night_scene(c); if (luna_f >= 0) luna(luna_f); if (hero_f >= 0) { tag_ = g.ride.in ? TAG : 0; hero(hero_f); tag_ = 0; } if (two_f >= 0) { static Ride keep; keep = g.ride; g.ride = other; hero(two_f); g.ride = keep; }
    if (g.live) { const Jet *j = &g.jet; bool out = j->state != J_FLY; tag_ = out ? 0 : TAG; jet(out ? j->x : g.x, out ? j->y : g.y, out ? j->z : g.z, out ? j->yaw : g.yaw, out ? j->pitch : g.pitch, out ? j->roll : g.roll, out ? j->boost : g.boost, j->state == J_PARKED, out ? j->gear : g.craft == V_PEREGRINE ? ft.gear && !ft.belly : ft.wheels); if (g.p.on) { if (rope.state) cord(&g.p); if (g.p.state != P_DRIVE && !(g.p.state == P_BOAT && (hulls[bt.kind].deck <= 0 || bt.spin))) { tag_ = TAG; pilot(c); } } tag_ = 0; }
    GFX_FLUSH = GL_WBUFFERING;
}
