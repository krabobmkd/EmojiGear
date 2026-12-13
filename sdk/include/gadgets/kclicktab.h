#ifndef GADGETS_KCLICKTAB_H
#define GADGETS_KCLICKTAB_H
/*
 * kclicktab.h - public API for kclicktab.gadget
 *
 * A tab bar BOOPSI gadget, replacement for the OS3.2 clicktab.gadget (v47)
 * that also works with OS3.5/OS3.9.
 *
 * It deliberately uses the very same attributes (CLICKTAB_xxx for the gadget,
 * TNA_xxx for the tab nodes) with the same values as <gadgets/clicktab.h>.
 * The library functions also have the same offsets and registers, so there
 * are two ways to use it:
 *
 *  1. Keep all the source code as it is for clicktab.gadget, and just change
 *     the name of the library opened:
 *       ClickTabBase = OpenLibrary("gadgets/kclicktab.gadget", 6);
 *
 *  2. Use <proto/kclicktab.h>, KClickTabBase, KCLICKTAB_GetClass(),
 *     AllocKClickTabNode()... so both classes can be used by one program.
 *
 * Never mix nodes of one class with gadgets of the other: the node structures
 * are private and different.
 *
 * See sdk/autodocs/kclicktab_gc.doc for what is different from clicktab.gadget.
 */

#include <gadgets/clicktab.h>

/* The OS3.5/OS3.9 NDK clicktab.h stops at TNA_Disabled and
 * CLICKTAB_PageGroupBackFill. Complete it with the OS3.2 (v47) values. */

#ifndef TNA_CloseGadget
#define TNA_CloseGadget             (TNA_Dummy+13)
#endif
#ifndef TNA_HelpText
#define TNA_HelpText                (TNA_Dummy+15)
#endif

#ifndef CLICKTAB_Total
#define CLICKTAB_Total              (CLICKTAB_Dummy+10)
#endif
#ifndef CLICKTAB_PageGroupBorder
#define CLICKTAB_PageGroupBorder    (CLICKTAB_Dummy+11)
#endif
#ifndef CLICKTAB_AutoFit
#define CLICKTAB_AutoFit            (CLICKTAB_Dummy+12)
#endif
#ifndef CLICKTAB_AutoTabNumbering
#define CLICKTAB_AutoTabNumbering   (CLICKTAB_Dummy+13)
#endif
#ifndef CLICKTAB_CloseImage
#define CLICKTAB_CloseImage         (CLICKTAB_Dummy+14)
#endif
#ifndef CLICKTAB_Closed
#define CLICKTAB_Closed             (CLICKTAB_Dummy+15)
#endif
#ifndef CLICKTAB_NodeClosed
#define CLICKTAB_NodeClosed         (CLICKTAB_Dummy+16)
#endif
#ifndef CLICKTAB_ClosePlacement
#define CLICKTAB_ClosePlacement     (CLICKTAB_Dummy+17)
#endif
#ifndef CLICKTAB_MinorLabelChange
#define CLICKTAB_MinorLabelChange   (CLICKTAB_Dummy+19)
#endif

#ifndef PLACECLOSE_LEFT
#define PLACECLOSE_LEFT  0
#define PLACECLOSE_RIGHT 1
#endif

#endif /* GADGETS_KCLICKTAB_H */
