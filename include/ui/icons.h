#ifndef CBLOCK_UI_ICONS_H
#define CBLOCK_UI_ICONS_H

/* Order matches the cells of assets/textures/ps1_buttons.png. */
typedef enum cb_ps1_icon {
    CB_PS1_ICON_CROSS    = 0,
    CB_PS1_ICON_CIRCLE   = 1,
    CB_PS1_ICON_TRIANGLE = 2,
    CB_PS1_ICON_SQUARE   = 3,
    CB_PS1_ICON_L1       = 4,
    CB_PS1_ICON_R1       = 5,
    CB_PS1_ICON_L2       = 6,
    CB_PS1_ICON_R2       = 7,
    CB_PS1_ICON_COUNT    = 8
} cb_ps1_icon;

/* One entry in the button hint row. */
#define CB_HINT_MAX 4

typedef struct cb_hint {
    cb_ps1_icon icon;
    const char *label;
} cb_hint;

#endif /* CBLOCK_UI_ICONS_H */
