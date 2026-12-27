/*
 * keymapcodes_lib.c - library bases, version strings, open/expunge.
 * Called by libinit.s.
 */
#include <exec/types.h>
#include <proto/exec.h>

struct DosLibrary *DOSBase    = NULL;
struct LocaleBase *LocaleBase = NULL;
struct Library    *KeymapBase = NULL;

/* must be the same numbers as VERSION/REVISION in libinit.s */
const char VersionString[] = "keymapcodes.library 1.0 (27.12.2026)\r\n";
const char Lib_ID[]        = "keymapcodes.library";
/* for the Version command */
const char VerTag[] __attribute__((used)) = "$VER: keymapcodes.library 1.0 (27.12.2026)";

void CLibExpunge(void);

/* LibOpen calls it when the open count goes from 0 to 1. 0 is success. */
int CLibInit(void)
{
    if (DOSBase) return 0; /* still set up from a previous opening */

    DOSBase = (struct DosLibrary *)OpenLibrary((CONST_STRPTR)"dos.library", 36);
    if (!DOSBase) return 1;
    /* both optional: detection just skips what they give */
    LocaleBase = (struct LocaleBase *)OpenLibrary((CONST_STRPTR)"locale.library", 38);
    KeymapBase = OpenLibrary((CONST_STRPTR)"keymap.library", 37);
    return 0;
}

void CLibClose(void)
{
    /* keep the libraries open until expunge */
}

void CLibExpunge(void)
{
    if (KeymapBase) { CloseLibrary(KeymapBase); KeymapBase = NULL; }
    if (LocaleBase) { CloseLibrary((struct Library *)LocaleBase); LocaleBase = NULL; }
    if (DOSBase)    { CloseLibrary((struct Library *)DOSBase); DOSBase = NULL; }
}
