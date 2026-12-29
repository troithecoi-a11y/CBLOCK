#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200112L
#endif

#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>

#include "core/exit_code.h"
#include "core/fixed.h"
#include "gfx/mesh.h"
#include "gfx/texture.h"
#include "stub_mesh.h"
#include "core/inflate.h"
#include "core/math.h"
#include "core/time.h"
#include "core/types.h"
#include "ui/menu.h"
#include "ui/flow.h"
#include "platform/input.h"
#include "platform/synth.h"
#include "platform/padmap.h"
#include "platform/quit.h"
#include "platform/home.h"
#include "ui/toast.h"
#include "ui/card.h"
#include "ui/picker.h"
#include "ui/stick.h"
#include "world/block.h"
#include "world/chunk.h"
#include "world/raycast.h"
#include "world/hotbar.h"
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

static cb_hotbar g_hotbar; /* read back by tests that do not look at it */

static const cb_hotbar *start_hotbar(void)
{
    static cb_hotbar h;

    cb_hotbar_init(&h);
    return &h;
}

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

    CHECK(cb_world_save(&w_src, spawn_in, start_hotbar(), tmp_path));
    CHECK(cb_world_load(&w_dst, &spawn_out, &g_hotbar, tmp_path));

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

    CHECK(cb_world_open_slot(&world, path, CB_FALSE, 42U, &spawn, &g_hotbar) == CB_SLOT_CREATED);
    CHECK(world.seed == 42U);
    CHECK(file_size(path) > 0L);
    CHECK(cb_world_open_slot(&world, path, CB_FALSE, 99U, &spawn, &g_hotbar) == CB_SLOT_LOADED);
    CHECK(world.seed == 42U);

    /* A damaged save is reported and left exactly as it was */
    write_bytes(path, "not a save", 10U);
    cb_world_set_block(&world, 20, 60, 20, (u8)CB_BLOCK_BRICK);
    CHECK(cb_world_open_slot(&world, path, CB_FALSE, 99U, &spawn, &g_hotbar) == CB_SLOT_UNREADABLE);
    CHECK(file_size(path) == 10L);
    CHECK(world.seed == 42U);
    CHECK(cb_world_get_block(&world, 20, 60, 20) == (u8)CB_BLOCK_BRICK);

    /* Asking for a new world still replaces it */
    CHECK(cb_world_open_slot(&world, path, CB_TRUE, 99U, &spawn, &g_hotbar) == CB_SLOT_CREATED);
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
    CHECK(cb_world_save(&saved, cb_vec3_make(1.0f, 2.0f, 3.0f), start_hotbar(), path));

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

    CHECK(!cb_world_load(&live, &spawn, &g_hotbar, path));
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
    CHECK(cb_world_save(&world, cb_vec3_make(1.0f, 2.0f, 3.0f), start_hotbar(), path));
    before = file_size(path);

    signal(SIGXFSZ, SIG_IGN);
    CHECK(getrlimit(RLIMIT_FSIZE, &old_limit) == 0);
    small_limit          = old_limit;
    small_limit.rlim_cur = 100;
    fflush(NULL);
    CHECK(setrlimit(RLIMIT_FSIZE, &small_limit) == 0);
    saved = cb_world_save(&world, cb_vec3_make(1.0f, 2.0f, 3.0f), start_hotbar(), path);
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
    CHECK(!cb_slot_save(&world, cb_vec3_make(1.0f, 2.0f, 3.0f), start_hotbar(), "no_such_dir/a.cblk", 1, &playing));
    CHECK(playing == 0);
    CHECK(cb_slot_save(&world, cb_vec3_make(1.0f, 2.0f, 3.0f), start_hotbar(), "build/test_slot_save.cblk", 1, &playing));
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
    CHECK(cb_world_open_slot(&world, "no_such_dir/a.cblk", CB_FALSE, 7U, &pos, &g_hotbar) ==
          CB_SLOT_CREATED_UNSAVED);

    /* Quit: a failed save keeps the game open once, then lets the player go */
    warned = CB_FALSE;
    CHECK(!cb_slot_quit(&world, pos, start_hotbar(), "no_such_dir/a.cblk", &warned, &saved));
    CHECK(warned && !saved);
    CHECK(cb_slot_quit(&world, pos, start_hotbar(), "no_such_dir/a.cblk", &warned, &saved));
    CHECK(!saved);
    warned = CB_FALSE;
    CHECK(cb_slot_quit(&world, pos, start_hotbar(), "build/test_quit.cblk", &warned, &saved));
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

