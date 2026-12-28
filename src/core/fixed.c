#include <math.h>

#include "core/fixed.h"

#define CB_FIX_SIN_TABLE_SIZE 256

static cb_bool g_sin_table_ready = CB_FALSE;
static cb_fix  g_sin_table[CB_FIX_SIN_TABLE_SIZE];

static u32 cb_fix_abs_u32(cb_fix a)
{
    if (a < 0) {
        return (u32)(-(a + 1)) + 1U;
    }
    return (u32)a;
}

static void cb_fix_init_sin_table(void)
{
    int i;

    if (g_sin_table_ready) {
        return;
    }
    for (i = 0; i < CB_FIX_SIN_TABLE_SIZE; ++i) {
        double angle;

        angle = (2.0 * 3.14159265358979323846 * (double)i) / (double)CB_FIX_SIN_TABLE_SIZE;
        g_sin_table[i] = cb_fix_from_f32((f32)sin(angle));
    }
    g_sin_table_ready = CB_TRUE;
}

cb_fix cb_fix_from_f32(f32 f)
{
    double scaled;

    scaled = (double)f * 65536.0;
    if (scaled >= 0.0) {
        return (cb_fix)(scaled + 0.5);
    }
    return (cb_fix)(scaled - 0.5);
}

s32 cb_fix_floor_int(cb_fix x)
{
    if (x >= 0) {
        return (s32)((u32)x >> CB_FIX_SHIFT);
    }
    /* Arithmetic floor for negative Q16.16 without relying on signed right-shift */
    {
        u32 ux;
        u32 q;
        u32 r;

        ux = cb_fix_abs_u32(x);
        q  = ux >> CB_FIX_SHIFT;
        r  = ux & 0xFFFFU;
        return -(s32)(q + (r != 0U ? 1U : 0U));
    }
}

cb_fix cb_fix_floor(cb_fix x)
{
    return CB_FIX_FROM_INT(cb_fix_floor_int(x));
}

cb_fix cb_fix_abs(cb_fix x)
{
    return (x < 0) ? -x : x;
}

cb_fix cb_fix_mul(cb_fix a, cb_fix b)
{
    cb_bool neg;
    u32 ua;
    u32 ub;
    u32 ah;
    u32 al;
    u32 bh;
    u32 bl;
    u32 res;

    neg = ((a < 0) != (b < 0)) ? CB_TRUE : CB_FALSE;
    ua  = cb_fix_abs_u32(a);
    ub  = cb_fix_abs_u32(b);

    ah  = ua >> 16;
    al  = ua & 0xFFFFU;
    bh  = ub >> 16;
    bl  = ub & 0xFFFFU;

    res = ((ah * bh) << 16) + (ah * bl) + (al * bh) + ((al * bl) >> 16);
    return neg ? -(cb_fix)res : (cb_fix)res;
}

cb_fix cb_fix_div(cb_fix a, cb_fix b)
{
    cb_bool neg;
    u32 ua;
    u32 ub;
    u32 q_int;
    u32 rem;
    u32 q_frac;
    u32 res;
    int i;

    if (b == 0) {
        return 0;
    }

    neg = ((a < 0) != (b < 0)) ? CB_TRUE : CB_FALSE;
    ua  = cb_fix_abs_u32(a);
    ub  = cb_fix_abs_u32(b);

    q_int  = ua / ub;
    rem    = ua % ub;
    q_frac = 0U;

    for (i = 0; i < 16; ++i) {
        u32 carry;

        carry   = (rem >> 31) & 1U;
        rem   <<= 1;
        q_frac <<= 1;
        if (carry || rem >= ub) {
            rem    -= ub;
            q_frac |= 1U;
        }
    }

    res = (q_int << 16) | q_frac;
    return neg ? -(cb_fix)res : (cb_fix)res;
}

