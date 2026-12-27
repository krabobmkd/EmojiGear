/*
 * keymapcodes.c - public functions of keymapcodes.library.
 *
 * The conversions only read constant tables: any task can call them, even
 * input.device (BOOPSI GM_HANDLEINPUT). KMC_GetKeymapCodeSet() uses
 * dos.library and should be called from a Process.
 */
#include <exec/types.h>
#include <exec/tasks.h>
#include <dos/dos.h>
#include <dos/var.h>
#include <devices/keymap.h>
#include <libraries/locale.h>

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/locale.h>
#include <proto/keymap.h>

/* not <proto/keymapcodes.h>: its macros have the names of these functions */
#include <libraries/keymapcodes.h>

#include "compilers.h"
#include "kmc_core.h"

extern struct DosLibrary *DOSBase;
extern struct LocaleBase *LocaleBase;
extern struct Library    *KeymapBase;

/* Name of a keymap, NUL-terminated in dest. FALSE if not found.
 * keyMap NULL means the default keymap. */
static BOOL keymap_name(const struct KeyMap *keyMap, char *dest, ULONG max)
{
    struct KeyMapResource *kr;
    struct Node *n;
    BOOL found = FALSE;

    if (!keyMap) {
        if (!KeymapBase) return FALSE;
        keyMap = AskKeyMapDefault();
        if (!keyMap) return FALSE;
    }
    kr = (struct KeyMapResource *)OpenResource((CONST_STRPTR)"keymap.resource");
    if (!kr) return FALSE;

    Forbid();
    for (n = kr->kr_List.lh_Head; n->ln_Succ; n = n->ln_Succ) {
        struct KeyMapNode *kn = (struct KeyMapNode *)n;
        if (&kn->kn_KeyMap == keyMap) {
            const char *s = n->ln_Name;
            ULONG i = 0;
            if (s) {
                while (s[i] && i + 1 < max) { dest[i] = s[i]; i++; }
            }
            dest[i] = 0;
            found = (i > 0);
            break;
        }
    }
    Permit();
    return found;
}

/* MIB from an environment variable, 0 if not set or not known */
static ULONG codeset_from_env(CONST_STRPTR var)
{
    char buf[48];

    if (!DOSBase) return 0;
    if (GetVar(var, (STRPTR)buf, (LONG)sizeof(buf), 0) <= 0) return 0;
    return kmc_codeset_from_name(buf);
}

/*
 * Order:
 *  1. ENV:KeymapCodeSet, the user's choice.
 *  2. The keymap name: a keymap gives the same bytes whatever the locale.
 *  3. Locale loc_CodeSet, if not 0 (set by OS3.2 locale.library 47.31, OS4).
 *  4. ENV:Charset (AROS, some setups).
 *  5. ISO-8859-1.
 * Only charsets this library can convert are returned.
 */
ULONG KMC_GetKeymapCodeSet(REG(a0, const struct KeyMap *keyMap))
{
    struct Task *me = FindTask(NULL);
    BOOL isProcess = (me->tc_Node.ln_Type == NT_PROCESS);
    char name[32];
    ULONG cs;

    if (isProcess && (cs = codeset_from_env((CONST_STRPTR)KMC_ENV_CODESET)) != 0)
        return cs;

    if (keymap_name(keyMap, name, sizeof(name))
        && (cs = kmc_codeset_from_keymap_name(name)) != 0)
        return cs;

    if (LocaleBase) {
        struct Locale *loc = OpenLocale(NULL);
        if (loc) {
            cs = loc->loc_CodeSet;
            CloseLocale(loc);
            if (cs != 0 && kmc_find(cs)) return cs;
        }
    }

    if (isProcess && (cs = codeset_from_env((CONST_STRPTR)"Charset")) != 0)
        return cs;

    return KMC_CODESET_ISO_8859_1;
}

ULONG KMC_CodeToUnicode(REG(d0, ULONG codeSet), REG(d1, ULONG code))
{
    return kmc_code_to_unicode(codeSet, code);
}

ULONG KMC_UnicodeToCode(REG(d0, ULONG codeSet), REG(d1, ULONG unicode))
{
    return kmc_unicode_to_code(codeSet, unicode);
}

CONST_STRPTR KMC_CodeSetName(REG(d0, ULONG codeSet))
{
    return (CONST_STRPTR)kmc_codeset_name(codeSet);
}

ULONG KMC_CodeSetFromName(REG(a0, CONST_STRPTR name))
{
    return kmc_codeset_from_name((const char *)name);
}
