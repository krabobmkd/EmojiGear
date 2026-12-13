/*
 * urp_argb_blend.c  –  see urp_argb_blend.h.
 *
 * The target is NOT premultiplied (struct URPImage), and its alpha is
 * maintained: text can be drawn over an opaque picture as well as into a
 * transparent one, later drawn itself with the usual
 * glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA).
 *
 * "Over" with a source alpha a and a target alpha dA:
 *     k    = dA * (1 - a)          what remains of the target
 *     outA = a + k
 *     outC = (srcC * a + dstC * k) / outA
 * Without division when the target is opaque (outA = 1), or transparent for
 * plain text (outC = srcC): that leaves the division to edges drawn over
 * half-transparent pixels.
 */

#include "urp_argb_blend.h"
#include "urp_blend_math.h"

BOOL urp_argb_target_init(struct urp_argb_target *t, const struct URPImage *im,
                          const struct URPDrawContext *dc)
{
    ULONG bpr;

    if (!im->argb || im->width == 0 || im->width > URPIM_MAX_SIZE ||
        im->height == 0 || im->height > URPIM_MAX_SIZE)
        return FALSE;
    bpr = im->bytesPerRow ? im->bytesPerRow : im->width * 4;
    if (bpr < im->width * 4) return FALSE;

    t->base   = (UBYTE *)im->argb;
    t->bpr    = (LONG)bpr;
    t->width  = (LONG)im->width;
    t->height = (LONG)im->height;
    if (im->flags & URPIMF_RGBA) {
        t->oR = 0; t->oG = 1; t->oB = 2; t->oA = 3;
    } else {
        t->oA = 0; t->oR = 1; t->oG = 2; t->oB = 3;
    }
    t->R = dc->draw.argb.R;
    t->G = dc->draw.argb.G;
    t->B = dc->draw.argb.B;
    t->A = dc->draw.argb.A;
    return TRUE;
}

/* Text colour over the pixel at dp, with alpha a (1..255). */
INLINE void urp_argb_over_text(const struct urp_argb_target *t, UBYTE *dp, ULONG a)
{
    UBYTE *pR = dp + t->oR, *pG = dp + t->oG, *pB = dp + t->oB, *pA = dp + t->oA;
    ULONG  dA = *pA;

    if (a == 255 || dA == 0) {
        *pR = t->R; *pG = t->G; *pB = t->B; *pA = (UBYTE)a;
    } else if (dA == 255) {
        ULONG ia = 255 - a;
        *pR = (UBYTE)URP_DIV255(URP_MULUW(t->R, a) + URP_MULUW(*pR, ia));
        *pG = (UBYTE)URP_DIV255(URP_MULUW(t->G, a) + URP_MULUW(*pG, ia));
        *pB = (UBYTE)URP_DIV255(URP_MULUW(t->B, a) + URP_MULUW(*pB, ia));
    } else {
        ULONG k    = URP_DIV255(URP_MULUW(dA, 255 - a));
        ULONG outA = a + k, half = outA >> 1;
        *pR = (UBYTE)URP_DIVUW(URP_MULUW(t->R, a) + URP_MULUW(*pR, k) + half, outA);
        *pG = (UBYTE)URP_DIVUW(URP_MULUW(t->G, a) + URP_MULUW(*pG, k) + half, outA);
        *pB = (UBYTE)URP_DIVUW(URP_MULUW(t->B, a) + URP_MULUW(*pB, k) + half, outA);
        *pA = (UBYTE)outA;
    }
}

/* Colour glyph pixel sp (premultiplied R,G,B,A) over the pixel at dp. */
INLINE void urp_argb_over_color(const struct urp_argb_target *t, UBYTE *dp,
                                const UBYTE *sp)
{
    UBYTE *pR = dp + t->oR, *pG = dp + t->oG, *pB = dp + t->oB, *pA = dp + t->oA;
    ULONG  r = sp[0], g = sp[1], b = sp[2], a = sp[3], dA;

    if (t->A != 255) {
        r = URP_DIV255(URP_MULUW(r, t->A));
        g = URP_DIV255(URP_MULUW(g, t->A));
        b = URP_DIV255(URP_MULUW(b, t->A));
        a = URP_DIV255(URP_MULUW(a, t->A));
        if (a == 0) return;
    }
    dA = *pA;
    if (a == 255) {
        *pR = (UBYTE)r; *pG = (UBYTE)g; *pB = (UBYTE)b; *pA = 255;
    } else if (dA == 255) {
        ULONG ia = 255 - a;
        *pR = (UBYTE)URP_OVER_PREMUL(r, *pR, ia);
        *pG = (UBYTE)URP_OVER_PREMUL(g, *pG, ia);
        *pB = (UBYTE)URP_OVER_PREMUL(b, *pB, ia);
    } else {
        ULONG k    = URP_DIV255(URP_MULUW(dA, 255 - a));
        ULONG outA = a + k, half = outA >> 1;
        *pR = (UBYTE)URP_DIVUW(URP_MULUW(r, 255) + URP_MULUW(*pR, k) + half, outA);
        *pG = (UBYTE)URP_DIVUW(URP_MULUW(g, 255) + URP_MULUW(*pG, k) + half, outA);
        *pB = (UBYTE)URP_DIVUW(URP_MULUW(b, 255) + URP_MULUW(*pB, k) + half, outA);
        *pA = (UBYTE)outA;
    }
}

void urp_argb_draw_glyph(const struct urp_argb_target *t,
                         const struct URPGlyphEntry *ge, LONG dx, LONG dy)
{
    LONG x0 = 0, y0 = 0, x1 = ge->width, y1 = ge->rows, x, y;
    const UBYTE *srow;
    UBYTE       *drow;

    /* Everything written below is inside [x0,x1[ x [y0,y1[ : the glyph's
     * rectangle intersected with the image's. */
    if (dx < 0) x0 = -dx;
    if (dy < 0) y0 = -dy;
    if (x1 > t->width  - dx) x1 = t->width  - dx;
    if (y1 > t->height - dy) y1 = t->height - dy;
    if (x0 >= x1 || y0 >= y1 || !ge->pixels || t->A == 0) return;

    srow = ge->pixels + y0 * (LONG)ge->pitch;
    drow = t->base + (dy + y0) * t->bpr + (dx + x0) * 4;

    for (y = y0; y < y1; y++, srow += ge->pitch, drow += t->bpr) {
        UBYTE *dp = drow;

        switch (ge->pixelFmt) {
            case URP_CACHE_MONO:
                for (x = x0; x < x1; x++, dp += 4)
                    if (srow[x >> 3] & (0x80 >> (x & 7)))
                        urp_argb_over_text(t, dp, t->A);
                break;
            case URP_CACHE_GRAY:
                for (x = x0; x < x1; x++, dp += 4) {
                    ULONG a = srow[x];
                    if (a == 0) continue;
                    if (t->A != 255) {
                        a = URP_DIV255(URP_MULUW(a, t->A));
                        if (a == 0) continue;
                    }
                    urp_argb_over_text(t, dp, a);
                }
                break;
            case URP_CACHE_RGBA: {
                const UBYTE *sp = srow + x0 * 4;
                for (x = x0; x < x1; x++, dp += 4, sp += 4)
                    if (sp[3]) urp_argb_over_color(t, dp, sp);
                break;
            }
        }
    }
}
