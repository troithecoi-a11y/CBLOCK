#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "cb_gl.h"
#include "core/log.h"
#include "core/version.h"
#include "gfx/hud.h"
#include "gfx/view.h"
#include "world/block.h"

typedef struct cb_hud_vert {
    f32 x;
    f32 y;
    f32 u;
    f32 v;
    f32 r;
    f32 g;
    f32 b;
    f32 a;
} cb_hud_vert;

#define CB_HUD_OFFSET(field) ((const void *)offsetof(cb_hud_vert, field))

cb_bool cb_hud_init(cb_hud *hud)
{
    GLuint vao;
    GLuint vbo;

    if (!hud) {
        return CB_FALSE;
    }
    hud->font.id            = 0U;
    hud->font.width         = 0;
    hud->font.height        = 0;
    hud->margin_x           = 0.0f;
    hud->margin_y           = 0.0f;
    hud->ps1_buttons.id     = 0U;
    hud->ps1_buttons.width  = 0;
    hud->ps1_buttons.height = 0;
    hud->vao                = 0U;
    hud->vbo                = 0U;

    if (!cb_shader_load_files(&hud->shader,
                              "assets/shaders/hud.vert",
                              "assets/shaders/hud.frag")) {
        cb_log_error("cb_hud_init: failed to load HUD shaders");
        return CB_FALSE;
    }

    if (!cb_texture_load_png(&hud->font, "assets/fonts/font8x8.png")) {
        cb_log_warn("cb_hud_init: bitmap font not loaded; text disabled");
    }

    if (!cb_texture_load_png(&hud->ps1_buttons, "assets/textures/ps1_buttons.png")) {
        cb_log_warn("cb_hud_init: PS1 button icons not loaded");
    }

    vao = 0U;
    vbo = 0U;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(6U * sizeof(cb_hud_vert)), NULL, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, (GLsizei)sizeof(cb_hud_vert), CB_HUD_OFFSET(x));

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, (GLsizei)sizeof(cb_hud_vert), CB_HUD_OFFSET(u));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, (GLsizei)sizeof(cb_hud_vert), CB_HUD_OFFSET(r));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    hud->vao = (u32)vao;
    hud->vbo = (u32)vbo;
    return CB_TRUE;
}

void cb_hud_destroy(cb_hud *hud)
{
    GLuint id;

    if (!hud) {
        return;
    }
    if (hud->vbo != 0U) {
        id = (GLuint)hud->vbo;
        glDeleteBuffers(1, &id);
        hud->vbo = 0U;
    }
    if (hud->vao != 0U) {
        id = (GLuint)hud->vao;
        glDeleteVertexArrays(1, &id);
        hud->vao = 0U;
    }
    cb_texture_destroy(&hud->ps1_buttons);
    cb_texture_destroy(&hud->font);
    cb_shader_destroy(&hud->shader);
}

void cb_hud_begin(cb_hud *hud, s32 win_w, s32 win_h)
{
    cb_mat4 ortho;

    if (!hud || win_w <= 0 || win_h <= 0) {
        return;
    }

    /* The 800x600 canvas sits centred; margins cover the rest of the window */
    cb_ui_margins(win_w, win_h, CB_UI_W, CB_UI_H, &hud->margin_x, &hud->margin_y);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, (GLsizei)win_w, (GLsizei)win_h);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    ortho = cb_mat4_ortho(-hud->margin_x, (f32)CB_UI_W + hud->margin_x,
                          (f32)CB_UI_H + hud->margin_y, -hud->margin_y,
                          -1.0f, 1.0f);
    cb_shader_use(&hud->shader);
    cb_shader_set_mat4(&hud->shader, "u_ortho", &ortho);
    cb_shader_set_s32(&hud->shader, "u_tex", 0);
    cb_shader_set_s32(&hud->shader, "u_dither_alpha", 0);
}

void cb_hud_end(void)
{
    glDisable(GL_BLEND);
    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
}

static void cb_hud_emit_quad(const cb_hud *hud,
                             f32 x, f32 y, f32 w, f32 h,
                             f32 u0, f32 v0, f32 u1, f32 v1,
                             cb_vec4 c)
{
    cb_hud_vert verts[6];
    int i;

    verts[0].x = x;     verts[0].y = y;     verts[0].u = u0; verts[0].v = v0;
    verts[1].x = x;     verts[1].y = y + h; verts[1].u = u0; verts[1].v = v1;
    verts[2].x = x + w; verts[2].y = y + h; verts[2].u = u1; verts[2].v = v1;

    verts[3].x = x;     verts[3].y = y;     verts[3].u = u0; verts[3].v = v0;
    verts[4].x = x + w; verts[4].y = y + h; verts[4].u = u1; verts[4].v = v1;
    verts[5].x = x + w; verts[5].y = y;     verts[5].u = u1; verts[5].v = v0;

    for (i = 0; i < 6; ++i) {
        verts[i].r = c.x;
        verts[i].g = c.y;
        verts[i].b = c.z;
        verts[i].a = c.w;
    }

    glBindVertexArray((GLuint)hud->vao);
    glBindBuffer(GL_ARRAY_BUFFER, (GLuint)hud->vbo);
    /* Fresh storage each time: overwriting a buffer still being drawn from
     * stalls the macOS driver for most of a frame. */
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)sizeof(verts), verts, GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void cb_hud_draw_rect(const cb_hud *hud,
                      f32 x, f32 y, f32 w, f32 h,
                      cb_vec4 color)
{
    if (!hud || hud->vao == 0U) {
        return;
    }
    cb_shader_set_s32(&hud->shader, "u_use_tex", 0);
    cb_shader_set_s32(&hud->shader, "u_dither_alpha", 0);
    cb_hud_emit_quad(hud, x, y, w, h, 0.0f, 0.0f, 1.0f, 1.0f, color);
}

