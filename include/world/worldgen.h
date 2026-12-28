#ifndef CBLOCK_WORLD_WORLDGEN_H
#define CBLOCK_WORLD_WORLDGEN_H

#include "core/math.h"
#include "core/types.h"
#include "world/world.h"

#define CB_SEA_LEVEL 28

/* Sample Classic 2D fBm surface elevation for world column (wx, wz). */
s32  cb_worldgen_height(const cb_noise *noise, s32 wx, s32 wz);

/* Populate the entire world using world->seed. */
void cb_worldgen_generate(cb_world *world);

#endif /* CBLOCK_WORLD_WORLDGEN_H */
