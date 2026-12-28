#ifndef CBLOCK_CORE_PS1_LIMITS_H
#define CBLOCK_CORE_PS1_LIMITS_H

#include "core/types.h"

/* Authentic Sony PlayStation 1 (SCPH-1001, 1994-1998) Hardware Budgets */
#define CB_PS1_MAIN_RAM_BYTES     (2U * 1024U * 1024U)  /* 2 MB Main RAM       */
#define CB_PS1_VRAM_BYTES         (1U * 1024U * 1024U)  /* 1 MB GPU VRAM       */
#define CB_PS1_CPU_HZ             33868800U             /* 33.8688 MHz R3000A  */
#define CB_PS1_TARGET_FPS         14.0                  /* 14 FPS heavy PS1 3D */
#define CB_PS1_FRAME_DT           (1.0 / 14.0)          /* 71.43 ms / frame    */

/* PS1 GTE / GPU per-frame polygon budgets (quads = 2 triangles each) */
#define CB_PS1_MAX_QUADS_CRUNCH   2400U                 /* 4,800 tris / frame  */
#define CB_PS1_MAX_QUADS_EXTREME  1400U                 /* 2,800 tris / frame  */

/* PS1 R3000A CPU dirty-chunk rebuild budget per frame */
#define CB_PS1_MAX_CHUNK_REBUILDS 1U

#endif /* CBLOCK_CORE_PS1_LIMITS_H */