void cb_hud_draw_dither_rect(const cb_hud *hud,
                             f32 x, f32 y, f32 w, f32 h,
                             cb_vec4 color)
{
    if (!hud || hud->vao == 0U) {
        return;
    }
    cb_shader_set_s32(&hud->shader, "u_use_tex", 0);
    cb_shader_set_s32(&hud->shader, "u_dither_alpha", 1);
    cb_hud_emit_quad(hud, x, y, w, h, 0.0f, 0.0f, 1.0f, 1.0f, color);
    cb_shader_set_s32(&hud->shader, "u_dither_alpha", 0);
}

/* Dark-grey beveled frame with a solid backing */
void cb_hud_draw_ps1_panel(const cb_hud *hud,
                           f32 x, f32 y, f32 w, f32 h)
{
    cb_vec4 dark_outline;
    cb_vec4 bevel_hi;
    cb_vec4 bevel_lo;
    cb_vec4 fill;

    if (!hud || hud->vao == 0U) {
        return;
    }

    dark_outline = cb_vec4_make(0.05f, 0.05f, 0.06f, 1.0f);
    bevel_hi     = cb_vec4_make(0.68f, 0.68f, 0.70f, 1.0f);
    bevel_lo     = cb_vec4_make(0.24f, 0.24f, 0.26f, 1.0f);
    fill         = cb_vec4_make(0.14f, 0.14f, 0.16f, 1.0f);

    /* Outer 2px black border */
    cb_hud_draw_rect(hud, x - 4.0f, y - 4.0f, w + 8.0f, 2.0f, dark_outline);
    cb_hud_draw_rect(hud, x - 4.0f, y + h + 2.0f, w + 8.0f, 2.0f, dark_outline);
    cb_hud_draw_rect(hud, x - 4.0f, y - 4.0f, 2.0f, h + 8.0f, dark_outline);
    cb_hud_draw_rect(hud, x + w + 2.0f, y - 4.0f, 2.0f, h + 8.0f, dark_outline);

    /* Crisp 2px grey 3D bevel frame (top/left light, bottom/right shadow) */
    cb_hud_draw_rect(hud, x - 2.0f, y - 2.0f, w + 4.0f, 2.0f, bevel_hi);
    cb_hud_draw_rect(hud, x - 2.0f, y - 2.0f, 2.0f, h + 4.0f, bevel_hi);
    cb_hud_draw_rect(hud, x - 2.0f, y + h,    w + 4.0f, 2.0f, bevel_lo);
    cb_hud_draw_rect(hud, x + w,    y - 2.0f, 2.0f, h + 4.0f, bevel_lo);

    /* Solid dark-grey backing */
    cb_hud_draw_rect(hud, x, y, w, h, fill);
}

/* Bold high-contrast yellow cursor frame around active slot/button */
void cb_hud_draw_yellow_cursor(const cb_hud *hud,
                               f32 x, f32 y, f32 w, f32 h)
{
    cb_vec4 black;
    cb_vec4 yellow;
    f32 t;

    if (!hud || hud->vao == 0U) {
        return;
    }

    black  = cb_vec4_make(0.04f, 0.04f, 0.04f, 1.0f);
    yellow = cb_vec4_make(0.99f, 0.88f, 0.14f, 1.0f);
    t      = 4.0f;

    /* Outer 2px black outline for contrast */
    cb_hud_draw_rect(hud, x - t - 2.0f, y - t - 2.0f, w + (t + 2.0f) * 2.0f, 2.0f, black);
    cb_hud_draw_rect(hud, x - t - 2.0f, y + h + t,    w + (t + 2.0f) * 2.0f, 2.0f, black);
    cb_hud_draw_rect(hud, x - t - 2.0f, y - t - 2.0f, 2.0f, h + (t + 2.0f) * 2.0f, black);
    cb_hud_draw_rect(hud, x + w + t,    y - t - 2.0f, 2.0f, h + (t + 2.0f) * 2.0f, black);

    /* Thick 4px bright yellow cursor frame */
    cb_hud_draw_rect(hud, x - t, y - t, w + t * 2.0f, t, yellow);
    cb_hud_draw_rect(hud, x - t, y + h, w + t * 2.0f, t, yellow);
    cb_hud_draw_rect(hud, x - t, y - t, t, h + t * 2.0f, yellow);
    cb_hud_draw_rect(hud, x + w, y - t, t, h + t * 2.0f, yellow);
}

