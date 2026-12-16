/*
 * kclicktab_private.h - internal data structures and prototypes.
 * Do not include outside KClickTabGadget/.
 *
 * -- Who runs what --
 * The GM_GOACTIVE/HANDLEINPUT/GOINACTIVE/HELPTEST methods run on the
 * input.device task, OM_SET on the application task, GM_RENDER on both.
 *
 * So the gadget never keeps a pointer to the label list of the application:
 * CLICKTAB_Labels copies everything it needs to a private KTabSet. The app is
 * then free to change or delete its nodes whenever it wants.
 *
 * inst->sem protects the KTabSet and all that is computed from it.
 * Lock order is always: layer first, then inst->sem. So: NEVER call
 * ObtainGIRPort(), another object, or a notification while owning inst->sem
 * (drawing is ok when the layer was locked before, see kct_render()).
 */
#ifndef KCLICKTAB_PRIVATE_H
#define KCLICKTAB_PRIVATE_H

#include <exec/types.h>
#include <exec/lists.h>
#include <exec/semaphores.h>
#include <graphics/rastport.h>
#include <graphics/text.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <intuition/classes.h>
#include <intuition/classusr.h>
#include <intuition/gadgetclass.h>
#include <intuition/cghooks.h>
#include <intuition/imageclass.h>
#include <intuition/icclass.h>

#include <reaction/reaction.h>
#include <gadgets/kclicktab.h>
#include "compilers.h"

/* Not in the older NDKs */
#ifndef GA_GadgetHelpText
#define GA_GadgetHelpText   (GA_Dummy+45)
#endif
#ifndef GM_QUERYHOVERED
#define GM_QUERYHOVERED     (15)
#endif
#ifndef GM_HANDLESCROLL
#define GM_HANDLESCROLL     (14)
#endif

/* =========================================================================
 * Geometry, in pixels
 * ========================================================================= */
#define KCT_MARGIN      2   /* left and right of the whole bar */
#define KCT_SPACING     4   /* between two tabs, background is visible there */
#define KCT_CORNER      3   /* pixels of the diagonal at upper corners */
#define KCT_RAISE       2   /* the selected tab is higher than others */
#define KCT_PADX        8   /* between tab border and content */
#define KCT_PADY        2
#define KCT_GAP         4   /* between close button, image and text */
#define KCT_CLOSESIZE   9   /* built-in close button, when no CLICKTAB_CloseImage */
#define KCT_CHOOSERW    20  /* arrow-only drop-down chooser, see chooser autodoc */
#define KCT_CHOOSERGAP  4   /* between last tab and chooser */
#define KCT_MAXBEVEL    3   /* max lines of a border. <= KCT_CORNER */
/* what is around the content: raise + top border + padding*2 + base line,
 * the last being as thick as the top border */
#define KCT_EXTRAH(inst) (KCT_RAISE + KCT_PADY*2 + (inst)->bevel.topN * 2)

/* =========================================================================
 * Look of the buttons in ReAction preferences, see class_kclicktab_bevel.c
 * ========================================================================= */
struct KBevel {
    WORD  sideN, topN;          /* number of lines, at least 1 */
    UWORD left [KCT_MAXBEVEL];  /* their pens, from outside to inside */
    UWORD top  [KCT_MAXBEVEL];
    UWORD right[KCT_MAXBEVEL];
    UWORD fill;                 /* pen of the inside: not always BACKGROUNDPEN */
};

/* For REACTION_SpecialPens. The NDK has it in <reaction/reaction_class.h> or
 * <reaction/reaction_author.h>, with another name in each... */
struct KSpecialPens {
    WORD version;               /* 0 */
    LONG darkPen;
    LONG lightPen;
};

#define KCT_FONTNAMESIZE 128

/* =========================================================================
 * Tab node, what AllocKClickTabNodeA() returns. Owned by the application.
 * ========================================================================= */
struct KClickTabNode {
    struct Node   ktn_Node;
    STRPTR        ktn_Text;       /* private copy or NULL */
    STRPTR        ktn_HelpText;   /* private copy or NULL */
    APTR          ktn_UserData;
    struct Image *ktn_Image;
    struct Image *ktn_SelImage;
    LONG          ktn_Number;     /* valid if ktn_HasNumber */
    LONG          ktn_TextPen;    /* -1: default */
    BOOL          ktn_HasNumber;
    BOOL          ktn_Disabled;
    BOOL          ktn_CloseGadget;
};

/* =========================================================================
 * Private copy of the tabs
 * ========================================================================= */
struct KTab {
    struct Node  *node;         /* only ever returned to the app, never read */
    STRPTR        text;         /* never NULL */
    STRPTR        helpText;     /* can be NULL */
    struct Image *image;
    struct Image *selImage;
    LONG          number;
    LONG          labelPen;
    UWORD         textLen;
    WORD          textW;        /* set by kct_measure() */
    WORD          naturalW;     /* set by kct_measure() */
    WORD          x;            /* from gadget left; set by kct_place_tabs() */
    WORD          w;            /* 0 when the tab is not visible */
    BOOL          disabled;
    BOOL          closable;
};

