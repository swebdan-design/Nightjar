// Lower screen. Drawn in greys one 48-line band per game frame, then turned to ink like the picture above.
#include "game.h"
#include <stdio.h>
#include <string.h>
#define TILES ((volatile uint32_t *)0x06200800)
#define MAP ((volatile uint16_t *)0x06200000)
#define buf ((uint8_t (*)[256])SPARE)                          // the strip being drawn, in lent memory
static int y0_, band; static Game s; static bool on_[6]; static int pen = -1, whole;          // where the stylus is, and strips still to draw of a page just opened
 static int lev[6]; static int last_screen = -1;
enum { CREAM = 255, HOT = 180, DIM = 255, MID = 130, DEEP = 10, BG = 0 };

void ui_init(void) {
    videoSetModeSub(MODE_0_2D | DISPLAY_BG0_ACTIVE); vramSetBankH(VRAM_H_SUB_BG); REG_BG0CNT_SUB = BG_32x32 | BG_COLOR_16 | BG_MAP_BASE(0) | BG_TILE_BASE(0);
    for (int i = 0; i < 768; i++) MAP[i] = i + 64; for (int i = 768; i < 1024; i++) MAP[i] = 64;         // tiles start 2 KB in
    static const uint16_t t[][2] = {{RGB15(3, 3, 3), RGB15(28, 27, 25)}, {RGB15(4, 1, 1), RGB15(31, 19, 9)}, {RGB15(1, 2, 7), RGB15(22, 28, 31)}, {RGB15(1, 4, 3), RGB15(20, 30, 22)}, {RGB15(28, 27, 25), RGB15(3, 3, 3)}};
    for (int i = 0; i < 5; i++) { BG_PALETTE_SUB[(i + 1) * 16 + 1] = t[i][0]; BG_PALETTE_SUB[(i + 1) * 16 + 2] = t[i][1]; }
}
static inline void put(int x, int y, int c) { y -= y0_; if ((unsigned)y < 48 && (unsigned)x < 256) buf[y][x] = c; }
static void rect(int x, int y, int w, int h, int c) { int a = y - y0_, b = a + h; if (a < 0) a = 0; if (b > 48) b = 48; if (x < 0) w += x, x = 0; if (x + w > 256) w = 256 - x; if (w > 0) for (; a < b; a++) memset(&buf[a][x], c, w); }
static void line(int x0, int y0, int x1, int y1, int c) { if (y0 == y1) { rect(x0 < x1 ? x0 : x1, y0, abs(x1 - x0) + 1, 1, c); return; } int n = abs(x1 - x0) > abs(y1 - y0) ? abs(x1 - x0) : abs(y1 - y0); for (int i = 0; i <= n; i++) put(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, c); }
static int glyph(int c) { if (c >= 'a' && c <= 'z') c -= 32; return c < 32 || c > 127 ? 0 : c - 32; }
static int width(const char *t) { return (int)strlen(t) * 6 - 1; }
static void text(const char *t, int x, int y, int c, int al) { if (y + 7 < y0_ || y >= y0_ + 48) return; x -= width(t) * al / 2; for (; *t; t++, x += 6) for (int i = 0; i < 5; i++) for (int j = 0, b = font[glyph(*t)][i]; j < 7; j++) if (b >> j & 1) put(x + i, y + j, c); }
static uint8_t big_c = 0;
static void big(const char *t, int x, int y) { static const uint8_t sharp[5] = {20, 127, 20, 127, 20}; for (; *t; t++, x += 18) for (int i = 0; i < 5; i++) for (int j = 0, b = *t == '#' ? sharp[i] : font[glyph(*t)][i]; j < 7; j++) if (b >> j & 1) rect(x + i * 3, y + j * 3, 3, 3, big_c ? BG : CREAM); }
static void num(int v, int x, int y) { char t[12]; snprintf(t, sizeof t, "%d", v); text(t, x, y, CREAM, 1); }
static void panel(int x, int y, int w, int h, int bg, int a, int b) {
    if (y > y0_ + 48 || y + h < y0_) return; rect(x + 3, y, w - 6, h, bg); rect(x, y + 3, w, h - 6, bg);
    for (int q = 0; q < 2; q++) { int k = q * 3, c = q ? b : a, X = x + k, Y = y + k, W = w - 2 * k, H = h - 2 * k, R = X + W - 1, B = Y + H - 1; line(X + 3, Y, R - 3, Y, c); line(X + 3, B, R - 3, B, c); rect(X, Y + 3, 1, H - 6, c); rect(R, Y + 3, 1, H - 6, c);
        for (int e = 0; e < 4; e++) { int p = e & 1 ? R : X, r = e & 2 ? B : Y, m = e & 1 ? -1 : 1, n = e & 2 ? -1 : 1; rect(p + 3 * m, n > 0 ? r : r - 3, 1, 4, c); rect(m > 0 ? p : p - 3, r + 3 * n, 4, 1, c); } }
}
static void ribbon(void) { int y = 166; panel(6, y, 244, 22, DEEP, CREAM, MID); for (int i = 0; i < 25; i++) rect(12 + i * 48 / 5, y + 5, 1, i % 6 ? 5 : 12, MID); int w = (int)(116 * s.swell), x = 128 + (int)(s.bend * 56); rect(128 - w, y + 12, w * 2, 4, HOT); rect(x - 3, y + 3, 7, 16, CREAM); if (!s.touch) { rect(12, y + 7, 40, 9, DEEP); text("Ribbon", 14, y + 8, DIM, 0); } }

static void menu(void) { static const char *const t[] = {"Fly", "Synth", "Melody", "Album", "Mixer", "Tune the city", "About"}; for (int i = 0; i < N_MENU; i++) { bool on = i == s.sel; panel(44, 5 + i * 23, 168, 21, on ? CREAM : BG, CREAM, on ? HOT : MID); text(t[i], 128, 12 + i * 23, on ? BG : DIM, 1); } panel(44, 169, 168, 20, BG, CREAM, MID); text(s.mode ? "X: Listen instead" : "X: Play instead", 128, 175, CREAM, 1); }
static void front(void) { static const char *const t[2][4] = {{"PLAY", "Contracts, races", "and lighter music", 0}, {"LISTEN", "Free roam, with", "all of the music", 0}}; text("How tonight?", 128, 12, CREAM, 1); for (int i = 0; i < 2; i++) { bool on = i != s.mode; int y = 30 + i * 74; panel(28, y, 200, 64, on ? CREAM : BG, CREAM, on ? HOT : MID); big_c = on; big(t[i][0], 128 - (int)strlen(t[i][0]) * 9, y + 9); big_c = 0; text(t[i][1], 128, y + 38, on ? BG : DIM, 1); text(t[i][2], 128, y + 49, on ? BG : DIM, 1); } text("Up, down, then A. X in the menu changes it", 128, 179, DIM, 1); }
static void button(int x, int y, int w, const char *t, bool on) { rect(x, y, w, 17, on ? CREAM : MID); if (!on) rect(x + 1, y + 1, w - 2, 15, BG); text(t, x + w / 2, y + 5, on ? BG : CREAM, 1); }

