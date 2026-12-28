#ifndef CBLOCK_CORE_MATH_H
#define CBLOCK_CORE_MATH_H

#include "core/types.h"

#define CB_PI 3.14159265358979323846f
#define CB_DEG2RAD(deg) ((deg) * (CB_PI / 180.0f))
#define CB_RAD2DEG(rad) ((rad) * (180.0f / CB_PI))

typedef struct cb_vec2 {
    f32 x;
    f32 y;
} cb_vec2;

typedef struct cb_vec3 {
    f32 x;
    f32 y;
    f32 z;
} cb_vec3;

typedef struct cb_vec4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} cb_vec4;

/* Column-major 4x4 matrix (OpenGL layout): element (row, col) = m[col * 4 + row] */
typedef struct cb_mat4 {
    f32 m[16];
} cb_mat4;

/* Constructors */
cb_vec2 cb_vec2_make(f32 x, f32 y);
cb_vec3 cb_vec3_make(f32 x, f32 y, f32 z);
cb_vec4 cb_vec4_make(f32 x, f32 y, f32 z, f32 w);

/* vec2 operations */
cb_vec2 cb_vec2_add(cb_vec2 a, cb_vec2 b);
cb_vec2 cb_vec2_sub(cb_vec2 a, cb_vec2 b);
cb_vec2 cb_vec2_scale(cb_vec2 v, f32 s);
f32     cb_vec2_dot(cb_vec2 a, cb_vec2 b);
f32     cb_vec2_length(cb_vec2 v);
cb_vec2 cb_vec2_normalize(cb_vec2 v);

/* vec3 operations */
cb_vec3 cb_vec3_add(cb_vec3 a, cb_vec3 b);
cb_vec3 cb_vec3_sub(cb_vec3 a, cb_vec3 b);
cb_vec3 cb_vec3_scale(cb_vec3 v, f32 s);
f32     cb_vec3_dot(cb_vec3 a, cb_vec3 b);
cb_vec3 cb_vec3_cross(cb_vec3 a, cb_vec3 b);
f32     cb_vec3_length(cb_vec3 v);
cb_vec3 cb_vec3_normalize(cb_vec3 v);

/* vec4 operations */
cb_vec4 cb_vec4_add(cb_vec4 a, cb_vec4 b);
cb_vec4 cb_vec4_sub(cb_vec4 a, cb_vec4 b);
cb_vec4 cb_vec4_scale(cb_vec4 v, f32 s);
f32     cb_vec4_dot(cb_vec4 a, cb_vec4 b);

/* mat4 operations (column-major, right-handed) */
cb_mat4 cb_mat4_identity(void);
cb_mat4 cb_mat4_mul(cb_mat4 a, cb_mat4 b);
cb_mat4 cb_mat4_translate(cb_vec3 t);
cb_mat4 cb_mat4_rotate_x(f32 radians);
cb_mat4 cb_mat4_rotate_y(f32 radians);
cb_mat4 cb_mat4_rotate_z(f32 radians);
cb_mat4 cb_mat4_rotate(f32 radians, cb_vec3 axis);
cb_mat4 cb_mat4_perspective(f32 fov_radians, f32 aspect, f32 near_z, f32 far_z);
cb_mat4 cb_mat4_ortho(f32 left, f32 right, f32 bottom, f32 top, f32 near_z, f32 far_z);
cb_mat4 cb_mat4_look_at(cb_vec3 eye, cb_vec3 target, cb_vec3 up);

/* Deterministic 32-bit PRNG (xorshift32) */
typedef struct cb_rng {
    u32 state;
} cb_rng;

void cb_rand_seed(cb_rng *rng, u32 seed);
u32  cb_rand_u32(cb_rng *rng);
f32  cb_rand_f32(cb_rng *rng);

/* Seeded 2D/3D Improved Perlin noise and fBm */
typedef struct cb_noise {
    u8 perm[512];
} cb_noise;

void cb_noise_init(cb_noise *n, u32 seed);
f32  cb_noise_2d(const cb_noise *n, f32 x, f32 y);
f32  cb_noise_3d(const cb_noise *n, f32 x, f32 y, f32 z);
f32  cb_noise_fbm_2d(const cb_noise *n, f32 x, f32 y, int octaves, f32 lacunarity, f32 gain);
f32  cb_noise_fbm_3d(const cb_noise *n, f32 x, f32 y, f32 z, int octaves, f32 lacunarity, f32 gain);

#endif /* CBLOCK_CORE_MATH_H */