static void cb_hud_draw_slot_well(const cb_hud *hud,
                                  f32 x, f32 y, f32 w, f32 h)
{
    cb_vec4 dark;
    cb_vec4 light;
    cb_vec4 fill;

    dark  = cb_vec4_make(0.08f, 0.08f, 0.09f, 1.0f);
    light = cb_vec4_make(0.46f, 0.46f, 0.48f, 1.0f);
    fill  = cb_vec4_make(0.20f, 0.20f, 0.22f, 1.0f);

    /* Recessed grey slot border */
    cb_hud_draw_rect(hud, x - 2.0f, y - 2.0f, w + 4.0f, 2.0f, dark);
    cb_hud_draw_rect(hud, x - 2.0f, y - 2.0f, 2.0f, h + 4.0f, dark);
    cb_hud_draw_rect(hud, x - 2.0f, y + h,    w + 4.0f, 2.0f, light);
    cb_hud_draw_rect(hud, x + w,    y - 2.0f, 2.0f, h + 4.0f, light);

    cb_hud_draw_rect(hud, x, y, w, h, fill);
}

void cb_hud_draw_ps1_button(const cb_hud *hud,
                            cb_ps1_icon icon,
                            f32 x, f32 y, f32 size)
{
    f32 u0;
    f32 u1;

    if (!hud || hud->vao == 0U || hud->ps1_buttons.id == 0U ||
        icon < 0 || icon >= CB_PS1_ICON_COUNT) {
        return;
    }
    u0 = (f32)icon / (f32)CB_PS1_ICON_COUNT;
    u1 = (f32)(icon + 1) / (f32)CB_PS1_ICON_COUNT;
    cb_texture_bind(&hud->ps1_buttons, 0U);
    cb_shader_set_s32(&hud->shader, "u_use_tex", 1);
    cb_shader_set_s32(&hud->shader, "u_dither_alpha", 0);
    cb_hud_emit_quad(hud, x, y, size, size, u0, 0.0f, u1, 1.0f,
                     cb_vec4_make(1.0f, 1.0f, 1.0f, 1.0f));
}

void cb_hud_draw_tile(const cb_hud *hud,
                      const cb_texture *atlas,
                      u8 tile_id,
                      f32 x, f32 y, f32 w, f32 h,
                      cb_vec4 tint)
{
    f32 u0;
    f32 v0;
    f32 u1;
    f32 v1;

    if (!hud || !atlas || hud->vao == 0U) {
        return;
    }
    cb_atlas_get_uv(tile_id, &u0, &v0, &u1, &v1);
    cb_texture_bind(atlas, 0U);
    cb_shader_set_s32(&hud->shader, "u_use_tex", 1);
    cb_shader_set_s32(&hud->shader, "u_dither_alpha", 0);
    cb_hud_emit_quad(hud, x, y, w, h, u0, v0, u1, v1, tint);
}

/* High-contrast bold white '+' crosshair with thick black border so it shows on any background */
void cb_hud_draw_crosshair(const cb_hud *hud, s32 screen_w, s32 screen_h)
{
    f32 cx;
    f32 cy;
    f32 arm;
    f32 thick;
    f32 border;
    cb_vec4 black;
    cb_vec4 white;

    if (!hud || screen_w <= 0 || screen_h <= 0) {
        return;
    }

    cx     = (f32)(screen_w / 2);
    cy     = (f32)(screen_h / 2);
    arm    = 13.0f;
    thick  = 4.0f;
    border = 2.0f;
    black  = cb_vec4_make(0.0f, 0.0f, 0.0f, 1.0f);
    white  = cb_vec4_make(1.0f, 1.0f, 1.0f, 1.0f);

    /* Heavy black outline */
    cb_hud_draw_rect(hud,
                     cx - arm - border, cy - thick * 0.5f - border,
                     (arm + border) * 2.0f, thick + border * 2.0f, black);
    cb_hud_draw_rect(hud,
                     cx - thick * 0.5f - border, cy - arm - border,
                     thick + border * 2.0f, (arm + border) * 2.0f, black);

    /* Pure white high-contrast inner cross */
    cb_hud_draw_rect(hud, cx - arm, cy - thick * 0.5f, arm * 2.0f, thick, white);
    cb_hud_draw_rect(hud, cx - thick * 0.5f, cy - arm, thick, arm * 2.0f, white);
}