static void test_ui_pad_lost(void)
{
    static const cb_ui_screen menus[5] = {
        CB_UI_TITLE, CB_UI_PAUSE, CB_UI_CONTROLS, CB_UI_MEMORY_CARD, CB_UI_SETTINGS
    };
    cb_ui_flow f;
    int i;

    f.return_to = CB_UI_TITLE;
    f.screen    = CB_UI_PLAYING;
    CHECK(!cb_ui_pad_check(&f, CB_TRUE));
    CHECK(f.screen == CB_UI_PLAYING);
    CHECK(cb_ui_pad_check(&f, CB_FALSE));
    CHECK(f.screen == CB_UI_PAUSE);

    /* Still gone, then back: stays paused until the player resumes */
    CHECK(!cb_ui_pad_check(&f, CB_FALSE));
    CHECK(!cb_ui_pad_check(&f, CB_TRUE));
    CHECK(f.screen == CB_UI_PAUSE);

    for (i = 0; i < 5; ++i) {
        f.screen = menus[i];
        CHECK(!cb_ui_pad_check(&f, CB_FALSE));
        CHECK(f.screen == menus[i]);
    }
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
        CHECK(cb_world_open_slot(&world, path, CB_TRUE, seed, &spawn, &g_hotbar) == CB_SLOT_CREATED);
        if (cb_world_get_block(&world, (s32)spawn.x, (s32)spawn.y, (s32)spawn.z) ==
            (u8)CB_BLOCK_WATER) {
            ++wet;
        }
    }
    CHECK(wet == 0);
    remove(path);
    cb_world_destroy(&world);
}

static const u8 z_stored[] = {
    0x78, 0x01, 0x01, 0x0C, 0x00, 0xF3, 0xFF, 0x73, 0x74, 0x6F, 0x72, 0x65,
    0x64, 0x20, 0x62, 0x6C, 0x6F, 0x63, 0x6B, 0x1F, 0x80, 0x04, 0xBD
};
static const u8 z_fixed[] = {
    0x78, 0x01, 0x4B, 0xCB, 0xAC, 0x48, 0x4D, 0x51, 0x48, 0x43, 0x22, 0x33,
    0x4A, 0xD3, 0xD2, 0x72, 0x13, 0xF3, 0x00, 0x7A, 0x44, 0x09, 0x76
};
static const u8 z_dyn[] = {
    0x78, 0xDA, 0x55, 0x91, 0x5B, 0x0A, 0xC3, 0x30, 0x0C, 0x04, 0xAF, 0xE2,
    0xAB, 0x39, 0x0F, 0x4C, 0x68, 0x70, 0x83, 0x6D, 0xE8, 0xF5, 0x4B, 0x35,
    0x09, 0x9E, 0xFE, 0x88, 0x30, 0x5A, 0x49, 0xEB, 0x4D, 0x39, 0x73, 0xEF,
    0xA9, 0xB4, 0x5F, 0x5D, 0xDA, 0xB1, 0xBE, 0x52, 0x1F, 0xEF, 0xBA, 0xA7,
    0xED, 0x68, 0x83, 0x52, 0x42, 0x01, 0xED, 0xB9, 0x6E, 0x16, 0x30, 0x41,
    0x0D, 0x10, 0x02, 0xB5, 0xA4, 0xD5, 0xAC, 0x7B, 0xC2, 0xB8, 0xF8, 0xE4,
    0xB1, 0xB7, 0x5B, 0x02, 0x89, 0x71, 0xB0, 0x40, 0x0C, 0x62, 0x6E, 0x9A,
    0xD5, 0xCE, 0xEB, 0xCC, 0xF5, 0xF1, 0x86, 0x0C, 0x42, 0x85, 0xB0, 0x94,
    0x4D, 0xB1, 0x79, 0xFA, 0xA7, 0x65, 0x31, 0xDF, 0xF0, 0x79, 0xD1, 0x46,
    0x8B, 0xC2, 0xF4, 0x79, 0xA5, 0x70, 0x4B, 0x54, 0xED, 0x6A, 0xAE, 0xF5,
    0x79, 0xBD, 0xCC, 0xF8, 0x2F, 0x28, 0xFD, 0x24, 0x7B, 0x56, 0x5E, 0x60,
    0x05, 0x14, 0xF3, 0x5F, 0x87, 0xF2, 0xBD, 0x62
};
static const u8 z_empty[] = {
    0x78, 0xDA, 0x03, 0x00, 0x00, 0x00, 0x00, 0x01
};
static const char *const z_stored_text = "stored block";
static const char *const z_fixed_text = "fixed fixed fixed huffman";
static const char *const z_dyn_parts[] = {
    "glass grass brick stone dirt dirt glass stone sand stone dir",
    "t brick brick dirt sand dirt brick stone dirt sand stone bri",
    "ck stone sand stone grass water brick grass dirt water grass",
    " dirt sand glass dirt dirt stone sand plank brick glass plan",
    "k plank glass water sand grass sand dirt water plank glass p",
    "lank water dirt dirt brick grass glass grass plank brick sto",
    "ne dirt glass glass glass plank plank dirt dirt water plank ",
    "dirt stone water plank water brick glass stone plank glass g",
    "rass dirt plank stone sand water",
    NULL
};

static void check_inflates(const u8 *z, size_t n, const u8 *want, size_t len)
{
    u8 out[1024];
    size_t got = 12345U;

    CHECK(cb_inflate_zlib(z, n, out, sizeof(out), &got));
    CHECK(got == len);
    CHECK(got == len && memcmp(out, want, len) == 0);
}

