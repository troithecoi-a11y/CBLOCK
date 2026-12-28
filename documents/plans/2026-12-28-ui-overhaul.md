# UI Overhaul Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make CBLOCK clear to use with a PS1 controller without explanation, keeping the current look.

**Architecture:** All UI draws on a fixed 800x600 canvas. Menu behavior moves into small GL-free files under `src/ui/` that are unit tested; `src/gfx/hud.c` only draws and `src/main.c` connects the two.

**Tech Stack:** C89, SDL2 game controller, OpenGL 3.3.

**Spec:** `documents/specs/2026-12-28-ui-overhaul-design.md`

## Global Constraints

- C89; `make clean && make` prints no warnings (the Makefile does not track headers, so always clean after editing one).
- PS1 controller only. No keyboard or mouse input.
- Look unchanged: grey beveled panels, yellow cursor, pixel font, PS1 button icons.
- No change to the debug overlay, the 14 FPS cap, the screen filters, the save format or the 3 memory card slots.
- Every new `src/` file with logic is added to `TEST_SRCS`. Tests use `CHECK` in `tests/test_main.c` and are called from its `main`.
- `src/ui/*.c` includes no GL, SDL or `gfx/hud.h`.
- The project is not a git repository: there are no commit steps. Before Task 1, copy the project to the session scratchpad as a reference.
- Never run the game or a capture from the project folder: it holds the player's real `world.cblk`. Copy the project to the scratchpad first.

**Capture check** (used by verification steps): in a scratch copy, link the game with a harness that replaces `cb_window_poll` / `cb_window_swap` (build `window.c` with `-Dcb_window_poll=real_poll -Dcb_window_swap=real_swap`), presses buttons on chosen frames with `cb_input_set_pad_button`, and saves chosen frames with `glReadPixels`. Convert to PNG and look at them.

## Review Focus

- A button held while a menu closes (Cross on Resume): no jump until released. Task 4.
- Save fails (unwritable or full disk): "SAVE FAILED", playing slot unchanged. Task 5.
- Start pressed on Settings, Controls or Memory Card: nothing happens. Task 3.
- Controller unplugged while a button is latched: the button works after reconnecting. Task 4.
- Triangle on an empty slot, or Square with no world: nothing happens and no confirm prompt appears. Task 6.

---

## Stage 1

### Task 1: Canvas, solid panels, darker background

**Files:** Modify `include/gfx/hud.h`, `src/gfx/hud.c`, `src/main.c`. Drawing only, so it is verified by captures.

**Interfaces:** Produces `#define CB_UI_W 800` and `#define CB_UI_H 600` in `hud.h`.

- [ ] In `main.c`, pass `CB_UI_W, CB_UI_H` to `cb_hud_begin` and to every draw call that takes a screen size; lay out every screen from those. `cb_begin_4x3_menu_viewport` loses its two out parameters. The `glViewport` calls stay as they are.
- [ ] In `hud.c`, `cb_hud_draw_ps1_panel` and `cb_hud_draw_slot_well` use `cb_hud_draw_rect` with alpha 1.0 instead of the dither rect. The block picker's full-screen dim stays dithered.
- [ ] In `cb_hud_draw_random_block_bg`, change the tint to `(0.16, 0.16, 0.18)`.
- [ ] Run `make clean && make && make test`. Expected: no warnings, 0 failed.
- [ ] Capture check of title, memory card, settings, game and picker: everything inside the canvas, panels solid, menus no longer bunched in the top half.
- [ ] Stop for the user to check stage 1.

## Stage 2

### Task 2: Menu cursor

**Files:** Create `include/ui/menu.h`, `src/ui/menu.c`. Modify `Makefile`, `tests/test_main.c`.

**Interfaces:** Produces
```c
typedef struct cb_menu_input { cb_bool up, down, cross, circle; } cb_menu_input;
typedef enum cb_menu_event { CB_MENU_NONE, CB_MENU_MOVED, CB_MENU_SELECT, CB_MENU_BACK } cb_menu_event;
typedef struct cb_menu { s32 cursor; s32 count; } cb_menu;
void cb_menu_init(cb_menu *m, s32 count);
cb_menu_event cb_menu_update(cb_menu *m, const cb_menu_input *in);
```
Priority when several are pressed: circle, cross, then movement.