/* Large 5-slot framed hotbar with a yellow cursor */
void cb_hud_draw_hotbar(const cb_hud *hud,
                        const cb_texture *atlas,
                        s32 screen_w, s32 screen_h,
                        const u8 slots[CB_HOTBAR_SLOTS],
                        s32 active_slot)
{
    f32 slot_sz;
    f32 gap;
    f32 pad;
    f32 bar_w;
    f32 bar_h;
    f32 x0;
    f32 y0;
    cb_vec4 white;
    s32 i;

    if (!hud || !atlas || !slots || screen_w <= 0 || screen_h <= 0) {
        return;
    }

    slot_sz = 68.0f;
    gap     = 10.0f;
    pad     = 12.0f;
    bar_w   = (f32)CB_HOTBAR_SLOTS * slot_sz + (f32)(CB_HOTBAR_SLOTS - 1) * gap + pad * 2.0f;
    bar_h   = slot_sz + pad * 2.0f;
    x0      = ((f32)screen_w - bar_w) * 0.5f;
    y0      = (f32)screen_h - bar_h - 62.0f;
    white   = cb_vec4_make(1.0f, 1.0f, 1.0f, 1.0f);

    /* Chunky active block name label above hotbar */
    if (active_slot >= 0 && active_slot < CB_HOTBAR_SLOTS &&
        slots[active_slot] != (u8)CB_BLOCK_AIR) {
        const cb_block_info *ainfo;
        f32 tw;
        f32 tx;
        f32 ty;

        ainfo = cb_block_get_info(slots[active_slot]);
        tw    = (f32)strlen(ainfo->name) * 21.0f;
        tx    = ((f32)screen_w - tw) * 0.5f;
        ty    = y0 - 34.0f;
        cb_hud_draw_text(hud, ainfo->name, tx, ty, 3.0f,
                         cb_vec4_make(0.99f, 0.92f, 0.35f, 1.0f));
    }

    /* Framed backing for the slots */
    cb_hud_draw_ps1_panel(hud, x0, y0, bar_w, bar_h);

    /* PS1 L1 / R1 shoulder icons flanking the large 5-slot hotbar */
    cb_hud_draw_ps1_button(hud, CB_PS1_ICON_L1, x0 - 48.0f, y0 + (bar_h - 38.0f) * 0.5f, 38.0f);
    cb_hud_draw_ps1_button(hud, CB_PS1_ICON_R1, x0 + bar_w + 10.0f, y0 + (bar_h - 38.0f) * 0.5f, 38.0f);

    for (i = 0; i < CB_HOTBAR_SLOTS; ++i) {
        f32 sx;
        f32 sy;
        u8 block_id;

        sx = x0 + pad + (f32)i * (slot_sz + gap);
        sy = y0 + pad;

        cb_hud_draw_slot_well(hud, sx, sy, slot_sz, slot_sz);

        block_id = slots[i];
        if (block_id != (u8)CB_BLOCK_AIR) {
            const cb_block_info *info;
            f32 icon_pad;

            info     = cb_block_get_info(block_id);
            icon_pad = 9.0f;
            cb_hud_draw_tile(hud, atlas, info->tile_side,
                             sx + icon_pad, sy + icon_pad,
                             slot_sz - icon_pad * 2.0f, slot_sz - icon_pad * 2.0f,
                             white);
        }
    }

    /* Draw yellow cursor frame last so it sits cleanly on top of the active slot */
    if (active_slot >= 0 && active_slot < CB_HOTBAR_SLOTS) {
        f32 ax;
        f32 ay;

        ax = x0 + pad + (f32)active_slot * (slot_sz + gap);
        ay = y0 + pad;
        cb_hud_draw_yellow_cursor(hud, ax, ay, slot_sz, slot_sz);
    }
}

void cb_hud_draw_ps1_prompts(const cb_hud *hud)
{
    static const struct {
        int icon; /* cb_ps1_icon, or -1 where there is no picture */
        const char *label;
    } items[5] = {
        { CB_PS1_ICON_R2, "BREAK" },
        { CB_PS1_ICON_L2, "PLACE" },
        { CB_PS1_ICON_CROSS, "JUMP" },
        { CB_PS1_ICON_TRIANGLE, "BLOCKS" },
        { -1, "START MENU" }
    };
    cb_vec4 txt;
    f32 width;
    f32 x;
    f32 y;
    s32 i;

    if (!hud) {
        return;
    }
    width = 24.0f * 4.0f;
    for (i = 0; i < 5; ++i) {
        width += (f32)strlen(items[i].label) * 14.0f + ((items[i].icon >= 0) ? 28.0f : 0.0f);
    }
    x   = ((f32)CB_UI_W - width) * 0.5f;
    y   = (f32)CB_UI_H - 50.0f;
    txt = cb_vec4_make(0.94f, 0.94f, 0.94f, 1.0f);

    cb_hud_draw_ps1_panel(hud, x - 10.0f, y, width + 20.0f, 34.0f);
    for (i = 0; i < 5; ++i) {
        if (items[i].icon >= 0) {
            cb_hud_draw_ps1_button(hud, (cb_ps1_icon)items[i].icon, x, y + 5.0f, 24.0f);
            x += 28.0f;
        }
        cb_hud_draw_text(hud, items[i].label, x, y + 8.0f, 2.0f, txt);
        x += (f32)strlen(items[i].label) * 14.0f + 24.0f;
    }
}

