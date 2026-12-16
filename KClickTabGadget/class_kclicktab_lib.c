/*
 * KClickTab gadget - class registration (MakeClass / FreeClass).
 */
#include <proto/exec.h>
#include <proto/intuition.h>

#include "kclicktab_private.h"

struct GfxBase       *GfxBase       = NULL;
struct IntuitionBase *IntuitionBase = NULL;
struct Library       *UtilityBase   = NULL;
struct Library       *LayersBase    = NULL;
struct Library       *DiskfontBase  = NULL;
struct Library       *ChooserBase   = NULL;
struct Library       *BevelBase     = NULL;

/* must be the same numbers as VERSION/REVISION in libinit.s */
const char VersionString[] = "kclicktab.gadget 44.1 (" __DATE__ ")";
const char Lib_ID[]        = "kclicktab.gadget";

Class *KClickTabClass = NULL;

static void closeLibs(void)
{
    if (BevelBase)     { CloseLibrary(BevelBase);     BevelBase = NULL; }
    if (ChooserBase)   { CloseLibrary(ChooserBase);   ChooserBase = NULL; }
    if (DiskfontBase)  { CloseLibrary(DiskfontBase);  DiskfontBase = NULL; }
    if (LayersBase)    { CloseLibrary(LayersBase);    LayersBase = NULL; }
    if (UtilityBase)   { CloseLibrary(UtilityBase);   UtilityBase = NULL; }
    if (IntuitionBase) { CloseLibrary((struct Library *)IntuitionBase); IntuitionBase = NULL; }
    if (GfxBase)       { CloseLibrary((struct Library *)GfxBase);       GfxBase = NULL; }
}

/* called by libinit.s when opened by a first user. 0 is success. */
int KClickTab_Init(void)
{
    if (KClickTabClass) return 0;

    GfxBase       = (struct GfxBase *)OpenLibrary("graphics.library", 39);
    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 39);
    UtilityBase   = OpenLibrary("utility.library", 39);
    LayersBase    = OpenLibrary("layers.library", 39);
    /* exists since OS3.5, like clicktab.gadget itself */
    ChooserBase   = OpenLibrary("gadgets/chooser.gadget", 42);
    /* accept failure over these */
    BevelBase     = OpenLibrary("images/bevel.image", 42);
    DiskfontBase  = OpenLibrary("diskfont.library", 36);

    if (GfxBase && IntuitionBase && UtilityBase && LayersBase && ChooserBase)
    {
        KClickTabClass = MakeClass("kclicktab.gadget", "gadgetclass", NULL,
                                   sizeof(KClickTabData), 0);
    }
    if (!KClickTabClass)
    {
        closeLibs();
        return 1;
    }

    KClickTabClass->cl_Dispatcher.h_Entry    = (ULONG (*)())KClickTab_Dispatch;
    KClickTabClass->cl_Dispatcher.h_SubEntry = NULL;
    KClickTabClass->cl_Dispatcher.h_Data     = NULL;
    AddClass(KClickTabClass);
    return 0;
}

/* called by libinit.s at expunge.
 * Returns 0 (and keeps everything) if objects of the class are still
 * alive, 1 when the class is gone and the library can be unloaded. */
int KClickTab_Exit(void)
{
    if (KClickTabClass)
    {
        RemoveClass(KClickTabClass);
        if (!FreeClass(KClickTabClass))
        {
            AddClass(KClickTabClass);
            return 0;
        }
        KClickTabClass = NULL;
    }
    closeLibs();
    return 1;
}

Class *KCLICKTAB_GetClass(void)
{
    return KClickTabClass;
}