- [ ] Write `test_menu`:
```c
cb_menu m; cb_menu_input in;
cb_menu_init(&m, 4); memset(&in, 0, sizeof(in));
CHECK(cb_menu_update(&m, &in) == CB_MENU_NONE && m.cursor == 0);
in.up = CB_TRUE;
CHECK(cb_menu_update(&m, &in) == CB_MENU_MOVED && m.cursor == 3);
in.up = CB_FALSE; in.down = CB_TRUE;
CHECK(cb_menu_update(&m, &in) == CB_MENU_MOVED && m.cursor == 0);
in.cross = CB_TRUE;
CHECK(cb_menu_update(&m, &in) == CB_MENU_SELECT && m.cursor == 0);
in.circle = CB_TRUE;
CHECK(cb_menu_update(&m, &in) == CB_MENU_BACK);
```
- [ ] `make test`. Expected: compile failure, `ui/menu.h` missing.
- [ ] Implement; add `src/ui/menu.c` to `TEST_SRCS`.
- [ ] `make test`. Expected: 0 failed.

### Task 3: Screen flow

**Files:** Create `include/ui/flow.h`, `src/ui/flow.c`. Modify `Makefile`, `tests/test_main.c`.

**Interfaces:** Produces
```c
typedef enum cb_ui_screen { CB_UI_TITLE, CB_UI_PAUSE, CB_UI_CONTROLS,
    CB_UI_MEMORY_CARD, CB_UI_SETTINGS, CB_UI_PLAYING } cb_ui_screen;
typedef struct cb_ui_flow { cb_ui_screen screen; cb_ui_screen return_to; } cb_ui_flow;
void cb_ui_open(cb_ui_flow *f, cb_ui_screen next);   /* remembers where it came from */
void cb_ui_back(cb_ui_flow *f, cb_bool world_loaded);
void cb_ui_start(cb_ui_flow *f);                     /* PLAYING <-> PAUSE only */
```
`back`: TITLE goes to PLAYING if a world is loaded; PAUSE to PLAYING; CONTROLS, MEMORY_CARD and SETTINGS to `return_to`.

- [ ] Write `test_ui_flow`:
```c
cb_ui_flow f; f.screen = CB_UI_TITLE; f.return_to = CB_UI_TITLE;
cb_ui_back(&f, CB_FALSE); CHECK(f.screen == CB_UI_TITLE);
cb_ui_start(&f);          CHECK(f.screen == CB_UI_TITLE);
cb_ui_open(&f, CB_UI_MEMORY_CARD); cb_ui_back(&f, CB_FALSE); CHECK(f.screen == CB_UI_TITLE);
cb_ui_back(&f, CB_TRUE);  CHECK(f.screen == CB_UI_PLAYING);
cb_ui_start(&f);          CHECK(f.screen == CB_UI_PAUSE);
cb_ui_open(&f, CB_UI_SETTINGS);
cb_ui_start(&f);          CHECK(f.screen == CB_UI_SETTINGS);
cb_ui_back(&f, CB_TRUE);  CHECK(f.screen == CB_UI_PAUSE);
cb_ui_open(&f, CB_UI_CONTROLS); cb_ui_back(&f, CB_TRUE); CHECK(f.screen == CB_UI_PAUSE);
cb_ui_back(&f, CB_TRUE);  CHECK(f.screen == CB_UI_PLAYING);
```
- [ ] `make test`: fails to compile. Implement. `make test`: 0 failed.

### Task 4: Ignore buttons held into the game

**Files:** Modify `include/platform/input.h`, `src/platform/input.c`, `Makefile` (add `input.c` to `TEST_SRCS`), `tests/test_main.c`.

**Interfaces:** Produces `void cb_input_pad_consume_held(void);` After it, each button that is down reads as neither down nor pressed until it has been released once. Disconnecting the pad clears this.

