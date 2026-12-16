/*
 * KClickTab gadget - CLICKTAB_PageGroup: the embedded page.gadget.
 *
 * Like with the OS3.2 clicktab.gadget, the page object given by the
 * application is inside our gadget: the bar is at top, the page under it,
 * in a frame that continues the base line of the bar. Our gadget box covers
 * both, and layout.gadget only knows us: we forward it the methods, like
 * layout.gadget does with its children, and like we do with the chooser.
 *
 * Changing pages: PAGE_Current gets the TNA_Number of the current tab, with
 * OM_SET, which never draws. Then we do the GM_LAYOUT, erase and GM_RENDER
 * ourselves, so it doesn't depend on the page doing it (or deferring it).
 *
 * GADGETUP of a gadget in the page: layout.gadget uses the GadgetID of its
 * child, which is us. So while it is reported, G(o)->GadgetID is the one of
 * the page (which has it from its own child). Our own ID is in inst->ownID,
 * and is back at the next activation.
 *
 * Mouse coordinates in gadget methods are relative to the gadget: they are
 * moved by the difference between the two boxes.
 *
 * No inst->sem is owned when the page is called, see kclicktab_private.h.
 */
#include <string.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/layers.h>
#include <proto/alib.h>
#include <gadgets/layout.h>

#include "kclicktab_private.h"

/* Mouse input methods with GADGETUP: these result flags end the activity */
#define KCT_ENDFLAGS (GMR_NOREUSE | GMR_REUSE | GMR_NEXTACTIVE | GMR_PREVACTIVE)

/* Room around the page for the frame, see the drawing in kct_render() */
static void frame_sizes(KClickTabData *inst, WORD *side, WORD *bottom)
{
    if (inst->pageBorder)
    {
        *side   = inst->bevel.sideN;
        *bottom = inst->bevel.topN;
    }
    else *side = *bottom = 0;
}

/* Give it what layout.gadget gave us: font and look of the preferences,
 * background, and the parent layout itself. */
void kct_page_forward(KClickTabData *inst, ULONG tag, ULONG data)
{
    if (inst->page) SetAttrs(inst->page, tag, data, TAG_END);
}

/* CLICKTAB_PageGroup. The old one, if any, is not disposed: it belongs to the
 * application again. */
void kct_page_set(Class *cl, Object *o, Object *page)
{
    KClickTabData *inst = KCT_DATA(cl, o);
    struct Hook   *fill;

    ObtainSemaphore(&inst->sem);
    inst->page                = page;
    inst->pageActive          = FALSE;
    inst->pageInactivePending = FALSE;
    inst->pageKeyActive       = FALSE;
    inst->pageHovered         = FALSE;
    inst->pageShown           = -1;
    inst->pageLaidOut         = 0;
    inst->pageBox.Width       = 0;
    inst->placedW             = -1;
    fill = inst->pageBackFill ? inst->pageBackFill : inst->backFill;
    ReleaseSemaphore(&inst->sem);

    if (!page) return;

    if (inst->layoutParent)
        kct_page_forward(inst, LAYOUT_Parent, (ULONG)inst->layoutParent);
    if (fill)
        kct_page_forward(inst, GA_BackFill, (ULONG)fill);
    if (inst->hasSpecialPens)
        kct_page_forward(inst, REACTION_SpecialPens, (ULONG)&inst->specialPens);
    if (inst->prefsFont)
        kct_page_forward(inst, REACTION_TextAttr, (ULONG)&inst->prefsAttr);
    if (G(o)->Flags & GFLG_DISABLED)
        kct_page_forward(inst, GA_Disabled, TRUE);
    /* PAGE_Current is given by kct_page_sync() */
}

