/*
 * testcharsetprobe.c - print everything the system tells about the 8-bit
 * charset that keymap.library MapRawKey() returns.
 *
 * OS3.2 has no documented API for it: locale.library 46.8 and diskfont.library
 * 46.17 disabled their charset support. This tool shows what each possible
 * signal really says on a given configuration, to decide which ones the
 * charset detection can trust:
 *
 *   - library versions
 *   - Locale: loc_CodeSet, language names
 *   - ENV: variables Language, Charset, diskfont, Keymap
 *   - system catalogs: cat_CodeSet, and the CSET chunk read from the file
 *   - diskfont.library: GetDiskFontCtrl(DFCTRL_CHARSET), ObtainCharsetInfo()
 *   - default keymap name (keymap.resource), and the list of loaded keymaps
 *   - fonts: graphics default font, Workbench screen font, ENV:Sys/font.prefs
 *   - MapRawKey() output of the letter keys with Shift and Alt
 *   - keymapcodes.library, if installed: its guess, and the Q key decoded
 *
 * Run it from a Shell, redirect to a file to send it:
 *   testcharsetprobe >RAM:probe.txt
 */
#include <stdio.h>
#include <string.h>

#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <dos/dos.h>
#include <dos/var.h>
#include <devices/inputevent.h>
#include <devices/keymap.h>
#include <libraries/locale.h>
#include <diskfont/diskfonttag.h>
#include <graphics/gfxbase.h>
#include <graphics/text.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <libraries/iffparse.h> /* MAKE_ID */

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/locale.h>
#include <proto/keymap.h>
#include <proto/diskfont.h>
#include <proto/intuition.h>
#include <proto/keymapcodes.h>

struct LocaleBase    *LocaleBase    = NULL;
struct Library       *KeymapBase    = NULL;
struct Library       *DiskfontBase  = NULL;
struct IntuitionBase *IntuitionBase = NULL;
extern struct GfxBase  *GfxBase;
extern struct ExecBase *SysBase;

static const char *verStr = "$VER: testcharsetprobe 1.1 (27.12.2026)";

/* ------------------------------------------------------------------ */

static void printLibVersion(const char *name, struct Library *lib)
{
    if (lib)
        printf("  %-20s %d.%d\n", name, (int)lib->lib_Version, (int)lib->lib_Revision);
    else
        printf("  %-20s not opened\n", name);
}

/* Some IANA MIBenum numbers, only to make the output readable. */
static const char *mibName(ULONG mib)
{
    switch (mib) {
    case 0:    return "(0 = unset, Latin1)";
    case 3:    return "US-ASCII";
    case 4:    return "ISO-8859-1";
    case 5:    return "ISO-8859-2";
    case 6:    return "ISO-8859-3";
    case 7:    return "ISO-8859-4";
    case 8:    return "ISO-8859-5";
    case 9:    return "ISO-8859-6";
    case 10:   return "ISO-8859-7";
    case 11:   return "ISO-8859-8";
    case 12:   return "ISO-8859-9";
    case 13:   return "ISO-8859-10";
    case 109:  return "ISO-8859-13";
    case 110:  return "ISO-8859-14";
    case 111:  return "ISO-8859-15";
    case 112:  return "ISO-8859-16";
    case 106:  return "UTF-8";
    case 2084: return "KOI8-R";
    case 2104: return "Amiga-1251";
    case 2250: return "windows-1250";
    case 2251: return "windows-1251";
    case 2252: return "windows-1252";
    default:   return "?";
    }
}

static void printEnv(const char *name)
{
    char buf[256];
    LONG len = GetVar((STRPTR)name, (STRPTR)buf, (LONG)sizeof(buf), GVF_GLOBAL_ONLY);
    if (len >= 0)
        printf("  ENV:%-16s \"%s\"\n", name, buf);
    else
        printf("  ENV:%-16s (not set)\n", name);
}

