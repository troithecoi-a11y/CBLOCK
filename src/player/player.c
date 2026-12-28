#include "platform/audio.h"
#include "platform/input.h"
#include "player/player.h"
#include "world/block.h"

/* Q16.16 fixed-point player physics constants */
#define CB_FIX_HALF_W          ((cb_fix)19661L)   /* 0.30 */
#define CB_FIX_HEIGHT          ((cb_fix)117965L)  /* 1.80 */
#define CB_FIX_EYE_Y           ((cb_fix)106168L)  /* 1.62 */
#define CB_FIX_MOVE_SPEED      ((cb_fix)314573L)  /* 4.80 */
#define CB_FIX_WATER_SPEED     ((cb_fix)182452L)  /* 2.78 */
#define CB_FIX_GRAVITY         ((cb_fix)1835008L) /* 28.0 */
#define CB_FIX_JUMP_VEL        ((cb_fix)550502L)  /* 8.40 */
#define CB_FIX_MAX_FALL        ((cb_fix)2949120L) /* 45.0 */
#define CB_FIX_GROUND_ACCEL    ((cb_fix)2949120L) /* 45.0 */
#define CB_FIX_AIR_ACCEL       ((cb_fix)917504L)  /* 14.0 */
#define CB_FIX_WATER_ACCEL     ((cb_fix)1179648L) /* 18.0 */
#define CB_FIX_GROUND_FRICTION ((cb_fix)786432L)  /* 12.0 */
#define CB_FIX_AIR_DRAG        ((cb_fix)131072L)  /* 2.00 */
#define CB_FIX_WATER_DRAG      ((cb_fix)393216L)  /* 6.00 */
#define CB_FIX_WATER_GRAVITY   ((cb_fix)491520L)  /* 7.50 */
#define CB_FIX_WATER_SWIM_ACC  ((cb_fix)1572864L) /* 24.0 */
#define CB_FIX_WATER_MAX_UP    ((cb_fix)275251L)  /* 4.20 */
#define CB_FIX_WATER_MAX_DOWN  ((cb_fix)-209715L) /* -3.20 */
#define CB_FIX_SKIN_EPS        ((cb_fix)33L)      /* ~0.0005 */

typedef struct cb_faabb {
    cb_fvec3 min;
    cb_fvec3 max;
} cb_faabb;

static void cb_player_mirror_floats(cb_player *p)
{
    p->pos      = cb_fvec3_to_vec3(p->fpos);
    p->prev_pos = cb_fvec3_to_vec3(p->fprev_pos);
    p->vel      = cb_fvec3_to_vec3(p->fvel);
}

static cb_faabb cb_player_get_faabb(cb_fvec3 pos)
{
    cb_faabb box;

    box.min = cb_fvec3_make(pos.x - CB_FIX_HALF_W, pos.y, pos.z - CB_FIX_HALF_W);
    box.max = cb_fvec3_make(pos.x + CB_FIX_HALF_W, pos.y + CB_FIX_HEIGHT, pos.z + CB_FIX_HALF_W);
    return box;
}

static cb_bool cb_faabb_overlaps_block(cb_faabb box, s32 bx, s32 by, s32 bz)
{
    cb_fix x0;
    cb_fix y0;
    cb_fix z0;

    x0 = CB_FIX_FROM_INT(bx);
    y0 = CB_FIX_FROM_INT(by);
    z0 = CB_FIX_FROM_INT(bz);

    return (box.min.x < x0 + CB_FIX_ONE && box.max.x > x0 &&
            box.min.y < y0 + CB_FIX_ONE && box.max.y > y0 &&
            box.min.z < z0 + CB_FIX_ONE && box.max.z > z0) ? CB_TRUE : CB_FALSE;
}