// ---- inside a place: a plan of it, the clock, the run of tricks, and the balance he has to keep
static void clock_(char *t, int n, float s_) { int c = (int)(s_ * 10 + .5f); snprintf(t, n, "%d:%02d.%d", c / 600, c / 10 % 60, c % 10); }
static void plan(float x0, float z0, float x1, float z1, int t) { int a = 67 + (int)((x0 - 2) * .6f), b = 70 - (int)((z1 - 60) * .6f), w = (int)((x1 - x0) * .6f), h = (int)((z1 - z0) * .6f); rect(a, b, w < 2 ? 2 : w, h < 2 ? 2 : h, t > 200 ? CREAM : t > 150 ? HOT : MID); }
#pragma GCC push_options
static void place_page(void) {
    char t[32]; const Rider *r = &rd; bool roost = s.place == 1; panel(6, 6, 122, 128, DEEP, CREAM, MID); float sc = roost ? .205f : .6f, cx_ = 67, cy_ = 70, mx_ = s.place == 2 ? 2 : 0, mz_ = roost ? 187 : 60; float sv = sc; if (s.place == 3) { sc = .36f; sv = -.0563f; cy_ = 16; }
#define QX(v) ((int)(cx_ + ((v) - mx_) * sc))
#define QY(v) ((int)(cy_ - ((v) - (s.place == 3 ? 0 : mz_)) * sv))
    if (roost) { int n = trk.n; for (int i = 0; i < n; i += 9) { const Stn *a = &trk.s[i], *b = &trk.s[i + 9 < n ? i + 9 : 0]; line(QX(a->x / 32.0f), QY(a->z / 32.0f), QX(b->x / 32.0f), QY(b->z / 32.0f), CREAM); } for (int i = 0; i < n; i++) if (trk.s[i].f && !trk.s[i ? i - 1 : 0].f) rect(QX(trk.s[i].x / 32.0f) - 1, QY(trk.s[i].z / 32.0f) - 1, 3, 3, HOT); rect(QX(0), QY(-62) - 4, 1, 9, HOT); if (s.mode) for (int k = 0; k < N_RIVAL; k++) rect(QX(trk.r[k].x) - 2, QY(trk.r[k].z) - 2, 4, 4, DIM); }
    else if (s.place == 2) { under_map(plan); for (int k = 0; k < 2; k++) { float x, z, w; under_bowl(k, &x, &z, &w); static const int8_t c16[17] = {64, 59, 45, 24, 0, -24, -45, -59, -64, -59, -45, -24, 0, 24, 45, 59, 64}; int R = (int)(w * .6f); for (int i = 0; i < 16; i++) line(QX(x) + c16[i] * R / 64, QY(z) + c16[(i + 12) & 15] * R / 64, QX(x) + c16[i + 1] * R / 64, QY(z) + c16[(i + 13) & 15] * R / 64, HOT); } }
    else cold_map(line, CREAM, HOT, MID);
    { float x = r->on ? r->x : s.p.x - pk.ox, z = r->on ? r->z : s.p.z - pk.oz; int X = QX(x), Y = QY(z); if (!r->on) { int a = QX(r->x), b = QY(r->z); rect(a - 4, b - 4, 9, 9, CREAM); rect(a - 3, b - 3, 7, 7, BG); rect(a - 1, b - 1, 3, 3, CREAM); } rect(X - 3, Y - 3, 7, 7, BG); rect(X - 2, Y - 2, 5, 5, CREAM); int k = (int)(sinf(s.p.yaw) * 7), l = (int)(cosf(s.p.yaw) * 7); line(X, Y, X + k, s.place == 3 ? Y + l : Y - l, CREAM); }
    for (int i = place_word_at[s.place - 1]; i < place_word_at[s.place]; i++) { const uint8_t *w = place_word[i]; line(138 + ((w[0] - 26) * 9 >> 4), 7 + (w[1] * 9 >> 4), 138 + ((w[2] - 26) * 9 >> 4), 7 + (w[3] * 9 >> 4), CREAM); } int y = 36; if (roost) { clock_(t, sizeof t, r->lap); if (s.mode && trk.race == 2 && !trk.done) { char q[16]; snprintf(q, sizeof q, "Lap %d", (trk.lap & 7) + 1); text(q, 138, y, DIM, 0); } else text("Lap", 138, y, DIM, 0); if (s.mode && trk.race == 2) { static const char *const o[] = {"1st", "2nd", "3rd", "4th"}; char q[40]; snprintf(q, sizeof q, "%s  %s", o[(trk.place - 1) & 3], t); text(q, 248, y, HOT, 2); } else text(r->clock ? t : "Cross the line", 248, y, CREAM, 2); clock_(t, sizeof t, best[1].lap); text("Best", 138, y + 12, DIM, 0); text(best[1].lap > 0 ? t : "-", 248, y + 12, CREAM, 2); y += 28; }
    if (s.place == 3) { clock_(t, sizeof t, r->lap); text("Run", 138, y, DIM, 0); text(t, 248, y, CREAM, 2); clock_(t, sizeof t, best[3].lap); text("Fastest", 138, y + 12, DIM, 0); text(best[3].lap > 0 ? t : "-", 248, y + 12, CREAM, 2); y += 26; }
    snprintf(t, sizeof t, "%d", (int)(r->jump * .65f + .5f)); text("Jump", 138, y, DIM, 0); text(t, 212, y, CREAM, 2); snprintf(t, sizeof t, "/ %d m", (int)(best[s.place].jump * .65f + .5f)); text(t, 248, y, DIM, 2); y += 14; text("Tricks", 138, y, DIM, 0); if (r->mult) snprintf(t, sizeof t, "%d x%d", r->combo, r->mult); else snprintf(t, sizeof t, "%d", r->last); text(t, 248, y, r->mult ? HOT : CREAM, 2); y += s.place == 3 ? 11 : 12; text("Best", 138, y, DIM, 0); snprintf(t, sizeof t, "%d", (int)best[s.place].combo); text(t, 248, y, CREAM, 2);
    bool live = r->on && (r->wheel || r->state == R_GRIND); panel(138, 100, 112, 16, DEEP, live ? CREAM : MID, MID); rect(178, 103, 32, 10, live ? MID : BG); if (live) { int X = 194 + (int)(clampf(r->bal, -1, 1) * 50); rect(X - 2, 98, 5, 20, CREAM); } else if (s.place == 3) { rect(178, 103, 32, 10, BG); rect(140, 102, (int)(r->boost * 108), 12, HOT); if (r->boost > .2f) rect(167, 103, 54, 10, BG); text("Boost: X", 194, 105, CREAM, 1); } else text("Balance", 194, 105, MID, 1); button(138, 118, 112, pk.notes ? "Trick notes: on" : "Trick notes: off", pk.notes);
    bool busy = hint_busy(); panel(6, 138, 244, 24, busy ? BG : CREAM, CREAM, busy ? MID : CREAM); text(hint(), 128, 147, busy ? CREAM : BG, 1); ribbon();
}
// ---- tonight: three jobs, what they bring, and in the morning how it went
static void tick(int x, int y, int st) { rect(x, y, 11, 11, st == NJ_DONE ? CREAM : MID); if (st != NJ_DONE) rect(x + 1, y + 1, 9, 9, DEEP); else { line(x + 2, y + 5, x + 4, y + 8, BG); line(x + 4, y + 8, x + 8, y + 2, BG); line(x + 3, y + 5, x + 5, y + 8, BG); } }
static void board_page(void) {
    char t[44], h[12]; panel(6, 6, 244, 128, DEEP, CREAM, MID); snprintf(t, sizeof t, "Night %d", nt.n); big(t, 16, 13); night_time(h, sizeof h); text(h, 240, 17, HOT, 2);
    for (int i = 0; i < N_NJOB; i++) { int k = nt.slot[i], y = 43 + i * 23; tick(16, y, nt.job[k].state); text(night_title(k), 34, y - 1, nt.job[k].state == NJ_DONE ? DIM : CREAM, 0); text(night_line(k), 34, y + 9, DIM, 0); } rect(16, 111, 224, 1, MID); text("Any order, any way. Home by dawn.", 16, 119, HOT, 0);
    button(194, 46, 48, "Hangar", false); bool busy = hint_busy(); panel(6, 138, 244, 24, busy ? BG : CREAM, CREAM, busy ? MID : CREAM); text(busy ? "Walk up to a machine to go out" : hint(), 128, 147, busy ? CREAM : BG, 1); ribbon(); }
