#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200112L
#endif

#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>

#include "core/fixed.h"
#include "core/math.h"
#include "core/time.h"
#include "core/types.h"
#include "ui/menu.h"
#include "ui/flow.h"
#include "platform/input.h"
#include "ui/toast.h"
#include "ui/card.h"
#include "ui/picker.h"
#include "ui/stick.h"
#include "world/block.h"
#include "world/chunk.h"
#include "world/raycast.h"
#include "world/save.h"
#include "world/slot.h"
#include "world/world.h"
#include "gfx/view.h"
#include "world/worldgen.h"

static int g_tests_run    = 0;
static int g_tests_failed = 0;

#define CHECK(expr)                                                          \
    do {                                                                     \
        g_tests_run += 1;                                                    \
        if (!(expr)) {                                                       \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr);  \
            g_tests_failed += 1;                                             \
        }                                                                    \
    } while (0)

#define CHECK_NEAR(a, b, eps) CHECK(fabs((double)(a) - (double)(b)) <= (double)(eps))

static void test_math(void)
{
    cb_vec3 a;
    cb_vec3 b;
    cb_vec3 c;
    cb_mat4 id;
    cb_mat4 tr;
    cb_mat4 prod;
    cb_rng r1;
    cb_rng r2;
    cb_noise n1;
    cb_noise n2;

    a = cb_vec3_make(1.0f, 0.0f, 0.0f);
    b = cb_vec3_make(0.0f, 1.0f, 0.0f);
    c = cb_vec3_cross(a, b);
    CHECK_NEAR(c.x, 0.0f, 1e-5f);
    CHECK_NEAR(c.y, 0.0f, 1e-5f);
    CHECK_NEAR(c.z, 1.0f, 1e-5f);

    c = cb_vec3_normalize(cb_vec3_make(3.0f, 4.0f, 0.0f));
    CHECK_NEAR(c.x, 0.6f, 1e-5f);
    CHECK_NEAR(c.y, 0.8f, 1e-5f);
    CHECK_NEAR(cb_vec3_length(c), 1.0f, 1e-5f);

    id   = cb_mat4_identity();
    tr   = cb_mat4_translate(cb_vec3_make(5.0f, -2.0f, 9.0f));
    prod = cb_mat4_mul(id, tr);
    CHECK_NEAR(prod.m[12],  5.0f, 1e-5f);
    CHECK_NEAR(prod.m[13], -2.0f, 1e-5f);
    CHECK_NEAR(prod.m[14],  9.0f, 1e-5f);

    /* Determinism of PRNG and Perlin noise */
    cb_rand_seed(&r1, 1998U);
    cb_rand_seed(&r2, 1998U);
    CHECK(cb_rand_u32(&r1) == cb_rand_u32(&r2));
    CHECK_NEAR(cb_rand_f32(&r1), cb_rand_f32(&r2), 1e-6f);

    cb_noise_init(&n1, 42U);
    cb_noise_init(&n2, 42U);
    CHECK_NEAR(cb_noise_2d(&n1, 3.25f, -7.5f), cb_noise_2d(&n2, 3.25f, -7.5f), 1e-6f);
    CHECK_NEAR(cb_noise_3d(&n1, 1.1f, 2.2f, 3.3f), cb_noise_3d(&n2, 1.1f, 2.2f, 3.3f), 1e-6f);
}

static void test_chunk_and_world_borders(void)
{
    cb_world world;
    cb_chunk *c0;
    cb_chunk *c1;

    CHECK(cb_world_init(&world, 123U));

    c0 = cb_world_get_chunk(&world, 0, 0);
    c1 = cb_world_get_chunk(&world, 1, 0);
    CHECK(c0 != NULL && c1 != NULL);

    c0->dirty = CB_FALSE;
    c1->dirty = CB_FALSE;

    /* Out-of-bounds reads return air */
    CHECK(cb_chunk_get(c0, -1, 0, 0) == (u8)CB_BLOCK_AIR);
    CHECK(cb_world_get_block(&world, -1, 5, 0) == (u8)CB_BLOCK_AIR);

    /* Setting block on x=15 (chunk 0 border) must mark neighbor chunk 1 dirty */
    cb_world_set_block(&world, 15, 10, 4, (u8)CB_BLOCK_STONE);
    CHECK(cb_world_get_block(&world, 15, 10, 4) == (u8)CB_BLOCK_STONE);
    CHECK(c0->dirty == CB_TRUE);
    CHECK(c1->dirty == CB_TRUE);

    /* Skylight heightmap should report 11 for column (15, 4) */
    cb_chunk_recompute_skylight(c0);
    CHECK(cb_chunk_get_sky_height(c0, 15, 4) == 11U);

    cb_world_destroy(&world);
}