static void test_inflate(void)
{
    u8 dyn[1024];
    u8 out[1024];
    u8 bad[sizeof(z_dyn)];
    size_t dyn_len = 0U;
    size_t got;
    size_t i;
    /* zlib header, then a block of type 3 */
    static const u8 type3[] = { 0x78, 0x9C, 0x07, 0x00, 0x00, 0x00, 0x00, 0x01 };
    /* fixed block: a match of length 3, distance 1, with nothing before it */
    static const u8 far_back[] = { 0x78, 0x9C, 0x03, 0x02, 0x00, 0x00, 0x00, 0x00, 0x01 };

    for (i = 0U; z_dyn_parts[i]; ++i) {
        memcpy(dyn + dyn_len, z_dyn_parts[i], strlen(z_dyn_parts[i]));
        dyn_len += strlen(z_dyn_parts[i]);
    }
    check_inflates(z_stored, sizeof(z_stored), (const u8 *)z_stored_text, strlen(z_stored_text));
    check_inflates(z_fixed, sizeof(z_fixed), (const u8 *)z_fixed_text, strlen(z_fixed_text));
    check_inflates(z_dyn, sizeof(z_dyn), dyn, dyn_len);
    check_inflates(z_empty, sizeof(z_empty), (const u8 *)"", 0U);

    for (i = 0U; i < sizeof(z_dyn); ++i) {
        CHECK(!cb_inflate_zlib(z_dyn, i, out, sizeof(out), &got));
    }
    memcpy(bad, z_dyn, sizeof(z_dyn));
    bad[sizeof(z_dyn) - 1U] ^= 1U;
    CHECK(!cb_inflate_zlib(bad, sizeof(bad), out, sizeof(out), &got));

    out[dyn_len - 1U] = 0xA5U;
    CHECK(!cb_inflate_zlib(z_dyn, sizeof(z_dyn), out, dyn_len - 1U, &got));
    CHECK(out[dyn_len - 1U] == 0xA5U);

    CHECK(!cb_inflate_zlib(type3, sizeof(type3), out, sizeof(out), &got));
    CHECK(!cb_inflate_zlib(far_back, sizeof(far_back), out, sizeof(out), &got));
}

static void check_png(const char *path, size_t expect)
{
    static u8 file[20000];
    static u8 idat[20000];
    static u8 out[70000];
    size_t n;
    size_t pos;
    size_t idat_len = 0U;
    size_t got = 0U;
    FILE *fp;

    fp = fopen(path, "rb");
    CHECK(fp != NULL);
    if (!fp) {
        return;
    }
    n = fread(file, 1U, sizeof(file), fp);
    fclose(fp);
    for (pos = 8U; pos + 12U <= n; ) {
        size_t clen = ((size_t)file[pos] << 24) | ((size_t)file[pos + 1U] << 16) |
                      ((size_t)file[pos + 2U] << 8) | (size_t)file[pos + 3U];

        if (memcmp(file + pos + 4U, "IDAT", 4U) == 0) {
            memcpy(idat + idat_len, file + pos + 8U, clen);
            idat_len += clen;
        }
        pos += 12U + clen;
    }
    CHECK(cb_inflate_zlib(idat, idat_len, out, sizeof(out), &got));
    CHECK(got == expect);
}

static void test_shipped_pngs(void)
{
    check_png("assets/textures/atlas.png", 65664U);
    check_png("assets/textures/ps1_buttons.png", 8208U);
    check_png("assets/fonts/font8x8.png", 24624U);
}

static cb_bool all_silent(const s16 *x, u32 n)
{
    u32 i;

    for (i = 0U; i < n; ++i) {
        if (x[i] != 0) {
            return CB_FALSE;
        }
    }
    return CB_TRUE;
}

static void test_synth(void)
{
    static s16 buf[CB_AUDIO_RATE];
    cb_synth synth;
    u32 i;
    int id;
    cb_bool in_range = CB_TRUE;

    cb_synth_reset(&synth);
    cb_synth_render(&synth, buf, 512U);
    CHECK(all_silent(buf, 512U));

    cb_synth_play(&synth, CB_SFX_BREAK);
    cb_synth_render(&synth, buf, 512U);
    CHECK(!all_silent(buf, 512U));
    cb_synth_render(&synth, buf, CB_AUDIO_RATE);
    cb_synth_render(&synth, buf, 512U);
    CHECK(all_silent(buf, 512U));

    /* More effects than voices */
    for (id = CB_SFX_NONE + 1; id < CB_SFX_COUNT; ++id) {
        cb_synth_play(&synth, (cb_sfx_id)id);
    }
    cb_synth_render(&synth, buf, 4096U);
    for (i = 0U; i < 4096U; ++i) {
        if (buf[i] > 26600 || buf[i] < -26600) {
            in_range = CB_FALSE;
        }
    }
    CHECK(in_range);
    CHECK(!all_silent(buf, 4096U));

    cb_synth_reset(&synth);
    cb_synth_play(&synth, CB_SFX_NONE);
    cb_synth_play(&synth, CB_SFX_COUNT);
    cb_synth_render(&synth, buf, 512U);
    CHECK(all_silent(buf, 512U));
}

