/*
 * egencodings.c - legacy 8-bit encodings of load/save, see egencodings.h.
 */
#include <string.h>
#include <strings.h>

#include "egencodings.h"
#include "eglocale.h"
#include "kmc_core.h"

typedef struct {
    ULONG       mib;       /* IANA number, for kmc_core */
    const char *shortName;
    ULONG       shortMsg;  /* its translation, or 0 */
    const char *keyword;   /* Shell argument */
    ULONG       labelMsg;  /* MSG_ENC_xxx */
} EgEncoding;

/* index = encoding id */
static const EgEncoding s_enc[EG_ENC_COUNT] = {
    /* EG_ENC_UTF8      */ { 106,  "UTF-8",      0, "utf8",      0 },
    /* EG_ENC_LATIN1    */ { 4,    "Latin-1",    0, "latin1",    MSG_ENC_LATIN1 },
    /* EG_ENC_LATIN2    */ { 5,    "Latin-2",    0, "latin2",    MSG_ENC_LATIN2 },
    /* EG_ENC_GREEK     */ { 10,   "Greek",      MSG_ENCSHORT_GREEK, "greek",     MSG_ENC_GREEK },
    /* EG_ENC_TURKISH   */ { 12,   "Turkish",    MSG_ENCSHORT_TURKISH, "turkish",   MSG_ENC_TURKISH },
    /* EG_ENC_AMIGA1251 */ { 2104, "Amiga-1251", 0, "amiga1251", MSG_ENC_AMIGA1251 },
    /* EG_ENC_WIN1251   */ { 2251, "Win-1251",   0, "win1251",   MSG_ENC_WIN1251 },
};

BOOL EgEnc_IsLegacy(int enc)
{
    return enc >= EG_ENC_LEGACY_FIRST && enc < EG_ENC_COUNT;
}

const char *EgEnc_ShortName(int enc)
{
    if (enc < 0 || enc >= EG_ENC_COUNT) enc = EG_ENC_UTF8;
    if (s_enc[enc].shortMsg) return LOC(s_enc[enc].shortMsg);
    return s_enc[enc].shortName;
}

int EgEnc_FromKeyword(const char *word)
{
    int i;
    if (!word) return -1;
    for (i = 0; i < EG_ENC_COUNT; i++)
        if (strcasecmp(word, s_enc[i].keyword) == 0) return i;
    return -1;
}

ULONG EgEnc_LabelMsg(int enc)
{
    if (!EgEnc_IsLegacy(enc)) enc = EG_ENC_LATIN1;
    return s_enc[enc].labelMsg;
}

ULONG EgEnc_ByteToUnicode(int enc, UBYTE b)
{
    if (!EgEnc_IsLegacy(enc)) enc = EG_ENC_LATIN1;
    return kmc_code_to_unicode(s_enc[enc].mib, b);
}

ULONG EgEnc_UnicodeToByte(int enc, ULONG cp)
{
    if (!EgEnc_IsLegacy(enc)) enc = EG_ENC_LATIN1;
    return kmc_unicode_to_code(s_enc[enc].mib, cp);
}