static void test_raycast_dda(void)
{
    cb_world world;
    cb_raycast_hit hit;

    CHECK(cb_world_init(&world, 77U));

    cb_world_set_block(&world, 10, 5, 10, (u8)CB_BLOCK_STONE);
    cb_world_set_block(&world, 10, 5, 11, (u8)CB_BLOCK_WATER);

    /* Ray from +Z passing through water should hit stone at (10, 5, 10) with normal (0, 0, +1) */
    hit = cb_world_raycast(&world,
                           cb_vec3_make(10.5f, 5.5f, 13.5f),
                           cb_vec3_make(0.0f, 0.0f, -1.0f),
                           5.0f);
    CHECK(hit.hit == CB_TRUE);
    CHECK(hit.bx == 10 && hit.by == 5 && hit.bz == 10);
    CHECK(hit.nx == 0 && hit.ny == 0 && hit.nz == 1);

    /* Ray from above should hit top face with normal (0, +1, 0) */
    hit = cb_world_raycast(&world,
                           cb_vec3_make(10.5f, 9.0f, 10.5f),
                           cb_vec3_make(0.0f, -1.0f, 0.0f),
                           5.0f);
    CHECK(hit.hit == CB_TRUE);
    CHECK(hit.bx == 10 && hit.by == 5 && hit.bz == 10);
    CHECK(hit.nx == 0 && hit.ny == 1 && hit.nz == 0);

    /* Ray out of reach should miss */
    hit = cb_world_raycast(&world,
                           cb_vec3_make(10.5f, 5.5f, 20.0f),
                           cb_vec3_make(0.0f, 0.0f, -1.0f),
                           5.0f);
    CHECK(hit.hit == CB_FALSE);

    cb_world_destroy(&world);
}

static void test_rle_save_load(void)
{
    const char *tmp_path;
    cb_world w_src;
    cb_world w_dst;
    cb_vec3 spawn_in;
    cb_vec3 spawn_out;
    s32 x;
    s32 z;
    u32 ci;
    size_t bi;
    cb_bool all_match;

    tmp_path = "/tmp/cblock_unit_test.cblk";
    spawn_in = cb_vec3_make(64.5f, 35.25f, 64.5f);

    CHECK(cb_world_init(&w_src, 1998U));
    CHECK(cb_world_init(&w_dst, 0U));

    /* Mix of long runs and alternating blocks across chunks */
    for (z = 0; z < 32; ++z) {
        for (x = 0; x < 32; ++x) {
            cb_world_set_block(&w_src, x, 0, z, (u8)CB_BLOCK_BEDROCK);
            cb_world_set_block(&w_src, x, 1, z, (u8)CB_BLOCK_STONE);
            cb_world_set_block(&w_src, x, 2, z, ((x + z) & 1) ? (u8)CB_BLOCK_BRICK : (u8)CB_BLOCK_PLANKS);
        }
    }

    CHECK(cb_world_save(&w_src, spawn_in, tmp_path));
    CHECK(cb_world_load(&w_dst, &spawn_out, tmp_path));

    CHECK(w_dst.seed == 1998U);
    CHECK_NEAR(spawn_out.x, spawn_in.x, 1e-5f);
    CHECK_NEAR(spawn_out.y, spawn_in.y, 1e-5f);
    CHECK_NEAR(spawn_out.z, spawn_in.z, 1e-5f);

    all_match = CB_TRUE;
    for (ci = 0U; ci < w_src.chunk_count && all_match; ++ci) {
        for (bi = 0U; bi < (size_t)CB_CHUNK_VOLUME; ++bi) {
            if (w_src.chunks[ci].blocks[bi] != w_dst.chunks[ci].blocks[bi]) {
                all_match = CB_FALSE;
                break;
            }
        }
    }
    CHECK(all_match == CB_TRUE);

    remove(tmp_path);
    cb_world_destroy(&w_src);
    cb_world_destroy(&w_dst);
}

