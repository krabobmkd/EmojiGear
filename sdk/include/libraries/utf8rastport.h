/*
 * utf8rastport.h  –  UTF-8 text rendering on AmigaOS RastPorts (via FreeType2).
 *
 * Renders Unicode text (UTF-8 encoded) to any AmigaOS RastPort.
 * Supports TrueType (.ttf/.ttc) and OpenType (.otf/.otc) fonts.
 * Manages a fallback font chain: the first font in the list that contains
 * a glyph for a given codepoint is used.
 *
 * Glyph cache modes:
 *   URP_CACHE_MONO  – 1-bit/pixel, MSB-first, word-aligned rows.
 *                     Drawn with BltTemplate().  Works on any screen depth.
 *   URP_CACHE_GRAY  – 1-byte/pixel alpha mask.  Custom alpha-blend renderer
 *                     (future).
 *   URP_CACHE_RGBA  – 4-bytes/pixel R,G,B,A.  CyberGfx WritePixelArray /
 *                     alpha-blend path (future).
 *
 * The cache mode is chosen automatically from the DrawContext preferences
 * and the pixel format returned by FreeType (color emoji always → RGBA).
 * Scaling to the requested point size is applied at cache-fill time, so
 * embedded-bitmap glyphs (CBDT color emoji) are always stored at the right
 * size regardless of the strike that FreeType selected.
 */

#ifndef DEFS_UTF8RASTPORT_H
#define DEFS_UTF8RASTPORT_H

#include <exec/types.h>
#include <graphics/rastport.h>
#include <graphics/gfx.h>
#include <utility/tagitem.h>

struct Screen;

/* -------------------------------------------------------------------------
 * Glyph-cache pixel formats
 * ------------------------------------------------------------------------- */

#define URP_CACHE_MONO  0   /* 1 bit/pixel,  BltTemplate-compatible          */
#define URP_CACHE_GRAY  1   /* 1 byte/pixel alpha; future alpha-blend render  */
#define URP_CACHE_RGBA  2   /* 4 bytes/pixel R,G,B,A; future CyberGfx render */


/* -------------------------------------------------------------------------
 * DrawContext preference flags  (URPDC_SetPreferences)
 * ------------------------------------------------------------------------- */

/* Request anti-aliased (grey) glyph cache for scalable fonts.
 * Color emoji are always cached as RGBA regardless of this flag. */
#define URP_PREF_ANTIALIAS      (1UL << 0)

/* Request high-quality downscaling for color emoji (BGRA → RGBA).
 * When set, emoji glyphs that need to be shrunk by more than 2× use an
 * iterative 2×2 box-averaging pyramid before the final nearest-neighbour
 * pass.  Produces noticeably better results at large scale-down ratios
 * (e.g. NotoColorEmoji at small point sizes) at the cost of a one-time
 * per-glyph extra pass when the glyph is first cached.
 * Has no effect on MONO or GRAY glyphs. */
#define URP_PREF_HIGHFILTERING  (1UL << 2)

/* When in indexed color screens (AGA, or 8Bit cgx)
 *  and antialias enabled or color glyphs,
 *  glyphs whole rectangle are blitted with background color
 *  which is faster and use less memory.
 *  If not present, antialias blendded pixel are cutted through,
 *  but not blended to the actual background if there is a BG pattern or else.
 */
#define URP_PREF_CLUTMODE_NOMASK (1UL << 1)

/* Force all char have same width, even if font is not monopspace */
#define URP_PREF_FORCE_MONOSPACE (1UL << 3)

/* Draw color glyphs (emojis, image glyphs) on CyberGraphX 16/24/32 bit
 * rastports with exact alpha blending: their smooth edges mix properly with
 * the background, instead of the approximation used without this flag,
 * which darkens them. One 16-bit multiplication per component of each
 * half-transparent pixel.
 * No effect on 8-bit/native screens, where color glyphs are cut out by a
 * mask. URPArgbDrawTextUTF8() always blends this way, flag or not.
 * (Library version 7) */