static cb_bool only_button(const cb_pad_state *s, int btn)
{
    int i;

    for (i = 0; i < CB_PAD_COUNT; ++i) {
        if (s->button[i] != ((i == btn) ? CB_TRUE : CB_FALSE)) {
            return CB_FALSE;
        }
    }
    return CB_TRUE;
}

static void test_padmap(void)
{
    static const struct { u32 code; int button; } keys[] = {
        { 0x130U, CB_PAD_CROSS }, { 0x131U, CB_PAD_CIRCLE },
        { 0x133U, CB_PAD_SQUARE }, { 0x134U, CB_PAD_TRIANGLE },
        { 0x136U, CB_PAD_L1 }, { 0x137U, CB_PAD_R1 },
        { 0x13AU, CB_PAD_SELECT }, { 0x13BU, CB_PAD_START }
    };
    cb_pad_state s;
    u8 bits[96];
    size_t i;

    CHECK(cb_padmap_stick(0, -32768, 32767) == 0.0f);
    CHECK(cb_padmap_stick(32767, -32768, 32767) == 1.0f);
    CHECK(cb_padmap_stick(-32768, -32768, 32767) == -1.0f);
    CHECK(cb_padmap_stick(128, 0, 255) == 0.0f);
    CHECK(cb_padmap_stick(170, -1000, 1000) == 0.0f);
    CHECK(cb_padmap_stick(190, -1000, 1000) > 0.0f);
    CHECK(cb_padmap_stick(5, 5, 5) == 0.0f);
    CHECK(!cb_padmap_trigger(350, 0, 1000));
    CHECK(cb_padmap_trigger(360, 0, 1000));

    for (i = 0U; i < sizeof(keys) / sizeof(keys[0]); ++i) {
        memset(&s, 0, sizeof(s));
        cb_padmap_xpad(&s, 1U, keys[i].code, 1, 0, 1);
        CHECK(only_button(&s, keys[i].button));
        cb_padmap_xpad(&s, 1U, keys[i].code, 0, 0, 1);
        CHECK(only_button(&s, -1));
    }

    memset(&s, 0, sizeof(s));
    cb_padmap_xpad(&s, 3U, 0x02U, 1023, 0, 1023);
    CHECK(only_button(&s, CB_PAD_L2));
    cb_padmap_xpad(&s, 3U, 0x02U, 0, 0, 1023);
    cb_padmap_xpad(&s, 3U, 0x05U, 1023, 0, 1023);
    CHECK(only_button(&s, CB_PAD_R2));
    cb_padmap_xpad(&s, 3U, 0x05U, 0, 0, 1023);

    cb_padmap_xpad(&s, 3U, 0x00U, 32767, -32768, 32767);
    cb_padmap_xpad(&s, 3U, 0x01U, -32768, -32768, 32767);
    cb_padmap_xpad(&s, 3U, 0x03U, -32768, -32768, 32767);
    cb_padmap_xpad(&s, 3U, 0x04U, 32767, -32768, 32767);
    CHECK(s.lx == 1.0f && s.ly == -1.0f && s.rx == -1.0f && s.ry == 1.0f);

    cb_padmap_xpad(&s, 3U, 0x10U, -1, -1, 1);
    CHECK(only_button(&s, CB_PAD_LEFT));
    cb_padmap_xpad(&s, 3U, 0x10U, 1, -1, 1);
    CHECK(only_button(&s, CB_PAD_RIGHT));
    cb_padmap_xpad(&s, 3U, 0x10U, 0, -1, 1);
    cb_padmap_xpad(&s, 3U, 0x11U, -1, -1, 1);
    CHECK(only_button(&s, CB_PAD_UP));
    cb_padmap_xpad(&s, 3U, 0x11U, 1, -1, 1);
    CHECK(only_button(&s, CB_PAD_DOWN));
    cb_padmap_xpad(&s, 3U, 0x11U, 0, -1, 1);
    CHECK(only_button(&s, -1));

    memset(bits, 0, sizeof(bits));
    bits[0x120 / 8] = 1U; /* a joystick trigger, not a gamepad */
    CHECK(!cb_padmap_is_gamepad(bits, sizeof(bits)));
    bits[0x130 / 8] |= 1U;
    CHECK(cb_padmap_is_gamepad(bits, sizeof(bits)));
    CHECK(!cb_padmap_is_gamepad(bits, 0x130U / 8U));
}

