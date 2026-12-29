#include <stdio.h>
#include <string.h>

#include "cb_gl.h"
#include "core/exit_code.h"
#include "core/log.h"
#include "core/math.h"
#include "core/time.h"
#include "core/types.h"
#include "gfx/hud.h"
#include "gfx/renderer.h"
#include "platform/audio.h"
#include "platform/home.h"
#include "platform/input.h"
#include "platform/window.h"
#include "player/player.h"
#include "ui/card.h"
#include "ui/flow.h"
#include "ui/menu.h"
#include "ui/picker.h"
#include "ui/stick.h"
#include "ui/toast.h"
#include "world/block.h"
#include "world/save.h"
#include "world/slot.h"
#include "world/world.h"

#define CB_MEMCARD_SLOTS 3
#define CB_HINT_SECONDS 8.0 /* in-game hint bar after a world opens */

enum { CB_TITLE_PLAY, CB_TITLE_CARD, CB_TITLE_SETTINGS, CB_TITLE_QUIT, CB_TITLE_COUNT };
enum { CB_PAUSE_RESUME, CB_PAUSE_SAVE, CB_PAUSE_CONTROLS, CB_PAUSE_CARD,
       CB_PAUSE_SETTINGS, CB_PAUSE_TITLE, CB_PAUSE_COUNT };
enum { CB_SET_SHADERS, CB_SET_VSYNC, CB_SET_DEBUG, CB_SET_BACK, CB_SET_COUNT };

static const char *const g_slot_files[CB_MEMCARD_SLOTS] = {
    CB_DEFAULT_SAVE_PATH,
    "world_slot2.cblk",
    "world_slot3.cblk"
};
/* The same files, in the folder saves go in */
static char g_slot_paths[CB_MEMCARD_SLOTS][CB_HOME_PATH_MAX];

static const char *g_damaged_text[CB_MEMCARD_SLOTS] = {
    "SLOT 1 DAMAGED",
    "SLOT 2 DAMAGED",
    "SLOT 3 DAMAGED"
};

static void cb_show_loading_bar(cb_window *win,
                                cb_hud *hud,
                                const cb_texture *atlas,
                                const char *title,
                                f32 progress,
                                u32 bg_seed)
{
    s32 win_w;
    s32 win_h;

    cb_window_get_size(win, &win_w, &win_h);
    cb_hud_begin(hud, win_w, win_h);
    cb_hud_draw_loading_screen(hud, atlas, CB_UI_W, CB_UI_H, title, progress, bg_seed);
    cb_hud_end();
    cb_window_swap(win);
}

/* Returns CB_FALSE, leaving world and player untouched, if the slot holds a
 * save that cannot be read. */
static cb_bool cb_load_or_create_slot(cb_window *win,
                                   cb_hud *hud,
                                   const cb_texture *atlas,
                                   cb_world *world,
                                   cb_player *player,
                                   s32 slot_idx,
                                   cb_bool force_new,
                                   u32 bg_seed,
                                   cb_toast *toast)
{
    cb_vec3 spawn_pos;
    cb_hotbar hotbar;
    char title[48];
    cb_slot_result result;
    u32 ci;

    sprintf(title, force_new ? "CREATING SLOT %d..." : "LOADING SLOT %d...",
            (int)(slot_idx + 1));
    cb_audio_play(CB_SFX_MEMCARD);
    cb_show_loading_bar(win, hud, atlas, title, 0.15f, bg_seed);

    result = cb_world_open_slot(world, g_slot_paths[slot_idx], force_new,
                                cb_world_new_seed(), &spawn_pos, &hotbar);
    if (result == CB_SLOT_UNREADABLE) {
        cb_toast_show(toast, g_damaged_text[slot_idx]);
        return CB_FALSE;
    }
    cb_show_loading_bar(win, hud, atlas, title, 0.50f, bg_seed);

    /* Rebuild chunks in slices so the chunky ASCII loading bar steps visibly */
    for (ci = 0U; ci < 5U; ++ci) {
        cb_world_rebuild_dirty(world, 16U);
        cb_show_loading_bar(win, hud, atlas, title,
                            0.55f + 0.09f * (f32)(ci + 1U), bg_seed);
    }
    cb_world_rebuild_dirty(world, 0U);
    cb_player_init(player, spawn_pos);
    player->hotbar = hotbar;
    cb_show_loading_bar(win, hud, atlas, title, 1.0f, bg_seed);
    cb_window_sleep_ms(120U);
    if (result == CB_SLOT_CREATED_UNSAVED) {
        cb_toast_show(toast, "SAVE FAILED");
    }
    return CB_TRUE;
}

