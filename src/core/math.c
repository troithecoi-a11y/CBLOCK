#include <math.h>
#include "core/math.h"

#define CB_EPSILON 1e-6f

cb_vec2 cb_vec2_make(f32 x, f32 y)
{
    cb_vec2 r;
    r.x = x;
    r.y = y;
    return r;
}

cb_vec3 cb_vec3_make(f32 x, f32 y, f32 z)
{
    cb_vec3 r;
    r.x = x;
    r.y = y;
    r.z = z;
    return r;
}

cb_vec4 cb_vec4_make(f32 x, f32 y, f32 z, f32 w)
{
    cb_vec4 r;
    r.x = x;
    r.y = y;
    r.z = z;
    r.w = w;
    return r;
}

/* vec2 operations */

cb_vec2 cb_vec2_add(cb_vec2 a, cb_vec2 b)
{
    return cb_vec2_make(a.x + b.x, a.y + b.y);
}

cb_vec2 cb_vec2_sub(cb_vec2 a, cb_vec2 b)
{
    return cb_vec2_make(a.x - b.x, a.y - b.y);
}

cb_vec2 cb_vec2_scale(cb_vec2 v, f32 s)
{
    return cb_vec2_make(v.x * s, v.y * s);
}

f32 cb_vec2_dot(cb_vec2 a, cb_vec2 b)
{
    return a.x * b.x + a.y * b.y;
}

f32 cb_vec2_length(cb_vec2 v)
{
    return (f32)sqrt((double)cb_vec2_dot(v, v));
}

cb_vec2 cb_vec2_normalize(cb_vec2 v)
{
    f32 len;

    len = cb_vec2_length(v);
    if (len > CB_EPSILON) {
        return cb_vec2_scale(v, 1.0f / len);
    }
    return cb_vec2_make(0.0f, 0.0f);
}

/* vec3 operations */

cb_vec3 cb_vec3_add(cb_vec3 a, cb_vec3 b)
{
    return cb_vec3_make(a.x + b.x, a.y + b.y, a.z + b.z);
}

cb_vec3 cb_vec3_sub(cb_vec3 a, cb_vec3 b)
{
    return cb_vec3_make(a.x - b.x, a.y - b.y, a.z - b.z);
}

cb_vec3 cb_vec3_scale(cb_vec3 v, f32 s)
{
    return cb_vec3_make(v.x * s, v.y * s, v.z * s);
}

