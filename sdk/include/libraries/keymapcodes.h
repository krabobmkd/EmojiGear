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

#endif /* LIBRARIES_KEYMAPCODES_H */
