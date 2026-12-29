#ifndef CBLOCK_WORLD_HOTBAR_H
#define CBLOCK_WORLD_HOTBAR_H

#include "core/types.h"

#define CB_HOTBAR_SLOTS 5

typedef struct cb_hotbar {
    u8  blocks[CB_HOTBAR_SLOTS];
    s32 active; /* slot in hand */
} cb_hotbar;

/* The blocks a new world starts with. */
void    cb_hotbar_init(cb_hotbar *h);

/* Every slot holds a block the player can pick, and active is a slot. */
cb_bool cb_hotbar_is_valid(const cb_hotbar *h);

#endif /* CBLOCK_WORLD_HOTBAR_H */