static void test_padmap_mac(void)
{
    static const struct { u32 usage; int button; } keys[] = {
        { 15U, CB_PAD_CROSS }, { 14U, CB_PAD_CIRCLE },
        { 16U, CB_PAD_SQUARE }, { 13U, CB_PAD_TRIANGLE },
        { 11U, CB_PAD_L1 }, { 12U, CB_PAD_R1 },
        { 9U, CB_PAD_L2 }, { 10U, CB_PAD_R2 },
        { 5U, CB_PAD_UP }, { 6U, CB_PAD_RIGHT },
        { 7U, CB_PAD_DOWN }, { 8U, CB_PAD_LEFT },
        { 4U, CB_PAD_START }, { 1U, CB_PAD_SELECT }
    };
    const cb_mac_pad_model *m;
    cb_pad_state s;
    size_t i;

    CHECK(cb_padmap_mac_model(0U, 0U) == NULL);
    CHECK(cb_padmap_mac_model(0x054CU, 0x0269U) == NULL);
    m = cb_padmap_mac_model(0x054CU, 0x0268U);
    CHECK(m != NULL);
    if (!m) {
        return;
    }
    for (i = 0U; i < sizeof(keys) / sizeof(keys[0]); ++i) {
        memset(&s, 0, sizeof(s));
        cb_padmap_mac(&s, m, 9U, keys[i].usage, 1, 0, 1);
        CHECK(only_button(&s, keys[i].button));
        cb_padmap_mac(&s, m, 9U, keys[i].usage, 0, 0, 1);
        CHECK(only_button(&s, -1));
    }

    memset(&s, 0, sizeof(s));
    cb_padmap_mac(&s, m, 1U, 48U, 255, 0, 255);
    cb_padmap_mac(&s, m, 1U, 49U, 255, 0, 255);
    cb_padmap_mac(&s, m, 1U, 50U, 0, 0, 255);
    cb_padmap_mac(&s, m, 1U, 53U, 253, 0, 255);
    CHECK(s.lx == 1.0f && s.ly == 1.0f && s.rx == -1.0f && s.ry > 0.9f);
    cb_padmap_mac(&s, m, 1U, 48U, 128, 0, 255);
    CHECK(s.lx == 0.0f);

    /* Unmapped controls change nothing: L3, the PS button, pressure bytes */
    memset(&s, 0, sizeof(s));
    cb_padmap_mac(&s, m, 9U, 2U, 1, 0, 1);
    cb_padmap_mac(&s, m, 9U, 17U, 1, 0, 1);
    cb_padmap_mac(&s, m, 1U, 1U, 255, 0, 255);
    CHECK(only_button(&s, -1) && s.lx == 0.0f && s.ry == 0.0f);
}

static void test_padmap_focus(void)
{
    cb_pad_state s;
    f32 lx;
    f32 ly;

    memset(&s, 0, sizeof(s));
    cb_input_init();
    cb_input_set_pad_connected(CB_TRUE);
    s.button[CB_PAD_CROSS] = CB_TRUE;
    s.lx = 1.0f;
    cb_padmap_deliver(&s, CB_TRUE);
    CHECK(cb_input_pad_down(CB_PAD_CROSS));

    /* Another window takes focus: everything lets go, new presses ignored */
    cb_input_begin_frame();
    s.button[CB_PAD_CIRCLE] = CB_TRUE;
    cb_padmap_deliver(&s, CB_FALSE);
    cb_input_pad_left_stick(&lx, &ly);
    CHECK(!cb_input_pad_down(CB_PAD_CROSS));
    CHECK(!cb_input_pad_down(CB_PAD_CIRCLE));
    CHECK(lx == 0.0f);

    /* Focus returns: a held button does not fire until pressed again */
    cb_input_begin_frame();
    cb_padmap_deliver(&s, CB_TRUE);
    cb_input_pad_left_stick(&lx, &ly);
    CHECK(!cb_input_pad_pressed(CB_PAD_CIRCLE));
    CHECK(!cb_input_pad_down(CB_PAD_CROSS));
    CHECK(lx == 1.0f);
    cb_input_begin_frame();
    s.button[CB_PAD_CIRCLE] = CB_FALSE;
    cb_padmap_deliver(&s, CB_TRUE);
    cb_input_begin_frame();
    s.button[CB_PAD_CIRCLE] = CB_TRUE;
    cb_padmap_deliver(&s, CB_TRUE);
    CHECK(cb_input_pad_pressed(CB_PAD_CIRCLE));
    cb_input_init();
}

static void test_quit_signals(void)
{
    cb_quit_install();
    CHECK(!cb_quit_requested());
    raise(SIGINT); /* Ctrl+C */
    CHECK(cb_quit_requested());
    cb_quit_install();
    CHECK(!cb_quit_requested());
    raise(SIGTERM);
    CHECK(cb_quit_requested());
#ifdef SIGHUP
    /* Closing the terminal. The system and the shell may each send one, and
     * the second must not cut the save short */
    cb_quit_install();
    raise(SIGHUP);
    raise(SIGHUP);
    CHECK(cb_quit_requested());

    /* Started with nohup: a closed terminal is still ignored */
    signal(SIGHUP, SIG_IGN);
    cb_quit_install();
    raise(SIGHUP);
    CHECK(!cb_quit_requested());
    signal(SIGHUP, SIG_DFL);
#endif
}