/* ------------------------------------------------------------------ */
/* IFF: find a chunk in a FORM file. Returns the chunk size, or -1.
 * Only the first "maxLen" bytes of the chunk are copied. */
static LONG readIffChunk(const char *path, ULONG chunkId, UBYTE *dest, LONG maxLen, char *formType)
{
    BPTR fh;
    ULONG hdr[3];
    LONG result = -1;

    formType[0] = 0;
    fh = Open((STRPTR)path, MODE_OLDFILE);
    if (!fh) return -2;

    if (Read(fh, hdr, 12) == 12 && hdr[0] == MAKE_ID('F','O','R','M')) {
        ULONG formEnd = hdr[1] + 8;
        ULONG pos = 12;
        memcpy(formType, &hdr[2], 4);
        formType[4] = 0;
        while (pos + 8 <= formEnd) {
            ULONG ch[2];
            if (Read(fh, ch, 8) != 8) break;
            pos += 8;
            if (ch[0] == chunkId) {
                LONG n = (ch[1] < (ULONG)maxLen) ? (LONG)ch[1] : maxLen;
                if (Read(fh, dest, n) == n) result = (LONG)ch[1];
                break;
            }
            {
                ULONG skip = (ch[1] + 1) & ~1UL;
                if (Seek(fh, (LONG)skip, OFFSET_CURRENT) < 0) break;
                pos += skip;
            }
        }
    } else {
        result = -3; /* not IFF: maybe a compressed .Z left from the disk */
    }
    Close(fh);
    return result;
}

static void probeCatalog(const char *catName)
{
    struct Catalog *cat;

    cat = OpenCatalog(NULL, (STRPTR)catName, OC_BuiltInLanguage, (ULONG)"english", TAG_DONE);
    if (!cat) {
        printf("  %-24s no catalog (english, or not installed)\n", catName);
        return;
    }
    printf("  %-24s cat_Language=\"%s\" cat_CodeSet=%lu %s  v%d.%d\n",
           catName,
           cat->cat_Language ? (char *)cat->cat_Language : "(null)",
           (unsigned long)cat->cat_CodeSet, mibName(cat->cat_CodeSet),
           (int)cat->cat_Version, (int)cat->cat_Revision);

    if (cat->cat_Language) {
        char path[256];
        UBYTE cset[32];
        char form[8];
        LONG n;

        snprintf(path, sizeof(path), "LOCALE:Catalogs/%s/%s", (char *)cat->cat_Language, catName);
        n = readIffChunk(path, MAKE_ID('C','S','E','T'), cset, (LONG)sizeof(cset), form);
        if (n >= 4) {
            ULONG mib = ((ULONG)cset[0] << 24) | ((ULONG)cset[1] << 16) | ((ULONG)cset[2] << 8) | cset[3];
            printf("  %-24s file CSET=%lu %s  (%s)\n", "", (unsigned long)mib, mibName(mib), path);
        } else if (n == -2) {
            printf("  %-24s file not found: %s\n", "", path);
        } else if (n == -3) {
            printf("  %-24s file is not IFF (compressed?): %s\n", "", path);
        } else {
            printf("  %-24s no CSET chunk (FORM %s): %s\n", "", form, path);
        }
    }
    CloseCatalog(cat);
}

/* ------------------------------------------------------------------ */