/* Tile random solid blocks from the atlas across the menu background */
void cb_hud_draw_random_block_bg(const cb_hud *hud,
                                 const cb_texture *atlas,
                                 s32 screen_w, s32 screen_h,
                                 u32 seed)
{
    static const u8 bg_tiles[8] = {
        0U,  /* stone */
        1U,  /* dirt */
        4U,  /* cobblestone */
        5U,  /* planks */
        7U,  /* sand */
        8U,  /* gravel */
        9U,  /* oak_log_side */
        14U  /* brick */
    };
    f32 tile_sz;
    s32 cols;
    s32 rows;
    s32 gx;
    s32 gy;
    cb_vec4 tint;

    if (!hud || !atlas || screen_w <= 0 || screen_h <= 0) {
        return;
    }

    tile_sz = 72.0f;
    cols    = (s32)(((f32)screen_w + hud->margin_x * 2.0f) / tile_sz) + 2;
    rows    = (s32)(((f32)screen_h + hud->margin_y * 2.0f) / tile_sz) + 2;
    tint    = cb_vec4_make(0.16f, 0.16f, 0.18f, 1.0f);

    for (gy = 0; gy < rows; ++gy) {
        for (gx = 0; gx < cols; ++gx) {
            u32 h;
            u8 tile_id;

            h = (u32)(gx * 73856093) ^ (u32)(gy * 19349663) ^ (seed * 83492791U);
            h ^= (h >> 13);
            h *= 1274126177U;
            tile_id = bg_tiles[(h >> 16) & 7U];

            cb_hud_draw_tile(hud, atlas, tile_id,
                             (f32)gx * tile_sz - hud->margin_x,
                             (f32)gy * tile_sz - hud->margin_y,
                             tile_sz, tile_sz, tint);
        }
    }
}

/* Characters advance 7 units per unit of scale. */
static f32 cb_hud_text_width(const char *text, f32 scale)
{
    return (f32)strlen(text) * 7.0f * scale;
}

static void cb_hud_draw_text_centred(const cb_hud *hud, const char *text,
                                     f32 y, f32 scale, cb_vec4 color)
{
    cb_hud_draw_text(hud, text,
                     ((f32)CB_UI_W - cb_hud_text_width(text, scale)) * 0.5f,
                     y, scale, color);
}

static void cb_hud_draw_menu_button(const cb_hud *hud,
                                    f32 x, f32 y, f32 w, f32 h,
                                    const char *label,
                                    cb_bool selected)
{
    f32 scale;

    cb_hud_draw_ps1_panel(hud, x, y, w, h);
    if (selected) {
        cb_hud_draw_yellow_cursor(hud, x, y, w, h);
    }

    scale = (cb_hud_text_width(label, 3.0f) > w - 24.0f) ? 2.0f : 3.0f;
    cb_hud_draw_text(hud, label,
                     x + (w - cb_hud_text_width(label, scale)) * 0.5f,
                     y + (h - (8.0f * scale)) * 0.5f, scale,
                     selected ? cb_vec4_make(0.99f, 0.92f, 0.20f, 1.0f)
                              : cb_vec4_make(0.94f, 0.94f, 0.94f, 1.0f));
}

void cb_hud_draw_menu(const cb_hud *hud, const char *title,
                      const char *const *labels, s32 count, s32 cursor)
{
    s32 i;

    if (!hud || !labels) {
        return;
    }
    if (title) {
        cb_hud_draw_text_centred(hud, title, 60.0f, 4.0f,
                                 cb_vec4_make(0.99f, 0.92f, 0.22f, 1.0f));
    }
    for (i = 0; i < count; ++i) {
        cb_hud_draw_menu_button(hud, ((f32)CB_UI_W - 520.0f) * 0.5f,
                                150.0f + (f32)i * 64.0f, 520.0f, 52.0f,
                                labels[i], (i == cursor) ? CB_TRUE : CB_FALSE);
    }
}

void cb_hud_draw_hints(const cb_hud *hud, const cb_hint *hints, s32 count)
{
    f32 width;
    f32 x;
    s32 i;

    if (!hud || !hints || count <= 0) {
        return;
    }
    width = 24.0f * (f32)(count - 1);
    for (i = 0; i < count; ++i) {
        width += 30.0f + cb_hud_text_width(hints[i].label, 2.0f);
    }
    x = ((f32)CB_UI_W - width) * 0.5f;

    cb_hud_draw_ps1_panel(hud, x - 12.0f, 552.0f, width + 24.0f, 32.0f);
    for (i = 0; i < count; ++i) {
        cb_hud_draw_ps1_button(hud, hints[i].icon, x, 556.0f, 24.0f);
        cb_hud_draw_text(hud, hints[i].label, x + 30.0f, 560.0f, 2.0f,
                         cb_vec4_make(0.95f, 0.95f, 0.95f, 1.0f));
        x += 30.0f + cb_hud_text_width(hints[i].label, 2.0f) + 24.0f;
    }
}

