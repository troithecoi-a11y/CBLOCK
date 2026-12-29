#include "world/block.h"
#include "world/hotbar.h"

void cb_hotbar_init(cb_hotbar *h)
{
    h->blocks[0] = (u8)CB_BLOCK_STONE;
    h->blocks[1] = (u8)CB_BLOCK_COBBLESTONE;
    h->blocks[2] = (u8)CB_BLOCK_PLANKS;
    h->blocks[3] = (u8)CB_BLOCK_BRICK;
    h->blocks[4] = (u8)CB_BLOCK_GLASS;
    h->active    = 0;
}

cb_bool cb_hotbar_is_valid(const cb_hotbar *h)
{
    s32 i;

    for (i = 0; i < CB_HOTBAR_SLOTS; ++i) {
        if (h->blocks[i] == (u8)CB_BLOCK_AIR ||
            h->blocks[i] >= (u8)CB_BLOCK_COUNT ||
            cb_block_is_unbreakable(h->blocks[i])) {
            return CB_FALSE;
        }
    }
    return (h->active >= 0 && h->active < CB_HOTBAR_SLOTS) ? CB_TRUE : CB_FALSE;
}
