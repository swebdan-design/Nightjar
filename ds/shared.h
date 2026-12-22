// The ARM9 writes this; the ARM7 copies it to the sound chip 128 times a second.
#pragma once
#include <stdint.h>
#define N_CH 16
typedef struct { uint32_t src, len, cnt; uint16_t loop, timer; uint32_t gen; } SndCh;   // gen changes: start again. cnt bit 31 clear: silent
typedef struct { SndCh ch[N_CH]; } SndShared;
