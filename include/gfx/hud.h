#ifndef CBLOCK_GFX_HUD_H
#define CBLOCK_GFX_HUD_H

#include "core/math.h"
#include "core/types.h"
#include "gfx/shader.h"
#include "gfx/texture.h"
#include "ui/icons.h"
#include "ui/picker.h"

#define CB_HOTBAR_SLOTS 5

/* All UI is laid out on this canvas, centred in the window (see cb_ui_margins). */
#define CB_UI_W 800
#define CB_UI_H 600

typedef struct cb_hud {
    cb_shader  shader;
    cb_texture font;
    cb_texture ps1_buttons;
    f32        margin_x; /* canvas units outside 800x600 on each side */
    f32        margin_y;
    u32        vao;
    u32        vbo;
} cb_hud;

cb_bool cb_hud_init(cb_hud *hud);
void    cb_hud_destroy(cb_hud *hud);

void    cb_hud_begin(cb_hud *hud, s32 win_w, s32 win_h);
void    cb_hud_end(void);

void    cb_hud_draw_rect(const cb_hud *hud,
                         f32 x, f32 y, f32 w, f32 h,
                         cb_vec4 color);
void    cb_hud_draw_dither_rect(const cb_hud *hud,
                                f32 x, f32 y, f32 w, f32 h,
                                cb_vec4 color);
void    cb_hud_draw_ps1_panel(const cb_hud *hud,
                              f32 x, f32 y, f32 w, f32 h);
void    cb_hud_draw_yellow_cursor(const cb_hud *hud,
                                  f32 x, f32 y, f32 w, f32 h);
void    cb_hud_draw_ps1_button(const cb_hud *hud,
                               cb_ps1_icon icon,
                               f32 x, f32 y, f32 size);
void    cb_hud_draw_tile(const cb_hud *hud,
                         const cb_texture *atlas,
                         u8 tile_id,
                         f32 x, f32 y, f32 w, f32 h,
                         cb_vec4 tint);

void    cb_hud_draw_crosshair(const cb_hud *hud, s32 screen_w, s32 screen_h);
void    cb_hud_draw_hotbar(const cb_hud *hud,
                           const cb_texture *atlas,
                           s32 screen_w, s32 screen_h,
                           const u8 slots[CB_HOTBAR_SLOTS],
                           s32 active_slot);
void    cb_hud_draw_ps1_prompts(const cb_hud *hud);

/* Menu primitives: random atlas block wall, menus, Memory Card slots, ASCII loader */
void    cb_hud_draw_random_block_bg(const cb_hud *hud,
                                    const cb_texture *atlas,
                                    s32 screen_w, s32 screen_h,
                                    u32 seed);
/* Menu screen: title (may be NULL) over a list with one highlighted item. */
void    cb_hud_draw_menu(const cb_hud *hud, const char *title,
                         const char *const *labels, s32 count, s32 cursor);
void    cb_hud_draw_hints(const cb_hud *hud, const cb_hint *hints, s32 count);
void    cb_hud_draw_toast(const cb_hud *hud, const char *text);
void    cb_hud_draw_controls(const cb_hud *hud);
void    cb_hud_draw_version(const cb_hud *hud);
void    cb_hud_draw_memory_slot(const cb_hud *hud,
                                f32 x, f32 y, f32 w, f32 h,
                                s32 slot_index,
                                cb_bool has_save,
                                cb_bool selected);
void    cb_hud_draw_loading_screen(const cb_hud *hud,
                                   const cb_texture *atlas,
                                   s32 screen_w, s32 screen_h,
                                   const char *title,
                                   f32 progress,
                                   u32 bg_seed);

/* Block grid with the hotbar beneath it; input lives in ui/picker. */
void    cb_hud_draw_block_picker(const cb_hud *hud,
                                 const cb_texture *atlas,
                                 const cb_picker *picker,
                                 const u8 slots[CB_HOTBAR_SLOTS],
                                 s32 active_slot);

void    cb_hud_draw_text(const cb_hud *hud,
                         const char *text,
                         f32 x, f32 y,
                         f32 scale,
                         cb_vec4 color);

#endif /* CBLOCK_GFX_HUD_H */