cb_fix cb_fix_sqrt(cb_fix x)
{
    u32 hi;
    u32 lo;
    u32 rem;
    u32 root;
    int i;

    if (x <= 0) {
        return 0;
    }

    /* Compute floor(sqrt(x * 65536)) via 24-step digit-by-digit binary sqrt on 48-bit (x << 16) */
    hi   = (u32)x >> 16;
    lo   = ((u32)x & 0xFFFFU) << 16;
    rem  = 0U;
    root = 0U;

    for (i = 0; i < 24; ++i) {
        u32 top2;
        u32 trial;

        if (i < 8) {
            top2 = (hi >> (14 - i * 2)) & 3U;
        } else {
            top2 = (lo >> (30 - (i - 8) * 2)) & 3U;
        }

        rem   = (rem << 2) | top2;
        trial = (root << 2) | 1U;
        root <<= 1;
        if (rem >= trial) {
            rem  -= trial;
            root |= 1U;
        }
    }

    return (cb_fix)root;
}

cb_fix cb_fix_sin(cb_fix radians)
{
    cb_fix norm;
    cb_fix scaled;
    s32 idx;
    cb_fix frac;
    cb_fix s0;
    cb_fix s1;

    cb_fix_init_sin_table();

    /* Wrap radians into [0, 2*PI) */
    norm = radians % CB_FIX_TWO_PI;
    if (norm < 0) {
        norm += CB_FIX_TWO_PI;
    }

    /* Map [0, 2*PI) to [0, 256) in Q16.16 */
    scaled = cb_fix_div(norm, CB_FIX_TWO_PI);
    scaled = scaled * CB_FIX_SIN_TABLE_SIZE;

    idx  = cb_fix_floor_int(scaled) & (CB_FIX_SIN_TABLE_SIZE - 1);
    frac = scaled - CB_FIX_FROM_INT(cb_fix_floor_int(scaled));
    s0   = g_sin_table[idx];
    s1   = g_sin_table[(idx + 1) & (CB_FIX_SIN_TABLE_SIZE - 1)];
    return s0 + cb_fix_mul(s1 - s0, frac);
}

cb_fix cb_fix_cos(cb_fix radians)
{
    return cb_fix_sin(radians + (CB_FIX_PI / 2));
}

/* Fixed-point 3D vector operations */

cb_fvec3 cb_fvec3_make(cb_fix x, cb_fix y, cb_fix z)
{
    cb_fvec3 r;

    r.x = x;
    r.y = y;
    r.z = z;
    return r;
}

cb_fvec3 cb_fvec3_from_vec3(cb_vec3 v)
{
    return cb_fvec3_make(cb_fix_from_f32(v.x),
                         cb_fix_from_f32(v.y),
                         cb_fix_from_f32(v.z));
}

cb_vec3 cb_fvec3_to_vec3(cb_fvec3 v)
{
    return cb_vec3_make(CB_FIX_TO_F32(v.x),
                        CB_FIX_TO_F32(v.y),
                        CB_FIX_TO_F32(v.z));
}

cb_fvec3 cb_fvec3_add(cb_fvec3 a, cb_fvec3 b)
{
    return cb_fvec3_make(a.x + b.x, a.y + b.y, a.z + b.z);
}

cb_fvec3 cb_fvec3_sub(cb_fvec3 a, cb_fvec3 b)
{
    return cb_fvec3_make(a.x - b.x, a.y - b.y, a.z - b.z);
}

cb_fvec3 cb_fvec3_scale(cb_fvec3 v, cb_fix s)
{
    return cb_fvec3_make(cb_fix_mul(v.x, s),
                         cb_fix_mul(v.y, s),
                         cb_fix_mul(v.z, s));
}

cb_fix cb_fvec3_dot(cb_fvec3 a, cb_fvec3 b)
{
    return cb_fix_mul(a.x, b.x) + cb_fix_mul(a.y, b.y) + cb_fix_mul(a.z, b.z);
}

cb_fix cb_fvec3_length(cb_fvec3 v)
{
    return cb_fix_sqrt(cb_fvec3_dot(v, v));
}

cb_fvec3 cb_fvec3_normalize(cb_fvec3 v)
{
    cb_fix len;

    len = cb_fvec3_length(v);
    if (len > 4) {
        return cb_fvec3_make(cb_fix_div(v.x, len),
                             cb_fix_div(v.y, len),
                             cb_fix_div(v.z, len));
    }
    return cb_fvec3_make(0, 0, 0);
}
