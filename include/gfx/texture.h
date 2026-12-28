#ifndef CBLOCK_GFX_TEXTURE_H
#define CBLOCK_GFX_TEXTURE_H

#include "core/types.h"

#define CB_ATLAS_GRID_SIZE 8
#define CB_ATLAS_TILE_PX   16

typedef struct cb_texture {
    u32 id;
    s32 width;
    s32 height;
} cb_texture;

cb_bool cb_texture_load_png(cb_texture *tex, const char *path);
void    cb_texture_bind(const cb_texture *tex, u32 slot);
void    cb_texture_destroy(cb_texture *tex);

/* Map a 0-based tile index in the 8x8 atlas to normalized UV bounds. */
void    cb_atlas_get_uv(u8 tile_id, f32 *u0, f32 *v0, f32 *u1, f32 *v1);

#endif /* CBLOCK_GFX_TEXTURE_H */
