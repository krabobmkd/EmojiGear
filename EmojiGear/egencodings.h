/*
 * egencodings.h - the legacy 8-bit encodings EmojiGear loads and saves.
 *
 * The ids are stored in app->tabEncoding[] and in the RECENTENC tooltypes,
 * so they must never change: 0 UTF-8, 1 Latin-1, 2 Latin-2 are the ids of
 * the first versions, the others were added after.
 * The tables come from KeymapCodes/kmc_core.c, linked in: no library needed.
 */
#ifndef EGENCODINGS_H
#define EGENCODINGS_H

#include <exec/types.h>

enum {
    EG_ENC_UTF8      = 0,
    EG_ENC_LATIN1    = 1, /* ISO-8859-1 */
    EG_ENC_LATIN2    = 2, /* ISO-8859-2 */
    EG_ENC_GREEK     = 3, /* ISO-8859-7 */
    EG_ENC_TURKISH   = 4, /* ISO-8859-9 */
    EG_ENC_AMIGA1251 = 5, /* Amiga-1251, OS3.2 Russian keymaps */
    EG_ENC_WIN1251   = 6, /* windows-1251 */
    EG_ENC_COUNT
};

/* first and number of the legacy (8-bit) ones, in menu order */
#define EG_ENC_LEGACY_FIRST EG_ENC_LATIN1
#define EG_ENC_LEGACY_COUNT (EG_ENC_COUNT - EG_ENC_LEGACY_FIRST)

/* TRUE for 1..6 */
BOOL EgEnc_IsLegacy(int enc);

/* Short name for the recent files menu: "UTF-8", "Latin-1", "Greek"... */
const char *EgEnc_ShortName(int enc);

/* Shell keyword ("latin1", "greek", ...) to id, -1 if not a keyword. */
int EgEnc_FromKeyword(const char *word);

/* MSG_ENC_xxx menu label of a legacy encoding */
ULONG EgEnc_LabelMsg(int enc);

/* byte -> Unicode, 0 if the byte has no character */
ULONG EgEnc_ByteToUnicode(int enc, UBYTE b);
/* Unicode -> byte, 0 if the character is not in the encoding */
ULONG EgEnc_UnicodeToByte(int enc, ULONG cp);

#endif
