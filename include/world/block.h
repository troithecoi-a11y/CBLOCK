#ifndef CBLOCK_WORLD_BLOCK_H
#define CBLOCK_WORLD_BLOCK_H

#include "core/types.h"

typedef enum cb_block_id {
    CB_BLOCK_AIR         = 0,
    CB_BLOCK_STONE       = 1,
    CB_BLOCK_DIRT        = 2,
    CB_BLOCK_GRASS       = 3,
    CB_BLOCK_COBBLESTONE = 4,
    CB_BLOCK_PLANKS      = 5,
    CB_BLOCK_BEDROCK     = 6,
    CB_BLOCK_SAND        = 7,
    CB_BLOCK_GRAVEL      = 8,
    CB_BLOCK_OAK_LOG     = 9,
    CB_BLOCK_OAK_LEAVES  = 10,
    CB_BLOCK_WATER       = 11,
    CB_BLOCK_GLASS            = 12,
    CB_BLOCK_BRICK            = 13,
    CB_BLOCK_BRICK_TERRACOTTA = 14,
    CB_BLOCK_BRICK_OCHRE      = 15,
    CB_BLOCK_BRICK_CREAM      = 16,
    CB_BLOCK_BRICK_MOSS       = 17,
    CB_BLOCK_BRICK_SAGE       = 18,
    CB_BLOCK_BRICK_SLATE      = 19,
    CB_BLOCK_BRICK_COBALT     = 20,
    CB_BLOCK_BRICK_PLUM       = 21,
    CB_BLOCK_BRICK_CRIMSON    = 22,
    CB_BLOCK_BRICK_BROWN      = 23,
    CB_BLOCK_BRICK_CHARCOAL   = 24,
    CB_BLOCK_BRICK_ASH        = 25,
    CB_BLOCK_SAND_TERRACOTTA  = 26,
    CB_BLOCK_SAND_OCHRE       = 27,
    CB_BLOCK_SAND_CREAM       = 28,
    CB_BLOCK_SAND_MOSS        = 29,
    CB_BLOCK_SAND_SAGE        = 30,
    CB_BLOCK_SAND_SLATE       = 31,
    CB_BLOCK_SAND_COBALT      = 32,
    CB_BLOCK_SAND_PLUM        = 33,
    CB_BLOCK_SAND_CRIMSON     = 34,
    CB_BLOCK_SAND_BROWN       = 35,
    CB_BLOCK_SAND_CHARCOAL    = 36,
    CB_BLOCK_SAND_ASH         = 37,
    CB_BLOCK_GLASS_TERRACOTTA = 38,
    CB_BLOCK_GLASS_OCHRE      = 39,
    CB_BLOCK_GLASS_CREAM      = 40,
    CB_BLOCK_GLASS_MOSS       = 41,
    CB_BLOCK_GLASS_SAGE       = 42,
    CB_BLOCK_GLASS_SLATE      = 43,
    CB_BLOCK_GLASS_COBALT     = 44,
    CB_BLOCK_GLASS_PLUM       = 45,
    CB_BLOCK_GLASS_CRIMSON    = 46,
    CB_BLOCK_GLASS_BROWN      = 47,
    CB_BLOCK_GLASS_CHARCOAL   = 48,
    CB_BLOCK_GLASS_ASH        = 49,
    CB_BLOCK_COUNT            = 50
} cb_block_id;

#define CB_BLOCK_FLAG_NONE        0U
#define CB_BLOCK_FLAG_SOLID       (1U << 0)
#define CB_BLOCK_FLAG_TRANSPARENT (1U << 1)
#define CB_BLOCK_FLAG_LIQUID      (1U << 2)
#define CB_BLOCK_FLAG_UNBREAKABLE (1U << 3)

typedef struct cb_block_info {
    const char *name;
    u8          tile_top;
    u8          tile_side;
    u8          tile_bottom;
    u8          flags;
} cb_block_info;

const cb_block_info *cb_block_get_info(u8 id);
cb_bool              cb_block_is_solid(u8 id);
cb_bool              cb_block_is_transparent(u8 id);
cb_bool              cb_block_is_liquid(u8 id);
cb_bool              cb_block_is_unbreakable(u8 id);

#endif /* CBLOCK_WORLD_BLOCK_H */