static void probeDiskfont(void)
{
    if (!DiskfontBase) return;

    if (DiskfontBase->lib_Version >= 45) {
        LONG cs = GetDiskFontCtrl(DFCTRL_CHARSET);
        printf("  GetDiskFontCtrl(DFCTRL_CHARSET) = %ld %s\n", (long)cs, mibName((ULONG)cs));

        /* ObtainCharsetInfo() was added in 46.10. Check that the vector
         * exists before the call: -126 must be inside the jump table. */
        if (DiskfontBase->lib_Version >= 46 && DiskfontBase->lib_NegSize >= 126) {
            ULONG name = ObtainCharsetInfo(DFCS_NUMBER, (ULONG)cs, DFCS_NAME);
            ULONG mime = ObtainCharsetInfo(DFCS_NUMBER, (ULONG)cs, DFCS_MIMENAME);
            ULONG map  = ObtainCharsetInfo(DFCS_NUMBER, (ULONG)cs, DFCS_MAPTABLE);
            printf("  ObtainCharsetInfo(%ld): name=\"%s\" mime=\"%s\" maptable=%s\n",
                   (long)cs,
                   name ? (char *)name : "(null)",
                   mime ? (char *)mime : "(null)",
                   map ? "yes" : "no");
            if (map) {
                const ULONG *t = (const ULONG *)map;
                printf("    map[0xC9]=U+%04lX map[0xE9]=U+%04lX map[0xA8]=U+%04lX map[0xF0]=U+%04lX\n",
                       (unsigned long)t[0xC9], (unsigned long)t[0xE9],
                       (unsigned long)t[0xA8], (unsigned long)t[0xF0]);
            }
            /* which charsets does it know? */
            {
                ULONG n = 3;
                int count = 0;
                printf("  known charsets:");
                while (count < 64) {
                    ULONG next = ObtainCharsetInfo(DFCS_NUMBER, n, DFCS_NEXTNUMBER);
                    if (next == 0 || next <= n) break;
                    printf(" %lu", (unsigned long)next);
                    n = next;
                    count++;
                }
                printf("%s\n", count ? "" : " (none)");
            }
        } else {
            printf("  ObtainCharsetInfo() not available\n");
        }
    } else {
        printf("  diskfont < 45: no GetDiskFontCtrl()\n");
    }
}

/* ------------------------------------------------------------------ */

static void probeKeymapNames(void)
{
    struct KeyMapResource *kr;
    struct KeyMap *defKm = AskKeyMapDefault();
    char names[16][32];
    int defIndex = -1, count = 0, i;

    kr = (struct KeyMapResource *)OpenResource((STRPTR)"keymap.resource");
    if (!kr) {
        printf("  keymap.resource not found\n");
        return;
    }
    /* Copy the names under Forbid(), print them after. */
    Forbid();
    {
        struct Node *n;
        for (n = kr->kr_List.lh_Head; n->ln_Succ && count < 16; n = n->ln_Succ) {
            struct KeyMapNode *kn = (struct KeyMapNode *)n;
            strncpy(names[count], n->ln_Name ? n->ln_Name : "(null)", sizeof(names[0]) - 1);
            names[count][sizeof(names[0]) - 1] = 0;
            if (&kn->kn_KeyMap == defKm) defIndex = count;
            count++;
        }
    }
    Permit();

    printf("  default keymap: %s\n", defIndex >= 0 ? names[defIndex] : "(not in keymap.resource list)");
    printf("  loaded keymaps:");
    for (i = 0; i < count; i++) printf(" %s", names[i]);
    printf("\n");
}

/* Keys of the 3 letter rows, plus a few punctuation keys. */
static const UBYTE probeKeys[] = {
    0x00, 0x01, 0x02, 0x0b, 0x0c, 0x0d,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b,
    0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a
};

static const UWORD probeQuals[4] = {
    0, IEQUALIFIER_LSHIFT, IEQUALIFIER_LALT, IEQUALIFIER_LSHIFT | IEQUALIFIER_LALT
};

static void printMapped(UBYTE *buf, LONG n)
{
    char cell[16];
    int len = 0, k;

    if (n <= 0) {
        strcpy(cell, n == 0 ? "--" : "ovf");
    } else {
        cell[0] = 0;
        for (k = 0; k < n && k < 3; k++)
            len += sprintf(cell + len, "%02X", (unsigned)buf[k]);
        if (n > 3) strcat(cell, "+");
    }
    printf(" %-8s", cell);
}