static void test_home(void)
{
    char out[CB_HOME_PATH_MAX];
    char tiny[8];

    /* Only a program directly inside an app has files there */
    CHECK(cb_home_bundle_files("/Applications/CBLOCK.app/Contents/MacOS/CBLOCK",
                               out, sizeof(out)));
    CHECK(strcmp(out, "/Applications/CBLOCK.app/Contents/Resources") == 0);
    CHECK(cb_home_bundle_files("/A.app/Contents/MacOS/B.app/Contents/MacOS/b",
                               out, sizeof(out)));
    CHECK(strcmp(out, "/A.app/Contents/MacOS/B.app/Contents/Resources") == 0);
    CHECK(!cb_home_bundle_files("/Users/me/CBLOCK/build/cblock", out,
                                sizeof(out)));
    CHECK(!cb_home_bundle_files("/A.app/Contents/MacOS/build/cblock", out,
                                sizeof(out)));
    CHECK(!cb_home_bundle_files("/A.app/Contents/MacOS/a", tiny, sizeof(tiny)));

    /* From source, saves stay in the folder the game is started in */
    CHECK(cb_home_save_path(out, sizeof(out), "", "world.cblk"));
    CHECK(strcmp(out, "world.cblk") == 0);
    CHECK(cb_home_save_path(out, sizeof(out), "/home/me/saves", "world.cblk"));
    CHECK(strcmp(out, "/home/me/saves/world.cblk") == 0);
    CHECK(!cb_home_save_path(tiny, sizeof(tiny), "", "world.cblk"));
    CHECK(!cb_home_save_path(tiny, sizeof(tiny), "/a", "world"));
    CHECK(cb_home_save_path(tiny, sizeof(tiny), "/a", "worl"));

    /* Folders are made with those above them, and again without complaint */
    CHECK(cb_home_make_folder("build/home_test/a b/c"));
    CHECK(cb_home_make_folder("build/home_test/a b/c"));
    CHECK(!cb_home_make_folder("Makefile/x"));
    CHECK(!cb_home_make_folder("Makefile"));
    CHECK(!cb_home_make_folder(""));
    remove("build/home_test/a b/c");
    remove("build/home_test/a b");
    remove("build/home_test");
}

static void test_exit_codes(void)
{
    static const int codes[] = {
        CB_EXIT_OK, CB_EXIT_NO_DISPLAY, CB_EXIT_NO_OPENGL,
        CB_EXIT_MISSING_FILES, CB_EXIT_BAD_GRAPHICS, CB_EXIT_NO_MEMORY,
        CB_EXIT_SAVE_FAILED
    };
    const char *present[2];
    const char *absent[2];
    const size_t n = sizeof(codes) / sizeof(codes[0]);
    size_t i;
    size_t j;

    for (i = 0U; i < n; ++i) {
        /* 1 means a checking tool failed; 126 and up belong to the shell */
        CHECK(codes[i] == 0 || (codes[i] > 1 && codes[i] < 126));
        CHECK(strcmp(cb_exit_text(codes[i]), cb_exit_text(99)) != 0);
        for (j = i + 1U; j < n; ++j) {
            CHECK(codes[i] != codes[j]);
            CHECK(strcmp(cb_exit_text(codes[i]), cb_exit_text(codes[j])) != 0);
        }
    }

    present[0] = "assets/textures/atlas.png";
    present[1] = "assets/shaders/world.vert";
    absent[0]  = "assets/textures/atlas.png";
    absent[1]  = "assets/no_such_file";
    CHECK(cb_first_missing_file(present, 2) == NULL);
    CHECK(cb_first_missing_file(absent, 2) == absent[1]);
}

static void put_le32(u8 *at, u32 v)
{
    at[0] = (u8)v;
    at[1] = (u8)(v >> 8);
    at[2] = (u8)(v >> 16);
    at[3] = (u8)(v >> 24);
}

static size_t read_whole(const char *path, u8 *buf, size_t cap)
{
    FILE *fp = fopen(path, "rb");
    size_t n = 0U;

    if (fp) {
        n = fread(buf, 1U, cap, fp);
        fclose(fp);
    }
    return n;
}

static void write_whole(const char *path, const u8 *buf, size_t n)
{
    FILE *fp = fopen(path, "wb");

    if (fp) {
        CHECK(fwrite(buf, 1U, n, fp) == n);
        fclose(fp);
    }
}

/* A save that is cut short or altered must never crash the loader, and one
 * that is refused must leave the world as it was. */
static void test_damaged_saves(void)
{
    const char *path = "/tmp/cblock_damaged_test.cblk";
    static u8 good[4 * 1024 * 1024];
    static u8 bad[4 * 1024 * 1024];
    cb_world world;
    cb_vec3 spawn;
    size_t size;
    int i;

    CHECK(cb_world_init(&world, 7U));
    cb_worldgen_generate(&world);
    CHECK(cb_world_save(&world, cb_vec3_make(1.0f, 40.0f, 1.0f), start_hotbar(), path));
    size = read_whole(path, good, sizeof(good));
    CHECK(size > 36U && size < sizeof(good));
    world.chunks[0].blocks[0] = (u8)CB_BLOCK_BRICK;

    /* Dimensions whose chunk count wraps around to nothing */
    memcpy(bad, good, size);
    put_le32(bad + 12, 0x00100000U);
    put_le32(bad + 20, 0x00100000U);
    write_whole(path, bad, size);
    CHECK(!cb_world_load(&world, &spawn, &g_hotbar, path));
    CHECK(world.chunks[0].blocks[0] == (u8)CB_BLOCK_BRICK);

    /* A spawn point that is not a number */
    memcpy(bad, good, size);
    put_le32(bad + 24, 0x7FC00000U);
    write_whole(path, bad, size);
    CHECK(!cb_world_load(&world, &spawn, &g_hotbar, path));
    CHECK(world.chunks[0].blocks[0] == (u8)CB_BLOCK_BRICK);

    for (i = 0; i < 100; ++i) {
        size_t at = ((size_t)i * 7919U) % size;

        memcpy(bad, good, size);
        bad[(i & 1) ? (at % 36U) : at] ^= (u8)(1U << (i % 8));
        write_whole(path, bad, (i % 3 == 0) ? at : size);
        if (cb_world_load(&world, &spawn, &g_hotbar, path)) {
            CHECK(spawn.x == spawn.x && spawn.y == spawn.y);
        }
    }
    cb_world_destroy(&world);
    remove(path);
}

