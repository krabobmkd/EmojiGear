/*
 * urp_glyphset.c  –  image glyph sets for libutf8rastport (library v7).
 *
 * A URPGlyphSet maps codepoints to images. DCs attached to it (see
 * URPDCA_GlyphSet) use those images in place of font glyphs; the DC side
 * (cache entry building, eviction) lives in utf8rastport.c next to the
 * font glyph code it reuses. This file only manages the set itself.
 *
 * The set references the application's original images (struct URPImage,
 * straight A,R,G,B at their native size), it never copies, converts or
 * frees them: the application keeps them valid while they are linked. Each
 * DC scales what it needs from them into its own glyph cache.
 *
 * Concurrency: a set may be shared by DCs used from several tasks. Lookups
 * (and the DC building its cache entry from the pixels) hold gs->sem
 * shared; set/remove hold it exclusive, so once URPGS_SetGlyph() or
 * URPGS_RemoveGlyph() returns nobody reads the previous pixels any more.
 * Each change bumps gs->generation, which attached DCs compare with their
 * own copy to know they must look for outdated cached glyphs.
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <exec/semaphores.h>
#include <proto/exec.h>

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
            FreeVec(e);
        }
    }
    FreeVec(gs);
}

BOOL URPGS_SetGlyph(REG(a0, struct URPGlyphSet *gs), REG(d0, ULONG codepoint),
                    REG(a1, const struct URPImage *image))
{
    ULONG  hb;
    struct URPGSEntry *e;

    if (!gs || !image || !image->argb ||
        image->width == 0 || image->width > URPIM_MAX_SIZE ||
        image->height == 0 || image->height > URPIM_MAX_SIZE ||
        (image->bytesPerRow != 0 && image->bytesPerRow < image->width * 4))
        return FALSE;

    ObtainSemaphore(&gs->sem);
    hb = urp_gs_hash(codepoint);
    for (e = gs->buckets[hb]; e; e = e->next)
        if (e->codepoint == codepoint) break;

    if (!e) {
        e = (struct URPGSEntry *)AllocVec(sizeof(*e), MEMF_PUBLIC | MEMF_CLEAR);
        if (!e) {
            ReleaseSemaphore(&gs->sem);
            return FALSE;
        }
        e->codepoint = codepoint;
        e->next = gs->buckets[hb];
        gs->buckets[hb] = e;
        gs->count++;
        if (codepoint < gs->minCp) gs->minCp = codepoint;
        if (codepoint > gs->maxCp) gs->maxCp = codepoint;
    }
    e->image = *image;
    if (e->image.bytesPerRow == 0) e->image.bytesPerRow = image->width * 4;
    e->generation = ++gs->generation;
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
            FreeVec(e);
            gs->count--;
            gs->generation++;
            break;
        }
    }
    ReleaseSemaphore(&gs->sem);
}
