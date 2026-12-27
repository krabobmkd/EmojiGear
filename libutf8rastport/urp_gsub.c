/*
 * urp_gsub.c  –  minimal OpenType GSUB ligature support for libutf8rastport.
 *
 * Colour emoji fonts (NotoColorEmoji...) have no character code for most
 * of their images: skin tones (👨 + 🏿), ZWJ sequences (👨 ZWJ 💻), keycaps
 * (1 + U+20E3), flags (two regional indicators) and tag sequences are only
 * reachable through the font's GSUB table, which maps a glyph sequence to
 * one ligature glyph. FreeType does not apply GSUB, so we do the small part
 * we need here: LigatureSubst (lookup type 4, also wrapped in an Extension
 * lookup, type 7), format 1, from the 'ccmp', 'liga' and 'rlig' features.
 * Contextual lookups (types 5/6) are ignored: in emoji fonts they only
 * handle fallbacks for broken sequences.
 *
 * The raw table is copied once per shared face (urp_shared_font_acquire)
 * and read in place, big-endian. Every read is bounds-checked against the
 * table length (rd16/rd32 return 0 past the end), so a damaged font can at
 * worst fail to match, never read outside the buffer.
 *
 * Callers hold urpFontSem: the table belongs to the shared face.
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <proto/exec.h>

#include <string.h>

#include "compilers.h"
#include "urp_internal.h"

#include FT_TRUETYPE_TABLES_H
#include FT_TRUETYPE_TAGS_H

/* Feature tags we apply (tttags.h only names the table tags). */
#define URP_TAG_ccmp  FT_MAKE_TAG('c', 'c', 'm', 'p')
#define URP_TAG_liga  FT_MAKE_TAG('l', 'i', 'g', 'a')
#define URP_TAG_rlig  FT_MAKE_TAG('r', 'l', 'i', 'g')

INLINE ULONG rd16(const struct URPGsub *g, ULONG off)
{
    if (off + 2 > g->len) return 0;
    return ((ULONG)g->data[off] << 8) | g->data[off + 1];
}

INLINE ULONG rd32(const struct URPGsub *g, ULONG off)
{
    if (off + 4 > g->len) return 0;
    return ((ULONG)g->data[off] << 24) | ((ULONG)g->data[off + 1] << 16) |
           ((ULONG)g->data[off + 2] << 8) | g->data[off + 3];
}

/* Is lookup index li used by one of the features we apply? */
static int urp_gsub_lookup_wanted(const struct URPGsub *g, ULONG featList, ULONG li)
{
    ULONG nf = rd16(g, featList), i, j;

    for (i = 0; i < nf; i++) {
        ULONG rec = featList + 2 + 6 * i;
        ULONG tag = rd32(g, rec);
        ULONG feat, nl;
        if (tag != URP_TAG_ccmp && tag != URP_TAG_liga && tag != URP_TAG_rlig) continue;
        feat = featList + rd16(g, rec + 4);
        nl   = rd16(g, feat + 2);
        for (j = 0; j < nl; j++)
            if (rd16(g, feat + 4 + 2 * j) == li) return TRUE;
    }
    return FALSE;
}