static cb_bool cb_player_overlaps_liquid(const cb_world *world, cb_fvec3 pos)
{
    cb_fix inset;
    s32 min_x;
    s32 max_x;
    s32 min_y;
    s32 max_y;
    s32 min_z;
    s32 max_z;
    s32 x;
    s32 y;
    s32 z;

    if (!world) {
        return CB_FALSE;
    }

    inset = (cb_fix)6554L; /* 0.10 */
    min_x = cb_fix_floor_int(pos.x - CB_FIX_HALF_W);
    max_x = cb_fix_floor_int(pos.x + CB_FIX_HALF_W);
    min_y = cb_fix_floor_int(pos.y + inset);
    max_y = cb_fix_floor_int(pos.y + CB_FIX_HEIGHT - inset);
    min_z = cb_fix_floor_int(pos.z - CB_FIX_HALF_W);
    max_z = cb_fix_floor_int(pos.z + CB_FIX_HALF_W);

    for (y = min_y; y <= max_y; ++y) {
        for (z = min_z; z <= max_z; ++z) {
            for (x = min_x; x <= max_x; ++x) {
                if (cb_block_is_liquid(cb_world_get_block(world, x, y, z))) {
                    return CB_TRUE;
                }
            }
        }
    }
    return CB_FALSE;
}

static void cb_player_move_axis(cb_player *p, const cb_world *world, int axis, cb_fix delta)
{
    cb_faabb box;
    s32 min_x;
    s32 max_x;
    s32 min_y;
    s32 max_y;
    s32 min_z;
    s32 max_z;
    s32 x;
    s32 y;
    s32 z;
    cb_fix world_max_x;
    cb_fix world_max_z;

    if (delta == 0) {
        return;
    }

    if (axis == 0) {
        p->fpos.x += delta;
    } else if (axis == 1) {
        p->fpos.y += delta;
    } else {
        p->fpos.z += delta;
    }

    if (!world) {
        return;
    }

    box   = cb_player_get_faabb(p->fpos);
    min_x = cb_fix_floor_int(box.min.x);
    max_x = cb_fix_floor_int(box.max.x - CB_FIX_SKIN_EPS);
    min_y = cb_fix_floor_int(box.min.y);
    max_y = cb_fix_floor_int(box.max.y - CB_FIX_SKIN_EPS);
    min_z = cb_fix_floor_int(box.min.z);
    max_z = cb_fix_floor_int(box.max.z - CB_FIX_SKIN_EPS);

    for (y = min_y; y <= max_y; ++y) {
        for (z = min_z; z <= max_z; ++z) {
            for (x = min_x; x <= max_x; ++x) {
                if (!cb_block_is_solid(cb_world_get_block(world, x, y, z))) {
                    continue;
                }
                if (!cb_faabb_overlaps_block(cb_player_get_faabb(p->fpos), x, y, z)) {
                    continue;
                }
                if (axis == 1) {
                    if (delta > 0) {
                        p->fpos.y = CB_FIX_FROM_INT(y) - CB_FIX_HEIGHT - CB_FIX_SKIN_EPS;
                    } else {
                        p->fpos.y    = CB_FIX_FROM_INT(y + 1);
                        p->on_ground = CB_TRUE;
                    }
                    p->fvel.y = 0;
                } else if (axis == 0) {
                    if (delta > 0) {
                        p->fpos.x = CB_FIX_FROM_INT(x) - CB_FIX_HALF_W - CB_FIX_SKIN_EPS;
                    } else {
                        p->fpos.x = CB_FIX_FROM_INT(x + 1) + CB_FIX_HALF_W + CB_FIX_SKIN_EPS;
                    }
                    p->fvel.x = 0;
                } else {
                    if (delta > 0) {
                        p->fpos.z = CB_FIX_FROM_INT(z) - CB_FIX_HALF_W - CB_FIX_SKIN_EPS;
                    } else {
                        p->fpos.z = CB_FIX_FROM_INT(z + 1) + CB_FIX_HALF_W + CB_FIX_SKIN_EPS;
                    }
                    p->fvel.z = 0;
                }
            }
        }
    }

    world_max_x = CB_FIX_FROM_INT(CB_WORLD_SIZE_X) - CB_FIX_HALF_W;
    world_max_z = CB_FIX_FROM_INT(CB_WORLD_SIZE_Z) - CB_FIX_HALF_W;

    if (p->fpos.x < CB_FIX_HALF_W) {
        p->fpos.x = CB_FIX_HALF_W;
        p->fvel.x = 0;
    } else if (p->fpos.x > world_max_x) {
        p->fpos.x = world_max_x;
        p->fvel.x = 0;
    }

    if (p->fpos.z < CB_FIX_HALF_W) {
        p->fpos.z = CB_FIX_HALF_W;
        p->fvel.z = 0;
    } else if (p->fpos.z > world_max_z) {
        p->fpos.z = world_max_z;
        p->fvel.z = 0;
    }
}