void cb_hud_draw_toast(const cb_hud *hud, const char *text)
{
    f32 width;

    if (!hud || !text) {
        return;
    }
    /* Kept above y 40 so it clears the title logo and screen headings */
    width = cb_hud_text_width(text, 2.0f) + 24.0f;
    cb_hud_draw_ps1_panel(hud, ((f32)CB_UI_W - width) * 0.5f, 8.0f, width, 28.0f);
    cb_hud_draw_text_centred(hud, text, 14.0f, 2.0f,
                             cb_vec4_make(0.99f, 0.92f, 0.22f, 1.0f));
}

void cb_hud_draw_controls(const cb_hud *hud)
{
    static const struct {
        int icon;          /* cb_ps1_icon, or -1 to show name instead */
        int icon2;         /* second icon, or -1 */
        const char *name;
        const char *action;
    } rows[10] = {
        { -1, -1, "LEFT STICK / D-PAD", "MOVE" },
        { -1, -1, "RIGHT STICK", "LOOK" },
        { CB_PS1_ICON_CROSS, -1, NULL, "JUMP / SWIM" },
        { CB_PS1_ICON_R2, -1, NULL, "BREAK" },
        { CB_PS1_ICON_L2, -1, NULL, "PLACE" },
        { CB_PS1_ICON_L1, CB_PS1_ICON_R1, NULL, "HOTBAR" },
        { CB_PS1_ICON_TRIANGLE, -1, NULL, "BLOCKS" },
        { CB_PS1_ICON_SQUARE, -1, NULL, "RETRO SHADERS" },
        { -1, -1, "START", "PAUSE" },
        { -1, -1, "SELECT", "DEBUG INFO" }
    };
    cb_vec4 white;
    s32 i;

    if (!hud) {
        return;
    }
    white = cb_vec4_make(0.95f, 0.95f, 0.95f, 1.0f);
    cb_hud_draw_text_centred(hud, "CONTROLS", 60.0f, 4.0f,
                             cb_vec4_make(0.99f, 0.92f, 0.22f, 1.0f));
    cb_hud_draw_ps1_panel(hud, 100.0f, 118.0f, 600.0f, 408.0f);
    for (i = 0; i < 10; ++i) {
        f32 y;

        y = 130.0f + (f32)i * 39.0f;
        if (rows[i].icon >= 0) {
            cb_hud_draw_ps1_button(hud, (cb_ps1_icon)rows[i].icon, 124.0f, y, 30.0f);
        }
        if (rows[i].icon2 >= 0) {
            cb_hud_draw_ps1_button(hud, (cb_ps1_icon)rows[i].icon2, 162.0f, y, 30.0f);
        }
        if (rows[i].name) {
            cb_hud_draw_text(hud, rows[i].name, 124.0f, y + 7.0f, 2.0f, white);
        }
        cb_hud_draw_text(hud, rows[i].action, 440.0f, y + 7.0f, 2.0f, white);
    }
}

void cb_hud_draw_version(const cb_hud *hud)
{
    if (!hud) {
        return;
    }
    cb_hud_draw_text(hud, CB_VERSION_LABEL,
                     6.0f - hud->margin_x, 6.0f - hud->margin_y, 2.0f,
                     cb_vec4_make(0.95f, 0.95f, 0.95f, 1.0f));
}

void cb_hud_draw_memory_slot(const cb_hud *hud,
                                f32 x, f32 y, f32 w, f32 h,
                                s32 slot_index,
                                cb_bool has_save,
                                cb_bool selected)
{
    char title[32];

    if (!hud) {
        return;
    }

    cb_hud_draw_ps1_panel(hud, x, y, w, h);
    /* Classic PS1 Memory Card top notch bar */
    cb_hud_draw_rect(hud, x, y, w, 34.0f,
                     selected ? cb_vec4_make(0.28f, 0.28f, 0.30f, 1.0f)
                              : cb_vec4_make(0.18f, 0.18f, 0.20f, 1.0f));
    cb_hud_draw_rect(hud, x, y + 34.0f, w, 2.0f,
                     cb_vec4_make(0.55f, 0.55f, 0.58f, 0.95f));

    sprintf(title, "SLOT %d", (int)(slot_index + 1));
    cb_hud_draw_text(hud, title, x + 14.0f, y + 7.0f, 2.5f,
                     selected ? cb_vec4_make(0.99f, 0.92f, 0.20f, 1.0f)
                              : cb_vec4_make(0.92f, 0.92f, 0.92f, 1.0f));

    /* Memory Card block icon indicator */
    cb_hud_draw_rect(hud, x + 16.0f, y + 48.0f, 44.0f, 44.0f,
                     has_save ? cb_vec4_make(0.32f, 0.72f, 0.38f, 0.95f)
                              : cb_vec4_make(0.26f, 0.26f, 0.28f, 0.90f));
    cb_hud_draw_rect(hud, x + 22.0f, y + 54.0f, 32.0f, 10.0f,
                     cb_vec4_make(0.86f, 0.86f, 0.88f, 0.90f));

    cb_hud_draw_text(hud, has_save ? "SAVED WORLD" : "EMPTY", x + 76.0f, y + 61.0f, 2.5f,
                     has_save ? cb_vec4_make(0.95f, 0.95f, 0.95f, 1.0f)
                              : cb_vec4_make(0.68f, 0.68f, 0.70f, 1.0f));
    if (selected) {
        cb_hud_draw_yellow_cursor(hud, x, y, w, h);
    }
}

