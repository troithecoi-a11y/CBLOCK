#include "world/block.h"

/* Tile indices match assets/textures/atlas.png (8x8 grid of 16x16 tiles):
 *  0: stone, 1: dirt, 2: grass_top, 3: grass_side, 4: cobblestone,
 *  5: planks, 6: bedrock, 7: sand, 8: gravel, 9: oak_log_side,
 * 10: oak_log_top, 11: oak_leaves, 12: water, 13: glass, 14: brick,
 * 16-27: colored bricks, 28-39: colored sands, 40-51: colored glass
 */
static const cb_block_info g_block_table[CB_BLOCK_COUNT] = {
    { "Air",         0U,  0U,  0U, (u8)(CB_BLOCK_FLAG_TRANSPARENT) },
    { "Stone",       0U,  0U,  0U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Dirt",        1U,  1U,  1U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Grass",       2U,  3U,  1U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Cobblestone", 4U,  4U,  4U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Wood Planks", 5U,  5U,  5U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Bedrock",     6U,  6U,  6U, (u8)(CB_BLOCK_FLAG_SOLID | CB_BLOCK_FLAG_UNBREAKABLE) },
    { "Sand",        7U,  7U,  7U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Gravel",      8U,  8U,  8U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Oak Log",    10U,  9U, 10U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Oak Leaves", 11U, 11U, 11U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Water",      12U, 12U, 12U, (u8)(CB_BLOCK_FLAG_TRANSPARENT | CB_BLOCK_FLAG_LIQUID) },
    { "Glass",            13U, 13U, 13U, (u8)(CB_BLOCK_FLAG_SOLID | CB_BLOCK_FLAG_TRANSPARENT) },
    { "Brick",            14U, 14U, 14U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Terracotta Brick", 16U, 16U, 16U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Ochre Brick",      17U, 17U, 17U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Cream Brick",      18U, 18U, 18U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Moss Brick",       19U, 19U, 19U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Sage Brick",       20U, 20U, 20U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Slate Brick",      21U, 21U, 21U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Cobalt Brick",     22U, 22U, 22U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Plum Brick",       23U, 23U, 23U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Crimson Brick",    24U, 24U, 24U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Brown Brick",      25U, 25U, 25U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Charcoal Brick",   26U, 26U, 26U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Ash Brick",        27U, 27U, 27U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Terracotta Sand",  28U, 28U, 28U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Ochre Sand",       29U, 29U, 29U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Cream Sand",       30U, 30U, 30U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Moss Sand",        31U, 31U, 31U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Sage Sand",        32U, 32U, 32U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Slate Sand",       33U, 33U, 33U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Cobalt Sand",      34U, 34U, 34U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Plum Sand",        35U, 35U, 35U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Crimson Sand",     36U, 36U, 36U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Brown Sand",       37U, 37U, 37U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Charcoal Sand",    38U, 38U, 38U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Ash Sand",         39U, 39U, 39U, (u8)(CB_BLOCK_FLAG_SOLID) },
    { "Terracotta Glass", 40U, 40U, 40U, (u8)(CB_BLOCK_FLAG_SOLID | CB_BLOCK_FLAG_TRANSPARENT) },
    { "Ochre Glass",      41U, 41U, 41U, (u8)(CB_BLOCK_FLAG_SOLID | CB_BLOCK_FLAG_TRANSPARENT) },
    { "Cream Glass",      42U, 42U, 42U, (u8)(CB_BLOCK_FLAG_SOLID | CB_BLOCK_FLAG_TRANSPARENT) },
    { "Moss Glass",       43U, 43U, 43U, (u8)(CB_BLOCK_FLAG_SOLID | CB_BLOCK_FLAG_TRANSPARENT) },
    { "Sage Glass",       44U, 44U, 44U, (u8)(CB_BLOCK_FLAG_SOLID | CB_BLOCK_FLAG_TRANSPARENT) },
    { "Slate Glass",      45U, 45U, 45U, (u8)(CB_BLOCK_FLAG_SOLID | CB_BLOCK_FLAG_TRANSPARENT) },
    { "Cobalt Glass",     46U, 46U, 46U, (u8)(CB_BLOCK_FLAG_SOLID | CB_BLOCK_FLAG_TRANSPARENT) },
    { "Plum Glass",       47U, 47U, 47U, (u8)(CB_BLOCK_FLAG_SOLID | CB_BLOCK_FLAG_TRANSPARENT) },
    { "Crimson Glass",    48U, 48U, 48U, (u8)(CB_BLOCK_FLAG_SOLID | CB_BLOCK_FLAG_TRANSPARENT) },
    { "Brown Glass",      49U, 49U, 49U, (u8)(CB_BLOCK_FLAG_SOLID | CB_BLOCK_FLAG_TRANSPARENT) },
    { "Charcoal Glass",   50U, 50U, 50U, (u8)(CB_BLOCK_FLAG_SOLID | CB_BLOCK_FLAG_TRANSPARENT) },
    { "Ash Glass",        51U, 51U, 51U, (u8)(CB_BLOCK_FLAG_SOLID | CB_BLOCK_FLAG_TRANSPARENT) }
};

const cb_block_info *cb_block_get_info(u8 id)
{
    if (id >= (u8)CB_BLOCK_COUNT) {
        return &g_block_table[CB_BLOCK_AIR];
    }
    return &g_block_table[id];
}

cb_bool cb_block_is_solid(u8 id)
{
    return (cb_block_get_info(id)->flags & CB_BLOCK_FLAG_SOLID) ? CB_TRUE : CB_FALSE;
}

cb_bool cb_block_is_transparent(u8 id)
{
    return (cb_block_get_info(id)->flags & CB_BLOCK_FLAG_TRANSPARENT) ? CB_TRUE : CB_FALSE;
}

cb_bool cb_block_is_liquid(u8 id)
{
    return (cb_block_get_info(id)->flags & CB_BLOCK_FLAG_LIQUID) ? CB_TRUE : CB_FALSE;
}

cb_bool cb_block_is_unbreakable(u8 id)
{
    return (cb_block_get_info(id)->flags & CB_BLOCK_FLAG_UNBREAKABLE) ? CB_TRUE : CB_FALSE;
}