static void dawn_page(void) {
    char t[44]; panel(6, 6, 244, 128, DEEP, CREAM, MID); big(nt.done >= N_NJOB ? "Clean sweep" : nt.done ? "Morning" : "Quiet night", 16, 13); for (int i = 0; i < N_NJOB; i++) { int k = nt.slot[i]; tick(16, 39 + i * 13, nt.job[k].state); text(night_title(k), 34, 41 + i * 13, nt.job[k].state == NJ_DONE ? CREAM : DIM, 0); }
    snprintf(t, sizeof t, "Seen %d", nt.times); text(t, 240, 41, DIM, 2); snprintf(t, sizeof t, "Caught %d", nt.caught); text(t, 240, 54, DIM, 2);
    if (nt.pick[0] >= 0) { text("Take one for tomorrow", 16, 81, HOT, 0); for (int i = 0; i < 2; i++) if (nt.pick[i] >= 0) { bool on = i == nt.choice; int x = 12 + i * 118; rect(x, 91, 114, 37, on ? CREAM : MID); if (!on) rect(x + 1, 92, 112, 35, BG); text(night_up(nt.pick[i], 0), x + 57, 97, on ? BG : CREAM, 1); const char *s_ = night_up(nt.pick[i], 1); int n = strlen(s_), c = n; if (n > 17) for (c = 17; c > 0 && s_[c] != ' '; c--) {} snprintf(t, sizeof t, "%.*s", c, s_); text(t, x + 57, 108, on ? BG : DIM, 1); if (c < n) text(s_ + c + 1, x + 57, 118, on ? BG : DIM, 1); } }
    else { text(nt.done ? nt.up == 31 ? "He has everything he needs." : "Two jobs earn something new." : "Tomorrow, then.", 16, 90, CREAM, 0); if (nt.clue) text("The map shows what you were told.", 16, 104, DIM, 0); }
    panel(6, 138, 244, 24, CREAM, CREAM, CREAM); text("A: Sleep till dark", 128, 147, BG, 1); ribbon(); }
static void hang_page(void) {
    if (nt.on && nt.phase == NP_DAWN) { dawn_page(); return; } if (nt.on && nt.board) { board_page(); return; }
    static const char *const what[10][2] = {{"Yours. It comes", "wherever he calls."}, {"Quick and steady.", "R slides."}, {"Small and nimble.", "R spins it round."}, {"Pushes through.", "R throws him up."}, {"Hovers anywhere.", "R hangs a line."}, {"R opens its wings:", "over the traffic."}, {"R: nitro. Cars go", "over the top."}, {"Touch the map and", "it drives there."}, {"Fastest of all. R", "glides, no engine."}, {"R loops and rolls", "among the towers."}};
    panel(6, 6, 122, 128, DEEP, CREAM, MID); for (int i = 0; i <= N_VEH; i++) { int y = 9 + i * 12; bool on = i == hang.sel, has = hang_has(i); if (on) rect(10, y, 114, 12, CREAM); text(has ? i ? kinds[i - 1].name : "Nightjar" : "? ? ?", 18, y + 3, on ? BG : has ? CREAM : DIM, 0); }
    for (int i = place_word_at[3]; i < place_word_at[4]; i++) { const uint8_t *w = place_word[i]; line(138 + ((w[0] - 84) * 9 >> 4), 7 + (w[1] * 9 >> 4), 138 + ((w[2] - 84) * 9 >> 4), 7 + (w[3] * 9 >> 4), CREAM); }
    int k = hang.sel - 1; if (hang.sel < 0) { text("Walk up to one", 138, 40, HOT, 0); text("and press Y to", 138, 54, CREAM, 0); text("take it out.", 138, 65, CREAM, 0); text("Touch a name and", 138, 86, DIM, 0); text("he walks to it.", 138, 97, DIM, 0); goto done; }
    { bool has = hang_has(hang.sel); text(has ? k < 0 ? "Nightjar" : kinds[k].name : "Not found yet", 138, 40, HOT, 0); if (has) { text(what[hang.sel][0], 138, 54, CREAM, 0); text(what[hang.sel][1], 138, 65, CREAM, 0); float v = k < 0 ? 139 : kinds[k].top, m = k < 0 ? 1.6f : kinds[k].mass; text("Speed", 138, 86, DIM, 0); rect(176, 86, 74, 7, MID); rect(176, 86, (int)(v * 74 / 190), 7, CREAM); text("Weight", 138, 100, DIM, 0); rect(176, 100, 74, 7, MID); rect(176, 100, (int)(sqrtf(m / 9) * 74), 7, CREAM); }
    else { float X, Z; fleet_at_(k, s.luna.z, &X, &Z); text(X < -150 ? "Look on the west" : X > 250 ? "Look on the east" : "Look in the middle", 138, 54, CREAM, 0); text(kinds[k].f & (K_PLANE | K_AIR) ? "side, on a roof." : "side, in a street.", 138, 65, CREAM, 0); text("A ? marks it on", 138, 86, DIM, 0); text("the map up close.", 138, 97, DIM, 0); }
    }
done:
    if (nt.on) { button(138, 116, 54, "Tonight", false); button(196, 116, 54, "Deck", false); } else button(138, 116, 112, "Up on deck", false); bool busy = hint_busy(); panel(6, 138, 244, 24, busy ? BG : CREAM, CREAM, busy ? MID : CREAM); text(hint(), 128, 147, busy ? CREAM : BG, 1); ribbon();
}
// while one place is changed for another, this fills the lower screen and the great doors fill the upper. Nothing of either place is drawn or touched until it has gone
static void loading(void) {
    static const char *const tips[] = {"Y calls the jet from anywhere", "Hold R in the air to swing", "Loose posts and carts go over", "Luna knows where every car is", "L turns the page: the music is yours", "Three doors: a wheel, a board, a peak"}; static int n; static bool was; if (!y0_ && shut.done != was) { was = shut.done; n += was; }
    for (int x = 7; x < 256; x += 7) if (x < 122 || x > 134) for (int e = 0; e < 1; e++) rect(x, 0, 1, 192, DEEP); rect(126, 0, 1, 192, CREAM); rect(129, 0, 1, 192, CREAM); for (int i = 0; i < 6; i++) { static const uint8_t y[6] = {14, 15, 18, 173, 176, 177}; rect(0, y[i], 256, 1, CREAM); }
    rect(0, 56, 256, 83, BG); rect(0, 56, 256, 1, CREAM); rect(0, 138, 256, 1, CREAM); static const uint8_t bat[7] = {0x01, 0x07, 0x1F, 0x39, 0x60, 0x41, 0x03}; for (int v = 0; v < 14; v++) for (int u = -13; u < 14; u++) if (bat[v >> 1] >> (abs(u) >> 1) & 1) put(128 + u, 68 + v, CREAM);
    float q = shut.done ? .45f + .55f * (shut.hold > 0 ? shut.t / shut.hold : 1) : shut.s * .45f; panel(68, 92, 120, 12, DEEP, CREAM, MID); rect(72, 96, (int)(clampf(q, 0, 1) * 112), 4, CREAM); text(tips[n % 6], 128, 118, HOT, 1); }