/* Erase the page box with the right hook, then draw the page. */
static void redraw_page(Class *cl, Object *o, struct GadgetInfo *gi)
{
    static const UWORD defaultPens[NUMDRIPENS] = { 0,1,1,2,1,3,1,0,2 };
    KClickTabData   *inst = KCT_DATA(cl, o);
    struct DrawInfo *dri  = gi->gi_DrInfo;
    const UWORD     *pens = (dri && dri->dri_Pens) ? dri->dri_Pens : defaultPens;
    struct RastPort *rp;
    struct IBox      box  = inst->pageBox;
    struct Hook     *hook = inst->pageBackFill ? inst->pageBackFill : inst->backFill;

    if (box.Width <= 0 || box.Height <= 0) return;
    rp = ObtainGIRPort(gi);
    if (!rp) return;

    if (rp->Layer) LockLayerRom(rp->Layer);
    kct_erase_hook(rp, pens, hook, box.Left, box.Top,
                   box.Left + box.Width - 1, box.Top + box.Height - 1);
    if (rp->Layer) UnlockLayerRom(rp->Layer);

    kct_page_render(cl, o, gi, rp, GREDRAW_REDRAW);
    ReleaseGIRPort(rp);
}

/* Make the page show the current tab, if it doesn't already.
 * gi: draw it now. NULL: only PAGE_Current is changed, like with the original
 * the application then has to refresh the window (RethinkLayout()...) */
void kct_page_sync(Class *cl, Object *o, struct GadgetInfo *gi)
{
    KClickTabData  *inst = KCT_DATA(cl, o);
    struct gpLayout l;
    LONG            cur;
    BOOL            change;

    if (!inst->page) return;

    ObtainSemaphore(&inst->sem);
    cur    = inst->current;
    /* no current tab, maybe the labels are detached: keep the page */
    change = (BOOL)(inst->set && inst->curIndex >= 0 && cur != inst->pageShown);
    if (change) inst->pageShown = cur;
    ReleaseSemaphore(&inst->sem);

    if (!change) return;

    SetAttrs(inst->page, PAGE_Current, (ULONG)cur, TAG_END);

    /* never laid out yet: the window will do all */
    if (!gi || inst->pageBox.Width <= 0) return;

    /* A page that never had GM_LAYOUT in this window gets an initial one,
     * as it would have if it had been the current one at opening. */
    l.MethodID    = GM_LAYOUT;
    l.gpl_GInfo   = gi;
    l.gpl_Initial = TRUE;
    if (cur >= 0 && cur < 32)
    {
        if (inst->pageLaidOut & (1UL << cur)) l.gpl_Initial = FALSE;
        inst->pageLaidOut |= (1UL << cur);
    }
    DoMethodA(inst->page, (Msg)&l);

    redraw_page(cl, o, gi);
}

/* GM_DOMAIN: add the one of the page under the bar. barH: of the bar alone. */
void kct_page_domain(Class *cl, Object *o, struct gpDomain *msg, WORD barH)
{
    KClickTabData  *inst = KCT_DATA(cl, o);
    struct gpDomain d    = *msg;
    WORD            side, bottom;
    LONG            w, h;

    if (!inst->page) return;
    frame_sizes(inst, &side, &bottom);

    d.gpd_Domain.Left = d.gpd_Domain.Top = 0;
    d.gpd_Domain.Width = d.gpd_Domain.Height = 0;
    DoMethodA(inst->page, (Msg)&d);

    w = (LONG)d.gpd_Domain.Width + side * 2;
    h = (LONG)barH + d.gpd_Domain.Height + bottom;
    if (w > 32767) w = 32767;
    if (h > 32767) h = 32767;

    /* as large as the page can be, else at least what both need */
    if (msg->gpd_Which == GDOMAIN_MAXIMUM || w > msg->gpd_Domain.Width)
        msg->gpd_Domain.Width = (WORD)w;
    msg->gpd_Domain.Height = (WORD)h;
}