- [ ] Write `test_held_buttons_are_consumed`:
```c
cb_input_init();
cb_input_set_pad_button(CB_PAD_CROSS, CB_TRUE);
cb_input_pad_consume_held();
CHECK(!cb_input_pad_down(CB_PAD_CROSS));
CHECK(!cb_input_pad_pressed(CB_PAD_CROSS));
cb_input_begin_frame(); cb_input_set_pad_button(CB_PAD_CROSS, CB_TRUE);
CHECK(!cb_input_pad_down(CB_PAD_CROSS));
cb_input_set_pad_button(CB_PAD_CROSS, CB_FALSE);
cb_input_begin_frame(); cb_input_set_pad_button(CB_PAD_CROSS, CB_TRUE);
CHECK(cb_input_pad_down(CB_PAD_CROSS) && cb_input_pad_pressed(CB_PAD_CROSS));

cb_input_pad_consume_held();
cb_input_set_pad_connected(CB_FALSE); cb_input_set_pad_connected(CB_TRUE);
cb_input_begin_frame(); cb_input_set_pad_button(CB_PAD_CROSS, CB_TRUE);
CHECK(cb_input_pad_down(CB_PAD_CROSS));
```
- [ ] `make test`: fails to compile. Implement. `make test`: 0 failed.

### Task 5: Saving and messages

**Files:** Create `include/ui/toast.h`, `src/ui/toast.c`. Modify `include/world/slot.h`, `src/world/slot.c`, `Makefile`, `tests/test_main.c`.

**Interfaces:** Produces
```c
typedef struct cb_toast { const char *text; f64 left; } cb_toast; /* text is a string literal */
void cb_toast_show(cb_toast *t, const char *text);  /* 2.0 seconds */
void cb_toast_tick(cb_toast *t, f64 dt);
cb_bool cb_toast_visible(const cb_toast *t);
cb_bool cb_slot_save(const cb_world *world, cb_vec3 pos, const char *path,
                     s32 slot, s32 *playing_slot); /* sets *playing_slot only on success */
```

- [ ] Write `test_toast_and_slot_save`:
```c
cb_toast t; cb_world world; s32 playing = 0;
cb_toast_show(&t, "SAVED");  CHECK(cb_toast_visible(&t));
cb_toast_tick(&t, 1.9);      CHECK(cb_toast_visible(&t));
cb_toast_tick(&t, 0.2);      CHECK(!cb_toast_visible(&t));
CHECK(cb_world_init(&world, 1998U));
CHECK(!cb_slot_save(&world, cb_vec3_make(1.0f, 2.0f, 3.0f), "no_such_dir/a.cblk", 1, &playing));
CHECK(playing == 0);
CHECK(cb_slot_save(&world, cb_vec3_make(1.0f, 2.0f, 3.0f), "test_slot_save.cblk", 1, &playing));
CHECK(playing == 1);
remove("test_slot_save.cblk"); cb_world_destroy(&world);
```
- [ ] `make test`: fails to compile. Implement. `make test`: 0 failed.

### Task 6: Rebuild the menus

**Files:** Create `include/ui/icons.h` (move `cb_ps1_icon` here from `hud.h`), `include/ui/card.h`, `src/ui/card.c`. Modify `include/gfx/hud.h`, `src/gfx/hud.c`, `src/main.c`, `Makefile`, `tests/test_main.c`.

**Interfaces:** Consumes Tasks 2 to 5. Produces
```c
#define CB_HINT_MAX 4
typedef struct cb_hint { cb_ps1_icon icon; const char *label; } cb_hint;
s32 cb_card_hints(cb_bool occupied, cb_bool world_loaded, cb_hint out[CB_HINT_MAX]);
cb_slot_action cb_card_action(cb_bool cross, cb_bool triangle, cb_bool square,
                              cb_bool occupied, cb_bool world_loaded);

void cb_hud_draw_menu(const cb_hud *hud, const char *title,
                      const char *const *labels, s32 count, s32 cursor);
void cb_hud_draw_hints(const cb_hud *hud, const cb_hint *hints, s32 count);
void cb_hud_draw_toast(const cb_hud *hud, const char *text);
void cb_hud_draw_memory_slot(const cb_hud *hud, f32 x, f32 y, f32 w, f32 h,
                             s32 slot_index, cb_bool has_save, cb_bool selected);
```
Cross is `LOAD` (also on an empty slot, which creates), Triangle is `NEW` only if occupied, Square is `SAVE` only with a world loaded.