#pragma GCC pop_options
// ---- a contract: who, how to know him, what is left
static void contract_page(void) {
    char t[40]; panel(6, 6, 244, 128, DEEP, CREAM, MID); snprintf(t, sizeof t, "Contract %d of %d", sn.k + 1, N_JOB); text(t, 16, 16, DIM, 0); for (int i = 0; i < N_JOB; i++) { rect(180 + i * 10, 15, 8, 8, CREAM); if (!(best[0].combo >> i & 1)) rect(181 + i * 10, 16, 6, 6, DEEP); }
    big(snipe_name(), 16, 31); text(snipe_clue(0), 16, 62, CREAM, 0); text(snipe_clue(1), 16, 73, CREAM, 0); rect(16, 87, 224, 1, MID);
    text("Rounds", 16, 95, DIM, 0); for (int i = 0; i < (night_has(UP_ROUND) ? 4 : 3); i++) { int x = 62 + i * 12, c = i < sn.rounds ? CREAM : MID; rect(x, 97, 5, 7, c); rect(x + 1, 94, 3, 3, c); } text("Time", 118, 95, DIM, 0); clock_(t, sizeof t, sn.left); text(t, 188, 95, sn.left < 15 ? HOT : CREAM, 2);
    text("Breath", 16, 113, DIM, 0); rect(62, 112, 126, 9, MID); rect(63, 113, 124, 7, BG); rect(63, 113, (int)(124 * sn.breath), 7, sn.hold ? CREAM : HOT); static const char *const zm[3] = {"4x", "8x", "16x"}; text(zm[sn.zoom], 238, 113, CREAM, 2);
    panel(6, 138, 244, 24, CREAM, CREAM, CREAM); text(hint(), 128, 147, BG, 1); ribbon();
}
static void fly(void) {
    if (hang.on == 2) { hang_page(); return; }
    if (sn.on) { contract_page(); return; }
    if (s.place) { place_page(); return; }
    bool foot = s.p.on; float X = foot ? s.p.x : s.x, Z = foot ? s.p.z : s.z, yaw = foot ? s.p.yaw : s.yaw, alt = foot ? (s.p.y > 0 ? s.p.y : 0) : s.y; int M = (int)((foot ? .42f : s.M) * 256), x = U(X), z = U(Z), h = U(alt - 8);
    panel(56, 6, 144, 128, DEEP, CREAM, MID);
#define PX(v) (128 + (((v) - x) * M >> 13))
#define PY(v) (70 - (((v) - z) * M >> 13))
#define CUT(a, b, c, d, col) do { int X0 = a, Y0 = b, X1 = c, Y1 = d; if (X0 < 61) X0 = 61; if (X1 > 196) X1 = 196; if (Y0 < 11) Y0 = 11; if (Y1 > 130) Y1 = 130; if (X1 > X0) rect(X0, Y0, X1 - X0, Y1 - Y0, col); } while (0)
    int bx = fl(X / AVE), bz = fl(Z / ST), rx = 68 * 256 / (M * AVE) + 1, rz = 60 * 256 / (M * ST) + 1;
    if (y0_ < 131) for (int j = -rz; j <= rz; j++) { int Z0 = PY(U((bz + j) * ST + ST)), Z1 = PY(U((bz + j) * ST)); if (Z1 < y0_ || Z0 >= y0_ + 48) continue; for (int i = -rx; i <= rx; i++) { int q = zone(bx + i, bz + j); if (q == Z_RIVER || q == Z_PARK) { CUT(PX(U(bx + i == 7 ? BANK : (bx + i) * AVE)), Z0, PX(U(bx + i == -8 ? -BANK : (bx + i + 1) * AVE)), Z1, q == Z_RIVER ? 60 : 140); continue; } Cell *c = cell(bx + i, bz + j); for (int k = 0; k < c->n; k++) { Bld *b = &c->b[k]; CUT(PX(b->x - b->w), PY(b->z + b->d), PX(b->x + b->w), PY(b->z - b->d), b->h > h ? HOT : 64 + (b->h * 26 >> 10)); } } }
    { float cx, cz, hw; for (int e = -1; e < 2; e += 2) { deck_near(e * 900, Z, &cx, &cz, &hw); int y = PY(U(cz)); CUT(PX(U(cx - 200)), y - 1, PX(U(cx + 200)), y + 1, CREAM); } }
    if (s.has_way && (!foot || (s.p.state == P_DRIVE && kinds[s.ride.kind].f & K_PING))) { int X1 = PX(U(s.wx)), Y1 = PY(U(s.wz)); X1 = X1 < 66 ? 66 : X1 > 190 ? 190 : X1; Y1 = Y1 < 16 ? 16 : Y1 > 125 ? 125 : Y1; line(X1 - 5, Y1, X1, Y1 - 5, CREAM); line(X1, Y1 - 5, X1 + 5, Y1, CREAM); line(X1 + 5, Y1, X1, Y1 + 5, CREAM); line(X1, Y1 + 5, X1 - 5, Y1, CREAM); }
    int c = (int)(cosf(yaw) * 256), n = (int)(sinf(yaw) * 256);
#define RX(a, b) (128 + (((a) * c + (b) * n) >> 8))
#define RY(a, b) (70 + (((a) * n - (b) * c) >> 8))
    for (int p = 0; p < 2; p++) for (int i = 0; i <= 5; i++) line(RX(0, 7) + p, RY(0, 7), RX(-5 + i, -5 + i * 3 / 5) + p, RY(-5 + i, -5 + i * 3 / 5), CREAM), line(RX(0, 7) + p, RY(0, 7), RX(5 - i, -5 + i * 3 / 5) + p, RY(5 - i, -5 + i * 3 / 5), CREAM);
    if (s.ride.ping > 3.5f && foot) { int R = (int)((6 - s.ride.ping) * 34); for (int i = 0; i < 24; i++) { float a = i * PI_F / 12, b = a + PI_F / 24; CUT(128 + (int)(sinf(a) * R), 70 + (int)(cosf(a) * R), 129 + (int)(sinf(b) * R), 71 + (int)(cosf(b) * R), CREAM); } }          // the Oilbird's click going out
    // his vehicles: a coupe on wheels, a moth for the Hawkmoth, a ? for one he has not found yet. Held at the edge when off the map. Luna is always there
    static float at[N_VEH + 1][2]; if (y0_ < 48) { for (int k = 0; k < N_VEH; k++) fleet_at_(k, Z, &at[k][0], &at[k][1]); at[N_VEH][0] = s.luna.x; at[N_VEH][1] = s.luna.z; }
    for (int k = 0; k <= N_VEH; k++) { if (foot && s.p.state == P_DRIVE && k == s.ride.kind) continue; float vx = at[k][0], vz = at[k][1]; bool sure = true; if (k < N_VEH) { sure = s.fleet[k].found; float D = fabsf(vx - X) + fabsf(vz - Z); if (k && k == s.craft && !foot) continue; if (D > (k == s.mine ? 1e9f : nt.clue >> k & 1 ? 1e9f : s.ride.ping > 0 ? 1500 : sure ? 700 : 260)) continue; }
        int X1 = PX(U(vx)), Y1 = PY(U(vz)); X1 = X1 < 68 ? 68 : X1 > 188 ? 188 : X1; Y1 = Y1 < 16 ? 16 : Y1 > 125 ? 125 : Y1; if (Y1 + 5 < y0_ || Y1 - 5 >= y0_ + 48) continue; static const uint16_t icon[5][8] = {{0x0F0, 0x198, 0x30C, 0x7FF, 0xFFF, 0xFFF, 0x30C, 0x30C}, {0x801, 0x402, 0x264, 0x198, 0x0F0, 0x0F0, 0x060, 0x1F8}, {0x1F8, 0x7FE, 0xFFF, 0xFFF, 0x7FE, 0x1F8, 0x294, 0x492}, {0x0F0, 0x198, 0x180, 0x0C0, 0x060, 0x060, 0x000, 0x060}, {0x060, 0x060, 0x0F0, 0x7FE, 0xFFF, 0x060, 0x0F0, 0x1F8}}; const uint16_t *q = icon[kinds[k == N_VEH ? 0 : k].f & K_PLANE && sure ? 4 : k == N_VEH ? 2 : !sure ? 3 : kinds[k].f & K_AIR ? 1 : 0];
        rect(X1 - 7, Y1 - 5, 14, 10, DEEP); for (int v = 0; v < 8; v++) for (int u = 0; u < 12; u++) if (q[v] >> u & 1) put(X1 + u - 6, Y1 + v - 4, CREAM); }
    // the places, each with its own sign and always on the map, held at the edge when it is far off: a wheel for the Roost, a board on wheels for Underspan, a snowy peak for Coldwing
    for (int k = 1; k < 4; k++) { static float at_[4][2]; if (!y0_) door_at(k, Z, &at_[k][0], &at_[k][1]); int X1 = PX(U(at_[k][0])), Y1 = PY(U(at_[k][1])); X1 = X1 < 69 ? 69 : X1 > 187 ? 187 : X1; Y1 = Y1 < 17 ? 17 : Y1 > 124 ? 124 : Y1; if (Y1 + 6 < y0_ || Y1 - 6 >= y0_ + 48) continue;
        static const uint16_t sign[3][9] = {{0x0F8, 0x124, 0x222, 0x272, 0x3FE, 0x272, 0x222, 0x124, 0x0F8}, {0x000, 0x401, 0x603, 0x3FE, 0x1FC, 0x000, 0x18C, 0x18C, 0x000}, {0x020, 0x070, 0x050, 0x0A8, 0x174, 0x1FC, 0x3FE, 0x3FE, 0x7FF}}; rect(X1 - 7, Y1 - 6, 14, 12, DEEP); for (int v = 0; v < 9; v++) for (int u = 0; u < 11; u++) if (sign[k - 1][v] >> u & 1) put(X1 + u - 5, Y1 + v - 4, CREAM); }
    { float b = field_z(Z); for (int k = 0; k < 2; k++) CUT(PX(U(k ? 1228 : RUN_X - RUN_W)), PY(U(b + RUN_B)), PX(U(k ? 1236 : RUN_X + RUN_W)) + 1, PY(U(b + RUN_A)), k ? MID : CREAM); int X1 = PX(U(RUN_X)), Y1 = PY(U(b + 1400)); X1 = X1 < 69 ? 69 : X1 > 187 ? 187 : X1; Y1 = Y1 < 17 ? 17 : Y1 > 124 ? 124 : Y1; if (Y1 + 6 >= y0_ && Y1 - 6 < y0_ + 48) { static const uint16_t sign[9] = {0x020, 0x070, 0x070, 0x0F8, 0x1FC, 0x3FE, 0x7FF, 0x070, 0x0D8}; rect(X1 - 7, Y1 - 6, 14, 12, DEEP); for (int v = 0; v < 9; v++) for (int u = 0; u < 11; u++) if (sign[v] >> u & 1) put(X1 + u - 5, Y1 + v - 4, CREAM); } }          // the airfield: its runway, and a fighter seen from above
    { float dk = dock_z(Z); CUT(PX(U(BANK)), PY(U(dk + 3)), PX(U(DOCK_X1)), PY(U(dk - 3)), CREAM); for (int k = -1; k < N_BOAT + N_SHIP; k++) { float bx_ = 746, bz_ = dk, bw_; if (k >= N_BOAT) ship_at(k - N_BOAT, Z, &bx_, &bz_, &bw_); else if (k >= 0) { if (!boat_left(k) || (s.p.state == P_BOAT && k == bt.kind)) continue; boat_at(k, Z, &bx_, &bz_, &bw_); } int X1 = PX(U(bx_)), Y1 = PY(U(bz_)); if (k < N_BOAT) { X1 = X1 < 69 ? 69 : X1 > 187 ? 187 : X1; Y1 = Y1 < 17 ? 17 : Y1 > 124 ? 124 : Y1; } else { if (X1 > 67 && X1 < 189 && Y1 > 16 && Y1 < 124) rect(X1 - 1, Y1 - 3, 3, 7, MID); continue; } if (Y1 + 6 < y0_ || Y1 - 6 >= y0_ + 48) continue;
        static const uint16_t sign[2][9] = {{0x020, 0x050, 0x020, 0x0F8, 0x020, 0x421, 0x623, 0x3AE, 0x0F8}, {0x000, 0x020, 0x030, 0x038, 0x03C, 0x020, 0x7FF, 0x3FE, 0x1FC}}; rect(X1 - 7, Y1 - 6, 14, 12, DEEP); for (int v = 0; v < 9; v++) for (int u = 0; u < 11; u++) if (sign[k >= 0][v] >> u & 1) put(X1 + u - 5, Y1 + v - 4, CREAM); } }          // the marina: an anchor. A boat he left somewhere has a sail, and ships are dashes on the river
    { static Spot q; static bool ok; if (!y0_) ok = snipe_nest(&q); if (ok) { int X1 = PX(U(q.x)), Y1 = PY(U(q.z)); X1 = X1 < 69 ? 69 : X1 > 187 ? 187 : X1; Y1 = Y1 < 17 ? 17 : Y1 > 124 ? 124 : Y1; rect(X1 - 6, Y1 - 6, 13, 13, DEEP); for (int e = -1; e < 2; e += 2) { rect(X1 + (e < 0 ? -5 : 2), Y1, 4, 1, CREAM); rect(X1, Y1 + (e < 0 ? -5 : 2), 1, 4, CREAM); rect(X1 + e * 4, Y1 - 2, 1, 5, CREAM); rect(X1 - 2, Y1 + e * 4, 5, 1, CREAM); put(X1 + e * 3, Y1 - 3, CREAM); put(X1 + e * 3, Y1 + 3, CREAM); } put(X1, Y1, CREAM); } }          // the next contract: a sight
    for (int k = 0; k < N_KIND; k++) { if (k == JOB_SHOT) continue; static float mx_[N_KIND], my_[N_KIND], mz_[N_KIND]; static bool ok[N_KIND]; if (!y0_) ok[k] = night_mark(k, &mx_[k], &my_[k], &mz_[k]); if (!ok[k]) continue; int X1 = PX(U(mx_[k])), Y1 = PY(U(mz_[k])); X1 = X1 < 69 ? 69 : X1 > 187 ? 187 : X1; Y1 = Y1 < 17 ? 17 : Y1 > 124 ? 124 : Y1; bool on = nt.cur == k && (int)(s.t * 4) & 1; rect(X1 - 7, Y1 - 7, 15, 15, on ? DEEP : CREAM); static const uint16_t job[N_KIND][9] = {{0x000, 0x078, 0x084, 0x102, 0x3FF, 0x3FF, 0x3FF, 0x186, 0x186}, {0x030, 0x030, 0x1F8, 0x034, 0x032, 0x078, 0x0CC, 0x182, 0x003}, {0}, {0x010, 0x030, 0x070, 0x010, 0x010, 0x3FF, 0x1FE, 0x0FC, 0x000}, {0x3FF, 0x231, 0x249, 0x285, 0x303, 0x201, 0x201, 0x3FF, 0x000}, {0x00C, 0x00C, 0x01E, 0x00C, 0x000, 0x0FC, 0x102, 0x3FF, 0x186}, {0x1FE, 0x132, 0x132, 0x1FE, 0x132, 0x1FE, 0x000, 0x3FF, 0x1FE}}; for (int v = 0; v < 9; v++) for (int u = 0; u < 10; u++) if (job[k][v] >> u & 1) put(X1 + u - 4, Y1 + v - 4, on ? CREAM : BG); }          // tonight's jobs, in white squares: a car, a running man, a boat, a letter, a man and a car, a parcel on a roof
    if (foot) { int X1 = PX(U(s.jet.x)), Y1 = PY(U(s.jet.z)); X1 = X1 < 68 ? 68 : X1 > 188 ? 188 : X1; Y1 = Y1 < 16 ? 16 : Y1 > 125 ? 125 : Y1; static const uint8_t bat[7] = {0x01, 0x07, 0x1F, 0x39, 0x60, 0x41, 0x03}; for (int v = 0; v < 7; v++) for (int u = -6; u <= 6; u++) if (bat[v] >> abs(u) & 1) put(X1 + u, Y1 + v - 3, CREAM); }
    bool busy = hint_busy(); const char *t = hint(); panel(56, 138, 144, 24, busy ? BG : CREAM, CREAM, busy ? MID : CREAM); text(t, 128, 147, busy ? CREAM : BG, 1);
    int fill = (int)(clampf(alt / 220, 0, 1) * 118); for (int j = 0; j < 118; j++) { int y = 134 - j; if (y < y0_ || y >= y0_ + 48) continue; int w = j < 60 ? 14 : j < 88 ? 10 : j < 104 ? 6 : 1; rect(28 - w, y, w * 2 + 1, 1, j < fill ? HOT : DEEP); if (j < fill) for (int i = -w; i <= w; i++) if (!(i & 3)) put(28 + i, y, MID); put(28 - w, y, CREAM); put(28 + w, y, CREAM); }
    rect(13, 135, 31, 2, s.street ? CREAM : MID); text(s.street && !foot ? "Street" : "Alt", 28, 140, CREAM, 1); num((int)(alt + .5f), 28, 150);
    panel(216, 14, 24, 120, DEEP, CREAM, MID); for (int i = 0; i < 9; i++) rect(222, 24 + i * 12, 12, 1, MID); int ty = 118 - (int)(s.throttle * 94); rect(212, ty, 32, 9, CREAM); rect(212, ty + 4, 32, 1, BG); text("Speed", 228, 140, DIM, 1); num((int)(foot ? hypotf(s.p.vx, s.p.vz) : s.speed * 2.2f), 228, 150); ribbon();
}
#pragma GCC push_options
#pragma GCC optimize("Os")
// ---- about: three pages to read. A new line starts a line, an empty one leaves a small gap
int about_tab;
static const char *const about_text[3] = {
    "Nightjar is a night flight over a city\nthat never ends.\n\nTake the jet up past the towers, or\nbring it down between the street signs.\nLand on a roof, climb out and run. Jump,\nopen your wings, or throw a line and\nswing.\n\nThere are cars and aircraft to find, a\ndirt track, a skate park and a snowy\nmountain. Luna, the airship, is home.\n\nIn Play, three jobs wait each night, and\nevery one brings a player into the band.\nIn Listen, just fly and hear it all.",
    "Synth Centric is Dan Schwebel, an\nAustralian beat maker, music producer,\nwriter and educator.\n\nSynth Centric makes music, and small\ngames and instruments to play it on.\nNightjar shares its music engine with\nHush, a flying game for the PSP.\n\nDesign and music system by Synth\nCentric. Programmed with Claude Code.",
    "Nobody recorded these songs. The game\nwrites them while you fly.\n\nA small composer inside picks the key,\nthe chords and the notes for six\nplayers: drone, brass, bass, drums, lead\nand air.\n\nThe city conducts. Fly high and the bass\nand drums thin out. Fly fast and they\npush forward. Swing or glide and the\nbrass opens up.\n\nEach album song keeps its own chords and\nmood, but a new flight brings new notes.\nWrite your own tune on the Melody page\nand the band will follow."};
