#ifndef GADGETS_KCLICKTAB_H
#define GADGETS_KCLICKTAB_H
/*
 * kclicktab.h - public API for kclicktab.gadget
 *
 * A tab bar BOOPSI gadget, with optional close buttons, a drop-down list of
 * all tabs when they do not fit, and an optional embedded page group.
 *
 * Its attributes are CLICKTAB_xxx for the gadget and TNA_xxx for the tab
 * nodes, defined in <gadgets/clicktab.h>, included here.
 *
 * Use <proto/kclicktab.h>, KClickTabBase, KCLICKTAB_GetClass(),
 * AllocKClickTabNode()... Tab nodes must come from AllocKClickTabNode().
 *
 * See sdk/autodocs/kclicktab_gc.doc.
 */

#include <gadgets/clicktab.h>

/* Some versions of <gadgets/clicktab.h> do not define all of these. */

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
