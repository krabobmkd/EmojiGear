#ifndef LIBRARIES_KEYMAPCODES_H
#define LIBRARIES_KEYMAPCODES_H
/*
 * keymapcodes.library - which 8-bit charset keymap.library MapRawKey()
 * returns, and conversion of those bytes to and from Unicode.
 *
 * Charsets are identified by their IANA MIBenum number, the same numbers
 * as locale.library loc_CodeSet and catalog files use
 * (https://www.iana.org/assignments/character-sets).
 *
 * The library is optional for applications: without it, read the bytes
 * as ISO-8859-1.
 */

#ifndef EXEC_TYPES_H
#include <exec/types.h>
#endif

#define KEYMAPCODES_NAME    "keymapcodes.library"
#define KEYMAPCODES_VERSION 1

/* Charsets supported by V1 (IANA MIBenum). */
#define KMC_CODESET_ISO_8859_1    4    /* Latin-1, Western Europe */
#define KMC_CODESET_ISO_8859_2    5    /* Latin-2, Central Europe */
#define KMC_CODESET_ISO_8859_5    8    /* Cyrillic */
#define KMC_CODESET_ISO_8859_7    10   /* Greek */
#define KMC_CODESET_ISO_8859_9    12   /* Latin-5, Turkish */
#define KMC_CODESET_ISO_8859_13   109  /* Latin-7, Baltic */
#define KMC_CODESET_ISO_8859_15   111  /* Latin-9, Latin-1 with Euro */
#define KMC_CODESET_ISO_8859_16   112  /* Latin-10, South-East Europe */
#define KMC_CODESET_KOI8_R        2084
#define KMC_CODESET_AMIGA_1251    2104 /* Russian on AmigaOS 3.x */
#define KMC_CODESET_WINDOWS_1250  2250
#define KMC_CODESET_WINDOWS_1251  2251
#define KMC_CODESET_WINDOWS_1252  2252

/* Environment variable read by KMC_GetKeymapCodeSet() before anything
 * else, to force a charset: a name ("ISO-8859-2", "Amiga-1251", "latin2")
 * or a MIB number ("2104"). Example: SetEnv SAVE KeymapCodeSet Amiga-1251 */
#define KMC_ENV_CODESET "KeymapCodeSet"

/* Environment variable read after the locale (AROS Locale prefs set it). */
#define KMC_ENV_CHARSET "Charset"

/* kdi_Method: which step of KMC_GetKeymapCodeSet() gave the charset. */
#define KMC_METHOD_DEFAULT        0 /* nothing found: ISO-8859-1 */
#define KMC_METHOD_ENV_CODESET    1 /* ENV:KeymapCodeSet */
#define KMC_METHOD_KEYMAP_NAME    2 /* name of the keymap (keymap.resource) */
#define KMC_METHOD_LOCALE         3 /* loc_CodeSet of the default locale */
#define KMC_METHOD_ENV_CHARSET    4 /* ENV:Charset */

/* kdi_Flags */
#define KMCF_PROCESS      (1UL<<0) /* called from a Process: ENV: was read */
#define KMCF_KEYMAP_FOUND (1UL<<1) /* the keymap was found, kdi_KeymapName set */
#define KMCF_LOCALE_OPEN  (1UL<<2) /* the default locale could be opened */

#define KMC_INFO_NAMELEN  32

/* Filled by KMC_GetKeymapCodeSetInfo(). Every step is evaluated, not only
 * the one that won, so an application can show the whole detection.
 * Codesets are IANA numbers, 0 where a step gave nothing this library
 * supports. Strings are NUL-terminated, "" when not available. */
struct KmcDetectInfo
{
    ULONG kdi_StructSize; /* in: sizeof(struct KmcDetectInfo) */
    ULONG kdi_CodeSet;    /* the result, same as KMC_GetKeymapCodeSet() */
    ULONG kdi_Method;     /* KMC_METHOD_xxx that gave kdi_CodeSet */
    ULONG kdi_Flags;      /* KMCF_xxx */

    /* 1. ENV:KeymapCodeSet */
    char  kdi_EnvCodeSetText[KMC_INFO_NAMELEN];
    ULONG kdi_EnvCodeSet;

    /* 2. keymap name */
    char  kdi_KeymapName[KMC_INFO_NAMELEN];
    ULONG kdi_KeymapCodeSet;

    /* 3. locale */
    char  kdi_LocaleLanguage[KMC_INFO_NAMELEN]; /* loc_LanguageName */
    ULONG kdi_LocaleRawCodeSet; /* loc_CodeSet as is, even if unsupported */
    ULONG kdi_LocaleCodeSet;    /* the same if supported and not 0, else 0 */

    /* 4. ENV:Charset */
    char  kdi_EnvCharsetText[KMC_INFO_NAMELEN];
    ULONG kdi_EnvCharset;
};

#endif /* LIBRARIES_KEYMAPCODES_H */