static cb_bool cb_player_check_ground(const cb_world *world, const cb_player *p)
{
    cb_faabb probe;
    cb_fix eps;
    s32 min_x;
    s32 max_x;
    s32 min_z;
    s32 max_z;
    s32 foot_y;
    s32 x;
    s32 z;

    if (!world || !p || p->fvel.y > 0) {
        return CB_FALSE;
    }

    eps = (cb_fix)66L; /* ~0.001 */
    probe.min = cb_fvec3_make(p->fpos.x - CB_FIX_HALF_W + eps,
                              p->fpos.y - (cb_fix)1311L, /* -0.02 */
                              p->fpos.z - CB_FIX_HALF_W + eps);
    probe.max = cb_fvec3_make(p->fpos.x + CB_FIX_HALF_W - eps,
                              p->fpos.y + (cb_fix)655L,  /* +0.01 */
                              p->fpos.z + CB_FIX_HALF_W - eps);

    min_x  = cb_fix_floor_int(probe.min.x);
    max_x  = cb_fix_floor_int(probe.max.x);
    min_z  = cb_fix_floor_int(probe.min.z);
    max_z  = cb_fix_floor_int(probe.max.z);
    foot_y = cb_fix_floor_int(probe.min.y);

    for (z = min_z; z <= max_z; ++z) {
        for (x = min_x; x <= max_x; ++x) {
            if (cb_block_is_solid(cb_world_get_block(world, x, foot_y, z)) &&
                cb_faabb_overlaps_block(probe, x, foot_y, z)) {
                return CB_TRUE;
            }
        }
    }
    return CB_FALSE;
}

void cb_player_init(cb_player *p, cb_vec3 spawn_pos)
{
    if (!p) {
        return;
    }

    p->fpos        = cb_fvec3_from_vec3(spawn_pos);
    p->fprev_pos   = p->fpos;
    p->fvel        = cb_fvec3_make(0, 0, 0);
    p->on_ground   = CB_FALSE;
    p->in_water    = CB_FALSE;
    p->step_timer  = 0.0f;
    p->active_slot = 0;

    p->hotbar[0] = (u8)CB_BLOCK_STONE;
    p->hotbar[1] = (u8)CB_BLOCK_COBBLESTONE;
    p->hotbar[2] = (u8)CB_BLOCK_PLANKS;
    p->hotbar[3] = (u8)CB_BLOCK_BRICK;
    p->hotbar[4] = (u8)CB_BLOCK_GLASS;

    cb_player_mirror_floats(p);
    cb_camera_init(&p->camera,
                   cb_vec3_make(spawn_pos.x, spawn_pos.y + CB_PLAYER_EYE_Y, spawn_pos.z),
                   0.0f, 0.0f);
}

void cb_player_teleport(cb_player *p, cb_vec3 pos)
{
    if (!p) {
        return;
    }
    p->fpos      = cb_fvec3_from_vec3(pos);
    p->fprev_pos = p->fpos;
    p->fvel      = cb_fvec3_make(0, 0, 0);
    cb_player_mirror_floats(p);
}

void cb_player_look(cb_player *p, f32 dx, f32 dy, f32 sensitivity)
{
    if (!p) {
        return;
    }
    cb_camera_rotate(&p->camera, dx * sensitivity, -dy * sensitivity);
}