static void cb_begin_menu(s32 win_w, s32 win_h, cb_hud *hud,
                          const cb_texture *atlas, u32 bg_seed)
{
    cb_hud_begin(hud, win_w, win_h);
    cb_hud_draw_random_block_bg(hud, atlas, CB_UI_W, CB_UI_H, bg_seed);
}

static void cb_end_menu(cb_window *win, const cb_hud *hud, const cb_toast *toast)
{
    if (cb_toast_visible(toast)) {
        cb_hud_draw_toast(hud, toast->text);
    }
    cb_hud_end();
    cb_window_swap(win);
}

static void cb_menu_sound(cb_menu_event ev)
{
    if (ev == CB_MENU_MOVED) {
        cb_audio_play(CB_SFX_MENU_MOVE);
    } else if (ev == CB_MENU_SELECT) {
        cb_audio_play(CB_SFX_MENU_SELECT);
    } else if (ev == CB_MENU_BACK) {
        cb_audio_play(CB_SFX_MENU_BACK);
    }
}

static void cb_save_with_toast(const cb_world *world, const cb_player *player,
                               s32 slot, s32 *playing_slot, cb_toast *toast)
{
    cb_audio_play(CB_SFX_MEMCARD);
    cb_toast_show(toast, cb_slot_save(world, player->pos, &player->hotbar,
                                      g_slot_paths[slot], slot, playing_slot)
                             ? "SAVED" : "SAVE FAILED");
}

/* Everything the game reads, checked first so a wrong folder is named. */
static const char *const g_files[] = {
    "assets/shaders/world.vert", "assets/shaders/world.frag",
    "assets/shaders/line.vert",  "assets/shaders/line.frag",
    "assets/shaders/hud.vert",   "assets/shaders/hud.frag",
    "assets/textures/atlas.png", "assets/textures/ps1_buttons.png",
    "assets/fonts/font8x8.png"
};

/* Find the game's files and the player's saves. */
static cb_bool cb_find_folders(void)
{
    char saves[CB_HOME_PATH_MAX];
    int i;

    cb_home_enter(saves, sizeof(saves));
    for (i = 0; i < CB_MEMCARD_SLOTS; ++i) {
        if (!cb_home_save_path(g_slot_paths[i], sizeof(g_slot_paths[i]), saves,
                               g_slot_files[i])) {
            cb_log_error("The save folder's path is too long: '%s'", saves);
            return CB_FALSE;
        }
    }
    return CB_TRUE;
}

/* Say why the program is ending, and end with that code. */
static int cb_leave(int code)
{
    if (code != CB_EXIT_OK) {
        cb_log_error("Exit code %d: %s", code, cb_exit_text(code));
    }
    return code;
}