/* Chunky ASCII loading bar screen over random atlas block wall */
void cb_hud_draw_loading_screen(const cb_hud *hud,
                                const cb_texture *atlas,
                                s32 screen_w, s32 screen_h,
                                const char *title,
                                f32 progress,
                                u32 bg_seed)
{
    f32 box_w;
    f32 box_h;
    f32 bx;
    f32 by;
    s32 filled;
    s32 i;
    s32 pct;
    char bar[64];
    f32 tw;

    if (!hud || !atlas || screen_w <= 0 || screen_h <= 0) {
        return;
    }

    if (progress < 0.0f) {
        progress = 0.0f;
    } else if (progress > 1.0f) {
        progress = 1.0f;
    }

    cb_hud_draw_random_block_bg(hud, atlas, screen_w, screen_h, bg_seed);

    box_w = 720.0f;
    box_h = 190.0f;
    bx    = ((f32)screen_w - box_w) * 0.5f;
    by    = ((f32)screen_h - box_h) * 0.5f;

    cb_hud_draw_ps1_panel(hud, bx, by, box_w, box_h);

    if (title) {
        tw = (f32)strlen(title) * 24.5f;
        cb_hud_draw_text(hud, title, bx + (box_w - tw) * 0.5f, by + 34.0f, 3.5f,
                         cb_vec4_make(0.99f, 0.92f, 0.22f, 1.0f));
    }

    filled = (s32)(progress * 20.0f + 0.5f);
    if (filled < 0) {
        filled = 0;
    } else if (filled > 20) {
        filled = 20;
    }
    pct = (s32)(progress * 100.0f + 0.5f);

    bar[0] = '[';
    for (i = 0; i < 20; ++i) {
        bar[1 + i] = (i < filled) ? '#' : '.';
    }
    sprintf(bar + 21, "] %3d%%", (int)pct);

    tw = (f32)strlen(bar) * 21.0f;
    cb_hud_draw_text(hud, bar, bx + (box_w - tw) * 0.5f, by + 106.0f, 3.0f,
                     cb_vec4_make(0.96f, 0.96f, 0.96f, 1.0f));
}

static void cb_hud_draw_block_slot(const cb_hud *hud, const cb_texture *atlas,
                                   u8 block_id, f32 x, f32 y, f32 size)
{
    f32 pad;

    cb_hud_draw_slot_well(hud, x, y, size, size);
    if (block_id != (u8)CB_BLOCK_AIR) {
        pad = size * 0.14f;
        cb_hud_draw_tile(hud, atlas, cb_block_get_info(block_id)->tile_side,
                         x + pad, y + pad, size - pad * 2.0f, size - pad * 2.0f,
                         cb_vec4_make(1.0f, 1.0f, 1.0f, 1.0f));
    }
}