f32 cb_vec3_dot(cb_vec3 a, cb_vec3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

cb_vec3 cb_vec3_cross(cb_vec3 a, cb_vec3 b)
{
    return cb_vec3_make(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    );
}

f32 cb_vec3_length(cb_vec3 v)
{
    return (f32)sqrt((double)cb_vec3_dot(v, v));
}

cb_vec3 cb_vec3_normalize(cb_vec3 v)
{
    f32 len;

    len = cb_vec3_length(v);
    if (len > CB_EPSILON) {
        return cb_vec3_scale(v, 1.0f / len);
    }
    return cb_vec3_make(0.0f, 0.0f, 0.0f);
}

/* vec4 operations */

cb_vec4 cb_vec4_add(cb_vec4 a, cb_vec4 b)
{
    return cb_vec4_make(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
}

cb_vec4 cb_vec4_sub(cb_vec4 a, cb_vec4 b)
{
    return cb_vec4_make(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w);
}

cb_vec4 cb_vec4_scale(cb_vec4 v, f32 s)
{
    return cb_vec4_make(v.x * s, v.y * s, v.z * s, v.w * s);
}

f32 cb_vec4_dot(cb_vec4 a, cb_vec4 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

/* mat4 operations */

static cb_mat4 cb_mat4_zero(void)
{
    cb_mat4 r;
    int i;

    for (i = 0; i < 16; ++i) {
        r.m[i] = 0.0f;
    }
    return r;
}

cb_mat4 cb_mat4_identity(void)
{
    cb_mat4 r;

    r = cb_mat4_zero();
    r.m[0]  = 1.0f;
    r.m[5]  = 1.0f;
    r.m[10] = 1.0f;
    r.m[15] = 1.0f;
    return r;
}

cb_mat4 cb_mat4_mul(cb_mat4 a, cb_mat4 b)
{
    cb_mat4 r;
    int col;
    int row;
    int k;
    f32 sum;

    for (col = 0; col < 4; ++col) {
        for (row = 0; row < 4; ++row) {
            sum = 0.0f;
            for (k = 0; k < 4; ++k) {
                sum += a.m[k * 4 + row] * b.m[col * 4 + k];
            }
            r.m[col * 4 + row] = sum;
        }
    }
    return r;
}

cb_mat4 cb_mat4_translate(cb_vec3 t)
{
    cb_mat4 r;

    r = cb_mat4_identity();
    r.m[12] = t.x;
    r.m[13] = t.y;
    r.m[14] = t.z;
    return r;
}

cb_mat4 cb_mat4_rotate_x(f32 radians)
{
    cb_mat4 r;
    f32 c;
    f32 s;

    c = (f32)cos((double)radians);
    s = (f32)sin((double)radians);
    r = cb_mat4_identity();
    r.m[5]  =  c;
    r.m[6]  =  s;
    r.m[9]  = -s;
    r.m[10] =  c;
    return r;
}

cb_mat4 cb_mat4_rotate_y(f32 radians)
{
    cb_mat4 r;
    f32 c;
    f32 s;

    c = (f32)cos((double)radians);
    s = (f32)sin((double)radians);
    r = cb_mat4_identity();
    r.m[0]  =  c;
    r.m[2]  = -s;
    r.m[8]  =  s;
    r.m[10] =  c;
    return r;
}

cb_mat4 cb_mat4_rotate_z(f32 radians)
{
    cb_mat4 r;
    f32 c;
    f32 s;

    c = (f32)cos((double)radians);
    s = (f32)sin((double)radians);
    r = cb_mat4_identity();
    r.m[0] =  c;
    r.m[1] =  s;
    r.m[4] = -s;
    r.m[5] =  c;
    return r;
}

cb_mat4 cb_mat4_rotate(f32 radians, cb_vec3 axis)
{
    cb_mat4 r;
    cb_vec3 a;
    f32 c;
    f32 s;
    f32 t;

    a = cb_vec3_normalize(axis);
    c = (f32)cos((double)radians);
    s = (f32)sin((double)radians);
    t = 1.0f - c;

    r = cb_mat4_identity();
    r.m[0]  = t * a.x * a.x + c;
    r.m[1]  = t * a.x * a.y + s * a.z;
    r.m[2]  = t * a.x * a.z - s * a.y;

    r.m[4]  = t * a.x * a.y - s * a.z;
    r.m[5]  = t * a.y * a.y + c;
    r.m[6]  = t * a.y * a.z + s * a.x;

    r.m[8]  = t * a.x * a.z + s * a.y;
    r.m[9]  = t * a.y * a.z - s * a.x;
    r.m[10] = t * a.z * a.z + c;
    return r;
}

cb_mat4 cb_mat4_perspective(f32 fov_radians, f32 aspect, f32 near_z, f32 far_z)
{
    cb_mat4 r;
    f32 f;
    f32 nf;

    r = cb_mat4_zero();
    f = 1.0f / (f32)tan((double)fov_radians * 0.5);
    nf = 1.0f / (near_z - far_z);

    r.m[0]  = f / aspect;
    r.m[5]  = f;
    r.m[10] = (far_z + near_z) * nf;
    r.m[11] = -1.0f;
    r.m[14] = (2.0f * far_z * near_z) * nf;
    return r;
}

cb_mat4 cb_mat4_ortho(f32 left, f32 right, f32 bottom, f32 top, f32 near_z, f32 far_z)
{
    cb_mat4 r;

    r = cb_mat4_identity();
    r.m[0]  =  2.0f / (right - left);
    r.m[5]  =  2.0f / (top - bottom);
    r.m[10] = -2.0f / (far_z - near_z);
    r.m[12] = -(right + left) / (right - left);
    r.m[13] = -(top + bottom) / (top - bottom);
    r.m[14] = -(far_z + near_z) / (far_z - near_z);
    return r;
}

cb_mat4 cb_mat4_look_at(cb_vec3 eye, cb_vec3 target, cb_vec3 up)
{
    cb_mat4 r;
    cb_vec3 f;
    cb_vec3 s;
    cb_vec3 u;

    f = cb_vec3_normalize(cb_vec3_sub(target, eye));
    s = cb_vec3_normalize(cb_vec3_cross(f, up));
    u = cb_vec3_cross(s, f);

    r = cb_mat4_identity();
    r.m[0]  =  s.x;
    r.m[1]  =  u.x;
    r.m[2]  = -f.x;

    r.m[4]  =  s.y;
    r.m[5]  =  u.y;
    r.m[6]  = -f.y;

    r.m[8]  =  s.z;
    r.m[9]  =  u.z;
    r.m[10] = -f.z;

    r.m[12] = -cb_vec3_dot(s, eye);
    r.m[13] = -cb_vec3_dot(u, eye);
    r.m[14] =  cb_vec3_dot(f, eye);
    return r;
}

/* Deterministic 32-bit PRNG (xorshift32) */

void cb_rand_seed(cb_rng *rng, u32 seed)
{
    rng->state = (seed != 0U) ? seed : 0x6D2B79F5U;
}

u32 cb_rand_u32(cb_rng *rng)
{
    u32 x;

    x = rng->state;
    if (x == 0U) {
        x = 0x6D2B79F5U;
    }
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng->state = x;
    return x;
}

f32 cb_rand_f32(cb_rng *rng)
{
    return (f32)(cb_rand_u32(rng) >> 8) * (1.0f / 16777216.0f);
}

/* Seeded 2D/3D Improved Perlin noise and fBm */

static f32 cb_fade(f32 t)
{
    return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
}

static f32 cb_lerp(f32 t, f32 a, f32 b)
{
    return a + t * (b - a);
}

static f32 cb_grad2(u8 hash, f32 x, f32 y)
{
    int h;
    f32 u;
    f32 v;

    h = (int)(hash & 7U);
    u = (h < 4) ? x : y;
    v = (h < 4) ? y : x;
    return ((h & 1) ? -u : u) + ((h & 2) ? -2.0f * v : 2.0f * v);
}

static f32 cb_grad3(u8 hash, f32 x, f32 y, f32 z)
{
    int h;
    f32 u;
    f32 v;

    h = (int)(hash & 15U);
    u = (h < 8) ? x : y;
    v = (h < 4) ? y : ((h == 12 || h == 14) ? x : z);
    return ((h & 1) ? -u : u) + ((h & 2) ? -v : v);
}

void cb_noise_init(cb_noise *n, u32 seed)
{
    cb_rng rng;
    u8 p[256];
    int i;
    int j;
    u8 tmp;

    cb_rand_seed(&rng, seed);
    for (i = 0; i < 256; ++i) {
        p[i] = (u8)i;
    }
    for (i = 255; i > 0; --i) {
        j = (int)(cb_rand_u32(&rng) % (u32)(i + 1));
        tmp = p[i];
        p[i] = p[j];
        p[j] = tmp;
    }
    for (i = 0; i < 256; ++i) {
        n->perm[i] = p[i];
        n->perm[i + 256] = p[i];
    }
}

f32 cb_noise_2d(const cb_noise *n, f32 x, f32 y)
{
    int xi;
    int yi;
    f32 xf;
    f32 yf;
    f32 u;
    f32 v;
    int aa;
    int ab;
    int ba;
    int bb;
    f32 x1;
    f32 x2;

    xi = (int)floor((double)x);
    yi = (int)floor((double)y);
    xf = x - (f32)xi;
    yf = y - (f32)yi;
    xi &= 255;
    yi &= 255;

    u = cb_fade(xf);
    v = cb_fade(yf);

    aa = n->perm[n->perm[xi] + yi];
    ab = n->perm[n->perm[xi] + yi + 1];
    ba = n->perm[n->perm[xi + 1] + yi];
    bb = n->perm[n->perm[xi + 1] + yi + 1];

    x1 = cb_lerp(u, cb_grad2((u8)aa, xf, yf), cb_grad2((u8)ba, xf - 1.0f, yf));
    x2 = cb_lerp(u, cb_grad2((u8)ab, xf, yf - 1.0f), cb_grad2((u8)bb, xf - 1.0f, yf - 1.0f));
    return cb_lerp(v, x1, x2) * 0.45f;
}

f32 cb_noise_3d(const cb_noise *n, f32 x, f32 y, f32 z)
{
    int xi;
    int yi;
    int zi;
    f32 xf;
    f32 yf;
    f32 zf;
    f32 u;
    f32 v;
    f32 w;
    int a;
    int aa;
    int ab;
    int b;
    int ba;
    int bb;
    f32 x1;
    f32 x2;
    f32 y1;
    f32 y2;

    xi = (int)floor((double)x);
    yi = (int)floor((double)y);
    zi = (int)floor((double)z);
    xf = x - (f32)xi;
    yf = y - (f32)yi;
    zf = z - (f32)zi;
    xi &= 255;
    yi &= 255;
    zi &= 255;

    u = cb_fade(xf);
    v = cb_fade(yf);
    w = cb_fade(zf);

    a  = n->perm[xi] + yi;
    aa = n->perm[a] + zi;
    ab = n->perm[a + 1] + zi;
    b  = n->perm[xi + 1] + yi;
    ba = n->perm[b] + zi;
    bb = n->perm[b + 1] + zi;

    x1 = cb_lerp(u, cb_grad3(n->perm[aa], xf, yf, zf),
                    cb_grad3(n->perm[ba], xf - 1.0f, yf, zf));
    x2 = cb_lerp(u, cb_grad3(n->perm[ab], xf, yf - 1.0f, zf),
                    cb_grad3(n->perm[bb], xf - 1.0f, yf - 1.0f, zf));
    y1 = cb_lerp(v, x1, x2);

    x1 = cb_lerp(u, cb_grad3(n->perm[aa + 1], xf, yf, zf - 1.0f),
                    cb_grad3(n->perm[ba + 1], xf - 1.0f, yf, zf - 1.0f));
    x2 = cb_lerp(u, cb_grad3(n->perm[ab + 1], xf, yf - 1.0f, zf - 1.0f),
                    cb_grad3(n->perm[bb + 1], xf - 1.0f, yf - 1.0f, zf - 1.0f));
    y2 = cb_lerp(v, x1, x2);

    return cb_lerp(w, y1, y2);
}

f32 cb_noise_fbm_2d(const cb_noise *n, f32 x, f32 y, int octaves, f32 lacunarity, f32 gain)
{
    f32 sum;
    f32 amp;
    f32 freq;
    f32 norm;
    int i;

    sum  = 0.0f;
    amp  = 1.0f;
    freq = 1.0f;
    norm = 0.0f;
    for (i = 0; i < octaves; ++i) {
        sum  += cb_noise_2d(n, x * freq, y * freq) * amp;
        norm += amp;
        freq *= lacunarity;
        amp  *= gain;
    }
    return (norm > CB_EPSILON) ? (sum / norm) : 0.0f;
}

f32 cb_noise_fbm_3d(const cb_noise *n, f32 x, f32 y, f32 z, int octaves, f32 lacunarity, f32 gain)
{
    f32 sum;
    f32 amp;
    f32 freq;
    f32 norm;
    int i;

    sum  = 0.0f;
    amp  = 1.0f;
    freq = 1.0f;
    norm = 0.0f;
    for (i = 0; i < octaves; ++i) {
        sum  += cb_noise_3d(n, x * freq, y * freq, z * freq) * amp;
        norm += amp;
        freq *= lacunarity;
        amp  *= gain;
    }
    return (norm > CB_EPSILON) ? (sum / norm) : 0.0f;
}
