#include "ui/picker.h"
#include "world/block.h"

static const u8 g_pages[CB_PICKER_PAGES][CB_PICKER_CELLS] = {
    {
    (u8)CB_BLOCK_STONE,
    (u8)CB_BLOCK_DIRT,
    (u8)CB_BLOCK_GRASS,
    (u8)CB_BLOCK_COBBLESTONE,
    (u8)CB_BLOCK_PLANKS,
    (u8)CB_BLOCK_SAND,
    (u8)CB_BLOCK_GRAVEL,
    (u8)CB_BLOCK_OAK_LOG,
    (u8)CB_BLOCK_OAK_LEAVES,
    (u8)CB_BLOCK_WATER,
    (u8)CB_BLOCK_GLASS,
    (u8)CB_BLOCK_BRICK,
    (u8)CB_BLOCK_BRICK_TERRACOTTA,
    (u8)CB_BLOCK_BRICK_OCHRE,
    (u8)CB_BLOCK_BRICK_CREAM,
    (u8)CB_BLOCK_BRICK_MOSS,
    (u8)CB_BLOCK_BRICK_SAGE,
    (u8)CB_BLOCK_BRICK_SLATE,
    (u8)CB_BLOCK_BRICK_COBALT,
    (u8)CB_BLOCK_BRICK_PLUM,
    (u8)CB_BLOCK_BRICK_CRIMSON,
    (u8)CB_BLOCK_BRICK_BROWN,
    (u8)CB_BLOCK_BRICK_CHARCOAL,
    (u8)CB_BLOCK_BRICK_ASH
    },
    {
    (u8)CB_BLOCK_SAND_TERRACOTTA,
    (u8)CB_BLOCK_SAND_OCHRE,
    (u8)CB_BLOCK_SAND_CREAM,
    (u8)CB_BLOCK_SAND_MOSS,
    (u8)CB_BLOCK_SAND_SAGE,
    (u8)CB_BLOCK_SAND_SLATE,
    (u8)CB_BLOCK_SAND_COBALT,
    (u8)CB_BLOCK_SAND_PLUM,
    (u8)CB_BLOCK_SAND_CRIMSON,
    (u8)CB_BLOCK_SAND_BROWN,
    (u8)CB_BLOCK_SAND_CHARCOAL,
    (u8)CB_BLOCK_SAND_ASH,
    (u8)CB_BLOCK_GLASS_TERRACOTTA,
    (u8)CB_BLOCK_GLASS_OCHRE,
    (u8)CB_BLOCK_GLASS_CREAM,
    (u8)CB_BLOCK_GLASS_MOSS,
    (u8)CB_BLOCK_GLASS_SAGE,
    (u8)CB_BLOCK_GLASS_SLATE,
    (u8)CB_BLOCK_GLASS_COBALT,
    (u8)CB_BLOCK_GLASS_PLUM,
    (u8)CB_BLOCK_GLASS_CRIMSON,
    (u8)CB_BLOCK_GLASS_BROWN,
    (u8)CB_BLOCK_GLASS_CHARCOAL,
    (u8)CB_BLOCK_GLASS_ASH
    }
};

u8 cb_picker_block_at(s32 page, s32 index)
{
    if (page < 0 || page >= CB_PICKER_PAGES || index < 0 || index >= CB_PICKER_CELLS) {
        return (u8)CB_BLOCK_AIR;
    }
    return g_pages[page][index];
}

u8 cb_picker_block(const cb_picker *p)
{
    return cb_picker_block_at(p->page, p->cursor);
}

cb_picker_event cb_picker_update(cb_picker *p, const cb_picker_input *in,
                                 s32 *active_slot, s32 slot_count)
{
    s32 step;

    if (in->circle || in->triangle || in->start) {
        return CB_PICKER_CLOSED;
    }
    if (in->cross) {
        return CB_PICKER_CHOSE;
    }
    if (in->l1 || in->r1) {
        step         = in->r1 ? 1 : slot_count - 1;
        *active_slot = (*active_slot + step) % slot_count;
        return CB_PICKER_MOVED;
    }
    if (in->l2 || in->r2) {
        p->page   = (p->page + 1) % CB_PICKER_PAGES;
        p->cursor = 0;
        return CB_PICKER_MOVED;
    }
    if (in->right) {
        step = 1;
    } else if (in->left) {
        step = CB_PICKER_CELLS - 1;
    } else if (in->down) {
        step = CB_PICKER_COLS;
    } else if (in->up) {
        step = CB_PICKER_CELLS - CB_PICKER_COLS;
    } else {
        return CB_PICKER_NONE;
    }
    p->cursor = (p->cursor + step) % CB_PICKER_CELLS;
    return CB_PICKER_MOVED;
}
