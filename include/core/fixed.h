#ifndef CBLOCK_CORE_FIXED_H
#define CBLOCK_CORE_FIXED_H

#include "core/math.h"
#include "core/types.h"

/* Q16.16 signed fixed-point scalar (strict C89, 32-bit, no long long). */
typedef s32 cb_fix;

#define CB_FIX_SHIFT  16
#define CB_FIX_ONE    ((cb_fix)65536L)
#define CB_FIX_HALF   ((cb_fix)32768L)
#define CB_FIX_PI     ((cb_fix)205887L)  /* 3.14159265 * 65536 */
#define CB_FIX_TWO_PI ((cb_fix)411775L)  /* 6.28318531 * 65536 */

#define CB_FIX_FROM_INT(i) ((cb_fix)((s32)(i) * CB_FIX_ONE))
#define CB_FIX_TO_INT(x)   ((s32)cb_fix_floor_int(x))
#define CB_FIX_FROM_F32(f) cb_fix_from_f32(f)
#define CB_FIX_TO_F32(x)   ((f32)(x) * (1.0f / 65536.0f))

typedef struct cb_fvec3 {
    cb_fix x;
    cb_fix y;
    cb_fix z;
} cb_fvec3;

/* Conversions & scalar ops */
cb_fix   cb_fix_from_f32(f32 f);
s32      cb_fix_floor_int(cb_fix x);
cb_fix   cb_fix_floor(cb_fix x);
cb_fix   cb_fix_abs(cb_fix x);
cb_fix   cb_fix_mul(cb_fix a, cb_fix b);
cb_fix   cb_fix_div(cb_fix a, cb_fix b);
cb_fix   cb_fix_sqrt(cb_fix x);
cb_fix   cb_fix_sin(cb_fix radians);
cb_fix   cb_fix_cos(cb_fix radians);

/* Fixed-point 3D vector ops */
cb_fvec3 cb_fvec3_make(cb_fix x, cb_fix y, cb_fix z);
cb_fvec3 cb_fvec3_from_vec3(cb_vec3 v);
cb_vec3  cb_fvec3_to_vec3(cb_fvec3 v);
cb_fvec3 cb_fvec3_add(cb_fvec3 a, cb_fvec3 b);
cb_fvec3 cb_fvec3_sub(cb_fvec3 a, cb_fvec3 b);
cb_fvec3 cb_fvec3_scale(cb_fvec3 v, cb_fix s);
cb_fix   cb_fvec3_dot(cb_fvec3 a, cb_fvec3 b);
cb_fix   cb_fvec3_length(cb_fvec3 v);
cb_fvec3 cb_fvec3_normalize(cb_fvec3 v);

#endif /* CBLOCK_CORE_FIXED_H */