static void test_fixed_point(void)
{
    cb_fix a;
    cb_fix b;
    cb_fix prod;
    cb_fix quot;
    cb_fix sq;
    cb_fvec3 v;
    cb_fvec3 vn;

    a = cb_fix_from_f32(3.5f);
    b = cb_fix_from_f32(-2.25f);
    prod = cb_fix_mul(a, b);
    CHECK_NEAR(CB_FIX_TO_F32(prod), -7.875f, 1e-4f);

    quot = cb_fix_div(cb_fix_from_f32(-7.875f), b);
    CHECK_NEAR(CB_FIX_TO_F32(quot), 3.5f, 1e-4f);

    /* Negative floor check: floor(-0.1) == -1, floor(-2.0) == -2 */
    CHECK(cb_fix_floor_int(cb_fix_from_f32(-0.1f)) == -1);
    CHECK(cb_fix_floor_int(cb_fix_from_f32(-2.0f)) == -2);
    CHECK(cb_fix_floor_int(cb_fix_from_f32(2.9f)) == 2);

    /* Fixed-point sqrt */
    sq = cb_fix_sqrt(CB_FIX_FROM_INT(4));
    CHECK_NEAR(CB_FIX_TO_F32(sq), 2.0f, 1e-4f);
    sq = cb_fix_sqrt(CB_FIX_FROM_INT(2));
    CHECK_NEAR(CB_FIX_TO_F32(sq), 1.41421f, 2e-4f);

    /* Fixed-point trig */
    CHECK_NEAR(CB_FIX_TO_F32(cb_fix_sin(0)), 0.0f, 1e-3f);
    CHECK_NEAR(CB_FIX_TO_F32(cb_fix_cos(0)), 1.0f, 1e-3f);
    CHECK_NEAR(CB_FIX_TO_F32(cb_fix_sin(CB_FIX_PI / 2)), 1.0f, 2e-3f);
    CHECK_NEAR(CB_FIX_TO_F32(cb_fix_cos(CB_FIX_PI)), -1.0f, 2e-3f);

    /* Fixed-point 3D vector length & normalize */
    v  = cb_fvec3_make(CB_FIX_FROM_INT(3), CB_FIX_FROM_INT(4), 0);
    CHECK_NEAR(CB_FIX_TO_F32(cb_fvec3_length(v)), 5.0f, 1e-3f);
    vn = cb_fvec3_normalize(v);
    CHECK_NEAR(CB_FIX_TO_F32(vn.x), 0.6f, 1e-3f);
    CHECK_NEAR(CB_FIX_TO_F32(vn.y), 0.8f, 1e-3f);
}

static cb_bool worlds_equal(const cb_world *a, const cb_world *b)
{
    u32 i;

    for (i = 0U; i < a->chunk_count; ++i) {
        if (memcmp(a->chunks[i].blocks, b->chunks[i].blocks,
                   (size_t)CB_CHUNK_VOLUME) != 0) {
            return CB_FALSE;
        }
    }
    return CB_TRUE;
}

static void write_bytes(const char *path, const char *bytes, size_t n)
{
    FILE *fp;

    fp = fopen(path, "wb");
    CHECK(fp != NULL);
    if (fp) {
        CHECK(fwrite(bytes, 1U, n, fp) == n);
        fclose(fp);
    }
}

static long file_size(const char *path)
{
    FILE *fp;
    long n;

    fp = fopen(path, "rb");
    if (!fp) {
        return -1L;
    }
    fseek(fp, 0L, SEEK_END);
    n = ftell(fp);
    fclose(fp);
    return n;
}

/* Generating over a used world must give the same result as a fresh one. */
static void test_worldgen_replaces_old_blocks(void)
{
    cb_world used;
    cb_world fresh;

    CHECK(cb_world_init(&used, 1998U));
    CHECK(cb_world_init(&fresh, 2075U));
    cb_worldgen_generate(&used);
    cb_world_set_block(&used, 20, 60, 20, (u8)CB_BLOCK_BRICK);

    used.seed = 2075U;
    cb_worldgen_generate(&used);
    cb_worldgen_generate(&fresh);

    CHECK(cb_world_get_block(&used, 20, 60, 20) == (u8)CB_BLOCK_AIR);
    CHECK(worlds_equal(&used, &fresh));

    cb_world_destroy(&used);
    cb_world_destroy(&fresh);
}