int main(void)
{
    const char *missing;
    int result;
    cb_window_config cfg;
    cb_window *win;
    cb_renderer renderer;
    cb_hud hud;
    cb_world world;
    cb_player player;
    cb_clock clk;
    cb_ui_flow ui;
    cb_ui_screen last_screen;
    cb_menu title_menu;
    cb_menu pause_menu;
    cb_menu slot_menu;
    cb_menu settings_menu;
    cb_toast toast;
    cb_slot_confirm confirm_slot;
    cb_bool world_loaded;
    cb_bool picker_open;
    cb_bool debug_open;
    s32     active_save_slot;
    cb_picker picker;
    f64     hint_left;
    cb_stick_nav stick_nav;
    cb_bool quit_warned;
    cb_bool saved_on_quit;
    u32     menu_bg_seed;
    f64     fps_timer;
    u32     fps_frames;
    f32     fps_display;

    ui.screen        = CB_UI_TITLE;
    ui.return_to     = CB_UI_TITLE;
    last_screen      = CB_UI_TITLE;
    toast.text       = "";
    toast.left       = 0.0;
    cb_menu_init(&title_menu, CB_TITLE_COUNT);
    cb_menu_init(&pause_menu, CB_PAUSE_COUNT);
    cb_menu_init(&slot_menu, CB_MEMCARD_SLOTS);
    cb_menu_init(&settings_menu, CB_SET_COUNT);
    world_loaded     = CB_FALSE;
    picker_open      = CB_FALSE;
    debug_open       = CB_FALSE;
    active_save_slot = 0;
    picker.cursor    = 0;
    picker.page      = 0;
    hint_left        = 0.0;
    cb_stick_nav_init(&stick_nav);
    quit_warned      = CB_FALSE;
    saved_on_quit    = CB_FALSE;
    menu_bg_seed     = 1998U;
    fps_timer        = 0.0;
    fps_frames       = 0U;
    fps_display      = 0.0f;
    cb_slot_confirm_clear(&confirm_slot);

    cfg.title  = "CBLOCK";
    cfg.width  = 800;
    cfg.height = 600;
    cfg.vsync  = CB_FALSE;

    if (!cb_find_folders()) {
        return cb_leave(CB_EXIT_SAVE_FAILED);
    }
    missing = cb_first_missing_file(g_files,
                                    (int)(sizeof(g_files) / sizeof(g_files[0])));
    if (missing) {
        cb_log_error("Cannot open '%s'", missing);
        return cb_leave(CB_EXIT_MISSING_FILES);
    }

    win = cb_window_init(&cfg);
    if (!win) {
        return cb_leave(cb_window_error());
    }

    if (!cb_renderer_init(&renderer)) {
        cb_window_shutdown(win);
        return cb_leave(CB_EXIT_BAD_GRAPHICS);
    }

    if (!cb_hud_init(&hud)) {
        cb_renderer_destroy(&renderer);
        cb_window_shutdown(win);
        return cb_leave(CB_EXIT_BAD_GRAPHICS);
    }

    if (!cb_world_init(&world, 1998U)) {
        cb_hud_destroy(&hud);
        cb_renderer_destroy(&renderer);
        cb_window_shutdown(win);
        return cb_leave(CB_EXIT_NO_MEMORY);
    }

    cb_audio_init();
    cb_player_init(&player, cb_vec3_make(64.5f, 34.0f, 64.5f));
    cb_clock_init(&clk, CB_FIXED_DT);

    cb_log_info("CBLOCK ready! Controller only: START pause | TRIANGLE blocks | SELECT stats | SQUARE retro shaders");

    while (!cb_window_should_close(win)) {
        s32 win_w;
        s32 win_h;
        cb_bool nav_up;
        cb_bool nav_down;
        cb_bool nav_left;
        cb_bool nav_right;
        cb_menu_input menu_in;

        cb_clock_begin_frame(&clk);
        cb_window_poll(win);
        cb_window_get_size(win, &win_w, &win_h);
        if (cb_ui_pad_check(&ui, cb_input_pad_connected())) {
            picker_open       = CB_FALSE;
            pause_menu.cursor = CB_PAUSE_RESUME;
        }
        if (ui.screen != CB_UI_MEMORY_CARD) {
            cb_slot_confirm_clear(&confirm_slot);
        }
        if (ui.screen != CB_UI_PLAYING) {
            cb_clock_reset(&clk); /* menus pause the simulation */
        }

        fps_timer  += clk.frame_dt;
        fps_frames += 1U;
        if (fps_timer >= 0.25) {
            fps_display = (f32)((f64)fps_frames / fps_timer);
            fps_timer   = 0.0;
            fps_frames  = 0U;
        }

        if (ui.screen == CB_UI_PLAYING && cb_input_pad_pressed(CB_PAD_SELECT)) {
            debug_open = !debug_open;
            cb_audio_play(CB_SFX_MENU_MOVE);
        }
        cb_toast_tick(&toast, clk.frame_dt);

        if (cb_input_pad_pressed(CB_PAD_START)) {
            if (ui.screen == CB_UI_PLAYING && picker_open) {
                picker_open = CB_FALSE;
                cb_input_pad_consume_held();
                cb_audio_play(CB_SFX_MENU_BACK);
            } else if (ui.screen == CB_UI_PLAYING || ui.screen == CB_UI_PAUSE) {
                cb_ui_start(&ui);
                pause_menu.cursor = CB_PAUSE_RESUME;
                cb_audio_play(CB_SFX_MENU_SELECT);
            }
        }
        /* A button still held from a menu must not act in the game */
        if (ui.screen == CB_UI_PLAYING && last_screen != CB_UI_PLAYING) {
            cb_input_pad_consume_held();
        }
        if (ui.screen != last_screen) {
            cb_stick_nav_hold(&stick_nav);
        }
        last_screen = ui.screen;
        if (ui.screen != CB_UI_TITLE) {
            quit_warned = CB_FALSE;
        }

        /* D-pad and left stick steer menus; read after any screen change */
        {
            f32 slx;
            f32 sly;
            cb_nav stick;

            cb_input_pad_left_stick(&slx, &sly);
            stick     = cb_stick_nav_update(&stick_nav, slx, sly, clk.frame_dt);
            nav_up    = (stick.up || cb_input_pad_pressed(CB_PAD_UP)) ? CB_TRUE : CB_FALSE;
            nav_down  = (stick.down || cb_input_pad_pressed(CB_PAD_DOWN)) ? CB_TRUE : CB_FALSE;
            nav_left  = (stick.left || cb_input_pad_pressed(CB_PAD_LEFT)) ? CB_TRUE : CB_FALSE;
            nav_right = (stick.right || cb_input_pad_pressed(CB_PAD_RIGHT)) ? CB_TRUE : CB_FALSE;
        }

        if (ui.screen == CB_UI_PLAYING && !picker_open && cb_input_pad_pressed(CB_PAD_SQUARE)) {
            cb_renderer_cycle_retro_mode(&renderer);
            cb_audio_play(CB_SFX_MENU_SELECT);
        }

        menu_in.up     = nav_up;
        menu_in.down   = nav_down;
        menu_in.cross  = cb_input_pad_pressed(CB_PAD_CROSS);
        menu_in.circle = cb_input_pad_pressed(CB_PAD_CIRCLE);

        if (ui.screen == CB_UI_TITLE) {
            const char *labels[CB_TITLE_COUNT];
            cb_hint hints[2];
            cb_menu_event ev;

            ev = cb_menu_update(&title_menu, &menu_in);
            if (ev != CB_MENU_BACK || world_loaded) {
                cb_menu_sound(ev);
            }

            labels[CB_TITLE_PLAY]     = world_loaded ? "RESUME GAME" : "PLAY WORLD";
            labels[CB_TITLE_CARD]     = "MEMORY CARD";
            labels[CB_TITLE_SETTINGS] = "SETTINGS";
            labels[CB_TITLE_QUIT]     = "QUIT";
            hints[0].icon  = CB_PS1_ICON_CROSS;
            hints[0].label = "SELECT";
            hints[1].icon  = CB_PS1_ICON_CIRCLE;
            hints[1].label = "RESUME";

            cb_begin_menu(win_w, win_h, &hud, &renderer.atlas, menu_bg_seed);
            cb_hud_draw_version(&hud);
            cb_hud_draw_text(&hud, "CBLOCK", ((f32)CB_UI_W - 6.0f * 42.0f) * 0.5f, 44.0f, 6.0f,
                             cb_vec4_make(0.99f, 0.92f, 0.22f, 1.0f));
            if (ev == CB_MENU_MOVED) {
                quit_warned = CB_FALSE;
            }
            if (quit_warned) {
                cb_hud_draw_text(&hud, "SAVE FAILED - PRESS X AGAIN TO QUIT",
                                 ((f32)CB_UI_W - 35.0f * 14.0f) * 0.5f, 126.0f, 2.0f,
                                 cb_vec4_make(1.0f, 0.42f, 0.32f, 1.0f));
            }
            cb_hud_draw_menu(&hud, NULL, labels, CB_TITLE_COUNT, title_menu.cursor);
            cb_hud_draw_hints(&hud, hints, world_loaded ? 2 : 1);
            cb_end_menu(win, &hud, &toast);

            if (ev == CB_MENU_BACK) {
                cb_ui_back(&ui, world_loaded);
            } else if (ev == CB_MENU_SELECT) {
                if (title_menu.cursor == CB_TITLE_PLAY) {
                    if (!world_loaded) {
                        world_loaded = cb_load_or_create_slot(win, &hud, &renderer.atlas,
                                                              &world, &player,
                                                              active_save_slot, CB_FALSE,
                                                              menu_bg_seed, &toast);
                        cb_clock_reset(&clk);
                        hint_left = world_loaded ? CB_HINT_SECONDS : 0.0;
                    }
                    if (world_loaded) {
                        ui.screen = CB_UI_PLAYING;
                    }
                } else if (title_menu.cursor == CB_TITLE_CARD) {
                    cb_ui_open(&ui, CB_UI_MEMORY_CARD);
                } else if (title_menu.cursor == CB_TITLE_SETTINGS) {
                    settings_menu.cursor = CB_SET_SHADERS;
                    cb_ui_open(&ui, CB_UI_SETTINGS);
                } else if (!world_loaded ||
                           cb_slot_quit(&world, player.pos, &player.hotbar,
                                        g_slot_paths[active_save_slot],
                                        &quit_warned, &saved_on_quit)) {
                    cb_window_request_close(win);
                }
            }
        } else if (ui.screen == CB_UI_PAUSE) {
            static const char *const labels[CB_PAUSE_COUNT] = {
                "RESUME", "SAVE", "CONTROLS", "MEMORY CARD", "SETTINGS", "TITLE SCREEN"
            };
            static const cb_hint hints[2] = {
                { CB_PS1_ICON_CROSS, "SELECT" }, { CB_PS1_ICON_CIRCLE, "RESUME" }
            };
            cb_menu_event ev;

            ev = cb_menu_update(&pause_menu, &menu_in);
            cb_menu_sound(ev);

            cb_begin_menu(win_w, win_h, &hud, &renderer.atlas, menu_bg_seed);
            cb_hud_draw_version(&hud);
            cb_hud_draw_menu(&hud, "PAUSED", labels, CB_PAUSE_COUNT, pause_menu.cursor);
            cb_hud_draw_hints(&hud, hints, 2);
            cb_end_menu(win, &hud, &toast);

            if (ev == CB_MENU_BACK) {
                cb_ui_back(&ui, world_loaded);
            } else if (ev == CB_MENU_SELECT) {
                if (pause_menu.cursor == CB_PAUSE_RESUME) {
                    cb_ui_back(&ui, world_loaded);
                } else if (pause_menu.cursor == CB_PAUSE_SAVE) {
                    cb_save_with_toast(&world, &player, active_save_slot,
                                       &active_save_slot, &toast);
                } else if (pause_menu.cursor == CB_PAUSE_CONTROLS) {
                    cb_ui_open(&ui, CB_UI_CONTROLS);
                } else if (pause_menu.cursor == CB_PAUSE_CARD) {
                    cb_ui_open(&ui, CB_UI_MEMORY_CARD);
                } else if (pause_menu.cursor == CB_PAUSE_SETTINGS) {
                    settings_menu.cursor = CB_SET_SHADERS;
                    cb_ui_open(&ui, CB_UI_SETTINGS);
                } else {
                    ui.screen         = CB_UI_TITLE;
                    title_menu.cursor = CB_TITLE_PLAY;
                }
            }
        } else if (ui.screen == CB_UI_CONTROLS) {
            static const cb_hint hints[1] = { { CB_PS1_ICON_CIRCLE, "BACK" } };

            cb_begin_menu(win_w, win_h, &hud, &renderer.atlas, menu_bg_seed);
            cb_hud_draw_controls(&hud);
            cb_hud_draw_hints(&hud, hints, 1);
            cb_end_menu(win, &hud, &toast);

            if (menu_in.circle) {
                cb_audio_play(CB_SFX_MENU_BACK);
                cb_ui_back(&ui, world_loaded);
            }
        } else if (ui.screen == CB_UI_MEMORY_CARD) {
            cb_hint hints[CB_HINT_MAX];
            cb_menu_event ev;
            cb_slot_action action;
            cb_bool occupied;
            s32 slot;
            s32 s;

            ev = cb_menu_update(&slot_menu, &menu_in);
            if (ev == CB_MENU_MOVED) {
                cb_slot_confirm_clear(&confirm_slot);
                cb_menu_sound(ev);
            }
            slot     = slot_menu.cursor;
            occupied = cb_slot_is_occupied(g_slot_paths[slot]);

            cb_begin_menu(win_w, win_h, &hud, &renderer.atlas, menu_bg_seed + 1U);
            cb_hud_draw_text(&hud, "MEMORY CARD", ((f32)CB_UI_W - 11.0f * 28.0f) * 0.5f, 60.0f, 4.0f,
                             cb_vec4_make(0.99f, 0.92f, 0.22f, 1.0f));

            if (confirm_slot.action != CB_SLOT_ACTION_NONE) {
                char ask[48];

                if (confirm_slot.action == CB_SLOT_ACTION_SAVE) {
                    sprintf(ask, "PRESS SQUARE AGAIN: OVERWRITES SLOT %d",
                            (int)(confirm_slot.slot + 1));
                } else if (confirm_slot.action == CB_SLOT_ACTION_LOAD) {
                    sprintf(ask, "PRESS X AGAIN: UNSAVED CHANGES LOST");
                } else if (cb_slot_is_occupied(g_slot_paths[confirm_slot.slot])) {
                    sprintf(ask, "PRESS TRIANGLE AGAIN: ERASES SLOT %d",
                            (int)(confirm_slot.slot + 1));
                } else {
                    sprintf(ask, "PRESS TRIANGLE AGAIN: UNSAVED LOST");
                }
                cb_hud_draw_text(&hud, ask, ((f32)CB_UI_W - (f32)strlen(ask) * 17.5f) * 0.5f,
                                 102.0f, 2.5f, cb_vec4_make(1.0f, 0.42f, 0.32f, 1.0f));
            }

            for (s = 0; s < CB_MEMCARD_SLOTS; ++s) {
                cb_hud_draw_memory_slot(&hud, ((f32)CB_UI_W - 560.0f) * 0.5f,
                                        132.0f + (f32)s * 128.0f, 560.0f, 110.0f, s,
                                        cb_slot_is_occupied(g_slot_paths[s]),
                                        (slot == s) ? CB_TRUE : CB_FALSE);
            }
            cb_hud_draw_hints(&hud, hints,
                              cb_card_hints(occupied, world_loaded,
                                            (confirm_slot.action != CB_SLOT_ACTION_NONE)
                                                ? CB_TRUE : CB_FALSE,
                                            hints));
            cb_end_menu(win, &hud, &toast);

            action = cb_card_action(menu_in.cross,
                                    cb_input_pad_pressed(CB_PAD_TRIANGLE),
                                    cb_input_pad_pressed(CB_PAD_SQUARE),
                                    occupied, world_loaded);
            if (ev == CB_MENU_BACK) {
                cb_menu_sound(ev);
                if (confirm_slot.action != CB_SLOT_ACTION_NONE) {
                    cb_slot_confirm_clear(&confirm_slot);
                } else {
                    cb_ui_back(&ui, world_loaded);
                }
            } else if (action != CB_SLOT_ACTION_NONE) {
                if (!cb_slot_confirm_press(&confirm_slot, action, slot, occupied,
                                           world_loaded ? active_save_slot : -1)) {
                    cb_audio_play(CB_SFX_MENU_MOVE);
                } else if (action == CB_SLOT_ACTION_SAVE) {
                    cb_save_with_toast(&world, &player, slot, &active_save_slot, &toast);
                } else {
                    if (cb_load_or_create_slot(win, &hud, &renderer.atlas, &world, &player,
                                               slot,
                                               (action == CB_SLOT_ACTION_NEW) ? CB_TRUE : CB_FALSE,
                                               menu_bg_seed + 1U, &toast)) {
                        active_save_slot = slot;
                        world_loaded     = CB_TRUE;
                        hint_left        = CB_HINT_SECONDS;
                        ui.screen        = CB_UI_PLAYING;
                    }
                    cb_clock_reset(&clk);
                }
            }
        } else if (ui.screen == CB_UI_SETTINGS) {
            static const cb_hint hints[2] = {
                { CB_PS1_ICON_CROSS, "SELECT" }, { CB_PS1_ICON_CIRCLE, "BACK" }
            };
            const char *labels[CB_SET_COUNT];
            char shader_lbl[64];
            cb_menu_event ev;

            ev = cb_menu_update(&settings_menu, &menu_in);
            cb_menu_sound(ev);

            sprintf(shader_lbl, "RETRO SHADERS: %s",
                    cb_retro_name(renderer.retro_mode));
            labels[CB_SET_SHADERS] = shader_lbl;
            labels[CB_SET_VSYNC]  = cb_window_vsync(win) ? "VSYNC: ON" : "VSYNC: OFF";
            labels[CB_SET_DEBUG]  = debug_open ? "DEBUG INFO: ON" : "DEBUG INFO: OFF";
            labels[CB_SET_BACK]   = "BACK";

            cb_begin_menu(win_w, win_h, &hud, &renderer.atlas, menu_bg_seed + 2U);
            cb_hud_draw_menu(&hud, "SETTINGS", labels, CB_SET_COUNT, settings_menu.cursor);
            cb_hud_draw_hints(&hud, hints, 2);
            cb_end_menu(win, &hud, &toast);

            if (ev == CB_MENU_BACK) {
                cb_ui_back(&ui, world_loaded);
            } else if (ev == CB_MENU_SELECT) {
                if (settings_menu.cursor == CB_SET_SHADERS) {
                    cb_renderer_cycle_retro_mode(&renderer);
                } else if (settings_menu.cursor == CB_SET_VSYNC) {
                    cb_window_set_vsync(win, cb_window_vsync(win) ? CB_FALSE : CB_TRUE);
                } else if (settings_menu.cursor == CB_SET_DEBUG) {
                    debug_open = !debug_open;
                } else {
                    cb_ui_back(&ui, world_loaded);
                }
            }
        } else {
            /* CB_UI_PLAYING */
            cb_raycast_hit hit;
            f32 aspect;
            cb_mat4 view_proj;

            if (!picker_open) {
                if (cb_input_pad_pressed(CB_PAD_TRIANGLE)) {
                    picker_open = CB_TRUE;
                    cb_stick_nav_hold(&stick_nav);
                    cb_audio_play(CB_SFX_MENU_SELECT);
                }
            } else {
                cb_picker_input pin;
                cb_picker_event pev;

                pin.up       = nav_up;
                pin.down     = nav_down;
                pin.left     = nav_left;
                pin.right    = nav_right;
                pin.l1       = cb_input_pad_pressed(CB_PAD_L1);
                pin.r1       = cb_input_pad_pressed(CB_PAD_R1);
                pin.l2       = cb_input_pad_pressed(CB_PAD_L2);
                pin.r2       = cb_input_pad_pressed(CB_PAD_R2);
                pin.cross    = cb_input_pad_pressed(CB_PAD_CROSS);
                pin.circle   = cb_input_pad_pressed(CB_PAD_CIRCLE);
                pin.triangle = cb_input_pad_pressed(CB_PAD_TRIANGLE);
                pin.start    = CB_FALSE; /* handled above, for every screen */

                pev = cb_picker_update(&picker, &pin, &player.hotbar.active, CB_HOTBAR_SLOTS);
                if (pev == CB_PICKER_MOVED) {
                    cb_audio_play(CB_SFX_MENU_MOVE);
                } else if (pev == CB_PICKER_CHOSE || pev == CB_PICKER_CLOSED) {
                    if (pev == CB_PICKER_CHOSE) {
                        player.hotbar.blocks[player.hotbar.active] = cb_picker_block(&picker);
                    }
                    picker_open = CB_FALSE;
                    /* The closing press must not also jump, place or break */
                    cb_input_pad_consume_held();
                    cb_audio_play((pev == CB_PICKER_CHOSE) ? CB_SFX_MENU_SELECT
                                                           : CB_SFX_MENU_BACK);
                }
            }

            if (!picker_open) {
                f32 rx;
                f32 ry;

                cb_input_pad_right_stick(&rx, &ry);
                if (rx != 0.0f || ry != 0.0f) {
                    f32 look_spd;

                    look_spd = (f32)(clk.frame_dt * 2.4);
                    cb_player_look(&player, rx * look_spd, ry * look_spd, 1.0f);
                }
            }

            while (cb_clock_step(&clk)) {
                if (!picker_open) {
                    cb_player_tick(&player, &world, (f32)clk.fixed_dt);
                    if (hint_left > 0.0) {
                        hint_left -= clk.fixed_dt;
                    }
                }
            }

            cb_player_sync_camera(&player, (f32)clk.alpha);

            hit.hit = CB_FALSE;
            if (!picker_open) {
                cb_player_handle_actions(&player, &world, &hit);
            }

            cb_world_rebuild_dirty(&world, 0U);

            aspect    = (win_h > 0) ? (f32)win_w / (f32)win_h : 4.0f / 3.0f;
            view_proj = cb_camera_view_proj(&player.camera, aspect);

            cb_renderer_begin_frame(&renderer, win_w, win_h);
            cb_renderer_draw_chunks(&renderer, world.chunks, world.chunk_count,
                                    &view_proj, player.camera.pos);

            if (hit.hit) {
                cb_renderer_draw_block_outline(&renderer, &view_proj, hit.bx, hit.by, hit.bz);
            }

            cb_renderer_present(&renderer, win_w, win_h);

            {
                cb_hud_begin(&hud, win_w, win_h);
                cb_hud_draw_version(&hud);
                if (debug_open) {
                    char dbg[160];

                    cb_hud_draw_ps1_panel(&hud, 28.0f - hud.margin_x, 34.0f - hud.margin_y,
                                          420.0f, 98.0f);
                    sprintf(dbg,
                            "FPS: %.0f\n"
                            "TRIS: %u  SLOT: %d\n"
                            "RETRO SHADERS: %s",
                            (double)fps_display,
                            (unsigned)renderer.last_frame_tris,
                            (int)(active_save_slot + 1),
                            cb_retro_name(renderer.retro_mode));
                    cb_hud_draw_text(&hud, dbg, 42.0f - hud.margin_x, 46.0f - hud.margin_y, 2.5f,
                                     cb_vec4_make(0.96f, 0.96f, 0.96f, 1.0f));
                }
                if (!picker_open) {
                    cb_hud_draw_crosshair(&hud, CB_UI_W, CB_UI_H);
                }
                if (picker_open) {
                    cb_hud_draw_block_picker(&hud, &renderer.atlas, &picker,
                                             player.hotbar.blocks, player.hotbar.active);
                } else {
                    cb_hud_draw_hotbar(&hud, &renderer.atlas, CB_UI_W, CB_UI_H,
                                       player.hotbar.blocks, player.hotbar.active);
                    if (hint_left > 0.0) {
                        cb_hud_draw_ps1_prompts(&hud);
                    }
                }
                if (cb_toast_visible(&toast)) {
                    cb_hud_draw_toast(&hud, toast.text);
                }
                cb_hud_end();
            }

            cb_window_swap(win);
        }

        /* The frame rate is uncapped; rest only while nothing can be seen */
        if (cb_window_is_minimized(win)) {
            cb_window_sleep_ms(16U);
        }
    }

    result = CB_EXIT_OK;
    if (world_loaded && !saved_on_quit &&
        !cb_world_save(&world, player.pos, &player.hotbar,
                       g_slot_paths[active_save_slot])) {
        result = CB_EXIT_SAVE_FAILED;
    }
    cb_audio_shutdown();
    cb_world_destroy(&world);
    cb_hud_destroy(&hud);
    cb_renderer_destroy(&renderer);
    cb_window_shutdown(win);
    return cb_leave(result);
}
