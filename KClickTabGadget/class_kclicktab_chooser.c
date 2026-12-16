/*
 * KClickTab gadget - the drop-down list at right of the bar when there are
 * too many tabs. It lists all of them, not only the hidden ones.
 *
 * It's a chooser.gadget object owned by our gadget. It is never added to a
 * window or layout: we forward it the gadget methods, like layout.gadget does.
 */
#include <string.h>
#include <exec/memory.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/alib.h>
#include <proto/chooser.h>
#include <gadgets/chooser.h>

#include "kclicktab_private.h"

static void free_list(struct List *list)
{
    struct Node *node;
    if (!list) return;
    while ((node = RemHead(list)) != NULL) FreeChooserNode(node);
    FreeVec(list);
}

static struct List *new_list(struct KTabSet *set)
{
    struct List *list;
    WORD i;

    list = (struct List *)AllocVec(sizeof(struct List), MEMF_PUBLIC | MEMF_CLEAR);
    if (!list) return NULL;
    NewList(list);

    for (i = 0; i < set->count; i++)
    {
        /* The chooser doesn't copy the text, it's why ->chooserSet exists.
         * All nodes are needed, as the index in the list is all we get back */
        struct Node *node = AllocChooserNode(
            CNA_Text,     (ULONG)set->tabs[i].text,
            CNA_Disabled, (ULONG)set->tabs[i].disabled,
            TAG_END);
        if (!node)
        {
            free_list(list);
            return NULL;
        }
        AddTail(list, node);
    }
    return list;
}

/* Give the current tabs to the chooser. If user has it open right now, this
 * is not possible: then ->chooserStale asks to do it later. */
void kct_chooser_update(KClickTabData *inst)
{
    struct KTabSet *set;
    struct List    *list = NULL, *oldList;
    struct KTabSet *oldSet;

    ObtainSemaphore(&inst->sem);
    set = inst->set;
    if (set == inst->chooserSet || inst->chooserUpdating)
    {
        ReleaseSemaphore(&inst->sem);
        return;
    }
    if (inst->chooserActive || inst->chooserInactivePending)
    {
        inst->chooserStale = TRUE;
        ReleaseSemaphore(&inst->sem);
        return;
    }
    inst->chooserUpdating = TRUE; /* can't be activated during that */
    inst->chooserStale    = FALSE;
    ReleaseSemaphore(&inst->sem);

    /* no use for it with a single tab */
    if (set && set->count > 1) list = new_list(set);

    if (inst->chooser)
    {
        SetAttrs(inst->chooser, CHOOSER_Labels, ~0UL, TAG_END);
        if (list)
            SetAttrs(inst->chooser,
                CHOOSER_Labels,    (ULONG)list,
                CHOOSER_MaxLabels, (ULONG)set->count,
                TAG_END);
    }
    else if (list)
    {
        inst->chooserBox.Width = 0;
        inst->chooser = (Object *)NewObject(CHOOSER_GetClass(), NULL,
            CHOOSER_DropDown,  TRUE,
            CHOOSER_AutoFit,   TRUE,    /* list as large as its texts */
            CHOOSER_Labels,    (ULONG)list,
            CHOOSER_MaxLabels, (ULONG)set->count,
            GA_RelVerify,      TRUE,
            GA_BackFill,       (ULONG)inst->backFill,
            inst->hasSpecialPens ? REACTION_SpecialPens : TAG_IGNORE,
                               (ULONG)&inst->specialPens,
            inst->prefsFont ? REACTION_TextAttr : TAG_IGNORE, (ULONG)&inst->prefsAttr,
            inst->textAttr ? GA_TextAttr : TAG_IGNORE, (ULONG)inst->textAttr,
            TAG_END);
    }

    oldList = inst->chooserList;
    oldSet  = inst->chooserSet;

    ObtainSemaphore(&inst->sem);
    inst->chooserList     = list;
    inst->chooserSet      = list ? set : NULL;
    inst->chooserUpdating = FALSE;
    ReleaseSemaphore(&inst->sem);

    /* chooserSet was not ->set (tested above), so we were its last user */
    free_list(oldList);
    if (oldSet) FreeVec(oldSet);
}