static void test_open_slot(void)
{
    const char *path = "build/test_slot.cblk";
    cb_world world;
    cb_vec3 spawn;

    remove(path);
    CHECK(cb_world_init(&world, 1U));

    CHECK(cb_world_open_slot(&world, path, CB_FALSE, 42U, &spawn) == CB_SLOT_CREATED);
    CHECK(world.seed == 42U);
    CHECK(file_size(path) > 0L);
    CHECK(cb_world_open_slot(&world, path, CB_FALSE, 99U, &spawn) == CB_SLOT_LOADED);
    CHECK(world.seed == 42U);

    /* A damaged save is reported and left exactly as it was */
    write_bytes(path, "not a save", 10U);
    cb_world_set_block(&world, 20, 60, 20, (u8)CB_BLOCK_BRICK);
    CHECK(cb_world_open_slot(&world, path, CB_FALSE, 99U, &spawn) == CB_SLOT_UNREADABLE);
    CHECK(file_size(path) == 10L);
    CHECK(world.seed == 42U);
    CHECK(cb_world_get_block(&world, 20, 60, 20) == (u8)CB_BLOCK_BRICK);

    /* Asking for a new world still replaces it */
    CHECK(cb_world_open_slot(&world, path, CB_TRUE, 99U, &spawn) == CB_SLOT_CREATED);
    CHECK(file_size(path) > 10L);

    remove(path);
    cb_world_destroy(&world);
}

/* A load that fails part way must not leave the world half overwritten. */
static void test_failed_load_keeps_world(void)
{
    const char *path = "build/test_truncated.cblk";
    cb_world saved;
    cb_world live;
    cb_world copy;
    cb_vec3 spawn;
    FILE *fp;
    char *bytes;
    long n;

    CHECK(cb_world_init(&saved, 5U));
    CHECK(cb_world_init(&live, 6U));
    CHECK(cb_world_init(&copy, 6U));
    cb_worldgen_generate(&saved);
    cb_worldgen_generate(&live);
    cb_worldgen_generate(&copy);
    CHECK(cb_world_save(&saved, cb_vec3_make(1.0f, 2.0f, 3.0f), path));

    n     = file_size(path);
    bytes = (char *)malloc((size_t)n);
    fp    = fopen(path, "rb");
    CHECK(bytes != NULL && fp != NULL);
    if (bytes && fp) {
        CHECK(fread(bytes, 1U, (size_t)n, fp) == (size_t)n);
        fclose(fp);
        write_bytes(path, bytes, (size_t)(n / 2));
    }
    free(bytes);

    CHECK(!cb_world_load(&live, &spawn, path));
    CHECK(worlds_equal(&live, &copy));

    remove(path);
    cb_world_destroy(&saved);
    cb_world_destroy(&live);
    cb_world_destroy(&copy);
}

/* Running out of disk space mid-save must keep the previous save. */
static void test_failed_save_keeps_old_file(void)
{
    const char *path = "build/test_full_disk.cblk";
    cb_world world;
    struct rlimit old_limit;
    struct rlimit small_limit;
    cb_bool saved;
    long before;

    CHECK(cb_world_init(&world, 7U));
    cb_worldgen_generate(&world);
    CHECK(cb_world_save(&world, cb_vec3_make(1.0f, 2.0f, 3.0f), path));
    before = file_size(path);

    signal(SIGXFSZ, SIG_IGN);
    CHECK(getrlimit(RLIMIT_FSIZE, &old_limit) == 0);
    small_limit          = old_limit;
    small_limit.rlim_cur = 100;
    fflush(NULL);
    CHECK(setrlimit(RLIMIT_FSIZE, &small_limit) == 0);
    saved = cb_world_save(&world, cb_vec3_make(1.0f, 2.0f, 3.0f), path);
    CHECK(setrlimit(RLIMIT_FSIZE, &old_limit) == 0);

    CHECK(!saved);
    CHECK(file_size(path) == before);

    remove(path);
    cb_world_destroy(&world);
}

static void test_clock_reset_drops_paused_time(void)
{
    cb_clock clk;

    cb_clock_init(&clk, CB_FIXED_DT);
    clk.accumulator = 60.0;
    clk.last_time  -= 60.0;

    cb_clock_reset(&clk);
    CHECK(!cb_clock_step(&clk));
    cb_clock_begin_frame(&clk);
    CHECK(clk.frame_dt < 0.1);
}