static void probeMapRawKey(void)
{
    struct InputEvent ie;
    UBYTE buf[16];
    ULONG highPlain = 0, highAlt = 0;
    unsigned i, q;

    printf("  raw  plain    shift    alt      shift+alt   (hex bytes, -- = none/dead)\n");
    for (i = 0; i < sizeof(probeKeys); i++) {
        printf("  %02X  ", (unsigned)probeKeys[i]);
        for (q = 0; q < 4; q++) {
            LONG n;
            memset(&ie, 0, sizeof(ie));
            ie.ie_Class     = IECLASS_RAWKEY;
            ie.ie_Code      = probeKeys[i];
            ie.ie_Qualifier = probeQuals[q];
            n = MapRawKey(&ie, (STRPTR)buf, (LONG)sizeof(buf), NULL);
            printMapped(buf, n);
            if (n == 1 && buf[0] >= 0xA0) {
                if (q < 2) highPlain++; else highAlt++;
            }
        }
        printf("\n");
    }
    printf("  bytes >= 0xA0: %lu without Alt, %lu with Alt\n",
           (unsigned long)highPlain, (unsigned long)highAlt);
}

/* ------------------------------------------------------------------ */

static void probeFonts(void)
{
    struct Screen *scr;

    if (GfxBase && GfxBase->DefaultFont) {
        struct TextFont *tf = GfxBase->DefaultFont;
        printf("  graphics DefaultFont: \"%s\" %d\n",
               tf->tf_Message.mn_Node.ln_Name ? tf->tf_Message.mn_Node.ln_Name : "(null)",
               (int)tf->tf_YSize);
    }
    if (IntuitionBase && (scr = LockPubScreen(NULL)) != NULL) {
        if (scr->Font)
            printf("  default pubscreen Font: \"%s\" %d\n",
                   scr->Font->ta_Name ? (char *)scr->Font->ta_Name : "(null)",
                   (int)scr->Font->ta_YSize);
        if (scr->RastPort.Font)
            printf("  default pubscreen RastPort font: \"%s\" %d\n",
                   scr->RastPort.Font->tf_Message.mn_Node.ln_Name ? scr->RastPort.Font->tf_Message.mn_Node.ln_Name : "(null)",
                   (int)scr->RastPort.Font->tf_YSize);
        UnlockPubScreen(NULL, scr);
    }

    /* Font prefs: fp_Name of each FONT chunk (struct FontPrefs, offset 28) */
    {
        BPTR fh = Open((STRPTR)"ENV:Sys/font.prefs", MODE_OLDFILE);
        if (fh) {
            static UBYTE data[2048];
            LONG n = Read(fh, data, (LONG)sizeof(data));
            LONG i = 12;
            Close(fh);
            while (i + 8 <= n) {
                ULONG id   = ((ULONG)data[i] << 24) | ((ULONG)data[i+1] << 16) | ((ULONG)data[i+2] << 8) | data[i+3];
                ULONG size = ((ULONG)data[i+4] << 24) | ((ULONG)data[i+5] << 16) | ((ULONG)data[i+6] << 8) | data[i+7];
                if (id == MAKE_ID('F','O','N','T') && size >= 29 && i + 8 + (LONG)size <= n) {
                    const UBYTE *fp = data + i + 8;
                    static const char *types[] = { "Workbench icons", "system (fixed)", "screen" };
                    UWORD type = (UWORD)((fp[14] << 8) | fp[15]);
                    UWORD ysize = (UWORD)((fp[24] << 8) | fp[25]);
                    printf("  font.prefs %-16s \"%.*s\" %d\n", type < 3 ? types[type] : "?",
                           (int)(size - 28), (const char *)fp + 28, (int)ysize);
                }
                i += 8 + (LONG)((size + 1) & ~1UL);
            }
        } else {
            printf("  ENV:Sys/font.prefs not found\n");
        }
    }
}

/* ------------------------------------------------------------------ */
/* keymapcodes.library, if installed: what it detects, and the Q key. */

