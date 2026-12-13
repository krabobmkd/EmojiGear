/*
 * urp_argb_blend.h  –  glyph blending into an application's 32-bit buffer
 * (struct URPImage), for URPArgbDrawTextUTF8().
 *
 * No rastport, no lock, no pixel format table: plain memory writes, always
 * clipped to the image's 0,0,width,height rectangle.
 */

#ifndef URP_ARGB_BLEND_H
#define URP_ARGB_BLEND_H

#include "urp_internal.h"

struct urp_argb_target {
    UBYTE *base;
    LONG   bpr;
    LONG   width, height;
    UBYTE  oA, oR, oG, oB;   /* byte offset of each component in a pixel */
    UBYTE  R, G, B, A;       /* text colour; A = opacity of the whole text */
};

/* FALSE if im can't be drawn to (NULL pixels, silly size or modulo). */
BOOL urp_argb_target_init(struct urp_argb_target *t, const struct URPImage *im,
                          const struct URPDrawContext *dc);

/* Blends ge, its top-left corner at dx,dy (any value: fully clipped). */
void urp_argb_draw_glyph(const struct urp_argb_target *t,
                         const struct URPGlyphEntry *ge, LONG dx, LONG dy);

#endif /* URP_ARGB_BLEND_H */