static void test_slot_confirm(void)
{
    cb_slot_confirm c;

    cb_slot_confirm_clear(&c);

    /* Nothing to lose: act on the first press */
    CHECK(cb_slot_confirm_press(&c, CB_SLOT_ACTION_LOAD, 0, CB_TRUE, -1));
    CHECK(cb_slot_confirm_press(&c, CB_SLOT_ACTION_NEW, 0, CB_FALSE, -1));

    /* Loading over a game in progress takes two presses, every time */
    CHECK(!cb_slot_confirm_press(&c, CB_SLOT_ACTION_LOAD, 1, CB_TRUE, 0));
    CHECK(c.action == CB_SLOT_ACTION_LOAD && c.slot == 1);
    CHECK(cb_slot_confirm_press(&c, CB_SLOT_ACTION_LOAD, 1, CB_TRUE, 0));
    CHECK(c.action == CB_SLOT_ACTION_NONE);
    CHECK(!cb_slot_confirm_press(&c, CB_SLOT_ACTION_LOAD, 1, CB_TRUE, 0));

    /* A different button or slot does not count as the second press */
    CHECK(!cb_slot_confirm_press(&c, CB_SLOT_ACTION_NEW, 1, CB_TRUE, 0));
    CHECK(!cb_slot_confirm_press(&c, CB_SLOT_ACTION_NEW, 2, CB_TRUE, 0));
    cb_slot_confirm_clear(&c);
    CHECK(!cb_slot_confirm_press(&c, CB_SLOT_ACTION_NEW, 2, CB_TRUE, 0));

    /* New world: confirm to erase a save, or to drop a game in progress */
    cb_slot_confirm_clear(&c);
    CHECK(!cb_slot_confirm_press(&c, CB_SLOT_ACTION_NEW, 0, CB_TRUE, -1));
    cb_slot_confirm_clear(&c);
    CHECK(!cb_slot_confirm_press(&c, CB_SLOT_ACTION_NEW, 0, CB_FALSE, 0));

    /* Saving: confirm only when it would replace another slot's world */
    cb_slot_confirm_clear(&c);
    CHECK(cb_slot_confirm_press(&c, CB_SLOT_ACTION_SAVE, 0, CB_TRUE, 0));
    CHECK(cb_slot_confirm_press(&c, CB_SLOT_ACTION_SAVE, 1, CB_FALSE, 0));
    CHECK(!cb_slot_confirm_press(&c, CB_SLOT_ACTION_SAVE, 1, CB_TRUE, 0));
    CHECK(c.action == CB_SLOT_ACTION_SAVE && c.slot == 1);
    CHECK(cb_slot_confirm_press(&c, CB_SLOT_ACTION_SAVE, 1, CB_TRUE, 0));
}

static void test_menu(void)
{
    cb_menu m;
    cb_menu_input in;

    cb_menu_init(&m, 4);
    memset(&in, 0, sizeof(in));
    CHECK(cb_menu_update(&m, &in) == CB_MENU_NONE && m.cursor == 0);
    in.up = CB_TRUE;
    CHECK(cb_menu_update(&m, &in) == CB_MENU_MOVED && m.cursor == 3);
    in.up   = CB_FALSE;
    in.down = CB_TRUE;
    CHECK(cb_menu_update(&m, &in) == CB_MENU_MOVED && m.cursor == 0);
    in.cross = CB_TRUE;
    CHECK(cb_menu_update(&m, &in) == CB_MENU_SELECT && m.cursor == 0);
    in.circle = CB_TRUE;
    CHECK(cb_menu_update(&m, &in) == CB_MENU_BACK);
}