#define URP_PREF_FULL_ARGB_BLEND (1UL << 4)


/* -------------------------------------------------------------------------
 * Style flags  (URPDC_SetStyle)
 * ------------------------------------------------------------------------- */
#define URP_STYLE_NORMAL  0
#define URP_STYLE_BOLD    (1UL << 0)
#define URP_STYLE_ITALIC  (1UL << 1)


/* -------------------------------------------------------------------------
 * Metric structs
 * ------------------------------------------------------------------------- */

struct URPTextMetric {
    WORD width;   /* total advance width of the string. If multiple lines, width of the longest line. */
    WORD height;  /* ascender + descender of the primary font. If multiple line, get full height of text. */
    WORD baseX;   /* baseline X offset from the origin (usually 0) */
    WORD baseY;   /* ascender: distance from origin to top of tallest glyph */
};

struct URPTextPos {
    WORD x;
    WORD y;
};


/* -------------------------------------------------------------------------
 * DrawContext  (opaque)
 * ------------------------------------------------------------------------- */

struct URPDrawContext; /* opaque */


/* -------------------------------------------------------------------------
 * DrawContext attribute tags  (URPDC_SetAttribsA / URPDC_SetAttribs)
 * ------------------------------------------------------------------------- */

#define URPDCA_Dummy        (TAG_USER | 0x7200)

/* [S] (ULONG) Number of space-glyph advances rendered per TAB character.
 *             Valid range: [1..12].  Default: 4. */
#define URPDCA_TabSpaces    (URPDCA_Dummy + 1)

/* [S] (LONG) Not persistent -- applies to the very next draw/measure call
 *            only, then must be re-set (default reverts to 0).
 *            Correction added to a draw call's local pen x before computing
 *            TAB stops, so that mid-line slices (e.g. a scrolled tile, or a
 *            selection-overlay redraw starting mid-line) still align TAB
 *            stops to the true left edge of the logical line rather than to
 *            the slice's own local x=0.  Pass
 *            (trueLineXOfFirstChar - pos.x) of the upcoming call.  Leave
 *            unset (0) when drawing/measuring a whole line from its own
 *            start. */
#define URPDCA_TabOriginX   (URPDCA_Dummy + 2)

/* [S] (struct URPGlyphSet *) Image glyph set this DC draws from, or NULL
 *            to detach. The DC retains the set (URPGS_Retain) and releases
 *            it when detached or when the DC is destroyed, so the caller
 *            may URPGS_Release() its own reference right after attaching.
 *            Several DCs can share one set; each scales its glyphs to its
 *            own font size in its own glyph cache. (Library version 7) */
#define URPDCA_GlyphSet     (URPDCA_Dummy + 3)


/* -------------------------------------------------------------------------
 * Image glyphs  (library version 7)
 *
 * A URPGlyphSet maps codepoints to ARGB images. When a DC with an attached
 * set (URPDCA_GlyphSet) meets one of those codepoints, it uses the image
 * instead of searching its fonts, so the image is measured, wrapped, cached
 * and drawn exactly like a color emoji glyph -- on every screen type the
 * library supports (alpha-blended on CyberGraphX/RTG, remapped + masked on
 * CLUT screens).
 *
 * Sizing follows the DC's own color emoji: the image is scaled, keeping
 * its aspect ratio, to the height of the DC's U+1F600 glyph, with the same
 * baseline offset and side spacing. Without an emoji font, the ascender
 * of the DC's fonts is used.
 *
 * Intended for codepoints of the Supplementary Private Use Areas
 * (URP_PUA_FIRST..URP_PUA_LAST, U+F0000..U+10FFFD), which no font uses:
 * e.g. Mastodon server custom emojis, given a codepoint each by the
 * application. Any codepoint is accepted though, and then overrides fonts.
 *
 * The set LINKS the images, it does not copy them: the application decodes
 * them by its own means (e.g. picture.datatype, PDTM_READPIXELARRAY with
 * PBPAFMT_ARGB), keeps them at their original size, and each DC scales and
 * remaps what it needs into its own glyph cache. See struct URPImage for
 * how long the pixels must stay valid.
 *
 * Replacing or removing a glyph takes effect at the next draw/measure of
 * every attached DC (their cached copies of that glyph are dropped).
 * A set can be shared by DCs used from different tasks.
 * ------------------------------------------------------------------------- */

