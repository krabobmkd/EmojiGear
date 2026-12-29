/*
 * class_unitexteditor_charset.c - 8-bit keymap charset to Unicode.
 *
 * MapRawKey() and IDCMP_VANILLAKEY give bytes in the charset of the keymap
 * (Latin-1, Latin-2, Amiga-1251 for Russian...). keymapcodes.library knows
 * them all; it is optional: without it, Latin-1 and Latin-2 still work.
 * Called from GM_HANDLEINPUT (input.device task): KMC_CodeToUnicode() is
 * a table lookup, it is safe there.
 */
#include <exec/types.h>
#include <exec/tasks.h>
#include <proto/exec.h>
#include <proto/keymapcodes.h>

#include "unitexteditor_private.h"

/* ISO 8859-2 (Latin-2) for bytes 0xA0-0xFF, used without the library. */
static const UWORD latin2_uni[96] = {
    /* A0 */ 0x00A0, 0x0104, 0x02D8, 0x0141, 0x00A4, 0x013D, 0x015A, 0x00A7,
    /* A8 */ 0x00A8, 0x0160, 0x015E, 0x0164, 0x0179, 0x00AD, 0x017D, 0x017B,
    /* B0 */ 0x00B0, 0x0105, 0x02DB, 0x0142, 0x00B4, 0x013E, 0x015B, 0x02C7,
    /* B8 */ 0x00B8, 0x0161, 0x015F, 0x0165, 0x017A, 0x02DD, 0x017E, 0x017C,
    /* C0 */ 0x0154, 0x00C1, 0x00C2, 0x0102, 0x00C4, 0x0139, 0x0106, 0x00C7,
    /* C8 */ 0x010C, 0x00C9, 0x0118, 0x00CB, 0x011A, 0x00CD, 0x00CE, 0x010E,
    /* D0 */ 0x0110, 0x0143, 0x0147, 0x00D3, 0x00D4, 0x0150, 0x00D6, 0x00D7,
    /* D8 */ 0x0158, 0x016E, 0x00DA, 0x0170, 0x00DC, 0x00DD, 0x0162, 0x00DF,
    /* E0 */ 0x0155, 0x00E1, 0x00E2, 0x0103, 0x00E4, 0x013A, 0x0107, 0x00E7,
    /* E8 */ 0x010D, 0x00E9, 0x0119, 0x00EB, 0x011B, 0x00ED, 0x00EE, 0x010F,
    /* F0 */ 0x0111, 0x0144, 0x0148, 0x00F3, 0x00F4, 0x0151, 0x00F6, 0x00F7,
    /* F8 */ 0x0159, 0x016F, 0x00FA, 0x0171, 0x00FC, 0x00FD, 0x0163, 0x02D9
};

ULONG uted_byte_to_unicode(ULONG ansiCode, UBYTE b)
{
    ULONG mib, cp;

    if (b < 0x80) return b;

    /* UTED_VANILLAKEY_LATIN1/2 are 1 and 2, IANA numbers are >= 3 */
    if (ansiCode == UTED_VANILLAKEY_LATIN2)      mib = 5;
    else if (ansiCode == UTED_VANILLAKEY_LATIN1) mib = 4;
    else                                         mib = ansiCode;

    if (mib == 4)
        cp = b; /* Latin-1: no table needed */
    else if (KeymapCodesBase)
        cp = KMC_CodeToUnicode(mib, b);
    else if (mib == 5 && b >= 0xA0)
        cp = latin2_uni[b - 0xA0];
    else
        cp = b; /* Latin-1, also for the charsets that need the library */

    /* C1 controls: never inserted */
    if (cp >= 0x80 && cp < 0xA0) return 0;
    return cp;
}

void uted_detect_keymap_codeset(UniTextEditorData *inst)
{
    struct Task *me;

    if (inst->vanillaAnsiCodeByApp) return;
    /* without the library: keep Latin-1 */
    if (!KeymapCodesBase) return;
    /* KMC_GetKeymapCodeSet() wants a Process: OM_UPDATE may come
     * from input.device, then keep the current value. */
    me = FindTask(NULL);
    if (me->tc_Node.ln_Type != NT_PROCESS) return;

    inst->vanillaAnsiCode = KMC_GetKeymapCodeSet(NULL);
    if (inst->vanillaAnsiCode == 0)
        inst->vanillaAnsiCode = UTED_VANILLAKEY_LATIN1;
}

ULONG uted_unicode_to_utf8(ULONG cp, char *out)
{
    if (cp < 0x80) {
        out[0] = (char)cp;
        return 1;
    }
    if (cp < 0x800) {
        out[0] = (char)(0xC0 | (cp >> 6));
        out[1] = (char)(0x80 | (cp & 0x3F));
        return 2;
    }
    if (cp < 0x10000) {
        out[0] = (char)(0xE0 | (cp >> 12));
        out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        out[2] = (char)(0x80 | (cp & 0x3F));
        return 3;
    }
    out[0] = (char)(0xF0 | (cp >> 18));
    out[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
    out[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
    out[3] = (char)(0x80 | (cp & 0x3F));
    return 4;
}