/* GM_LAYOUT: give the page all the room under the bar, in the frame */
void kct_page_layout(Class *cl, Object *o, struct GadgetInfo *gi, ULONG initial)
{
    KClickTabData  *inst = KCT_DATA(cl, o);
    struct Gadget  *g    = G(o);
    struct gpLayout l;
    struct IBox     box;
    WORD            side, bottom, barH;
    LONG            cur;

    if (!inst->page) return;

    ObtainSemaphore(&inst->sem);
    frame_sizes(inst, &side, &bottom);
    barH = KCT_BAR_H(inst, g);
    cur  = inst->pageShown;
    ReleaseSemaphore(&inst->sem);

    box.Left   = g->LeftEdge + side;
    box.Top    = g->TopEdge + barH;
    box.Width  = g->Width - side * 2;
    box.Height = g->Height - barH - bottom;
    if (box.Width  < 0) box.Width  = 0;
    if (box.Height < 0) box.Height = 0;

    SetAttrs(inst->page,
        GA_Left,   (LONG)box.Left,
        GA_Top,    (LONG)box.Top,
        GA_Width,  (LONG)box.Width,
        GA_Height, (LONG)box.Height,
        TAG_END);

    if (initial) inst->pageLaidOut = 0;
    if (cur >= 0 && cur < 32) inst->pageLaidOut |= (1UL << cur);

    l.MethodID    = GM_LAYOUT;
    l.gpl_GInfo   = gi;
    l.gpl_Initial = initial;
    DoMethodA(inst->page, (Msg)&l);
    inst->pageBox = box;
}

void kct_page_render(Class *cl, Object *o, struct GadgetInfo *gi,
                     struct RastPort *rp, ULONG redraw)
{
    KClickTabData  *inst = KCT_DATA(cl, o);
    struct gpRender r;

    if (!inst->page || inst->pageBox.Width <= 0 || inst->pageBox.Height <= 0)
        return;
    r.MethodID   = GM_RENDER;
    r.gpr_GInfo  = gi;
    r.gpr_RPort  = rp;
    r.gpr_Redraw = redraw;
    DoMethodA(inst->page, (Msg)&r);
}

/* Is this Y, relative to our gadget, under the bar? */
BOOL kct_page_at(Class *cl, Object *o, WORD my)
{
    KClickTabData *inst = KCT_DATA(cl, o);
    BOOL           under;

    if (!inst->page) return FALSE;
    ObtainSemaphore(&inst->sem);
    under = (BOOL)(my >= KCT_BAR_H(inst, G(o)));
    ReleaseSemaphore(&inst->sem);
    return under;
}

/* Is a point, relative to our gadget, in the page box? */
static BOOL in_page(Class *cl, Object *o, WORD mx, WORD my)
{
    KClickTabData *inst = KCT_DATA(cl, o);
    struct Gadget *g    = G(o);
    struct IBox   *b    = &inst->pageBox;
    WORD           x    = mx + g->LeftEdge, y = my + g->TopEdge;

    return (BOOL)(b->Width > 0 && x >= b->Left && y >= b->Top &&
                  x < b->Left + b->Width && y < b->Top + b->Height);
}

/* The page sends a GADGETUP: let layout.gadget see the ID of who sent it */
static void take_page_id(KClickTabData *inst, Object *o)
{
    G(o)->GadgetID = G(inst->page)->GadgetID;
}

/* GM_GOACTIVE, GM_HANDLEINPUT and GM_HANDLESCROLL (all struct gpInput) */
ULONG kct_page_input(Class *cl, Object *o, struct gpInput *msg)
{
    KClickTabData *inst = KCT_DATA(cl, o);
    struct Gadget *g    = G(o);
    struct gpInput m    = *msg;
    ULONG          result;

    m.gpi_Mouse.X += g->LeftEdge - G(inst->page)->LeftEdge;
    m.gpi_Mouse.Y += g->TopEdge  - G(inst->page)->TopEdge;

    result = DoMethodA(inst->page, (Msg)&m);

    if (msg->MethodID == GM_GOACTIVE)
    {
        BOOL active = (BOOL)((result & KCT_ENDFLAGS) == 0);
        inst->pageActive          = active;
        inst->pageInactivePending = active;
    }
    else if (msg->MethodID == GM_HANDLEINPUT)
    {
        if (result & KCT_ENDFLAGS) inst->pageActive = FALSE;
    }

    if (result & GMR_VERIFY) take_page_id(inst, o);
    return result;
}

