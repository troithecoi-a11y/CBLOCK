#ifndef CBLOCK_CORE_TYPES_H
#define CBLOCK_CORE_TYPES_H

#include <limits.h>
#include <stddef.h>

/* C89-compatible boolean type */
typedef int cb_bool;
#define CB_FALSE 0
#define CB_TRUE  1

/* Fixed-width integer types for C89 (no <stdint.h>) */
typedef unsigned char  u8;
typedef signed char    s8;
typedef unsigned short u16;
typedef signed short   s16;

#if UINT_MAX == 0xFFFFFFFFU
typedef unsigned int   u32;
typedef signed int     s32;
#else
typedef unsigned long  u32;
typedef signed long    s32;
#endif

typedef float  f32;
typedef double f64;

#define CB_UNUSED(x) ((void)(x))

#endif /* CBLOCK_CORE_TYPES_H */
