/*
 * urp_glyphset.c  –  image glyph sets for libutf8rastport (library v7).
 *
 * A URPGlyphSet maps codepoints to images. DCs attached to it (see
 * URPDCA_GlyphSet) use those images in place of font glyphs; the DC side
 * (cache entry building, eviction) lives in utf8rastport.c next to the
 * font glyph code it reuses. This file only manages the set itself.
 *
 * Images arrive as straight R,G,B,A (what URP_DecodePNG returns) and are
 * stored as premultiplied B,G,R,A, the format FreeType uses for color emoji
 * bitmaps, so building a DC cache entry from one is the same operation as
 * for a CBDT glyph.
 *
 * Concurrency: a set may be shared by DCs used from several tasks. Lookups
 * (and the DC building its cache entry from the pixels) hold gs->sem
 * shared; set/remove hold it exclusive. Each change bumps gs->generation,
 * which attached DCs compare with their own copy to know their cached
 * custom glyphs are out of date.
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <exec/semaphores.h>
#include <proto/exec.h>
#include <string.h>

#include "compilers.h"
#include "urp_internal.h"

INLINE ULONG urp_gs_hash(ULONG cp)
{
    return (cp ^ (cp >> 6)) & (URPGS_HASH - 1);
}

const struct URPGSEntry *urp_glyphset_find(const struct URPGlyphSet *gs, ULONG cp)
{
    const struct URPGSEntry *e;

    if (!gs || gs->count == 0 || cp < gs->minCp || cp > gs->maxCp) return NULL;
    for (e = gs->buckets[urp_gs_hash(cp)]; e; e = e->next)
        if (e->codepoint == cp) return e;
    return NULL;
}

struct URPGlyphSet *URPGS_Create(void)
{
    struct URPGlyphSet *gs =
        (struct URPGlyphSet *)AllocVec(sizeof(*gs), MEMF_PUBLIC | MEMF_CLEAR);
    if (!gs) return NULL;
    InitSemaphore(&gs->sem);
    gs->useCount   = 1;
    gs->generation = 1;   /* never 0: a DC's glyphSetGen of 0 means "none yet" */
    gs->minCp      = 0xFFFFFFFFUL;
    gs->maxCp      = 0;
    return gs;
}

void URPGS_Retain(REG(a0, struct URPGlyphSet *gs))
{
    if (!gs) return;
    ObtainSemaphore(&gs->sem);
    gs->useCount++;
    ReleaseSemaphore(&gs->sem);
}

void URPGS_Release(REG(a0, struct URPGlyphSet *gs))
{
    ULONG i, left;
    struct URPGSEntry *e, *next;

    if (!gs) return;
    ObtainSemaphore(&gs->sem);
    if (gs->useCount > 0) gs->useCount--;
    left = gs->useCount;
    ReleaseSemaphore(&gs->sem);
    if (left > 0) return;

    /* Last reference: nobody else can reach the set any more. */
    for (i = 0; i < URPGS_HASH; i++) {
        for (e = gs->buckets[i]; e; e = next) {
            next = e->next;
            if (e->bgra) FreeVec(e->bgra);
            FreeVec(e);
        }
    }
    FreeVec(gs);
}

/* Straight R,G,B,A -> premultiplied B,G,R,A (FreeType's rounding). */
static void urp_gs_premultiply(const UBYTE *src, UBYTE *dst, ULONG pixels)
{
    while (pixels--) {
        ULONG a = src[3];
        if (a == 255) {
            dst[0] = src[2]; dst[1] = src[1]; dst[2] = src[0];
        } else if (a == 0) {
            dst[0] = dst[1] = dst[2] = 0;
        } else {
            ULONG t;
            t = a * src[2] + 0x80; dst[0] = (UBYTE)((t + (t >> 8)) >> 8);
            t = a * src[1] + 0x80; dst[1] = (UBYTE)((t + (t >> 8)) >> 8);
            t = a * src[0] + 0x80; dst[2] = (UBYTE)((t + (t >> 8)) >> 8);
        }
        dst[3] = (UBYTE)a;
        src += 4;
        dst += 4;
    }
}

BOOL URPGS_SetGlyph(REG(a0, struct URPGlyphSet *gs), REG(d0, ULONG codepoint),
                    REG(a1, const UBYTE *rgba), REG(d1, ULONG width),
                    REG(d2, ULONG height), REG(d3, ULONG flags))
{
    UBYTE *bgra;
    ULONG  w = width, h = height;
    ULONG  hb;
    struct URPGSEntry *e;

    (void)flags;  /* reserved, pass 0 */
    if (!gs || !rgba || w == 0 || h == 0 ||
        w > URP_PNG_MAX_SIZE || h > URP_PNG_MAX_SIZE)
        return FALSE;

    bgra = (UBYTE *)AllocVec(w * h * 4UL, MEMF_ANY);
    if (!bgra) return FALSE;
    urp_gs_premultiply(rgba, bgra, w * h);

    /* Keep at most URPGS_MAX_STORE_SIZE per side: halving in place is safe
     * (see halve_bgra), then copy to an exact-size block. */
    if (w > URPGS_MAX_STORE_SIZE || h > URPGS_MAX_STORE_SIZE) {
        UBYTE *exact;
        while ((w > URPGS_MAX_STORE_SIZE || h > URPGS_MAX_STORE_SIZE) &&
               w >= 2 && h >= 2) {
            halve_bgra(bgra, (int)w, (int)h, (int)(w * 4), bgra, (int)((w / 2) * 4));
            w /= 2;
            h /= 2;
        }
        exact = (UBYTE *)AllocVec(w * h * 4UL, MEMF_ANY);
        if (exact) {
            memcpy(exact, bgra, w * h * 4UL);
            FreeVec(bgra);
            bgra = exact;
        }
    }

    ObtainSemaphore(&gs->sem);
    hb = urp_gs_hash(codepoint);
    for (e = gs->buckets[hb]; e; e = e->next)
        if (e->codepoint == codepoint) break;

    if (e) {
        if (e->bgra) FreeVec(e->bgra);
    } else {
        e = (struct URPGSEntry *)AllocVec(sizeof(*e), MEMF_PUBLIC | MEMF_CLEAR);
        if (!e) {
            ReleaseSemaphore(&gs->sem);
            FreeVec(bgra);
            return FALSE;
        }
        e->codepoint = codepoint;
        e->next = gs->buckets[hb];
        gs->buckets[hb] = e;
        gs->count++;
        if (codepoint < gs->minCp) gs->minCp = codepoint;
        if (codepoint > gs->maxCp) gs->maxCp = codepoint;
    }
    e->width  = (UWORD)w;
    e->height = (UWORD)h;
    e->bgra   = bgra;
    gs->generation++;
    ReleaseSemaphore(&gs->sem);
    return TRUE;
}

void URPGS_RemoveGlyph(REG(a0, struct URPGlyphSet *gs), REG(d0, ULONG codepoint))
{
    struct URPGSEntry **pp, *e;

    if (!gs) return;
    ObtainSemaphore(&gs->sem);
    for (pp = &gs->buckets[urp_gs_hash(codepoint)]; (e = *pp) != NULL; pp = &e->next) {
        if (e->codepoint == codepoint) {
            *pp = e->next;
            if (e->bgra) FreeVec(e->bgra);
            FreeVec(e);
            gs->count--;
            gs->generation++;
            break;
        }
    }
    ReleaseSemaphore(&gs->sem);
}