static cb_bool hotbars_equal(const cb_hotbar *a, const cb_hotbar *b)
{
    return (memcmp(a->blocks, b->blocks, sizeof(a->blocks)) == 0 &&
            a->active == b->active) ? CB_TRUE : CB_FALSE;
}

/* Each world keeps its own hotbar, however it was saved. */
static void test_saved_hotbar(void)
{
    const char *path = "build/test_hotbar.cblk";
    static u8 bytes[4 * 1024 * 1024];
    cb_world world;
    cb_vec3 pos;
    cb_hotbar mine;
    cb_hotbar got;
    cb_bool warned;
    cb_bool saved;
    s32 playing;
    size_t size;
    size_t cut;

    CHECK(cb_world_init(&world, 7U));
    pos = cb_vec3_make(1.0f, 40.0f, 1.0f);
    mine.blocks[0] = (u8)CB_BLOCK_WATER;
    mine.blocks[1] = (u8)CB_BLOCK_GLASS_ASH;
    mine.blocks[2] = (u8)CB_BLOCK_DIRT;
    mine.blocks[3] = (u8)CB_BLOCK_DIRT;
    mine.blocks[4] = (u8)CB_BLOCK_SAND_PLUM;
    mine.active    = 3;

    /* Saving from a menu, then loading the slot */
    playing = 0;
    CHECK(cb_slot_save(&world, pos, &mine, path, 1, &playing));
    CHECK(cb_world_open_slot(&world, path, CB_FALSE, 1U, &pos, &got) == CB_SLOT_LOADED);
    CHECK(hotbars_equal(&got, &mine));

    /* Saving on the way out */
    mine.active = 4;
    warned      = CB_FALSE;
    CHECK(cb_slot_quit(&world, pos, &mine, path, &warned, &saved) && saved);
    CHECK(cb_world_open_slot(&world, path, CB_FALSE, 1U, &pos, &got) == CB_SLOT_LOADED);
    CHECK(hotbars_equal(&got, &mine));

    /* Saves from before the hotbar was kept end after the blocks. They, and
     * any with a hotbar cut short, still load with the starting one. */
    size = read_whole(path, bytes, sizeof(bytes));
    CHECK(size > 36U + CB_SAVE_HOTBAR_BYTES && size < sizeof(bytes));
    for (cut = 1U; cut <= CB_SAVE_HOTBAR_BYTES; ++cut) {
        write_whole(path, bytes, size - cut);
        got = mine;
        CHECK(cb_world_load(&world, &pos, &got, path));
        CHECK(hotbars_equal(&got, start_hotbar()));
    }

    /* Bad slot number, then blocks that cannot be held */
    bytes[size - 6U] = (u8)CB_HOTBAR_SLOTS;
    write_whole(path, bytes, size);
    CHECK(cb_world_load(&world, &pos, &got, path));
    CHECK(hotbars_equal(&got, start_hotbar()));
    bytes[size - 6U] = 0U;
    bytes[size - 1U] = (u8)CB_BLOCK_COUNT;
    write_whole(path, bytes, size);
    CHECK(cb_world_load(&world, &pos, &got, path));
    CHECK(hotbars_equal(&got, start_hotbar()));
    bytes[size - 1U] = (u8)CB_BLOCK_AIR;
    write_whole(path, bytes, size);
    CHECK(cb_world_load(&world, &pos, &got, path));
    CHECK(hotbars_equal(&got, start_hotbar()));

    /* A file that cannot be read leaves the hotbar in play alone */
    write_whole(path, bytes, 50U);
    got = mine;
    CHECK(cb_world_open_slot(&world, path, CB_FALSE, 1U, &pos, &got) == CB_SLOT_UNREADABLE);
    CHECK(hotbars_equal(&got, &mine));

    /* A new world starts afresh */
    CHECK(cb_world_open_slot(&world, path, CB_TRUE, 1U, &pos, &got) == CB_SLOT_CREATED);
    CHECK(hotbars_equal(&got, start_hotbar()));

    remove(path);
    cb_world_destroy(&world);
}