static void about(void) {
    static const char *const T[] = {"Nightjar", "Synth Centric", "Music"}; static int tab; if (!y0_) tab = about_tab;
    for (int i = 0; i < 3; i++) button(i ? i * 104 - 24 : 4, 4, i == 1 ? 100 : i ? 68 : 72, T[i], i == tab); rect(4, 21, 248, 2, CREAM);
    char t[44]; int y = 32; for (const char *p = about_text[tab]; *p; y += 10) { if (*p == '\n') { p++; y += 5; } int n = 0; while (*p && *p != '\n' && n < 43) t[n++] = *p++; t[n] = 0; if (*p) p++; text(t, 8, y, CREAM, 0); }
}
static void score(void) {
    static const char *const L_[] = {"Drone", "Brass", "Bass", "Drum", "Lead", "Air"}; panel(6, 6, 244, 40, BG, CREAM, MID); big(music_chord(), 18, 15); text(music_section(), 238, 14, HOT, 2);
    for (int i = 0; i < 6; i++) { int x = 14 + i * 39; panel(x, 54, 34, 92, BG, on_[i] ? CREAM : MID, MID); for (int j = 0; j < 16; j++) rect(x + 7, 136 - j * 5, 20, 3, on_[i] && j < lev[i] ? j > 11 ? CREAM : HOT : DEEP); text(L_[i], x + 17, 151, on_[i] ? CREAM : MID, 1); } ribbon();
}
static const struct { const char *n; float a, b; } SL[] = {{"Height", .5f, 1.6f}, {"Density", .35f, 1}, {"Fog", 0, 1}, {"Rain", 0, 1}};
static float *slider(Opts *o, int i) { return i == 0 ? &o->height : i == 1 ? &o->density : i == 2 ? &o->fog : &o->rain; }
static void tune(void) {
    static const char *const nm[] = {"Paper", "Amber", "Frost", "Mint", "Daylight"}; text("Ink", 10, 8, DIM, 0); text(nm[s.tint], 246, 8, CREAM, 2);
    for (int i = 0; i < 5; i++) { int x = 8 + i * 48; rect(x, 24, 40, 40, 100); for (int j = 0; j < 10; j++) { int h = 10 + (H16(j, i, 3) * 14 >> 16); rect(x + j * 4, 64 - h, 4, h, 0); if (h > 16) rect(x + j * 4 + 1, 67 - h, 2, 1, 255); } for (int v = -5; v <= 5; v++) for (int u = -5; u <= 5; u++) if (u * u + v * v < 30) put(x + 14 + u, 34 + v, 255); if (i == s.tint) { rect(x, 24, 40, 2, 255); rect(x, 62, 40, 2, 255); rect(x, 24, 2, 40, 255); rect(x + 38, 24, 2, 40, 255); } }
    for (int i = 0; i < 4; i++) { int y = 82 + i * 27; int v = (int)((*slider(&s.o, i) - SL[i].a) / (SL[i].b - SL[i].a) * 161); if (i == 3) { rect(6, y - 8, 54, 22, CREAM); rect(7, y - 7, 52, 20, BG); text(g.snow ? "Snow" : "Rain", 33, y, CREAM, 1); } else text(SL[i].n, 10, y, CREAM, 0); for (int j = 0; j < 24; j++) { int h = 3 + j / 2; rect(78 + j * 7, y + 9 - h, 5, h, j * 7 <= v ? CREAM : MID); } rect(78 + v, y - 6, 5, 18, CREAM); rect(77 + v, y - 6, 1, 18, 0); rect(83 + v, y - 6, 1, 18, 0); }
}
// ---- the synth: seven tabs, a row of choices, four sliders and the ribbon to play it with
static const char *const TAB[] = {"Pad", "Lead", "Bass", "Drum", "Arp", "Song", "Mood"}, *const SOUND[5][3] = {{"Brass", "Choir", "Glass"}, {"Saw", "Flute", "Square"}, {"Round", "Pulse", "Sub"}, {"Timpani", "Slow beat", "Machine"}, {"Off", "Keys", "Bells"}},
    *const KNOB[N_TAB][4] = {{"Bright", "Attack", "Release", "Level"}, {"Bright", "Glide", "Vibrato", "Level"}, {"Attack", "Glide", "Release", "Level"}, {"Beats", "Swing", "Pitch", "Level"}, {"Speed", "Range", "Ring", "Level"}, {"Tempo", "Notes", "Harmony", "Melody"}, {"Dark", "Motion", "Variety", "Open"}},
    *const KEYS[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}, *const MODES[] = {"By district", "Minor", "Dorian", "Phrygian", "Lydian", "Harm minor", "Minor pent", "Suspended", "Locrian", "Mixolydian", "Major pent", "Hirajoshi", "Whole tone"}, *const STYLES[] = {"Follow city", "Uptown", "Midtown", "Village", "River"}, *const DRONES[] = {"Root", "Fifth", "Fourth"};
