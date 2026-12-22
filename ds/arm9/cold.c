// Coldwing: the mountain. (Next to be built: the door stays shut until then.)
#include "game.h"
bool cold_ready(void) { return false; }
float cold_h(float x, float z) { return 0; }
int cold_rails(const float (**R)[6]) { return 0; }
bool cold_walls(float *x, float *z) { return false; }
bool cold_exit(float x, float z) { return true; }
void cold_start(float *x, float *z, float *yaw) {}
void cold_foot(float *x, float *z) {}
void cold_load(void *mem) {}
void cold_step(float dt) {}
void cold_map(void (*line)(int, int, int, int, int), float cx, float cy, float sc, float mx, float mz) {}