static void probeKeymapCodes(void)
{
    struct Library *KeymapCodesBase = OpenLibrary((STRPTR)"keymapcodes.library", 1);
    ULONG cs;
    unsigned q;

    if (!KeymapCodesBase) {
        printf("  keymapcodes.library not installed\n");
        return;
    }
    printLibVersion("keymapcodes.library", KeymapCodesBase);
    cs = KMC_GetKeymapCodeSet(NULL);
    printf("  KMC_GetKeymapCodeSet(NULL) = %lu \"%s\"\n", (unsigned long)cs,
           KMC_CodeSetName(cs) ? (const char *)KMC_CodeSetName(cs) : "(null)");
    if (KeymapBase) {
        printf("  key 0x10:");
        for (q = 0; q < 4; q++) {
            struct InputEvent ie;
            UBYTE buf[8];
            LONG n;
            memset(&ie, 0, sizeof(ie));
            ie.ie_Class     = IECLASS_RAWKEY;
            ie.ie_Code      = 0x10;
            ie.ie_Qualifier = probeQuals[q];
            n = MapRawKey(&ie, (STRPTR)buf, (LONG)sizeof(buf), NULL);
            if (n == 1)
                printf("  %02X->U+%04lX", (unsigned)buf[0], (unsigned long)KMC_CodeToUnicode(cs, buf[0]));
            else
                printf("  --");
        }
        printf("\n");
    }
    CloseLibrary(KeymapCodesBase);
}

/* ------------------------------------------------------------------ */

int main(void)
{
    (void)verStr;

    LocaleBase    = (struct LocaleBase *)OpenLibrary((STRPTR)"locale.library", 38);
    KeymapBase    = OpenLibrary((STRPTR)"keymap.library", 37);
    DiskfontBase  = OpenLibrary((STRPTR)"diskfont.library", 36);
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 37);

    printf("== libraries\n");
    printLibVersion("exec.library",     (struct Library *)SysBase);
    printLibVersion("graphics.library", (struct Library *)GfxBase);
    printLibVersion("locale.library",   (struct Library *)LocaleBase);
    printLibVersion("keymap.library",   KeymapBase);
    printLibVersion("diskfont.library", DiskfontBase);

    printf("\n== locale\n");
    if (LocaleBase) {
        struct Locale *loc = OpenLocale(NULL);
        if (loc) {
            int i;
            printf("  loc_LocaleName   \"%s\"\n", loc->loc_LocaleName ? (char *)loc->loc_LocaleName : "(null)");
            printf("  loc_LanguageName \"%s\"\n", loc->loc_LanguageName ? (char *)loc->loc_LanguageName : "(null)");
            printf("  loc_CodeSet      %lu %s\n", (unsigned long)loc->loc_CodeSet, mibName(loc->loc_CodeSet));
            for (i = 0; i < 10 && loc->loc_PrefLanguages[i]; i++)
                printf("  loc_PrefLanguages[%d] \"%s\"\n", i, (char *)loc->loc_PrefLanguages[i]);
            CloseLocale(loc);
        }
    }

    printf("\n== environment\n");
    printEnv("Language");
    printEnv("Charset");
    printEnv("diskfont");
    printEnv("Keymap");

    printf("\n== catalogs\n");
    if (LocaleBase) {
        probeCatalog("sys/workbench.catalog");
        probeCatalog("sys/libs.catalog");
        probeCatalog("sys/system.catalog");
    }

    printf("\n== diskfont\n");
    probeDiskfont();

    printf("\n== keymap\n");
    if (KeymapBase) {
        probeKeymapNames();
        probeMapRawKey();
    }

    printf("\n== fonts\n");
    probeFonts();

    printf("\n== keymapcodes\n");
    probeKeymapCodes();

    if (IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
    if (DiskfontBase)  CloseLibrary(DiskfontBase);
    if (KeymapBase)    CloseLibrary(KeymapBase);
    if (LocaleBase)    CloseLibrary((struct Library *)LocaleBase);
    return 0;
}
