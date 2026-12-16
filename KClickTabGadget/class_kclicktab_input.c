/*
 * KClickTab gadget - mouse input and notification.
 *
 * All this runs on the input.device task: no DOS, no waiting.
 *
 * - Press on a tab shows it selected at once. With the button still down,
 *   the mouse can move over other tabs. It becomes the current tab when the
 *   button is released. Releasing elsewhere or pressing the menu button
 *   restores the previous state.
 * - Press and release on a close button only notifies CLICKTAB_NodeClosed:
 *   up to the application to remove the tab, or not.
 * - Press on the chooser opens the list of all tabs.
 */
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/alib.h>
#include <devices/inputevent.h>
#include <gadgets/chooser.h>

#include "kclicktab_private.h"

/* Send tags to ICA_TARGET. Must be called without inst->sem. */
static void kct_notify(Class *cl, Object *o, struct GadgetInfo *gi, struct TagItem *tags)
{
    KClickTabData  *inst = KCT_DATA(cl, o);
    struct opUpdate m;

    if (!inst->target) return;

    m.opu_AttrList = tags;
    m.opu_GInfo    = gi;
    m.opu_Flags    = 0;

    if (inst->icMap || inst->target == (Object *)ICTARGET_IDCMP)
    {
        m.MethodID = OM_NOTIFY;
        DoSuperMethodA(cl, o, (Msg)&m);
    }
    else
    {
        /* OS3.9 boopsi doesn't always send notifications with the regular
         * way just above (same problem and solution as unibutton.gadget) */
        m.MethodID = OM_UPDATE;
        DoMethodA(inst->target, (Msg)&m);
    }
}

/* Make a tab the current one after user choice, notify it and prepare the
 * GADGETUP. Returns what to add to the GM_HANDLEINPUT result. */
static ULONG kct_select(Class *cl, Object *o, struct gpInput *msg, WORD index)
{
    KClickTabData *inst = KCT_DATA(cl, o);
    struct TagItem tags[4];
    BOOL           changed = FALSE;

    ObtainSemaphore(&inst->sem);
    if (inst->set && index >= 0 && index < inst->set->count &&
        index != inst->curIndex)
    {
        struct KTab *tab = &inst->set->tabs[index];

        changed          = TRUE;
        inst->curIndex   = index;
        inst->current    = tab->number;
        inst->placedW    = -1; /* may have to scroll to it */
        inst->needRedraw = TRUE;

        tags[0].ti_Tag  = GA_ID;
        tags[0].ti_Data = inst->ownID;
        tags[1].ti_Tag  = CLICKTAB_Current;
        tags[1].ti_Data = (ULONG)tab->number;
        tags[2].ti_Tag  = CLICKTAB_CurrentNode;
        tags[2].ti_Data = (ULONG)tab->node;
        tags[3].ti_Tag  = TAG_END;
        tags[3].ti_Data = 0;
    }
    ReleaseSemaphore(&inst->sem);

    if (!changed) return 0;

    *msg->gpi_Termination = (LONG)tags[1].ti_Data;
    kct_notify(cl, o, msg->gpi_GInfo, tags);
    /* show the page of this tab now, the bar is redrawn at GM_GOINACTIVE */
    kct_page_sync(cl, o, msg->gpi_GInfo);
    return GMR_VERIFY;
}

/* same for a close button */
static ULONG kct_close(Class *cl, Object *o, struct gpInput *msg, WORD index)
{
    KClickTabData *inst = KCT_DATA(cl, o);
    struct TagItem tags[3];
    BOOL           done = FALSE;

    ObtainSemaphore(&inst->sem);
    if (inst->set && index >= 0 && index < inst->set->count)
    {
        struct KTab *tab = &inst->set->tabs[index];

        done               = TRUE;
        inst->closedNode   = tab->node;
        inst->closedNumber = tab->number;

        /* No CLICKTAB_Current here: applications test if CLICKTAB_NodeClosed
         * is in the message to tell the two cases apart. */
        tags[0].ti_Tag  = GA_ID;
        tags[0].ti_Data = inst->ownID;
        tags[1].ti_Tag  = CLICKTAB_NodeClosed;
        tags[1].ti_Data = (ULONG)tab->node;
        tags[2].ti_Tag  = TAG_END;
        tags[2].ti_Data = 0;

        *msg->gpi_Termination = inst->current;
    }
    ReleaseSemaphore(&inst->sem);

    if (!done) return 0;
    kct_notify(cl, o, msg->gpi_GInfo, tags);
    return GMR_VERIFY;
}

