/*
 * urp_blend_math.h  –  8-bit blending arithmetic shared by urp_cgx_blend.c
 * (URP_PREF_FULL_ARGB_BLEND) and urp_argb_blend.c.
 */

#ifndef URP_BLEND_MATH_H
#define URP_BLEND_MATH_H

#include <exec/types.h>
#include "compilers.h"   /* INLINE */

/* 16x16->32 unsigned product: always mulu.w, much faster than the 32-bit
 * mulu.l/muls.l on 68020/030. Writing it with UWORD casts isn't enough: once
 * gcc knows that the values are small it drops the casts, and uses muls.l.
 *
 * URP_DIVUW: n / d with divu.w; the quotient must fit in 16 bits. */
#if defined(__GNUC__) && defined(__mc68000__)
INLINE ULONG URP_MULUW(ULONG a, UWORD b)
{
    __asm__ ("mulu.w %2,%0" : "=d" (a) : "0" (a), "dm" (b) : "cc");
    return a;
}
INLINE UWORD URP_DIVUW(ULONG n, UWORD d)
{
    __asm__ ("divu.w %2,%0" : "=d" (n) : "0" (n), "dm" (d) : "cc");
    return (UWORD)n;   /* high word: remainder */
}
#else
#define URP_MULUW(a, b)  ((ULONG)(UWORD)(a) * (ULONG)(UWORD)(b))
#define URP_DIVUW(n, d)  ((UWORD)((ULONG)(n) / (UWORD)(d)))
#endif

/* Exact rounded t/255 for t in 0..255*255, with shifts only. */
INLINE ULONG URP_DIV255(ULONG t)
{
    t += 128;
    return (t + (t >> 8)) >> 8;
}

/* Premultiplied source component s over the opaque component d;
 * ia = 255 - source alpha. Can't exceed 255 since s <= source alpha. */
#define URP_OVER_PREMUL(s, d, ia)  ((ULONG)(s) + URP_DIV255(URP_MULUW(d, ia)))

#endif /* URP_BLEND_MATH_H */