void cb_player_tick(cb_player *p, const cb_world *world, f32 dt)
{
    cb_fix fdt;
    cb_fix fyaw;
    cb_fix sy;
    cb_fix cy;
    cb_fvec3 fwd;
    cb_fvec3 right;
    cb_fvec3 wish;

    cb_bool was_in_water;

    if (!p) {
        return;
    }

    was_in_water = p->in_water;
    fdt          = cb_fix_from_f32(dt);
    p->fprev_pos = p->fpos;
    p->in_water  = cb_player_overlaps_liquid(world, p->fpos);
    if (!was_in_water && p->in_water) {
        cb_audio_play(CB_SFX_SPLASH);
    }

    fyaw  = cb_fix_from_f32(p->camera.yaw);
    sy    = cb_fix_sin(fyaw);
    cy    = cb_fix_cos(fyaw);
    fwd   = cb_fvec3_make(sy, 0, -cy);
    right = cb_fvec3_make(cy, 0,  sy);
    wish  = cb_fvec3_make(0, 0, 0);

    if (cb_input_pad_down(CB_PAD_UP)) {
        wish = cb_fvec3_add(wish, fwd);
    }
    if (cb_input_pad_down(CB_PAD_DOWN)) {
        wish = cb_fvec3_sub(wish, fwd);
    }
    if (cb_input_pad_down(CB_PAD_RIGHT)) {
        wish = cb_fvec3_add(wish, right);
    }
    if (cb_input_pad_down(CB_PAD_LEFT)) {
        wish = cb_fvec3_sub(wish, right);
    }

    {
        f32 lx;
        f32 ly;

        cb_input_pad_left_stick(&lx, &ly);
        if (lx != 0.0f) {
            wish = cb_fvec3_add(wish, cb_fvec3_scale(right, cb_fix_from_f32(lx)));
        }
        if (ly != 0.0f) {
            wish = cb_fvec3_add(wish, cb_fvec3_scale(fwd, cb_fix_from_f32(-ly)));
        }
    }

    if (cb_fvec3_length(wish) > 64) {
        cb_fix accel;
        cb_fix max_speed;
        cb_fix horiz_speed;

        wish      = cb_fvec3_normalize(wish);
        accel     = p->in_water ? CB_FIX_WATER_ACCEL
                                : (p->on_ground ? CB_FIX_GROUND_ACCEL : CB_FIX_AIR_ACCEL);
        max_speed = p->in_water ? CB_FIX_WATER_SPEED : CB_FIX_MOVE_SPEED;

        p->fvel.x += cb_fix_mul(cb_fix_mul(wish.x, accel), fdt);
        p->fvel.z += cb_fix_mul(cb_fix_mul(wish.z, accel), fdt);

        horiz_speed = cb_fix_sqrt(cb_fix_mul(p->fvel.x, p->fvel.x) +
                                  cb_fix_mul(p->fvel.z, p->fvel.z));
        if (horiz_speed > max_speed) {
            cb_fix scale;

            scale     = cb_fix_div(max_speed, horiz_speed);
            p->fvel.x = cb_fix_mul(p->fvel.x, scale);
            p->fvel.z = cb_fix_mul(p->fvel.z, scale);
        }
    } else {
        cb_fix drag;
        cb_fix factor;

        drag   = p->in_water ? CB_FIX_WATER_DRAG
                             : (p->on_ground ? CB_FIX_GROUND_FRICTION : CB_FIX_AIR_DRAG);
        factor = CB_FIX_ONE - cb_fix_mul(drag, fdt);
        if (factor < 0) {
            factor = 0;
        }
        p->fvel.x = cb_fix_mul(p->fvel.x, factor);
        p->fvel.z = cb_fix_mul(p->fvel.z, factor);
    }

    if (p->in_water) {
        if (cb_input_pad_down(CB_PAD_CROSS)) {
            p->fvel.y += cb_fix_mul(CB_FIX_WATER_SWIM_ACC, fdt);
            if (p->fvel.y > CB_FIX_WATER_MAX_UP) {
                p->fvel.y = CB_FIX_WATER_MAX_UP;
            }
        } else {
            p->fvel.y -= cb_fix_mul(CB_FIX_WATER_GRAVITY, fdt);
            if (p->fvel.y < CB_FIX_WATER_MAX_DOWN) {
                p->fvel.y = CB_FIX_WATER_MAX_DOWN;
            }
        }
        p->on_ground = CB_FALSE;
    } else {
        if (p->on_ground && cb_input_pad_down(CB_PAD_CROSS)) {
            p->fvel.y    = CB_FIX_JUMP_VEL;
            p->on_ground = CB_FALSE;
            cb_audio_play(CB_SFX_JUMP);
        }

        p->fvel.y -= cb_fix_mul(CB_FIX_GRAVITY, fdt);
        if (p->fvel.y < -CB_FIX_MAX_FALL) {
            p->fvel.y = -CB_FIX_MAX_FALL;
        }
    }

    /* Axis-separated fixed-point AABB collision resolution: Y, then X, then Z */
    p->on_ground = CB_FALSE;
    cb_player_move_axis(p, world, 1, cb_fix_mul(p->fvel.y, fdt));
    cb_player_move_axis(p, world, 0, cb_fix_mul(p->fvel.x, fdt));
    cb_player_move_axis(p, world, 2, cb_fix_mul(p->fvel.z, fdt));

    p->on_ground = cb_player_check_ground(world, p);
    cb_player_mirror_floats(p);

    if (p->on_ground && !p->in_water) {
        f32 spd2;

        spd2 = p->vel.x * p->vel.x + p->vel.z * p->vel.z;
        if (spd2 > 0.6f) {
            p->step_timer += dt;
            if (p->step_timer >= 0.36f) {
                p->step_timer = 0.0f;
                cb_audio_play(CB_SFX_STEP);
            }
        } else {
            p->step_timer = 0.24f;
        }
    } else {
        p->step_timer = 0.0f;
    }
}

