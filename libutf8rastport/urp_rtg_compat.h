#ifndef URP_RTG_COMPAT_H
#define URP_RTG_COMPAT_H
/*
 * RTG (accelerated 15/16/24/32-bit chunky bitmap) pixel-format detection.
 *
 * On AmigaOS3, RTG boards are driven by a separate cybergraphics.library
 * (CyberGraphX) or Picasso96, which must be opened at runtime and queried
 * through GetCyberMapAttr() - CyberGfxBase may legitimately be NULL (no
 * RTG board/driver present), which is why the OS3 path below always
 * checks it first.
 *
 * On AmigaOS4.1+, Hyperion folded P96/CGX support directly into
 * graphics.library ("RTG functionality was completely integrated
 * straight into the native PowerPC graphics.library, rendering
 * standalone RTG subsystems obsolete"), reachable through the plain
 * GetBitMapAttr(bm, BMA_PIXELFORMAT) tag added at V54 - no
 * cybergraphics.library involved at all. cybergraphx/cybergraphics.h is
 * still pulled in there, but only for the shared PIXFMT_* constants.
 */
#include <proto/graphics.h>

#ifdef __amigaos4__
    #include <cybergraphx/cybergraphics.h>

    #define URP_HAVE_RTG(bm)    (1)
    #define URP_RTG_PIXFMT(bm)  GetBitMapAttr((bm), BMA_PIXELFORMAT)
#else
    #include <cybergraphics/cybergraphics.h>
    #include <proto/cybergraphics.h>

    extern struct Library *CyberGfxBase;

    #define URP_HAVE_RTG(bm) \
        (CyberGfxBase != NULL && GetCyberMapAttr((bm), CYBRMATTR_ISCYBERGFX) != 0)
    #define URP_RTG_PIXFMT(bm)  GetCyberMapAttr((bm), CYBRMATTR_PIXFMT)
#endif

/* Ensure PIXFMT_LUT8 is defined even if the CGX header omits it. */
#ifndef PIXFMT_LUT8
#define PIXFMT_LUT8  0
#endif

#endif /* URP_RTG_COMPAT_H */