struct KTabSet {
    WORD          count;
    struct KTab   tabs[1];      /* count elements, then the strings */
};

/* =========================================================================
 * Instance data
 * ========================================================================= */
typedef struct KClickTabData {
    struct SignalSemaphore sem;

    struct KTabSet  *set;           /* NULL: no label list attached */
    LONG             current;       /* value of CLICKTAB_Current: a TNA_Number */
    WORD             curIndex;      /* same as index in set, or -1 */
    WORD             first;         /* first visible tab */
    WORD             itemH;         /* height of the tallest tab content */
    WORD             placedW;       /* gadget width used by last kct_place_tabs() */
    BOOL             overflow;      /* not all tabs fit: chooser is shown */

    /* attributes */
    struct List     *labels;        /* only for OM_GET, never read */
    struct TextFont *ownFont;       /* GA_TextAttr, or NULL */
    struct TextFont *prefsFont;     /* REACTION_TextAttr, or NULL: second choice */
    /* Private copies of what the parent layout gives. They belong to a window
     * that can be closed while we still exist. */
    struct TextAttr  prefsAttr;
    UBYTE            prefsFontName[KCT_FONTNAMESIZE];
    struct KSpecialPens specialPens;
    BOOL             hasSpecialPens;

    struct KBevel    bevel;
    BOOL             bevelDirty;    /* kct_update_bevel() has to work */
    BOOL             bevelKnown;    /* it did at least once */
    struct TextAttr *textAttr;
    struct Image    *closeImage;    /* NULL: use the built-in one */
    WORD             closeW, closeH;
    WORD             closePlacement;
    BOOL             autoFit;
    BOOL             autoNumber;

    struct Hook     *backFill;      /* GA_BackFill given by layout.gadget, or NULL */

    struct TextFont *measuredFont;  /* font of the last kct_measure(), NULL: to redo */

    /* notification */
    Object          *target;
    struct TagItem  *icMap;
    struct Node     *closedNode;    /* CLICKTAB_NodeClosed */
    LONG             closedNumber;  /* CLICKTAB_Closed */

    /* input state, only between GM_GOACTIVE and GM_GOINACTIVE */
    WORD             hotIndex;      /* tab displayed as selected while the mouse
                                     * button is down, or -1 */
    WORD             closeIndex;    /* tab whose close button is held, or -1 */
    BOOL             closeOver;     /* and mouse is over it */
    BOOL             needRedraw;    /* at GM_GOINACTIVE */
    WORD             hoverIndex;    /* last GM_HELPTEST hit or -1 */

    /* the chooser that gives access to all tabs on overflow */
    Object          *chooser;
    struct List     *chooserList;
    struct KTabSet  *chooserSet;    /* the set whose strings chooserList uses */
    BOOL             chooserActive; /* input is forwarded to it */
    BOOL             chooserInactivePending; /* it must receive GM_GOINACTIVE */
    BOOL             chooserUpdating;   /* its labels are being changed */
    BOOL             chooserStale;      /* labels changed while it was active */
    LONG             chooserTerm;
    struct IBox      chooserBox;    /* last one given to it. Width 0: never done */

    /* CLICKTAB_PageGroup: a page.gadget under the bar, inside a frame.
     * See class_kclicktab_page.c */
    Object          *page;
    Object          *layoutParent;  /* LAYOUT_Parent, given to the page too */
    struct Hook     *pageBackFill;  /* CLICKTAB_PageGroupBackFill, or NULL */
    BOOL             pageBorder;    /* CLICKTAB_PageGroupBorder */
    BOOL             pageActive;    /* mouse input is forwarded to it */
    BOOL             pageInactivePending; /* it must receive GM_GOINACTIVE */
    BOOL             pageKeyActive; /* last GM_KEYTEST hit was for it */
    BOOL             pageHovered;   /* last GM_HELPTEST was over it */
    LONG             pageShown;     /* last PAGE_Current given, -1: none yet */
    ULONG            pageLaidOut;   /* bit n: page n had GM_LAYOUT since the
                                     * last initial one */
    struct IBox      pageBox;       /* last one given to it. Width 0: none */
    /* Our own GA_ID. G(o)->GadgetID becomes the one of a gadget of the page
     * when that one sends a GADGETUP, for layout.gadget to report it. */
    UWORD            ownID;
} KClickTabData;

/* Height of the bar: all the gadget, or its top only if there is a page.
 * itemH must have been measured. */
#define KCT_BAR_H(inst, g) ((inst)->page ? \
    (((inst)->itemH + KCT_EXTRAH(inst)) < (g)->Height ? \
     ((inst)->itemH + KCT_EXTRAH(inst)) : (g)->Height) : (g)->Height)