static BOOL in_gadget(struct Gadget *g, WORD x, WORD y)
{
    return (BOOL)(x >= 0 && y >= 0 && x < g->Width && y < g->Height);
}

/* In the bar: the whole gadget, or its top when there is a page */
static BOOL in_bar(Class *cl, Object *o, WORD x, WORD y)
{
    return (BOOL)(in_gadget(G(o), x, y) && !kct_page_at(cl, o, y));
}

/* after each event given to the chooser */
static ULONG chooser_event(Class *cl, Object *o, struct gpInput *msg)
{
    KClickTabData *inst = KCT_DATA(cl, o);
    WORD           picked;
    ULONG          result = kct_chooser_input(cl, o, msg, &picked);

    if (result != GMR_MEACTIVE)
    {
        inst->chooserActive = FALSE;
        /* Drawing waits for GM_GOINACTIVE, when the list is closed */
        if (picked >= 0) result |= kct_select(cl, o, msg, picked);
    }
    return result;
}

/* =========================================================================
 * GM_GOACTIVE
 * ========================================================================= */
ULONG KClickTab_OnGoActive(Class *cl, Object *o, struct gpInput *msg)
{
    KClickTabData *inst = KCT_DATA(cl, o);
    struct Gadget *g    = G(o);
    WORD           mx   = msg->gpi_Mouse.X;
    WORD           index, cur = 0;
    BOOL           toChooser = FALSE, active = FALSE;

    /* it is maybe the ID of a page gadget after its last GADGETUP */
    g->GadgetID = inst->ownID;
    inst->pageActive          = FALSE;
    inst->pageInactivePending = FALSE;

    /* Under the bar: all for the page. Also activation by the program or
     * keyboard (no event), as the tabs refuse it anyway. */
    if (inst->page && (!msg->gpi_IEvent || kct_page_at(cl, o, msg->gpi_Mouse.Y)))
        return kct_page_input(cl, o, msg);

    if (g->Flags & GFLG_DISABLED) return GMR_NOREUSE;
    /* no keyboard control: refuse ActivateGadget() */
    if (!msg->gpi_IEvent) return GMR_NOREUSE;

    inst->chooserActive          = FALSE;
    inst->chooserInactivePending = FALSE;
    if (inst->chooserStale) kct_chooser_update(inst);

    ObtainSemaphore(&inst->sem);
    inst->hotIndex   = -1;
    inst->closeIndex = -1;
    inst->needRedraw = FALSE;

    if (inst->overflow && g->Width >= KCT_CHOOSERW && mx >= g->Width - KCT_CHOOSERW)
    {
        if (inst->chooser && inst->chooserList && !inst->chooserUpdating &&
            inst->chooserBox.Width > 0)
        {
            toChooser                    = TRUE;
            inst->chooserActive          = TRUE;
            inst->chooserInactivePending = TRUE;
            if (inst->curIndex > 0) cur = inst->curIndex;
        }
    }
    else if ((index = kct_tab_at(inst, mx)) >= 0)
    {
        if (kct_is_on_close(inst, index, mx))
        {
            inst->closeIndex = index;
            inst->closeOver  = TRUE;
            active = TRUE;
        }
        else if (!inst->set->tabs[index].disabled)
        {
            inst->hotIndex = index;
            active = TRUE;
        }
    }
    ReleaseSemaphore(&inst->sem);

    if (toChooser)
    {
        SetAttrs(inst->chooser, CHOOSER_Active, (ULONG)cur, TAG_END);
        return chooser_event(cl, o, msg);
    }
    if (!active) return GMR_NOREUSE;

    kct_render_self(cl, o, msg->gpi_GInfo, FALSE);
    return GMR_MEACTIVE;
}

/* =========================================================================
 * GM_HANDLEINPUT
 * ========================================================================= */