- [ ] Write `test_card`:
```c
cb_hint h[CB_HINT_MAX];
CHECK(cb_card_hints(CB_FALSE, CB_FALSE, h) == 2);
CHECK(h[0].icon == CB_PS1_ICON_CROSS && strcmp(h[0].label, "NEW WORLD") == 0);
CHECK(h[1].icon == CB_PS1_ICON_CIRCLE && strcmp(h[1].label, "BACK") == 0);
CHECK(cb_card_hints(CB_TRUE, CB_TRUE, h) == 4);
CHECK(strcmp(h[0].label, "LOAD") == 0);
CHECK(h[1].icon == CB_PS1_ICON_TRIANGLE && strcmp(h[1].label, "NEW WORLD") == 0);
CHECK(h[2].icon == CB_PS1_ICON_SQUARE && strcmp(h[2].label, "SAVE") == 0);
CHECK(cb_card_action(CB_FALSE, CB_TRUE, CB_FALSE, CB_FALSE, CB_TRUE) == CB_SLOT_ACTION_NONE);
CHECK(cb_card_action(CB_FALSE, CB_FALSE, CB_TRUE, CB_TRUE, CB_FALSE) == CB_SLOT_ACTION_NONE);
CHECK(cb_card_action(CB_TRUE, CB_FALSE, CB_FALSE, CB_FALSE, CB_FALSE) == CB_SLOT_ACTION_LOAD);
CHECK(cb_card_action(CB_FALSE, CB_TRUE, CB_FALSE, CB_TRUE, CB_FALSE) == CB_SLOT_ACTION_NEW);
CHECK(cb_card_action(CB_FALSE, CB_FALSE, CB_TRUE, CB_FALSE, CB_TRUE) == CB_SLOT_ACTION_SAVE);
```
- [ ] `make test`: fails to compile. Implement `card.c`. `make test`: 0 failed.
- [ ] Add the draw functions. Title at y 60; list items 460x52, 12 apart, from y 150; hint row centred at y 552; message centred at y 20.
- [ ] Rewire `main.c` to `cb_ui_flow` and one `cb_menu` per screen (cursor reset to 0 when Pause opens). Call `cb_input_pad_consume_held()` whenever the screen becomes `CB_UI_PLAYING`. Simulation stays reset on every other screen.
  - Title: `PLAY WORLD` / `RESUME GAME`, `MEMORY CARD`, `SETTINGS`, `QUIT`. Hints: Cross `SELECT`, plus Circle `RESUME` with a world loaded.
  - Pause (title `PAUSED`): `RESUME`, `SAVE`, `CONTROLS`, `MEMORY CARD`, `SETTINGS`, `TITLE SCREEN`. Hints: Cross `SELECT`, Circle `RESUME`. Save uses `cb_slot_save` and shows `SAVED` or `SAVE FAILED`.
  - Controls (title `CONTROLS`), one row each, icons where they exist: `LEFT STICK / D-PAD  MOVE`, `RIGHT STICK  LOOK`, Cross `JUMP / SWIM`, R2 `BREAK`, L2 `PLACE`, L1 R1 `HOTBAR`, Triangle `BLOCKS`, Square `SCREEN FILTER`, `START  PAUSE`, `SELECT  DEBUG INFO`. Hint: Circle `BACK`.
  - Settings: `SCREEN FILTER: <cb_renderer_retro_mode_name>`, `DEBUG INFO: ON|OFF`, `BACK`. Hints: Cross `SELECT`, Circle `BACK`.
  - Memory card: title `MEMORY CARD`; slots show `SLOT n` and `EMPTY` or `SAVED WORLD`. Remove `cb_probe_slot` and the three footer buttons. Confirm prompts keep their text. Circle cancels a pending confirm, else `cb_ui_back`.
- [ ] A damaged save shows `SLOT n DAMAGED` as a message (no 2 second wait screen). Saving from the card shows a message instead of the loading bar.
- [ ] Run `make clean && make && make test`. Expected: no warnings, 0 failed.
- [ ] Capture check: title, pause, controls, settings, memory card (empty slot, saved slot, confirm pending), "SAVED" message. Check no text leaves its panel.
- [ ] Stop for the user to check stage 2.

## Stage 3

### Task 7: Block picker

**Files:** Create `include/ui/picker.h`, `src/ui/picker.c` (the two block tables move here from `hud.c`). Modify `include/gfx/hud.h`, `src/gfx/hud.c`, `src/main.c`, `Makefile`, `tests/test_main.c`.