static void put_be32(u8 *at, u32 v)
{
    at[0] = (u8)(v >> 24);
    at[1] = (u8)(v >> 16);
    at[2] = (u8)(v >> 8);
    at[3] = (u8)v;
}

/* A well formed RGBA picture one row high, stored without compression. */
static size_t make_png(u8 *out, u32 width)
{
    static const u8 signature[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    u32 raw = width * 4U + 1U;
    u32 a = 1U;
    u32 b = 0U;
    u32 i;
    u8 *p = out;

    memcpy(p, signature, 8U);
    p += 8;
    put_be32(p, 13U);
    memcpy(p + 4, "IHDR", 4U);
    put_be32(p + 8, width);
    put_be32(p + 12, 1U);
    p[16] = 8; p[17] = 6; p[18] = 0; p[19] = 0; p[20] = 0;
    put_be32(p + 21, 0U); /* checksums of chunks are not read */
    p += 25;
    put_be32(p, raw + 11U);
    memcpy(p + 4, "IDAT", 4U);
    p += 8;
    p[0] = 0x78; p[1] = 0x01; p[2] = 0x01;
    p[3] = (u8)raw; p[4] = (u8)(raw >> 8);
    p[5] = (u8)~raw; p[6] = (u8)(~raw >> 8);
    p += 7;
    for (i = 0U; i < raw; ++i) {
        p[i] = 0;
        a = (a + p[i]) % 65521U;
        b = (b + a) % 65521U;
    }
    p += raw;
    put_be32(p, (b << 16) | a);
    put_be32(p + 4, 0U);
    p += 8;
    put_be32(p, 0U);
    memcpy(p + 4, "IEND", 4U);
    put_be32(p + 8, 0U);
    return (size_t)(p + 12 - out);
}

static void test_damaged_pngs(void)
{
    static u8 good[65536];
    static u8 bad[65536];
    u8 *rgba;
    s32 w;
    s32 h;
    size_t size;
    size_t cut;
    int i;

    size = make_png(good, 16U);
    rgba = NULL;
    CHECK(cb_png_decode(good, size, &w, &h, &rgba));
    CHECK(w == 16 && h == 1);
    free(rgba);

    size = make_png(good, 5000U); /* far larger than any picture the game has */
    rgba = NULL;
    CHECK(!cb_png_decode(good, size, &w, &h, &rgba));

    size = read_whole("assets/textures/atlas.png", good, sizeof(good));
    CHECK(size > 0U && size < sizeof(good));
    for (cut = 0U; cut < size; cut += 97U) {
        u8 *exact = (u8 *)malloc(cut ? cut : 1U); /* so reads past it show */

        memcpy(exact, good, cut);
        rgba = NULL;
        if (cb_png_decode(exact, cut, &w, &h, &rgba)) {
            free(rgba);
        }
        free(exact);
    }
    for (i = 0; i < 500; ++i) {
        memcpy(bad, good, size);
        bad[((size_t)i * 131U) % size] ^= (u8)(1U << (i % 8));
        rgba = NULL;
        if (cb_png_decode(bad, size, &w, &h, &rgba)) {
            free(rgba);
        }
    }
}

/* Make and throw away a world the way play does, so the leak checkers see
 * every path, and count what is left on the graphics side. */
static void test_nothing_left_behind(void)
{
    const char *path = "/tmp/cblock_leak_test.cblk";
    int round;

    CHECK(cb_stub_live_meshes() == 0);
    for (round = 0; round < 3; ++round) {
        cb_world world;
        cb_vec3 spawn;

        CHECK(cb_world_init(&world, 11U + (u32)round));
        cb_worldgen_generate(&world);
        CHECK(cb_world_rebuild_dirty(&world, 0U) == CB_WORLD_CHUNK_COUNT);
        CHECK(cb_stub_live_meshes() > 0);
        CHECK(cb_world_save(&world, cb_vec3_make(1.0f, 40.0f, 1.0f), start_hotbar(), path));
        CHECK(cb_world_load(&world, &spawn, &g_hotbar, path));
        cb_world_set_block(&world, 15, 40, 15, (u8)CB_BLOCK_GLASS);
        cb_world_rebuild_dirty(&world, 0U);
        cb_world_destroy(&world);
        CHECK(cb_stub_live_meshes() == 0);
    }
    remove(path);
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
    test_ui_pad_lost();
    test_held_buttons_are_consumed();
    test_toast_and_slot_save();
    test_card();
    test_picker();
    test_stick_waits_for_centre();
    test_failed_saves_are_reported();
    test_retro_levels();
    test_ui_margins();
    test_far_to_near();
    test_inflate();
    test_shipped_pngs();
    test_synth();
    test_padmap();
    test_padmap_mac();
    test_padmap_focus();
    test_quit_signals();
    test_new_world_seeds();
    test_home();
    test_exit_codes();
    test_damaged_saves();
    test_saved_hotbar();
    test_damaged_pngs();
    test_nothing_left_behind();

    printf("CBLOCK C89 Tests: %d checks, %d failed\n", g_tests_run, g_tests_failed);
    return (g_tests_failed == 0) ? 0 : 1;
}