void urp_gsub_load(FT_Face face, struct URPGsub *g)
{
    FT_ULong len = 0;
    ULONG featList, lookList, nLook, li;

    memset(g, 0, sizeof(*g));
    if (!face || !FT_IS_SFNT(face)) return;
    if (FT_Load_Sfnt_Table(face, TTAG_GSUB, 0, NULL, &len) || len < 10) return;

    /* Library-global data, read from every opener's task. */
    g->data = (UBYTE *)AllocVec((ULONG)len, MEMF_PUBLIC);
    if (!g->data) return;
    if (FT_Load_Sfnt_Table(face, TTAG_GSUB, 0, g->data, &len)) {
        urp_gsub_free(g);
        return;
    }
    g->len = (ULONG)len;

    if (rd16(g, 0) != 1) { urp_gsub_free(g); return; }  /* majorVersion */
    featList = rd16(g, 6);
    lookList = rd16(g, 8);
    if (!featList || !lookList) { urp_gsub_free(g); return; }

    /* Walk lookups in LookupList order, the order OpenType applies them. */
    nLook = rd16(g, lookList);
    for (li = 0; li < nLook && g->numLig < URP_GSUB_MAX_SUBTABLES; li++) {
        ULONG look = lookList + rd16(g, lookList + 2 + 2 * li);
        ULONG type = rd16(g, look);
        ULONG nSub, s;

        if (type != 4 && type != 7) continue;
        if (!urp_gsub_lookup_wanted(g, featList, li)) continue;

        nSub = rd16(g, look + 4);
        for (s = 0; s < nSub && g->numLig < URP_GSUB_MAX_SUBTABLES; s++) {
            ULONG sub = look + rd16(g, look + 6 + 2 * s);
            if (type == 7) {
                /* ExtensionSubstFormat1: format, extensionLookupType, offset32 */
                if (rd16(g, sub) != 1 || rd16(g, sub + 2) != 4) continue;
                sub += rd32(g, sub + 4);
            }
            if (sub + 6 > g->len || rd16(g, sub) != 1) continue;  /* LigatureSubstFormat1 */
            g->ligSub[g->numLig++] = sub;
        }
    }

    /* No ligature lookups: nothing to keep. */
    if (g->numLig == 0) urp_gsub_free(g);
}

void urp_gsub_free(struct URPGsub *g)
{
    if (g->data) FreeVec(g->data);
    memset(g, 0, sizeof(*g));
}

/* Coverage index of glyph gid in the coverage table at cov, or -1. */
static LONG urp_gsub_coverage(const struct URPGsub *g, ULONG cov, ULONG gid)
{
    ULONG fmt = rd16(g, cov), n = rd16(g, cov + 2);
    LONG lo = 0, hi = (LONG)n - 1;

    if (fmt == 1) {
        while (lo <= hi) {
            LONG  mid = (lo + hi) >> 1;
            ULONG v   = rd16(g, cov + 4 + 2 * (ULONG)mid);
            if (v == gid) return mid;
            if (v < gid) lo = mid + 1; else hi = mid - 1;
        }
    } else if (fmt == 2) {
        while (lo <= hi) {
            LONG  mid = (lo + hi) >> 1;
            ULONG rec = cov + 4 + 6 * (ULONG)mid;
            ULONG start = rd16(g, rec), end = rd16(g, rec + 2);
            if (gid < start)    hi = mid - 1;
            else if (gid > end) lo = mid + 1;
            else return (LONG)(rd16(g, rec + 4) + (gid - start));
        }
    }
    return -1;
}

ULONG urp_gsub_match(const struct URPGsub *g, const UWORD *gids, int n, int *outLen)
{
    ULONG i;

    if (!g->numLig || n < 2) return 0;

    /* First lookup with a match wins; inside a LigatureSet the font lists
     * ligatures by preference, longest first, so the first fit is right. */
    for (i = 0; i < g->numLig; i++) {
        ULONG sub = g->ligSub[i];
        LONG  ci  = urp_gsub_coverage(g, sub + rd16(g, sub + 2), gids[0]);
        ULONG set, nLig, k;

        if (ci < 0 || (ULONG)ci >= rd16(g, sub + 4)) continue;
        set  = sub + rd16(g, sub + 6 + 2 * (ULONG)ci);
        nLig = rd16(g, set);
        for (k = 0; k < nLig; k++) {
            ULONG lig  = set + rd16(g, set + 2 + 2 * k);
            ULONG comp = rd16(g, lig + 2);
            ULONG j;

            if (comp < 2 || comp > (ULONG)n) continue;
            for (j = 1; j < comp; j++)
                if (rd16(g, lig + 4 + 2 * (j - 1)) != gids[j]) break;
            if (j == comp) {
                *outLen = (int)comp;
                return rd16(g, lig);
            }
        }
    }
    return 0;
}
