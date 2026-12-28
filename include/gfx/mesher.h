#ifndef CBLOCK_GFX_MESHER_H
#define CBLOCK_GFX_MESHER_H

#include "core/types.h"
#include "world/chunk.h"

typedef struct cb_chunk_neighbors {
    const cb_chunk *neg_x;
    const cb_chunk *pos_x;
    const cb_chunk *neg_z;
    const cb_chunk *pos_z;
} cb_chunk_neighbors;

/* Rebuild the opaque and translucent GPU meshes for a chunk. */
void cb_mesher_build_chunk(cb_chunk *chunk, const cb_chunk_neighbors *neighbors);

#endif /* CBLOCK_GFX_MESHER_H */
