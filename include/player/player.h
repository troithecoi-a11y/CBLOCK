#ifndef CBLOCK_PLAYER_PLAYER_H
#define CBLOCK_PLAYER_PLAYER_H

#include "core/fixed.h"
#include "core/math.h"
#include "core/types.h"
#include "gfx/camera.h"
#include "gfx/hud.h"
#include "world/raycast.h"
#include "world/world.h"

#define CB_PLAYER_HALF_W     0.3f
#define CB_PLAYER_HEIGHT     1.8f
#define CB_PLAYER_EYE_Y      1.62f
#define CB_PLAYER_MOVE_SPEED 4.8f
#define CB_PLAYER_REACH      5.0f

typedef struct cb_aabb {
    cb_vec3 min;
    cb_vec3 max;
} cb_aabb;

typedef struct cb_player {
    cb_fvec3  fpos;      /* Authoritative Q16.16 fixed-point position */
    cb_fvec3  fprev_pos; /* Previous tick Q16.16 position for interpolation */
    cb_fvec3  fvel;      /* Authoritative Q16.16 velocity */
    cb_vec3   pos;       /* Mirrored float position for HUD/save/camera */
    cb_vec3   prev_pos;
    cb_vec3   vel;
    cb_camera camera;
    cb_bool   on_ground;
    cb_bool   in_water;
    f32       step_timer;
    u8        hotbar[CB_HOTBAR_SLOTS];
    s32       active_slot;
} cb_player;

void           cb_player_init(cb_player *p, cb_vec3 spawn_pos);
void           cb_player_teleport(cb_player *p, cb_vec3 pos);
void           cb_player_look(cb_player *p, f32 dx, f32 dy, f32 sensitivity);
void    cb_player_tick(cb_player *p, const cb_world *world, f32 dt);
void    cb_player_sync_camera(cb_player *p, f32 alpha);

cb_aabb        cb_player_get_aabb(const cb_player *p);
cb_bool        cb_aabb_overlaps_block(cb_aabb box, s32 bx, s32 by, s32 bz);

cb_raycast_hit cb_player_raycast(const cb_player *p, const cb_world *world);
cb_bool        cb_player_break_block(const cb_player *p, cb_world *world, const cb_raycast_hit *hit);
cb_bool        cb_player_place_block(const cb_player *p, cb_world *world, const cb_raycast_hit *hit);
void           cb_player_handle_hotbar_input(cb_player *p);
void           cb_player_handle_actions(cb_player *p, cb_world *world, cb_raycast_hit *out_hit);

#endif /* CBLOCK_PLAYER_PLAYER_H */