void kct_page_inactive(Class *cl, Object *o, struct gpGoInactive *msg)
{
    KClickTabData      *inst = KCT_DATA(cl, o);
    struct gpGoInactive m    = *msg;

    inst->pageActive = FALSE;
    if (!inst->pageInactivePending || !inst->page) return;
    inst->pageInactivePending = FALSE;
    DoMethodA(inst->page, (Msg)&m);
}

/* GM_HITTEST: the bar is always a hit, the page only where it says so */
ULONG KClickTab_OnHitTest(Class *cl, Object *o, struct gpHitTest *msg)
{
    KClickTabData  *inst = KCT_DATA(cl, o);
    struct gpHitTest m;
    struct Gadget  *g = G(o);

    if (!kct_page_at(cl, o, msg->gpht_Mouse.Y)) return GMR_GADGETHIT;
    if (!in_page(cl, o, msg->gpht_Mouse.X, msg->gpht_Mouse.Y)) return 0;

    m = *msg;
    m.gpht_Mouse.X += g->LeftEdge - G(inst->page)->LeftEdge;
    m.gpht_Mouse.Y += g->TopEdge  - G(inst->page)->TopEdge;
    return DoMethodA(inst->page, (Msg)&m);
}

/* Other methods that concern the page, only called if there is one:
 * GM_HELPTEST under the bar, GM_QUERYHOVERED after it, the keyboard ones
 * and the mouse wheel. */
ULONG KClickTab_OnPageMethod(Class *cl, Object *o, Msg msg)
{
    KClickTabData *inst = KCT_DATA(cl, o);
    struct Gadget *g    = G(o);
    ULONG          result;

    switch (msg->MethodID)
    {
        case GM_HELPTEST:
        {
            struct gpHitTest m = *(struct gpHitTest *)msg;

            ObtainSemaphore(&inst->sem);
            inst->hoverIndex = -1;
            ReleaseSemaphore(&inst->sem);
            inst->pageHovered = TRUE;
            if (!in_page(cl, o, m.gpht_Mouse.X, m.gpht_Mouse.Y)) return GMR_NOHELPHIT;
            m.gpht_Mouse.X += g->LeftEdge - G(inst->page)->LeftEdge;
            m.gpht_Mouse.Y += g->TopEdge  - G(inst->page)->TopEdge;
            return DoMethodA(inst->page, (Msg)&m);
        }

        case GM_QUERYHOVERED:
            return DoMethodA(inst->page, msg);

        case GM_KEYTEST:
            /* the tabs have no keyboard shortcut: only the page can want it */
            result = DoMethodA(inst->page, msg);
            inst->pageKeyActive = (BOOL)(result != 0);
            return result;

        case GM_KEYGOACTIVE:
            g->GadgetID = inst->ownID;
            if (!inst->pageKeyActive) return 0;
            result = DoMethodA(inst->page, msg);
            if (result & GMR_KEYVERIFY) take_page_id(inst, o);
            return result;

        case GM_KEYGOINACTIVE:
            if (!inst->pageKeyActive) return 0;
            inst->pageKeyActive = FALSE;
            return DoMethodA(inst->page, msg);

        case GM_HANDLESCROLL:
            if (!in_page(cl, o, ((struct gpInput *)msg)->gpi_Mouse.X,
                                ((struct gpInput *)msg)->gpi_Mouse.Y))
                return GMR_NOREUSE;
            return kct_page_input(cl, o, (struct gpInput *)msg);
    }
    return DoSuperMethodA(cl, o, msg);
}