static void test_ui_flow(void)
{
    cb_ui_flow f;

    f.screen    = CB_UI_TITLE;
    f.return_to = CB_UI_TITLE;
    cb_ui_back(&f, CB_FALSE);
    CHECK(f.screen == CB_UI_TITLE);
    cb_ui_start(&f);
    CHECK(f.screen == CB_UI_TITLE);
    cb_ui_open(&f, CB_UI_MEMORY_CARD);
    cb_ui_back(&f, CB_FALSE);
    CHECK(f.screen == CB_UI_TITLE);
    cb_ui_back(&f, CB_TRUE);
    CHECK(f.screen == CB_UI_PLAYING);
    cb_ui_start(&f);
    CHECK(f.screen == CB_UI_PAUSE);
    cb_ui_open(&f, CB_UI_SETTINGS);
    cb_ui_start(&f);
    CHECK(f.screen == CB_UI_SETTINGS);
    cb_ui_back(&f, CB_TRUE);
    CHECK(f.screen == CB_UI_PAUSE);
    cb_ui_open(&f, CB_UI_CONTROLS);
    cb_ui_back(&f, CB_TRUE);
    CHECK(f.screen == CB_UI_PAUSE);
    cb_ui_back(&f, CB_TRUE);
    CHECK(f.screen == CB_UI_PLAYING);
}

static void test_held_buttons_are_consumed(void)
{
    cb_input_init();
    cb_input_set_pad_button(CB_PAD_CROSS, CB_TRUE);
    cb_input_pad_consume_held();
    CHECK(!cb_input_pad_down(CB_PAD_CROSS));
    CHECK(!cb_input_pad_pressed(CB_PAD_CROSS));
    cb_input_begin_frame();
    cb_input_set_pad_button(CB_PAD_CROSS, CB_TRUE);
    CHECK(!cb_input_pad_down(CB_PAD_CROSS));
    cb_input_set_pad_button(CB_PAD_CROSS, CB_FALSE);
    cb_input_begin_frame();
    cb_input_set_pad_button(CB_PAD_CROSS, CB_TRUE);
    CHECK(cb_input_pad_down(CB_PAD_CROSS) && cb_input_pad_pressed(CB_PAD_CROSS));

    cb_input_pad_consume_held();
    cb_input_set_pad_connected(CB_FALSE);
    cb_input_set_pad_connected(CB_TRUE);
    cb_input_begin_frame();
    cb_input_set_pad_button(CB_PAD_CROSS, CB_TRUE);
    CHECK(cb_input_pad_down(CB_PAD_CROSS));
}

static void test_toast_and_slot_save(void)
{
    cb_toast t;
    cb_world world;
    s32 playing = 0;

    cb_toast_show(&t, "SAVED");
    CHECK(cb_toast_visible(&t));
    cb_toast_tick(&t, 1.9);
    CHECK(cb_toast_visible(&t));
    cb_toast_tick(&t, 0.2);
    CHECK(!cb_toast_visible(&t));

    CHECK(cb_world_init(&world, 1998U));
    CHECK(!cb_slot_save(&world, cb_vec3_make(1.0f, 2.0f, 3.0f), "no_such_dir/a.cblk", 1, &playing));
    CHECK(playing == 0);
    CHECK(cb_slot_save(&world, cb_vec3_make(1.0f, 2.0f, 3.0f), "build/test_slot_save.cblk", 1, &playing));
    CHECK(playing == 1);
    remove("build/test_slot_save.cblk");
    cb_world_destroy(&world);
}

static void test_card(void)
{
    cb_hint h[CB_HINT_MAX];

    CHECK(cb_card_hints(CB_FALSE, CB_FALSE, CB_FALSE, h) == 2);
    CHECK(h[0].icon == CB_PS1_ICON_CROSS && strcmp(h[0].label, "NEW WORLD") == 0);
    CHECK(h[1].icon == CB_PS1_ICON_CIRCLE && strcmp(h[1].label, "BACK") == 0);
    CHECK(cb_card_hints(CB_TRUE, CB_TRUE, CB_FALSE, h) == 4);
    CHECK(strcmp(h[0].label, "LOAD") == 0);
    CHECK(h[1].icon == CB_PS1_ICON_TRIANGLE && strcmp(h[1].label, "NEW WORLD") == 0);
    CHECK(h[2].icon == CB_PS1_ICON_SQUARE && strcmp(h[2].label, "SAVE") == 0);
    /* While a confirmation waits, Circle only cancels it */
    CHECK(cb_card_hints(CB_TRUE, CB_TRUE, CB_TRUE, h) == 4);
    CHECK(h[3].icon == CB_PS1_ICON_CIRCLE && strcmp(h[3].label, "CANCEL") == 0);
    CHECK(cb_card_action(CB_FALSE, CB_TRUE, CB_FALSE, CB_FALSE, CB_TRUE) == CB_SLOT_ACTION_NONE);
    CHECK(cb_card_action(CB_FALSE, CB_FALSE, CB_TRUE, CB_TRUE, CB_FALSE) == CB_SLOT_ACTION_NONE);
    CHECK(cb_card_action(CB_TRUE, CB_FALSE, CB_FALSE, CB_FALSE, CB_FALSE) == CB_SLOT_ACTION_LOAD);
    CHECK(cb_card_action(CB_FALSE, CB_TRUE, CB_FALSE, CB_TRUE, CB_FALSE) == CB_SLOT_ACTION_NEW);
    CHECK(cb_card_action(CB_FALSE, CB_FALSE, CB_TRUE, CB_FALSE, CB_TRUE) == CB_SLOT_ACTION_SAVE);
}