void cb_hud_draw_block_picker(const cb_hud *hud,
                              const cb_texture *atlas,
                              const cb_picker *picker,
                              const u8 slots[CB_HOTBAR_SLOTS],
                              s32 active_slot)
{
    static const cb_hint hints[2] = {
        { CB_PS1_ICON_CROSS, "EQUIP" }, { CB_PS1_ICON_CIRCLE, "CLOSE" }
    };
    const f32 cell = 80.0f;
    const f32 gap = 8.0f;
    const f32 x0 = 124.0f;
    const f32 y0 = 30.0f;
    const f32 panel_w = 552.0f;
    const f32 bar_x = 264.0f; /* 5 slots of 48 with 8 between, centred */
    cb_vec4 white;
    char name[48];
    s32 i;

    if (!hud || !atlas || !picker || !slots) {
        return;
    }
    white = cb_vec4_make(0.98f, 0.98f, 0.98f, 1.0f);

    cb_hud_draw_dither_rect(hud, -hud->margin_x, -hud->margin_y,
                            (f32)CB_UI_W + hud->margin_x * 2.0f,
                            (f32)CB_UI_H + hud->margin_y * 2.0f,
                            cb_vec4_make(0.04f, 0.04f, 0.05f, 0.85f));
    cb_hud_draw_ps1_panel(hud, x0, y0, panel_w, 502.0f);
    cb_hud_draw_rect(hud, x0, y0, panel_w, 42.0f,
                     cb_vec4_make(0.20f, 0.20f, 0.22f, 1.0f));
    cb_hud_draw_text(hud, (picker->page == 1) ? "SAND & GLASS (2/2)" : "BLOCKS (1/2)",
                     x0 + 16.0f, y0 + 10.0f, 2.75f, white);
    cb_hud_draw_ps1_button(hud, CB_PS1_ICON_L2, x0 + panel_w - 80.0f, y0 + 7.0f, 30.0f);
    cb_hud_draw_ps1_button(hud, CB_PS1_ICON_R2, x0 + panel_w - 42.0f, y0 + 7.0f, 30.0f);

    for (i = 0; i < CB_PICKER_CELLS; ++i) {
        cb_hud_draw_block_slot(hud, atlas, cb_picker_block_at(picker->page, i),
                               x0 + 16.0f + (f32)(i % CB_PICKER_COLS) * (cell + gap),
                               y0 + 54.0f + (f32)(i / CB_PICKER_COLS) * (cell + gap),
                               cell);
    }
    cb_hud_draw_yellow_cursor(hud,
                              x0 + 16.0f + (f32)(picker->cursor % CB_PICKER_COLS) * (cell + gap),
                              y0 + 54.0f + (f32)(picker->cursor / CB_PICKER_COLS) * (cell + gap),
                              cell, cell);

    sprintf(name, "%s", cb_block_get_info(cb_picker_block(picker))->name);
    cb_hud_draw_text_centred(hud, name, y0 + 408.0f, 2.5f,
                             cb_vec4_make(0.99f, 0.92f, 0.20f, 1.0f));

    /* The hotbar, so the slot being filled is in view */
    cb_hud_draw_ps1_button(hud, CB_PS1_ICON_L1, bar_x - 46.0f, y0 + 447.0f, 34.0f);
    cb_hud_draw_ps1_button(hud, CB_PS1_ICON_R1, bar_x + 284.0f, y0 + 447.0f, 34.0f);
    for (i = 0; i < CB_HOTBAR_SLOTS; ++i) {
        cb_hud_draw_block_slot(hud, atlas, slots[i], bar_x + (f32)i * 56.0f, y0 + 440.0f, 48.0f);
    }
    if (active_slot >= 0 && active_slot < CB_HOTBAR_SLOTS) {
        cb_hud_draw_yellow_cursor(hud, bar_x + (f32)active_slot * 56.0f, y0 + 440.0f,
                                  48.0f, 48.0f);
    }

    cb_hud_draw_hints(hud, hints, 2);
}

static void cb_hud_draw_text_pass(const cb_hud *hud,
                                  const char *text,
                                  f32 x, f32 y,
                                  f32 scale,
                                  cb_vec4 color)
{
    f32 cx;
    f32 cy;
    f32 adv;
    f32 cell;
    const char *p;

    cx   = x;
    cy   = y;
    cell = 8.0f * scale;
    adv  = 7.0f * scale;

    for (p = text; *p != '\0'; ++p) {
        int ch;
        int idx;
        int col;
        int row;
        f32 u0;
        f32 v0;
        f32 u1;
        f32 v1;

        ch = (int)(unsigned char)(*p);
        if (ch == '\n') {
            cx  = x;
            cy += 10.0f * scale;
            continue;
        }
        if (ch < 32 || ch >= 128) {
            cx += adv;
            continue;
        }

        idx = ch - 32;
        col = idx % 16;
        row = idx / 16;
        u0  = (f32)col / 16.0f;
        v0  = (f32)row / 6.0f;
        u1  = (f32)(col + 1) / 16.0f;
        v1  = (f32)(row + 1) / 6.0f;

        cb_hud_emit_quad(hud, cx, cy, cell, cell, u0, v0, u1, v1, color);
        cx += adv;
    }
}

void cb_hud_draw_text(const cb_hud *hud,
                      const char *text,
                      f32 x, f32 y,
                      f32 scale,
                      cb_vec4 color)
{
    cb_vec4 shadow;

    if (!hud || !text || hud->vao == 0U || hud->font.id == 0U) {
        return;
    }

    cb_texture_bind(&hud->font, 0U);
    cb_shader_set_s32(&hud->shader, "u_use_tex", 1);
    cb_shader_set_s32(&hud->shader, "u_dither_alpha", 0);

    shadow = cb_vec4_make(0.02f, 0.02f, 0.02f, color.w * 0.95f);
    cb_hud_draw_text_pass(hud, text, x + scale, y + scale, scale, shadow);
    cb_hud_draw_text_pass(hud, text, x, y, scale, color);
}