void cb_player_sync_camera(cb_player *p, f32 alpha)
{
    cb_fix fa;
    cb_fix ix;
    cb_fix iy;
    cb_fix iz;

    if (!p) {
        return;
    }
    fa = cb_fix_from_f32(alpha);
    ix = p->fprev_pos.x + cb_fix_mul(p->fpos.x - p->fprev_pos.x, fa);
    iy = p->fprev_pos.y + cb_fix_mul(p->fpos.y - p->fprev_pos.y, fa);
    iz = p->fprev_pos.z + cb_fix_mul(p->fpos.z - p->fprev_pos.z, fa);
    p->camera.pos = cb_vec3_make(CB_FIX_TO_F32(ix),
                                 CB_FIX_TO_F32(iy + CB_FIX_EYE_Y),
                                 CB_FIX_TO_F32(iz));
}

cb_aabb cb_player_get_aabb(const cb_player *p)
{
    cb_aabb box;

    if (!p) {
        box.min = cb_vec3_make(0.0f, 0.0f, 0.0f);
        box.max = cb_vec3_make(0.0f, 0.0f, 0.0f);
        return box;
    }

    box.min = cb_vec3_make(p->pos.x - CB_PLAYER_HALF_W,
                           p->pos.y,
                           p->pos.z - CB_PLAYER_HALF_W);
    box.max = cb_vec3_make(p->pos.x + CB_PLAYER_HALF_W,
                           p->pos.y + CB_PLAYER_HEIGHT,
                           p->pos.z + CB_PLAYER_HALF_W);
    return box;
}

cb_bool cb_aabb_overlaps_block(cb_aabb box, s32 bx, s32 by, s32 bz)
{
    f32 x0;
    f32 y0;
    f32 z0;

    x0 = (f32)bx;
    y0 = (f32)by;
    z0 = (f32)bz;

    return (box.min.x < x0 + 1.0f && box.max.x > x0 &&
            box.min.y < y0 + 1.0f && box.max.y > y0 &&
            box.min.z < z0 + 1.0f && box.max.z > z0) ? CB_TRUE : CB_FALSE;
}

