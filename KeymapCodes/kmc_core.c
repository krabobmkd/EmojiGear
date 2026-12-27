/*
 * kmc_core.c - charset tables and lookups of keymapcodes.library.
 * No system call here: see kmc_core.h.
 */
#include "kmc_core.h"

const struct KmcCharset *kmc_find(ULONG mib)
{
    const struct KmcCharset *cs;

    if (mib == 0) mib = KMC_LATIN1_MIB;
    for (cs = kmc_charsets; cs->mib != 0; cs++)
        if (cs->mib == mib) return cs;
    return 0;
}

ULONG kmc_code_to_unicode(ULONG mib, ULONG code)
{
    const struct KmcCharset *cs;

    if (code < 0x80) return code;
    if (code > 0xFF) return 0;
    cs = kmc_find(mib);
    if (!cs) cs = kmc_find(KMC_LATIN1_MIB);
    return cs->table[code - 0x80];
}

ULONG kmc_unicode_to_code(ULONG mib, ULONG unicode)
{
    const struct KmcCharset *cs;
    ULONG i;

    if (unicode < 0x80) return unicode;
    if (unicode > 0xFFFF) return 0;
    cs = kmc_find(mib);
    if (!cs) cs = kmc_find(KMC_LATIN1_MIB);
    for (i = 0; i < 128; i++)
        if (cs->table[i] == unicode) return 0x80 + i;
    return 0;
}

const char *kmc_codeset_name(ULONG mib)
{
    const struct KmcCharset *cs = kmc_find(mib);
    return cs ? cs->mimeName : 0;
}

/* lower case without '-', '_', ' ' into dest (size max, always terminated) */
static void normalize(const char *src, char *dest, ULONG max)
{
    ULONG n = 0;
    while (*src && n + 1 < max) {
        char c = *src++;
        if (c == '-' || c == '_' || c == ' ' || c == '\t' || c == '\n' || c == '\r')
            continue;
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
        dest[n++] = c;
    }
    dest[n] = 0;
}

/* TRUE if word is one of the '|' separated entries of list */
static int in_list(const char *list, const char *word)
{
    while (*list) {
        const char *w = word;
        while (*list && *list != '|' && *list == *w) { list++; w++; }
        if (*w == 0 && (*list == '|' || *list == 0)) return 1;
        while (*list && *list != '|') list++;
        if (*list == '|') list++;
    }
    return 0;
}

ULONG kmc_codeset_from_name(const char *name)
{
    const struct KmcCharset *cs;
    char n[32];
    ULONG num = 0;
    const char *p;

    if (!name) return 0;
    normalize(name, n, sizeof(n));
    if (n[0] == 0) return 0;

    /* a decimal MIB number */
    for (p = n; *p >= '0' && *p <= '9' && num < 100000; p++)
        num = num * 10 + (ULONG)(*p - '0');
    if (*p == 0) return kmc_find(num) ? (num ? num : KMC_LATIN1_MIB) : 0;

    for (cs = kmc_charsets; cs->mib != 0; cs++)
        if (in_list(cs->names, n)) return cs->mib;
    return 0;
}

ULONG kmc_codeset_from_keymap_name(const char *name)
{
    char n[32];
    const char *p;

    if (!name) return 0;
    normalize(name, n, sizeof(n));

    /* OS3.2 Locale-RU keymaps: rusus, usrus, ruswin, winrus, rusd, drus,
     * rusgb, gbrus, rusuae, uaerus. All give Amiga-1251 bytes. */
    for (p = n; *p; p++)
        if (p[0] == 'r' && p[1] == 'u' && p[2] == 's') return 2104;

    return 0;
}