struct URPGlyphSet; /* opaque */

#define URP_PUA_FIRST  0x000F0000UL
#define URP_PUA_LAST   0x0010FFFDUL

/* A 32-bit image: source for URPGS_SetGlyph(), or target for
 * URPArgbDrawTextUTF8() (see below).
 *
 * As a source: the struct itself is copied and may be on the stack. The pixels it points
 * to are NOT: they stay the application's property and must remain valid and
 * unchanged until that codepoint is given another image (URPGS_SetGlyph), is
 * removed (URPGS_RemoveGlyph), or the set is destroyed. When either of the
 * first two returns, the previous pixels are no longer used by anyone and
 * can be freed, even if other tasks draw with the set. Note that attached
 * DCs retain the set: URPGS_Release() alone does not mean it is destroyed,
 * so remove the glyphs before freeing their pixels. */
struct URPImage {
    const UBYTE *argb;         /* 4 bytes per pixel A,R,G,B (PBPAFMT_ARGB),
                                * or R,G,B,A with URPIMF_RGBA; top-down, NOT
                                * premultiplied; A: 0 = transparent, 255 =
                                * opaque. Written to when used as a target */
    ULONG        width;        /* original size, 1..URPIM_MAX_SIZE each */
    ULONG        height;
    ULONG        bytesPerRow;  /* 0 = width * 4 */
    ULONG        flags;        /* URPIMF_* */
};

/* Fit the image, centered, in a square cell (as wide as high), whatever its
 * aspect ratio: every glyph using it then has the same metrics, so an image
 * can be swapped for another without changing the text layout. Without it
 * the glyph is as wide as the aspect ratio asks. (URPGS_SetGlyph only) */
#define URPIMF_SQUARE   (1UL<<0)

/* Bytes in memory are R,G,B,A instead of A,R,G,B: the layout OpenGL ES
 * textures use, glTexImage2D(..., GL_RGBA, GL_UNSIGNED_BYTE, pixels). */
#define URPIMF_RGBA     (1UL<<1)

#define URPIM_MAX_SIZE  4096


/* -------------------------------------------------------------------------
 * Drawing to a 32-bit buffer  (library version 7)
 *
 * URPArgbDrawTextUTF8(target, dc, pos, utf8, maxChars) is URPDrawTextUTF8()
 * with an application's own memory as target, e.g. an OpenGL ES texture
 * (then use URPIMF_RGBA) -- no rastport, no screen needed. pos, maxChars,
 * newlines and tabs work the same; pos->y is the baseline.
 *
 *  - Nothing is ever written outside 0,0,width,height of the image.
 *  - Set the colour with URPDC_SetDrawColor(dc, 0xAARRGGBB, 0), not
 *    URPDC_SetDrawColorFromPen(). AA is the opacity of the whole text,
 *    color emojis included: 0xFF = opaque, 0 = NOTHING IS DRAWN. Rastport
 *    drawing ignores it, so old style 0x00RRGGBB values must get an 0xFF
 *    here. The background colour is not used.
 *  - URP_PREF_ANTIALIAS: smooth, blended text; else hard edged.
 *  - The image keeps a correct, non-premultiplied alpha: text can be drawn
 *    in a transparent image, to be displayed with
 *    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA).
 *
 * One DC can be used for both kinds of target: fonts and cached glyphs are
 * shared.
 * ------------------------------------------------------------------------- */

/* Varargs convenience wrapper – builds the array on the stack. */
#define URPDC_SetAttribs(dc, ...) \
    do { ULONG _urpta_[] = {__VA_ARGS__, TAG_DONE}; \
         URPDC_SetAttribsA((dc), _urpta_); } while(0)


#endif /* UTF8RASTPORT_H */
