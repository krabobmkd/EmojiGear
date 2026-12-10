#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/utility.h>
#include <proto/layers.h>
#include <proto/cybergraphics.h>
#include <workbench/startup.h>
#include "bdbprintf.h"

/* libnix20 ADD2INIT/ADD2EXIT registrations are walked by ncrt0.S callfuncs,
   which is never linked (-nostartfiles).  We must call the critical ones
   explicitly.  Functions we need to call:
     __initmalloc  (-50)  sets up libnix malloc pool semaphore
     __initstdio   (-30)  initialises __sF[0..2] (stdin/stdout/stderr)
   Without __initstdio, __sF[2] (stderr) stays NULL.  libpng's default error
   handler calls fprintf(stderr,...) → NULL deref → crash on any PNG error.
   Note: this BSS is library-local, completely separate from the host process. */
extern void __initmalloc(void);
extern void __initstdio(void);
extern void __exitstdio(void);
extern void __exitmalloc(void);

/* Required by __initstdio (_WBenchMsg == NULL means CLI context). */
struct WBStartup *_WBenchMsg = NULL;

/* utf8rastport.c: one-time setup/teardown of the shared font pool (see
 * urp_internal.h's struct URPSharedFace/URPSharedSize design comment).
 * Must run exactly once per library residency: CLibInit is guarded by
 * DOSBase (LibOpen calls it on every 0 -> 1 open count transition),
 * CLibExpunge runs once when the library is really unloaded. */
extern int  urp_shared_fonts_init(void);
extern void urp_shared_fonts_cleanup(void);
extern void urp_shared_cluts_init(void);

struct DosLibrary      *DOSBase       ;
struct GfxBase         *GfxBase       ;
struct IntuitionBase   *IntuitionBase ;
struct Library         *UtilityBase   ;
struct Library         *LayersBase    ;
struct Library         *CyberGfxBase  ;

const char VersionString[] = "utf8rastport.library 7.0 ("__DATE__")";
const char Lib_ID[]= "utf8rastport.library";


void CLibClose();
void CLibExpunge();

int CLibInit()
{
    /* LibOpen calls us each time the open count goes from 0 to 1, which
     * also happens again when all users closed us but we were not
     * expunged meanwhile: everything is still set up then, keep it. */
    if (DOSBase) return 0;

    bdbprintf_init(); /* before anything below can possibly trace */

    DOSBase = NULL;
    GfxBase = NULL;
    IntuitionBase = NULL;
    UtilityBase = NULL;
    LayersBase = NULL;
    CyberGfxBase = NULL;

    DOSBase = (struct DosLibrary*)OpenLibrary("dos.library",32);
    if(!DOSBase) goto failinit;
    GfxBase = (struct GfxBase*) OpenLibrary("graphics.library",39);
    if(!GfxBase) goto failinit;
    IntuitionBase = (struct IntuitionBase*)OpenLibrary("intuition.library",39);
    if(!IntuitionBase) goto failinit;
    UtilityBase = OpenLibrary("utility.library",39);
    if(!UtilityBase) goto failinit;
    LayersBase = OpenLibrary("layers.library",39);
    if(!LayersBase) goto failinit;
        /* CyberGfxBase NULL accepted */
    CyberGfxBase = OpenLibrary("cybergraphics.library", 1);

    if (!urp_shared_fonts_init()) goto failinit;
    urp_shared_cluts_init();

    /* success is 0 */
    return 0;
failinit:
    CLibExpunge();
    return 1;
}
void CLibClose()
{
    // actually keep open
}
void CLibExpunge()
{
    urp_shared_fonts_cleanup();

    if(CyberGfxBase) CloseLibrary(CyberGfxBase);
    CyberGfxBase = NULL;
    if(LayersBase) CloseLibrary(LayersBase);
    LayersBase = NULL;
    if(UtilityBase) CloseLibrary(UtilityBase);
    UtilityBase = NULL;
    if(IntuitionBase) CloseLibrary(IntuitionBase);
    IntuitionBase = NULL;
    if(GfxBase) CloseLibrary(GfxBase);
    GfxBase = NULL;
    if(DOSBase) CloseLibrary(DOSBase);
    DOSBase = NULL;


}

/* stubs for missing startup */
void exit(int c)
{

}
