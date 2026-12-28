#ifndef CBLOCK_PLATFORM_AUDIO_H
#define CBLOCK_PLATFORM_AUDIO_H

#include "core/types.h"

typedef enum cb_sfx_id {
    CB_SFX_NONE = 0,
    CB_SFX_BREAK,
    CB_SFX_PLACE,
    CB_SFX_STEP,
    CB_SFX_JUMP,
    CB_SFX_SPLASH,
    CB_SFX_MENU_MOVE,
    CB_SFX_MENU_SELECT,
    CB_SFX_MENU_BACK,
    CB_SFX_MEMCARD,
    CB_SFX_COUNT
} cb_sfx_id;

cb_bool cb_audio_init(void);
void    cb_audio_shutdown(void);
void    cb_audio_play(cb_sfx_id id);

#endif /* CBLOCK_PLATFORM_AUDIO_H */