ULONG KClickTab_OnHandleInput(Class *cl, Object *o, struct gpInput *msg)
{
    KClickTabData     *inst = KCT_DATA(cl, o);
    struct InputEvent *ie   = msg->gpi_IEvent;
    BOOL               inside, changed = FALSE;
    WORD               mx = msg->gpi_Mouse.X;
    WORD               hot, closing;

    if (inst->pageActive)    return kct_page_input(cl, o, msg);
    if (inst->pageInactivePending) return GMR_NOREUSE; /* page is done */
    if (inst->chooserActive) return chooser_event(cl, o, msg);

    if (!ie || ie->ie_Class != IECLASS_RAWMOUSE) return GMR_MEACTIVE;

    /* GM_GOINACTIVE then restores the display */
    if (ie->ie_Code == MENUDOWN) return GMR_REUSE;

    inside = in_bar(cl, o, mx, msg->gpi_Mouse.Y);

    /* Note hotIndex and closeIndex can both be -1 here, if the application
     * changed the tabs in the meantime. */
    ObtainSemaphore(&inst->sem);
    if (inst->closeIndex >= 0)
    {
        BOOL over = (BOOL)(inside && kct_is_on_close(inst, inst->closeIndex, mx));
        if (over != inst->closeOver)
        {
            inst->closeOver = over;
            changed = TRUE;
        }
    }
    else if (inst->hotIndex >= 0)
    {
        WORD index = inside ? kct_tab_at(inst, mx) : -1;
        /* in the space after a tab: still that tab, else the display would
         * blink when moving from one to the next */
        if (index < 0 && inside) index = kct_tab_at(inst, mx - KCT_SPACING);
        if (index < 0 || inst->set->tabs[index].disabled) index = inst->curIndex;
        if (index >= 0 && index != inst->hotIndex)
        {
            inst->hotIndex = index;
            changed = TRUE;
        }
        else if (index < 0 && ie->ie_Code == SELECTUP)
        {
            /* there is no current tab, and released outside: select nothing */
            inst->hotIndex   = -1;
            inst->needRedraw = TRUE;
        }
    }
    hot     = inst->hotIndex;
    closing = (inst->closeIndex >= 0 && inst->closeOver) ? inst->closeIndex : -1;
    ReleaseSemaphore(&inst->sem);

    if (ie->ie_Code == SELECTUP)
    {
        ULONG result = GMR_NOREUSE;
        if (closing >= 0)  result |= kct_close(cl, o, msg, closing);
        else if (hot >= 0) result |= kct_select(cl, o, msg, hot);
        return result;
    }

    if (changed) kct_render_self(cl, o, msg->gpi_GInfo, FALSE);
    return GMR_MEACTIVE;
}

/* =========================================================================
 * GM_GOINACTIVE
 * ========================================================================= */
ULONG KClickTab_OnGoInactive(Class *cl, Object *o, struct gpGoInactive *msg)
{
    KClickTabData *inst = KCT_DATA(cl, o);
    BOOL           redraw;

    kct_page_inactive(cl, o, msg);

    if (inst->chooserInactivePending)
    {
        struct gpGoInactive m = *msg;
        DoMethodA(inst->chooser, (Msg)&m);

        ObtainSemaphore(&inst->sem);
        inst->chooserActive          = FALSE;
        inst->chooserInactivePending = FALSE;
        ReleaseSemaphore(&inst->sem);
    }

    ObtainSemaphore(&inst->sem);
    redraw = (BOOL)(inst->needRedraw || inst->hotIndex >= 0 || inst->closeIndex >= 0);
    inst->hotIndex   = -1;
    inst->closeIndex = -1;
    inst->closeOver  = FALSE;
    inst->needRedraw = FALSE;
    ReleaseSemaphore(&inst->sem);

    if (redraw) kct_render_self(cl, o, msg->gpgi_GInfo, FALSE);
    return 0;
}

/* =========================================================================
 * GM_HELPTEST
 * ========================================================================= */
ULONG KClickTab_OnHelpTest(Class *cl, Object *o, struct gpHitTest *msg)
{
    KClickTabData *inst = KCT_DATA(cl, o);
    ULONG          result;
    WORD           index;

    inst->pageHovered = FALSE;
    if (!in_bar(cl, o, msg->gpht_Mouse.X, msg->gpht_Mouse.Y)) return GMR_NOHELPHIT;

    ObtainSemaphore(&inst->sem);
    index = kct_tab_at(inst, msg->gpht_Mouse.X);
    inst->hoverIndex = index;
    result = (index >= 0) ? (GMR_HELPCODE | (UWORD)index) : GMR_HELPHIT;
    ReleaseSemaphore(&inst->sem);
    return result;
}