static void synth_pick(int i) {
    Synth *y = &g.syn; if (g.tab < TAB_SONG) { y->sound[g.tab] = i; music_try(g.tab); return; }
    if (g.tab == TAB_SONG) { if (i == 2) { g.song = -1; music_reseed(); } else if (i == 1) y->mode = (y->mode + 2) % 13 - 1; else y->key = (y->key + 1) % 12; }
    else if (i == 2) music_next_part(); else if (i == 1) y->style = (y->style + 1) % 5; else y->drone = (y->drone + 1) % 3;
}
static void trio(const char *k, const char *a, const char *b, const char *c) { panel(6, 29, 64, 24, BG, CREAM, MID); text(k, 14, 38, HOT, 0); text(a, 62, 38, CREAM, 2); panel(74, 29, 96, 24, BG, CREAM, MID); text(b, 122, 38, CREAM, 1); panel(174, 29, 76, 24, CREAM, CREAM, CREAM); text(c, 212, 38, BG, 1); }
static void synth(void) {
    for (int i = 0; i < N_TAB; i++) { bool on = i == s.tab; int x = 3 + i * 36; rect(x, 4, 34, 17, on ? CREAM : MID); if (!on) rect(x + 1, 5, 32, 15, BG); text(TAB[i], x + 17, 9, on ? BG : CREAM, 1); } rect(3, 21, 250, 2, CREAM);
    if (s.tab < TAB_SONG) for (int i = 0; i < 3; i++) { bool on = i == s.syn.sound[s.tab]; panel(6 + i * 83, 29, 78, 24, on ? CREAM : BG, CREAM, on ? CREAM : MID); text(SOUND[s.tab][i], 45 + i * 83, 38, on ? BG : CREAM, 1); }
    else if (s.tab == TAB_SONG) trio("Key", KEYS[s.syn.key], MODES[s.syn.mode + 1], "New song"); else trio("Low", DRONES[s.syn.drone], STYLES[s.syn.style], "Next part");
    for (int i = 0; i < 4; i++) { int y = 66 + i * 25, v = (int)(s.syn.v[s.tab][i] * 161); text(KNOB[s.tab][i], 10, y, CREAM, 0); for (int j = 0; j < 24; j++) { int h = 3 + j / 2; rect(66 + j * 7, y + 9 - h, 5, h, j * 7 <= v ? CREAM : MID); } rect(65 + v, y - 6, 7, 18, BG); rect(66 + v, y - 6, 5, 18, CREAM); if (s.tab == TAB_SONG && !i) num(50 + (int)(s.syn.v[TAB_SONG][0] * 60 + .5f), 243, y); }
    ribbon();
}
// ---- your melody: 16 steps, 8 notes that always fit the key the band is playing in
static const char *const VOX[] = {"Synth", "Keys", "Bells", "Choir", "Brass"}, *const OCT[] = {"Low", "Middle", "High"};
#define GX 26
#define GY 25
static bool held_cell(const uint8_t *n, int c) { return c && n[c] & 0x80 && (n[c] & 15) == (n[c - 1] & 15); }
static void melody(void) {
    int pos = music_pos(); bool mine = s.seq.on; button(4, 3, 62, mine ? "Stop" : "Play", mine); for (int i = 0; i < 4; i++) { char t[2] = {'A' + i, 0}; button(72 + i * 26, 3, 24, t, i == s.seq.cur); if (mine && pos >= 0 && pos >> 4 == i) rect(76 + i * 26, 16, 16, 2, i == s.seq.cur ? BG : HOT); }
    button(180, 3, 72, s.seq.bars == 1 ? "Loop one" : s.seq.bars == 2 ? "Play A-B" : "Play A-D", false);
    const uint8_t *n = s.seq.n[s.seq.cur]; for (int r = 0; r < 8; r++) { int y = GY + (7 - r) * 12; text(music_step_name(r + 1), 12, y + 2, r == 0 || r == 7 ? CREAM : HOT, 1);
        for (int c = 0; c < 16; c++) { int x = GX + c * 14, v = (n[c] & 15) == r + 1, on = mine && pos >= 0 && pos >> 4 == s.seq.cur && (pos & 15) == c; rect(x, y, 13, 11, v ? on ? HOT : CREAM : on ? MID : c & 4 ? 42 : 20); if (v && held_cell(n, c)) rect(x - 1, y, 1, 11, CREAM); if (v && c < 15 && held_cell(n, c + 1)) rect(x + 13, y, 1, 11, CREAM); } }
    button(4, 125, 78, VOX[s.seq.sound], false); button(86, 125, 52, OCT[s.seq.oct], false); button(142, 125, 48, s.seq.slow ? "Slow" : "Fast", false); button(194, 125, 58, "Surprise", false);
    button(4, 145, 134, s.seq.solo ? "Band lead: rests" : "Band lead: joins", s.seq.solo); button(142, 145, 48, "Copy", false); button(194, 145, 58, "Clear", false); ribbon();
}
static uint32_t dice = 77; static int roll(int n) { dice = dice * 1664525u + 1013904223u + g.z * 8; return (dice >> 16) % n; }
static void melody_touch(int x, int y, bool first) {
    Seq *q = &g.seq; uint8_t *n = q->n[q->cur]; static int row, lc; static bool rub;
    if (first) { row = -1; if (y < 22) { if (x < 68) q->on = !q->on; else if (x >= 72 && x < 176) q->cur = (x - 72) / 26; else if (x >= 180) q->bars = q->bars == 1 ? 2 : q->bars == 2 ? 4 : 1; return; }
        if (y >= 124 && y < 143) { if (x < 84) { q->sound = (q->sound + 1) % N_VOX; music_note(5); } else if (x < 140) { q->oct = (q->oct + 1) % 3; music_note(1); } else if (x < 192) q->slow = !q->slow; else { int at = 1 + roll(3) * 2; memset(n, 0, 16); for (int c = 0; c < 16; c++) { if (c & 1 && roll(5) < 2) { n[c] = n[c - 1] ? n[c - 1] | 0x80 : 0; continue; } if (c % 4 && roll(4) == 0) continue; at += roll(5) - 2; if (at < 1) at = 2; if (at > 8) at = 7; n[c] = at; } if (n[15]) n[15] = 0; q->on = 1; } return; }
        if (y >= 143 && y < 164) { if (x < 140) q->solo = !q->solo; else if (x < 192) { int to = (q->cur + 1) & 3; memcpy(q->n[to], n, 16); q->cur = to; if (q->bars <= to) q->bars = to < 2 ? 2 : 4; } else memset(n, 0, 16); return; } }
    int c = (x - GX) / 14, r = 7 - (y - GY) / 12; if (x < GX || c > 15 || y < GY || r < 0 || r > 7) return;
    if (first) { bool blank = true; for (int i = 0; i < 64; i++) if (q->n[i / 16][i % 16]) blank = false; rub = (n[c] & 15) == r + 1; row = r; lc = c; if (rub) n[c] = 0; else { n[c] = r + 1; music_note(r + 1); if (blank) q->on = 1; } return; }
    if (row < 0 || c == lc) return; if (rub) { if ((n[c] & 15) == r + 1) n[c] = 0; } else if (c > lc && r == row) for (int i = lc + 1; i <= c; i++) n[i] = (r + 1) | 0x80; else if (c != lc) { n[c] = r + 1; row = r; music_note(r + 1); } lc = c;
}
// ---- the album, and four places for your own songs
static void album(void) {
    char t[40]; panel(4, 3, 248, 26, CREAM, CREAM, CREAM); int m = (int)s.songt; snprintf(t, sizeof t, "%s", s.song < 0 ? "Your own song" : song_name(s.song)); text(t, 14, 13, BG, 0); if (s.song >= 0) { snprintf(t, sizeof t, "%d:%02d", m / 60, m % 60); text(t, 242, 13, BG, 2); }
    for (int i = 0; i < N_SONG; i++) { int x = 4 + i / 7 * 126, y = 33 + i % 7 * 15; bool on = i == s.song; rect(x, y, 122, 14, on ? CREAM : MID); if (!on) rect(x + 1, y + 1, 120, 12, BG); snprintf(t, sizeof t, "%d", i + 1); text(t, x + 12, y + 4, on ? BG : HOT, 1); text(song_name(i), x + 24, y + 4, on ? BG : CREAM, 0); }
    button(4, 143, 74, s.roll_on ? "Play on" : "Repeat", s.roll_on); text(s.arm ? "Save in" : "Mine", 104, 148, HOT, 1); for (int i = 0; i < N_SLOT; i++) { snprintf(t, sizeof t, "%d", i + 1); button(128 + i * 19, 143, 17, slot_used(i) || s.arm ? t : "-", s.arm); } button(206, 143, 46, "Save", s.arm); ribbon();
}
static void album_touch(int x, int y) { if (y < 30) return; if (y < 138) { int i = (y < 33 ? 0 : (y - 33) / 15) + (x < 128 ? 0 : 7); if (i >= 0 && i < N_SONG) song_play(i); } else if (y < 164) { if (x < 80) g.roll_on = !g.roll_on; else if (x >= 126 && x < 204) { int i = (x - 128) / 19; if (i > 3) i = 3; if (i < 0) i = 0; if (g.arm) { slot_save(i); g.arm = false; } else slot_load(i); } else if (x >= 204) g.arm = !g.arm; } }
ITCM_CODE __attribute__((target("arm"), noinline, optimize("O3"))) static void blit(int top) {
    static const uint8_t bayer[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
    for (int y = 0; y < 48; y++) { const uint8_t *t = &bayer[(y & 3) * 4], *p = buf[y]; volatile uint32_t *d = TILES + ((top + y) >> 3) * 256 + (y & 7);
        for (int x = 0; x < 32; x++, p += 8, d += 8) { uint32_t w0 = ((const uint32_t *)p)[0], w1 = ((const uint32_t *)p)[1]; if (!(w0 | w1)) { *d = 0x11111111; continue; } if ((w0 & w1) == 0xFFFFFFFF) { *d = 0x22222222; continue; }
            uint32_t w = 0; for (int i = 0; i < 8; i++) { int l = p[i], k = l < 34 ? 0 : l < 70 ? 2 : l < 112 ? 4 : l < 150 ? 8 : l < 190 ? 12 : l < 237 ? 14 : 16; w |= (t[i & 3] < k ? 2u : 1u) << (i * 4); } *d = w; } }
}
#pragma GCC pop_options
void ui_draw(void) {
    if (g.screen != last_screen) { last_screen = g.screen; band = 0; whole = 4; for (int i = 0; i < 25; i++) for (int y = 3; y < 8; y++) { int x = 1 + i / 5 * 6 + i % 5, t = y * 32 + x; MAP[t] = (t + 64) | (g.screen == SC_TUNE ? (i / 5 + 1) << 12 : 0); } }
    static bool was; bool load = shut.on && shut.s > 0 && !(shut.done && shut.t >= shut.hold); if (load != was) { was = load; band = 0; }
    // under the stylus the strip is drawn at once, turn about with the rest, so a slider keeps up with the hand
    static int turn; int now = band; bool quick = pen >= 0 && !load && whole <= 0 && ++turn % 3; if (quick) { now = pen / 48; int r = pen % 48; if (turn % 3 == 2) now += r < 18 ? -1 : r > 27 ? 1 : 0; if (now < 0 || now > 3) now = pen / 48; } pen = -1; whole--;
    if (!now || quick) { s = g; for (int i = 0; i < 6; i++) { on_[i] = !g.mute[i] && !night_locks(i); lev[i] = music_level(i); } }
    y0_ = now * 48; memset(buf, BG, SPARE_PAGE); s.touch = g.touch; s.bend = g.bend; s.swell = g.swell;
    if (load) { loading(); shut.low++; }
    else if (s.screen == SC_FLY) fly(); else if (s.screen == SC_MENU) { if (g.picked) menu(); else front(); } else if (s.screen == SC_SCORE) score(); else if (s.screen == SC_SYNTH) synth(); else if (s.screen == SC_SEQ) melody(); else if (s.screen == SC_ALBUM) album(); else if (s.screen == SC_ABOUT) about(); else tune();
    blit(y0_); if (!quick) band = (band + 1) & 3;
}
#pragma GCC optimize("Os")
void ui_touch(int x, int y, bool first) {
    if (shut.on) return; pen = y < 0 ? 0 : y > 191 ? 191 : y;
    if (g.screen < SC_TUNE && (first ? y > 164 : g.touch)) { g.touch = true; g.bend = clampf((x - 128) / 112.0f, -1, 1) * 2; g.swell = clampf(g.swell + .03f, 0, 1); }
    else if (g.screen == SC_FLY && hang.on == 2 && nt.on && nt.phase == NP_DAWN) { if (first) { if (y > 136 && y < 164) night_choose(2); else if (y > 88 && y < 130) night_choose(x > 128); } }
    else if (g.screen == SC_FLY && hang.on == 2 && nt.on && nt.board) { if (first) { if (y > 136) pilot_button(); else if (x > 190 && y > 42 && y < 66) nt.board = false; } }
    else if (g.screen == SC_FLY && hang.on) { if (first && hang.on == 2) { if (y > 136 && y < 164) pilot_button(); else if (x < 130 && y > 8 && y < 129) hang_walk((y - 9) / 12); else if (x > 136 && y > 114 && y < 136) { if (nt.on && x < 194) nt.board = true; else hang_up(); } } }
    else if (g.screen == SC_FLY && sn.on) { static int lx, ly; if (first && y > 136) pilot_button(); else if (!first && y < 136) { sn.dx += x - lx; sn.dy += y - ly; } lx = x; ly = y; }
    else if (g.screen == SC_FLY && g.place) { if (first && y > 136 && y < 164) pilot_button(); else if (first && y > 116 && y < 136 && x > 136) pk.notes = !pk.notes; }
    else if (g.screen == SC_FLY) { if (y > 136 && y < 164 && x > 56 && x < 200) { if (first) pilot_button(); } else if (g.jet.state != J_FLY) { if (g.p.on && (g.p.state == P_DRIVE || g.p.state == P_BOAT) && x > 204 && y < 142) g.throttle = clampf((122 - y) / 94.0f, 0, 1); else if (first && g.p.on && g.p.state == P_DRIVE && kinds[g.ride.kind].f & K_PING && x > 58 && x < 198 && y > 8 && y < 132) { g.has_way = true; way_street(g.p.x + (x - 128) / g.M, g.p.z - (y - 70) / g.M); } } else if (x < 54 && y < 150) { g.autop = false; float h = (134 - y) / 118.0f * 220; if (h < 26) go_street(true); else { g.street = false; g.has_alt = true; g.altT = h > 210 ? 210 : h; } } else if (x > 204 && y < 142) g.throttle = clampf((122 - y) / 94.0f, 0, 1); else if (first && x > 58 && x < 198 && y > 8 && y < 132) { g.has_way = true; g.autop = false; g.wx = g.x + (x - 128) / g.M; g.wz = g.z - (y - 70) / g.M; } }
    else if (g.screen == SC_SCORE) { if (first && y > 50 && y < 162) { int i = (x - 11) / 39; if (x >= 11 && i < 6) { night_layer(i); } } else if (first && y < 48) music_reseed(); }
    else if (g.screen == SC_MENU && !g.picked) { if (first && y > 28 && y < 170) { g.mode = y < 99; mode_pick(); } } else if (g.screen == SC_MENU && y > 168) { if (first) mode_swap(); } else if (g.screen == SC_MENU) { if (first && y > 5 && y < 168) { g.sel = (y - 5) / 23; if (g.sel > N_MENU - 1) g.sel = N_MENU - 1; g.screen = g.sel; g.live = true; } }
    else if (g.screen == SC_ABOUT) { if (first && y < 26) about_tab = x < 78 ? 0 : x < 182 ? 1 : 2; }
    else if (g.screen == SC_SEQ) melody_touch(x, y, first);
    else if (g.screen == SC_ALBUM) { if (first) album_touch(x, y); }
    else if (g.screen == SC_SYNTH) { static int grab; if (first) { grab = 0; if (y < 24) { int i = (x - 3) / 36; g.tab = i < 0 ? 0 : i > N_TAB - 1 ? N_TAB - 1 : i; } else if (y < 57) synth_pick(g.tab >= TAB_SONG ? (x < 72 ? 0 : x < 172 ? 1 : 2) : x < 86 ? 0 : x < 169 ? 1 : 2); else if (y < 162) grab = 1 + (y - 57) / 26 > 4 ? 4 : 1 + (y - 57) / 26; }
        if (grab) g.syn.v[g.tab][grab - 1] = clampf((x - 68) / 161.0f, 0, 1); }
    else if (y < 68) { if (first && y > 20 && x > 6) { int i = (x - 6) / 48; if (i > 4) i = 4; g.tint = i; set_tint(i); } } else { int i = (y - 72) / 27; if (i < 0) i = 0; if (i > 3) i = 3; static bool name; if (first) name = i == 3 && x < 66; if (name) { if (first) { g.snow = !g.snow; sfx(SFX_LINE); } } else *slider(&g.o, i) = SL[i].a + clampf((x - 80) / 161.0f, 0, 1) * (SL[i].b - SL[i].a); }
}