cb_raycast_hit cb_player_raycast(const cb_player *p, const cb_world *world)
{
    if (!p || !world) {
        cb_raycast_hit empty;

        empty.hit  = CB_FALSE;
        empty.bx   = 0;
        empty.by   = 0;
        empty.bz   = 0;
        empty.nx   = 0;
        empty.ny   = 0;
        empty.nz   = 0;
        empty.dist = 0.0f;
        return empty;
    }
    return cb_world_raycast(world, p->camera.pos, p->camera.forward, CB_PLAYER_REACH);
}

cb_bool cb_player_break_block(const cb_player *p, cb_world *world, const cb_raycast_hit *hit)
{
    u8 id;

    CB_UNUSED(p);

    if (!world || !hit || !hit->hit) {
        return CB_FALSE;
    }

    id = cb_world_get_block(world, hit->bx, hit->by, hit->bz);
    if (id == (u8)CB_BLOCK_AIR || cb_block_is_unbreakable(id)) {
        return CB_FALSE;
    }

    cb_world_set_block(world, hit->bx, hit->by, hit->bz, (u8)CB_BLOCK_AIR);
    cb_audio_play(CB_SFX_BREAK);
    return CB_TRUE;
}

cb_bool cb_player_place_block(const cb_player *p, cb_world *world, const cb_raycast_hit *hit)
{
    s32 px;
    s32 py;
    s32 pz;
    u8 block_id;
    u8 existing;

    if (!p || !world || !hit || !hit->hit) {
        return CB_FALSE;
    }
    if (p->active_slot < 0 || p->active_slot >= CB_HOTBAR_SLOTS) {
        return CB_FALSE;
    }

    block_id = p->hotbar[p->active_slot];
    if (block_id == (u8)CB_BLOCK_AIR) {
        return CB_FALSE;
    }

    px = hit->bx + hit->nx;
    py = hit->by + hit->ny;
    pz = hit->bz + hit->nz;

    if (!cb_world_in_bounds(px, py, pz)) {
        return CB_FALSE;
    }

    existing = cb_world_get_block(world, px, py, pz);
    if (cb_block_is_solid(existing)) {
        return CB_FALSE;
    }

    if (cb_block_is_solid(block_id) &&
        cb_aabb_overlaps_block(cb_player_get_aabb(p), px, py, pz)) {
        return CB_FALSE;
    }

    cb_world_set_block(world, px, py, pz, block_id);
    cb_audio_play(CB_SFX_PLACE);
    return CB_TRUE;
}

void cb_player_handle_hotbar_input(cb_player *p)
{
    s32 step;

    if (!p) {
        return;
    }

    step = 0;
    if (cb_input_pad_pressed(CB_PAD_L1)) {
        step -= 1;
    }
    if (cb_input_pad_pressed(CB_PAD_R1)) {
        step += 1;
    }
    if (step != 0) {
        s32 next;

        next = (p->active_slot + step) % CB_HOTBAR_SLOTS;
        if (next < 0) {
            next += CB_HOTBAR_SLOTS;
        }
        p->active_slot = next;
        cb_audio_play(CB_SFX_MENU_MOVE);
    }
}

void cb_player_handle_actions(cb_player *p, cb_world *world, cb_raycast_hit *out_hit)
{
    cb_raycast_hit hit;

    if (!p || !world) {
        return;
    }

    cb_player_handle_hotbar_input(p);
    hit = cb_player_raycast(p, world);

    if (hit.hit) {
        if (cb_input_pad_pressed(CB_PAD_R2)) {
            cb_player_break_block(p, world, &hit);
        } else if (cb_input_pad_pressed(CB_PAD_L2)) {
            cb_player_place_block(p, world, &hit);
        }
    }

    if (out_hit) {
        *out_hit = hit;
    }
}