#define KCT_DATA(cl, o)  ((KClickTabData *)INST_DATA((cl), (o)))
#define G(o)             ((struct Gadget *)(o))

/* =========================================================================
 * Prototypes
 * ========================================================================= */
/* class_kclicktab_lib.c */
extern Class *KClickTabClass;

/* class_kclicktab_dispatch.c */
ULONG ASM SAVEDS KClickTab_Dispatch(
    REG(a0, Class *cl), REG(a2, Object *o), REG(a1, Msg msg));

/* class_kclicktab_nodes.c */
struct KTabSet *kct_new_set(struct List *labels, BOOL autoNumber);
struct KTabSet *kct_new_set_from_array(STRPTR *texts);

/* class_kclicktab_attribs.c */
ULONG KClickTab_OnNew    (Class *cl, Object *o, struct opSet *msg);
ULONG KClickTab_OnDispose(Class *cl, Object *o, Msg msg);
ULONG KClickTab_OnSet    (Class *cl, Object *o, struct opSet *msg);
ULONG KClickTab_OnGet    (Class *cl, Object *o, struct opGet *msg);
ULONG KClickTab_OnQueryHovered(Class *cl, Object *o, struct opGet *msg);

/* class_kclicktab_layout.c : pure computing, caller must own inst->sem */
void kct_place_tabs(KClickTabData *inst, WORD gadgetW);
void kct_resolve_current(KClickTabData *inst);
LONG kct_total_width(KClickTabData *inst);
BOOL kct_close_pos(KClickTabData *inst, struct KTab *tab, WORD *x);
WORD kct_tab_at(KClickTabData *inst, WORD mx);
BOOL kct_is_on_close(KClickTabData *inst, WORD index, WORD mx);

/* class_kclicktab_bevel.c */
void  kct_default_bevel(struct KBevel *b, const UWORD *pens);
void  kct_update_bevel(KClickTabData *inst, struct GadgetInfo *gi);

/* class_kclicktab_render.c */
void  kct_measure(KClickTabData *inst, struct GadgetInfo *gi, struct RastPort *rp);
void  kct_render(Class *cl, Object *o, struct GadgetInfo *gi,
                 struct RastPort *rp, BOOL full);
void  kct_render_self(Class *cl, Object *o, struct GadgetInfo *gi, BOOL full);
ULONG KClickTab_OnLayout (Class *cl, Object *o, struct gpLayout *msg);
ULONG KClickTab_OnDomain (Class *cl, Object *o, struct gpDomain *msg);

/* class_kclicktab_input.c */
ULONG KClickTab_OnGoActive   (Class *cl, Object *o, struct gpInput *msg);
ULONG KClickTab_OnHandleInput(Class *cl, Object *o, struct gpInput *msg);
ULONG KClickTab_OnGoInactive (Class *cl, Object *o, struct gpGoInactive *msg);
ULONG KClickTab_OnHelpTest   (Class *cl, Object *o, struct gpHitTest *msg);

/* class_kclicktab_chooser.c */
void  kct_chooser_update (KClickTabData *inst);
void  kct_chooser_disable(KClickTabData *inst, BOOL disabled);
void  kct_chooser_forward(KClickTabData *inst, ULONG tag, ULONG data);
void  kct_chooser_place  (Class *cl, Object *o, struct GadgetInfo *gi, ULONG initial, BOOL force);
void  kct_chooser_dispose(KClickTabData *inst);
ULONG kct_chooser_input  (Class *cl, Object *o, struct gpInput *msg, WORD *pickedIndex);

/* class_kclicktab_render.c, also for the page */
void  kct_erase_hook(struct RastPort *rp, const UWORD *pens, struct Hook *hook,
                     WORD x1, WORD y1, WORD x2, WORD y2);

/* class_kclicktab_page.c : never call with inst->sem owned */
void  kct_page_set     (Class *cl, Object *o, Object *page);
void  kct_page_forward (KClickTabData *inst, ULONG tag, ULONG data);
void  kct_page_sync    (Class *cl, Object *o, struct GadgetInfo *gi);
void  kct_page_domain  (Class *cl, Object *o, struct gpDomain *msg, WORD barH);
void  kct_page_layout  (Class *cl, Object *o, struct GadgetInfo *gi, ULONG initial);
void  kct_page_render  (Class *cl, Object *o, struct GadgetInfo *gi,
                        struct RastPort *rp, ULONG redraw);
BOOL  kct_page_at      (Class *cl, Object *o, WORD my);
ULONG kct_page_input   (Class *cl, Object *o, struct gpInput *msg);
void  kct_page_inactive(Class *cl, Object *o, struct gpGoInactive *msg);
ULONG KClickTab_OnHitTest (Class *cl, Object *o, struct gpHitTest *msg);
ULONG KClickTab_OnPageMethod(Class *cl, Object *o, Msg msg);

#endif /* KCLICKTAB_PRIVATE_H */
