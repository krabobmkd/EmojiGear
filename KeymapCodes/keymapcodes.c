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

/* NUL-terminated copy, no libc here */
static void copy_str(char *dest, const char *src, ULONG max)
{
    ULONG i = 0;
    if (src)
        while (src[i] && i + 1 < max) { dest[i] = src[i]; i++; }
    dest[i] = 0;
}

/* Text of an environment variable in buf ("" if not set), and its MIB,
 * 0 if not set or not known. */
static ULONG codeset_from_env(CONST_STRPTR var, char *buf, ULONG max)
{
    buf[0] = 0;
    if (!DOSBase) return 0;
    if (GetVar(var, (STRPTR)buf, (LONG)max, 0) <= 0) {
        buf[0] = 0;
        return 0;
    }
    return kmc_codeset_from_name(buf);
}

/*
 * Every step is read, the first one with an answer wins:
 *  1. ENV:KeymapCodeSet, the user's choice.
 *  2. The keymap name: a keymap gives the same bytes whatever the locale.
 *  3. Locale loc_CodeSet, if not 0 (set by OS3.2 locale.library 47.31, OS4).
 *  4. ENV:Charset (AROS, some setups).
 *  5. ISO-8859-1.
 * Only charsets this library can convert are returned.
 */
static void detect(const struct KeyMap *keyMap, struct KmcDetectInfo *d)
{
    struct Task *me = FindTask(NULL);
    ULONG i;

    for (i = 0; i < sizeof(*d); i++) ((UBYTE *)d)[i] = 0;
    d->kdi_StructSize = sizeof(*d);

    if (me->tc_Node.ln_Type == NT_PROCESS) {
        d->kdi_Flags |= KMCF_PROCESS;
        d->kdi_EnvCodeSet = codeset_from_env((CONST_STRPTR)KMC_ENV_CODESET,
                                d->kdi_EnvCodeSetText, KMC_INFO_NAMELEN);
        d->kdi_EnvCharset = codeset_from_env((CONST_STRPTR)KMC_ENV_CHARSET,
                                d->kdi_EnvCharsetText, KMC_INFO_NAMELEN);
    }

    if (keymap_name(keyMap, d->kdi_KeymapName, KMC_INFO_NAMELEN)) {
        d->kdi_Flags |= KMCF_KEYMAP_FOUND;
        d->kdi_KeymapCodeSet = kmc_codeset_from_keymap_name(d->kdi_KeymapName);
    }

    if (LocaleBase) {
        struct Locale *loc = OpenLocale(NULL);
        if (loc) {
            d->kdi_Flags |= KMCF_LOCALE_OPEN;
            copy_str(d->kdi_LocaleLanguage, (const char *)loc->loc_LanguageName,
                     KMC_INFO_NAMELEN);
            d->kdi_LocaleRawCodeSet = loc->loc_CodeSet;
            if (loc->loc_CodeSet != 0 && kmc_find(loc->loc_CodeSet))
                d->kdi_LocaleCodeSet = loc->loc_CodeSet;
            CloseLocale(loc);
        }
    }

    if (d->kdi_EnvCodeSet) {
        d->kdi_CodeSet = d->kdi_EnvCodeSet;
        d->kdi_Method  = KMC_METHOD_ENV_CODESET;
    } else if (d->kdi_KeymapCodeSet) {
        d->kdi_CodeSet = d->kdi_KeymapCodeSet;
        d->kdi_Method  = KMC_METHOD_KEYMAP_NAME;
    } else if (d->kdi_LocaleCodeSet) {
        d->kdi_CodeSet = d->kdi_LocaleCodeSet;
        d->kdi_Method  = KMC_METHOD_LOCALE;
    } else if (d->kdi_EnvCharset) {
        d->kdi_CodeSet = d->kdi_EnvCharset;
        d->kdi_Method  = KMC_METHOD_ENV_CHARSET;
    } else {
        d->kdi_CodeSet = KMC_CODESET_ISO_8859_1;
        d->kdi_Method  = KMC_METHOD_DEFAULT;
    }
}

ULONG KMC_GetKeymapCodeSet(REG(a0, const struct KeyMap *keyMap))
{
    struct KmcDetectInfo d;
    detect(keyMap, &d);
    return d.kdi_CodeSet;
}

ULONG KMC_GetKeymapCodeSetInfo(REG(a0, const struct KeyMap *keyMap),
                               REG(a1, struct KmcDetectInfo *info))
{
    struct KmcDetectInfo d;
    ULONG i, n;

    detect(keyMap, &d);
    /* a caller built with a smaller struct gets its part only */
    if (info && info->kdi_StructSize >= 2 * sizeof(ULONG)) {
        n = info->kdi_StructSize;
        if (n > sizeof(d)) n = sizeof(d);
        for (i = 0; i < n; i++) ((UBYTE *)info)[i] = ((UBYTE *)&d)[i];
        info->kdi_StructSize = n;
    }
    return d.kdi_CodeSet;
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