**Interfaces:** Produces
```c
typedef struct cb_picker { s32 cursor; s32 page; } cb_picker;
typedef struct cb_picker_input {
    cb_bool up, down, left, right, l1, r1, l2, r2, cross, circle, triangle, start;
} cb_picker_input;
typedef enum cb_picker_event { CB_PICKER_NONE, CB_PICKER_MOVED, CB_PICKER_CHOSE, CB_PICKER_CLOSED } cb_picker_event;
cb_picker_event cb_picker_update(cb_picker *p, const cb_picker_input *in,
                                 s32 *active_slot, s32 slot_count);
u8 cb_picker_block(const cb_picker *p);  /* block under the cursor */
u8 cb_picker_block_at(s32 page, s32 index);
void cb_hud_draw_block_picker(const cb_hud *hud, const cb_texture *atlas,
                              const cb_picker *p, const u8 slots[CB_HOTBAR_SLOTS],
                              s32 active_slot);
```
Grid 6x4, 2 pages. Left/right move 1 and up/down move 6, wrapping over 24. L2 or R2 flips page and puts the cursor at 0. Circle, Triangle or Start returns `CB_PICKER_CLOSED`.

- [ ] Write `test_picker`:
```c
cb_picker p; cb_picker_input in; s32 slot = 0;
p.cursor = 0; p.page = 0; memset(&in, 0, sizeof(in));
in.l1 = CB_TRUE;
CHECK(cb_picker_update(&p, &in, &slot, 5) == CB_PICKER_MOVED && slot == 4 && p.page == 0);
memset(&in, 0, sizeof(in)); in.r1 = CB_TRUE;
cb_picker_update(&p, &in, &slot, 5); CHECK(slot == 0);
memset(&in, 0, sizeof(in)); in.up = CB_TRUE;
cb_picker_update(&p, &in, &slot, 5); CHECK(p.cursor == 18);
memset(&in, 0, sizeof(in)); in.r2 = CB_TRUE;
cb_picker_update(&p, &in, &slot, 5); CHECK(p.page == 1 && p.cursor == 0);
CHECK(cb_picker_block(&p) == (u8)CB_BLOCK_SAND_TERRACOTTA);
memset(&in, 0, sizeof(in)); in.cross = CB_TRUE;
CHECK(cb_picker_update(&p, &in, &slot, 5) == CB_PICKER_CHOSE);
memset(&in, 0, sizeof(in)); in.start = CB_TRUE;
CHECK(cb_picker_update(&p, &in, &slot, 5) == CB_PICKER_CLOSED);
```
- [ ] `make test`: fails to compile. Implement. `make test`: 0 failed.
- [ ] Draw: 80px cells, 8 apart; block name; a row of the 5 hotbar blocks with the yellow cursor on the active one, flanked by L1/R1; L2/R2 beside the page label; hints Cross `EQUIP`, Circle `CLOSE`.
- [ ] In `main.c`, Triangle opens the picker (and does nothing else that frame). While open, feed `cb_picker_update`; on `CHOSE` put the block in the active hotbar slot and close; on close call `cb_input_pad_consume_held()`. Start closes the picker without opening Pause. Hide the in-game hotbar while the picker is open.
- [ ] `make clean && make && make test`; capture both pages.

### Task 8: In-game display

**Files:** Modify `include/gfx/hud.h`, `src/gfx/hud.c`, `src/main.c`, `documents/README.md`.

**Interfaces:** `cb_hud_draw_ps1_prompts(const cb_hud *hud)` (no size or pad arguments).

- [ ] Remove the slot numbers from `cb_hud_draw_hotbar`.
- [ ] Hint bar: R2 `BREAK`, L2 `PLACE`, Cross `JUMP`, Triangle `BLOCKS`, `START MENU`. No CRT entry, no `[PAD]`.
- [ ] In `main.c`, a countdown of 8.0 seconds, set when a world is loaded or created, reduced by `clk.fixed_dt` in the simulation step; draw the bar only while it is above 0.
- [ ] In `documents/README.md`, add `specs/` and `plans/` to the tree and describe the pause menu if the controls are listed there.
- [ ] `make clean && make && make test`; capture the game at load and after 9 seconds of play.
- [ ] Stop for the user to check stage 3 with a real controller.
