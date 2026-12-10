/*
 * urp_png.c  –  standalone PNG decoding for libutf8rastport.
 *
 * libpng is already linked into the library for FreeType's CBDT color emoji
 * (sfnt/pngshim.c); this exposes it directly so applications can decode a
 * PNG with its full 8-bit alpha channel, which picture.datatype does not
 * reliably give on every system (it depends on the installed png.datatype
 * version). Typical use: Mastodon server custom emojis, decoded here and
 * registered as image glyphs with URPGS_SetGlyph().
 *
 * Same libpng call sequence as pngshim.c (itself based on cairo-png.c),
 * but the output is plain, non-premultiplied R,G,B,A -- the usual exchange
 * format. setjmp/longjmp and malloc/free come from lib_amiga_crt.c in the
 * shared library build.
 *
 * Reentrant: all state is local to the call.
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <proto/exec.h>

/* lib_amiga_crt.c provides setjmp: make libpng accept our <setjmp.h>. */
#define PNG_SKIP_SETJMP_CHECK 1
#include <png.h>
#include <setjmp.h>
#include <string.h>

#include "compilers.h"
#include <libraries/utf8rastport.h>

/* Memory "stream" libpng reads from. */
struct urp_png_src {
    const UBYTE *data;
    ULONG        len;
    ULONG        pos;
};

static void urp_png_read(png_structp png, png_bytep out, png_size_t length)
{
    struct urp_png_src *src = (struct urp_png_src *)png_get_io_ptr(png);

    if (length > src->len - src->pos) {
        png_error(png, "truncated");  /* longjmps, never returns */
        return;
    }
    memcpy(out, src->data + src->pos, length);
    src->pos += (ULONG)length;
}

/* Errors longjmp back to URP_DecodePNG; nothing is ever written to stderr. */
static void urp_png_error(png_structp png, png_const_charp msg)
{
    (void)msg;
    longjmp(png_jmpbuf(png), 1);
}

static void urp_png_warning(png_structp png, png_const_charp msg)
{
    (void)png; (void)msg;
}

UBYTE *URP_DecodePNG(REG(a0, const UBYTE *data), REG(d0, ULONG len),
                     REG(a1, ULONG *width), REG(a2, ULONG *height))
{
    struct urp_png_src src;
    png_structp        png  = NULL;
    png_infop          info = NULL;
    png_uint_32        w, h, y;
    int                bitDepth, colorType, interlace;
    /* Assigned between setjmp and longjmp: must be volatile. */
    UBYTE *volatile      pixels = NULL;
    png_bytep *volatile  rows   = NULL;

    if (width)  *width  = 0;
    if (height) *height = 0;
    if (!data || len < 8 || png_sig_cmp((png_const_bytep)data, 0, 8) != 0)
        return NULL;

    src.data = data;
    src.len  = len;
    src.pos  = 0;

    png = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL,
                                 urp_png_error, urp_png_warning);
    if (!png) return NULL;
    info = png_create_info_struct(png);
    if (!info) {
        png_destroy_read_struct(&png, NULL, NULL);
        return NULL;
    }

    if (setjmp(png_jmpbuf(png))) {
        if (rows)   FreeVec(rows);
        if (pixels) FreeVec(pixels);
        png_destroy_read_struct(&png, &info, NULL);
        return NULL;
    }

    png_set_read_fn(png, &src, urp_png_read);
    png_read_info(png, info);
    png_get_IHDR(png, info, &w, &h, &bitDepth, &colorType, &interlace, NULL, NULL);

    if (w == 0 || h == 0 || w > URP_PNG_MAX_SIZE || h > URP_PNG_MAX_SIZE)
        png_error(png, "size");

    /* Normalise every PNG flavour to 8-bit R,G,B,A. */
    if (colorType == PNG_COLOR_TYPE_PALETTE)
        png_set_palette_to_rgb(png);
    if (colorType == PNG_COLOR_TYPE_GRAY && bitDepth < 8)
        png_set_expand_gray_1_2_4_to_8(png);
    if (png_get_valid(png, info, PNG_INFO_tRNS))
        png_set_tRNS_to_alpha(png);
    if (bitDepth == 16)
        png_set_strip_16(png);
    if (bitDepth < 8)
        png_set_packing(png);
    if (colorType == PNG_COLOR_TYPE_GRAY || colorType == PNG_COLOR_TYPE_GRAY_ALPHA)
        png_set_gray_to_rgb(png);
    if (interlace != PNG_INTERLACE_NONE)
        png_set_interlace_handling(png);
    png_set_filler(png, 0xFF, PNG_FILLER_AFTER);  /* opaque A if none */

    png_read_update_info(png, info);
    png_get_IHDR(png, info, &w, &h, &bitDepth, &colorType, &interlace, NULL, NULL);
    if (bitDepth != 8 || png_get_rowbytes(png, info) != (png_size_t)w * 4)
        png_error(png, "format");

    pixels = (UBYTE *)AllocVec((ULONG)w * (ULONG)h * 4UL, MEMF_ANY);
    rows   = (png_bytep *)AllocVec((ULONG)h * sizeof(png_bytep), MEMF_ANY);
    if (!pixels || !rows)
        png_error(png, "memory");
    for (y = 0; y < h; y++)
        rows[y] = (png_bytep)(pixels + (ULONG)y * (ULONG)w * 4UL);

    png_read_image(png, rows);
    png_read_end(png, NULL);

    FreeVec(rows);
    png_destroy_read_struct(&png, &info, NULL);

    if (width)  *width  = (ULONG)w;
    if (height) *height = (ULONG)h;
    return pixels;
}

void URP_FreePixels(REG(a0, UBYTE *pixels))
{
    if (pixels) FreeVec(pixels);
}