static void test_picker(void)
{
    cb_picker p;
    cb_picker_input in;
    s32 slot = 0;

    p.cursor = 0;
    p.page   = 0;
    memset(&in, 0, sizeof(in));
    in.l1 = CB_TRUE;
    CHECK(cb_picker_update(&p, &in, &slot, 5) == CB_PICKER_MOVED && slot == 4 && p.page == 0);
    memset(&in, 0, sizeof(in));
    in.r1 = CB_TRUE;
    cb_picker_update(&p, &in, &slot, 5);
    CHECK(slot == 0);
    memset(&in, 0, sizeof(in));
    in.up = CB_TRUE;
    cb_picker_update(&p, &in, &slot, 5);
    CHECK(p.cursor == 18);
    memset(&in, 0, sizeof(in));
    in.r2 = CB_TRUE;
    cb_picker_update(&p, &in, &slot, 5);
    CHECK(p.page == 1 && p.cursor == 0);
    CHECK(cb_picker_block(&p) == (u8)CB_BLOCK_SAND_TERRACOTTA);
    memset(&in, 0, sizeof(in));
    in.cross = CB_TRUE;
    CHECK(cb_picker_update(&p, &in, &slot, 5) == CB_PICKER_CHOSE);
    memset(&in, 0, sizeof(in));
    in.start = CB_TRUE;
    CHECK(cb_picker_update(&p, &in, &slot, 5) == CB_PICKER_CLOSED);
    memset(&in, 0, sizeof(in));
    in.triangle = CB_TRUE;
    CHECK(cb_picker_update(&p, &in, &slot, 5) == CB_PICKER_CLOSED);
}

static void test_stick_waits_for_centre(void)
{
    cb_stick_nav s;
    cb_nav n;

    cb_stick_nav_init(&s);
    n = cb_stick_nav_update(&s, 0.0f, -1.0f, 0.07);
    CHECK(n.up && !n.down);

    cb_stick_nav_hold(&s); /* screen changed while walking */
    n = cb_stick_nav_update(&s, 0.0f, -1.0f, 1.0);
    CHECK(!n.up && !n.down && !n.left && !n.right);
    n = cb_stick_nav_update(&s, 0.0f, 0.0f, 0.07);
    CHECK(!n.up);
    n = cb_stick_nav_update(&s, 0.0f, 1.0f, 0.07);
    CHECK(n.down);
    n = cb_stick_nav_update(&s, 0.0f, 1.0f, 0.07);
    CHECK(!n.down); /* repeat delay */
    n = cb_stick_nav_update(&s, 0.0f, 1.0f, 0.2);
    CHECK(n.down);
}

static void test_failed_saves_are_reported(void)
{
    cb_world world;
    cb_vec3 pos;
    cb_bool warned;
    cb_bool saved;

    CHECK(cb_world_init(&world, 1998U));
    CHECK(cb_world_open_slot(&world, "no_such_dir/a.cblk", CB_FALSE, 7U, &pos) ==
          CB_SLOT_CREATED_UNSAVED);

    /* Quit: a failed save keeps the game open once, then lets the player go */
    warned = CB_FALSE;
    CHECK(!cb_slot_quit(&world, pos, "no_such_dir/a.cblk", &warned, &saved));
    CHECK(warned && !saved);
    CHECK(cb_slot_quit(&world, pos, "no_such_dir/a.cblk", &warned, &saved));
    CHECK(!saved);
    warned = CB_FALSE;
    CHECK(cb_slot_quit(&world, pos, "build/test_quit.cblk", &warned, &saved));
    CHECK(saved && !warned);
    remove("build/test_quit.cblk");
    cb_world_destroy(&world);
}