void kct_chooser_disable(KClickTabData *inst, BOOL disabled)
{
    if (inst->chooser)
        SetAttrs(inst->chooser, GA_Disabled, (ULONG)disabled, TAG_END);
}

/* For what layout.gadget gives to its children: GA_BackFill, REACTION_xxx */
void kct_chooser_forward(KClickTabData *inst, ULONG tag, ULONG data)
{
    if (inst->chooser) SetAttrs(inst->chooser, tag, data, TAG_END);
}

/* Put the chooser at right of the gadget. force: even if it didn't move. */
void kct_chooser_place(Class *cl, Object *o, struct GadgetInfo *gi,
                       ULONG initial, BOOL force)
{
    KClickTabData  *inst = KCT_DATA(cl, o);
    struct Gadget  *g    = G(o);
    struct IBox     box;
    struct gpLayout l;

    if (!inst->chooser || !gi || g->Width < KCT_CHOOSERW || g->Height < KCT_EXTRAH(inst))
        return;

    box.Left   = g->LeftEdge + g->Width - KCT_CHOOSERW;
    box.Top    = g->TopEdge;
    box.Width  = KCT_CHOOSERW;
    /* not over the base line, nor the page */
    box.Height = KCT_BAR_H(inst, g) - inst->bevel.topN - 1;

    if (!force && memcmp(&box, &inst->chooserBox, sizeof(box)) == 0) return;

    SetAttrs(inst->chooser,
        GA_Left,     (LONG)box.Left,
        GA_Top,      (LONG)box.Top,
        GA_Width,    (LONG)box.Width,
        GA_Height,   (LONG)box.Height,
        GA_Disabled, (ULONG)((g->Flags & GFLG_DISABLED) != 0),
        TAG_END);

    l.MethodID    = GM_LAYOUT;
    l.gpl_GInfo   = gi;
    l.gpl_Initial = (initial || inst->chooserBox.Width == 0);
    DoMethodA(inst->chooser, (Msg)&l);
    inst->chooserBox = box;
}

void kct_chooser_dispose(KClickTabData *inst)
{
    if (inst->chooser)
    {
        SetAttrs(inst->chooser, CHOOSER_Labels, ~0UL, TAG_END);
        DisposeObject(inst->chooser);
        inst->chooser = NULL;
    }
    free_list(inst->chooserList);
    inst->chooserList = NULL;
    if (inst->chooserSet && inst->chooserSet != inst->set) FreeVec(inst->chooserSet);
    inst->chooserSet = NULL;
}

/* Forward GM_GOACTIVE or GM_HANDLEINPUT. Returns what the chooser returned,
 * without GMR_VERIFY. *pickedIndex is the tab the user chose, or -1. */
ULONG kct_chooser_input(Class *cl, Object *o, struct gpInput *msg, WORD *pickedIndex)
{
    KClickTabData  *inst = KCT_DATA(cl, o);
    struct Gadget  *g    = G(o);
    struct Gadget  *cg   = (struct Gadget *)inst->chooser;
    struct gpInput  m    = *msg;
    ULONG           result;

    *pickedIndex = -1;

    /* the mouse is relative to the gadget */
    m.gpi_Mouse.X += g->LeftEdge - cg->LeftEdge;
    m.gpi_Mouse.Y += g->TopEdge  - cg->TopEdge;
    m.gpi_Termination = &inst->chooserTerm;
    inst->chooserTerm = -1;

    result = DoMethodA(inst->chooser, (Msg)&m);

    if (result & GMR_VERIFY)
    {
        LONG index = inst->chooserTerm;

        ObtainSemaphore(&inst->sem);
        /* if tabs changed while the list was open, this index is for others */
        if (inst->set && inst->chooserSet == inst->set)
        {
            if (index < 0 || index >= inst->set->count)
            {
                ULONG v = 0;
                GetAttr(CHOOSER_Active, inst->chooser, &v);
                index = (LONG)(WORD)v;
            }
            if (index >= 0 && index < inst->set->count &&
                !inst->set->tabs[index].disabled)
                *pickedIndex = (WORD)index;
        }
        ReleaseSemaphore(&inst->sem);

        result &= ~GMR_VERIFY;
        if (result == 0) result = GMR_NOREUSE;
    }
    return result;
}