static void test_retro_levels(void)
{
    cb_retro_params p;

    CHECK(cb_retro_next(CB_RETRO_OFF) == CB_RETRO_LIGHT);
    CHECK(cb_retro_next(CB_RETRO_HEAVY) == CB_RETRO_OFF);
    CHECK(strcmp(cb_retro_name(CB_RETRO_OFF), "OFF") == 0);
    CHECK(strcmp(cb_retro_name(CB_RETRO_MEDIUM), "MEDIUM") == 0);

    cb_retro_params_for(CB_RETRO_OFF, 1600, 900, &p);
    CHECK(p.low_w == 0 && p.low_h == 0);
    CHECK(p.warp == 0.0f && p.jitter_x == 0.0f && p.levels == 0.0f);

    cb_retro_params_for(CB_RETRO_MEDIUM, 800, 600, &p);
    CHECK(p.low_w == 320 && p.low_h == 240);
    CHECK(p.jitter_x == 240.0f && p.jitter_y == 150.0f);
    CHECK(p.warp > 0.0f && p.levels > 0.0f);

    /* a wide window widens the buffer instead of stretching it */
    cb_retro_params_for(CB_RETRO_MEDIUM, 1600, 900, &p);
    CHECK(p.low_w == 426 && p.low_h == 240);
    CHECK(p.jitter_x > 240.0f);
}

static void test_ui_margins(void)
{
    f32 mx;
    f32 my;

    cb_ui_margins(800, 600, 800, 600, &mx, &my);
    CHECK(mx == 0.0f && my == 0.0f);
    cb_ui_margins(1600, 600, 800, 600, &mx, &my);
    CHECK(mx == 400.0f && my == 0.0f);
    cb_ui_margins(800, 1200, 800, 600, &mx, &my);
    CHECK(mx == 0.0f && my == 300.0f);
    cb_ui_margins(0, 0, 800, 600, &mx, &my);
    CHECK(mx == 0.0f && my == 0.0f);
}

static void test_far_to_near(void)
{
    const f32 d[4] = { 4.0f, 100.0f, 1.0f, 25.0f };
    u32 order[4];

    cb_order_far_to_near(d, 4U, order);
    CHECK(order[0] == 1U && order[1] == 3U && order[2] == 0U && order[3] == 2U);
}

static void test_new_world_seeds(void)
{
    const char *path = "build/test_seed.cblk";
    cb_world world;
    cb_vec3 spawn;
    u32 seeds[50];
    u32 seed;
    int repeats;
    int wet;
    int i;
    int j;

    repeats = 0;
    for (i = 0; i < 50; ++i) {
        seeds[i] = cb_world_new_seed();
        for (j = 0; j < i; ++j) {
            repeats += (seeds[i] == seeds[j]) ? 1 : 0;
        }
    }
    CHECK(repeats == 0);

    /* Whatever the seed, the player starts on dry land */
    CHECK(cb_world_init(&world, 1U));
    wet = 0;
    for (seed = 1U; seed <= 40U; ++seed) {
        CHECK(cb_world_open_slot(&world, path, CB_TRUE, seed, &spawn) == CB_SLOT_CREATED);
        if (cb_world_get_block(&world, (s32)spawn.x, (s32)spawn.y, (s32)spawn.z) ==
            (u8)CB_BLOCK_WATER) {
            ++wet;
        }
    }
    CHECK(wet == 0);
    remove(path);
    cb_world_destroy(&world);
}

int main(void)
{
    test_math();
    test_fixed_point();
    test_chunk_and_world_borders();
    test_raycast_dda();
    test_rle_save_load();
    test_worldgen_replaces_old_blocks();
    test_open_slot();
    test_slot_confirm();
    test_failed_load_keeps_world();
    test_failed_save_keeps_old_file();
    test_clock_reset_drops_paused_time();
    test_menu();
    test_ui_flow();
    test_held_buttons_are_consumed();
    test_toast_and_slot_save();
    test_card();
    test_picker();
    test_stick_waits_for_centre();
    test_failed_saves_are_reported();
    test_retro_levels();
    test_ui_margins();
    test_far_to_near();
    test_new_world_seeds();

    printf("CBLOCK C89 Tests: %d checks, %d failed\n", g_tests_run, g_tests_failed);
    return (g_tests_failed == 0) ? 0 : 1;
}
