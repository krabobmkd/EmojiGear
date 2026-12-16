/*
 * KClickTab gadget - attribute handlers: OM_NEW, OM_DISPOSE, OM_SET, OM_GET.
 */
#include <string.h>
#include <dos/dosextens.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/utility.h>
#include <proto/diskfont.h>
#include <proto/alib.h>
#include <gadgets/layout.h>

#include "kclicktab_private.h"

static struct TextFont *open_font(struct TextAttr *ta)
{
    if (!ta || !ta->ta_Name) return NULL;
    /* loading from disk needs a real process */
    if (DiskfontBase && FindTask(NULL)->tc_Node.ln_Type == NT_PROCESS)
        return OpenDiskFont(ta);
    return OpenFont(ta);
}

/* =========================================================================
 * OM_NEW
 * ========================================================================= */
ULONG KClickTab_OnNew(Class *cl, Object *o, struct opSet *msg)
{
    KClickTabData  *inst;
    Object         *obj;
    struct TagItem *tag;

    obj = (Object *)DoSuperMethodA(cl, o, (Msg)msg);
    if (!obj) return 0;

    inst = KCT_DATA(cl, obj);
    memset(inst, 0, sizeof(KClickTabData));
    InitSemaphore(&inst->sem);
    inst->curIndex       = -1;
    inst->hotIndex       = -1;
    inst->closeIndex     = -1;
    inst->hoverIndex     = -1;
    inst->closedNumber   = -1;
    inst->bevel.sideN    = 1;   /* never drawn: see kct_render() */
    inst->bevel.topN     = 1;
    inst->bevelDirty     = TRUE;
    inst->closeW         = KCT_CLOSESIZE;
    inst->closeH         = KCT_CLOSESIZE;
    inst->closePlacement = PLACECLOSE_LEFT;
    inst->pageBorder     = TRUE;
    inst->pageShown      = -1;
    inst->ownID          = G(obj)->GadgetID;

    /* The original one sends WMHI_GADGETUP without being asked to.
     * Setting GA_RelVerify is not enough on all OS versions. */
    G(obj)->Activation |= GACT_RELVERIFY;

    /* GA_Text: array of strings, only for OM_NEW. CLICKTAB_Labels wins. */
    tag = FindTagItem(GA_Text, msg->ops_AttrList);
    if (tag && tag->ti_Data)
    {
        inst->set = kct_new_set_from_array((STRPTR *)tag->ti_Data);
        kct_resolve_current(inst);
    }

    KClickTab_OnSet(cl, obj, msg);

    kct_chooser_update(inst); /* when there was GA_Text and no labels */

    return (ULONG)obj;
}

/* =========================================================================
 * OM_DISPOSE
 * ========================================================================= */
ULONG KClickTab_OnDispose(Class *cl, Object *o, Msg msg)
{
    KClickTabData *inst = KCT_DATA(cl, o);

    /* the embedded page is ours, like children of a layout */
    if (inst->page)
    {
        DisposeObject(inst->page);
        inst->page = NULL;
    }
    kct_chooser_dispose(inst); /* also frees chooserSet if it's not ->set */
    if (inst->set)     FreeVec(inst->set);
    if (inst->ownFont) CloseFont(inst->ownFont);
    if (inst->prefsFont) CloseFont(inst->prefsFont);
    inst->set     = NULL;
    inst->ownFont = NULL;
    inst->prefsFont = NULL;

    /* closeImage and the nodes belong to the application */
    return DoSuperMethodA(cl, o, msg);
}

/* =========================================================================
 * OM_SET, OM_UPDATE (and end of OM_NEW). Superclass already done.
 * ========================================================================= */
ULONG KClickTab_OnSet(Class *cl, Object *o, struct opSet *msg)
{
    KClickTabData   *inst = KCT_DATA(cl, o);
    struct TagItem  *tags = msg->ops_AttrList;
    struct TagItem  *tag;
    struct TagItem  *labelsTag = NULL, *currentTag = NULL, *nodeTag = NULL;
    struct TagItem  *fontTag = NULL, *closeTag = NULL;
    struct KTabSet  *newSet = NULL, *oldSet = NULL;
    struct TextFont *newFont = NULL, *oldFont = NULL;
    BOOL             redraw = FALSE, disableChanged = FALSE, chooserOwnsOld = FALSE;
    struct TagItem  *prefsFontTag = NULL, *pensTag = NULL, *changeTag = NULL;
    struct TextFont *newPrefsFont = NULL, *oldPrefsFont = NULL;
    struct TextAttr  prefsAttr;
    UBYTE            prefsName[KCT_FONTNAMESIZE];
    BOOL             backFillChanged = FALSE;
    struct TagItem  *pageTag = NULL, *parentTag = NULL, *pageFillTag = NULL;

    /* The order of tags must not matter, so first look at all of them. */
    while ((tag = NextTagItem(&tags)) != NULL)
    {
        switch (tag->ti_Tag)
        {
            case CLICKTAB_Labels:      labelsTag  = tag; redraw = TRUE; break;
            case CLICKTAB_Current:     currentTag = tag; redraw = TRUE; break;
            case CLICKTAB_CurrentNode: nodeTag    = tag; redraw = TRUE; break;
            case CLICKTAB_CloseImage:  closeTag   = tag; redraw = TRUE; break;
            case GA_TextAttr:          fontTag    = tag; redraw = TRUE; break;

            /* From layout.gadget: look n' feel of ReAction preferences */
            case REACTION_TextAttr:    prefsFontTag = tag; redraw = TRUE; break;
            case REACTION_SpecialPens: pensTag      = tag; redraw = TRUE; break;
            case REACTION_ChangePrefs: changeTag    = tag; redraw = TRUE; break;

            case GA_Disabled:          disableChanged = TRUE; redraw = TRUE; break;

            case CLICKTAB_ClosePlacement:
                inst->closePlacement = (WORD)tag->ti_Data;
                redraw = TRUE;
                break;
            case CLICKTAB_AutoFit:
                inst->autoFit = (tag->ti_Data != 0);
                break;
            case CLICKTAB_AutoTabNumbering:
                inst->autoNumber = (tag->ti_Data != 0);
                break;

            /* The embedded page.gadget, see class_kclicktab_page.c */
            case CLICKTAB_PageGroup:          pageTag     = tag; break;
            case CLICKTAB_PageGroupBackFill:  pageFillTag = tag; break;
            case CLICKTAB_PageGroupBorder:
                inst->pageBorder = (tag->ti_Data != 0);
                redraw = TRUE;
                break;
            /* Set by layout.gadget on its children. The page needs it too. */
            case LAYOUT_Parent:               parentTag   = tag; break;
            /* superclass did set GadgetID, which can change: keep it */
            case GA_ID:
                inst->ownID = (UWORD)tag->ti_Data;
                break;

            /* Given by layout.gadget, also when it changes. Can come at any
             * time: the sem is so that it's not changed while drawing. */
            case GA_BackFill:
                ObtainSemaphore(&inst->sem);
                inst->backFill = (struct Hook *)tag->ti_Data;
                ReleaseSemaphore(&inst->sem);
                backFillChanged = TRUE;
                redraw = TRUE;
                break;

            /* Superclass knows these two, but notifying through it
             * doesn't work on OS3.9: see kct_notify() */
            case ICA_TARGET:
                inst->target = (Object *)tag->ti_Data;
                break;
            case ICA_MAP:
                inst->icMap = (struct TagItem *)tag->ti_Data;
                break;
        }
    }

    /* Everything that allocates is done before locking */
    if (labelsTag)
        newSet = kct_new_set((struct List *)labelsTag->ti_Data, inst->autoNumber);
    if (fontTag)
        newFont = open_font((struct TextAttr *)fontTag->ti_Data);
    if (prefsFontTag)
    {
        struct TextAttr *ta = (struct TextAttr *)prefsFontTag->ti_Data;
        if (ta && ta->ta_Name && strlen((char *)ta->ta_Name) < KCT_FONTNAMESIZE)
        {
            prefsAttr = *ta;
            prefsAttr.ta_Style &= ~FSF_TAGGED; /* it was maybe a TTextAttr */
            strcpy((char *)prefsName, (char *)ta->ta_Name);
            prefsAttr.ta_Name = (STRPTR)prefsName;
            newPrefsFont = open_font(&prefsAttr);
        }
    }

    if (redraw)
    {
        ObtainSemaphore(&inst->sem);

        if (fontTag)
        {
            oldFont            = inst->ownFont;
            inst->ownFont      = newFont;
            inst->textAttr     = (struct TextAttr *)fontTag->ti_Data;
            inst->measuredFont = NULL;
        }
        if (prefsFontTag)
        {
            oldPrefsFont       = inst->prefsFont;
            inst->prefsFont    = newPrefsFont;
            inst->measuredFont = NULL;
            if (newPrefsFont)
            {
                inst->prefsAttr = prefsAttr;
                strcpy((char *)inst->prefsFontName, (char *)prefsName);
                inst->prefsAttr.ta_Name = (STRPTR)inst->prefsFontName;
            }
        }
        if (pensTag)
        {
            const struct KSpecialPens *p = (struct KSpecialPens *)pensTag->ti_Data;
            inst->hasSpecialPens = (p != NULL);
            if (p) /* version stays 0, we only copy what is in this version */
            {
                inst->specialPens.darkPen  = p->darkPen;
                inst->specialPens.lightPen = p->lightPen;
            }
        }
        if (pensTag || changeTag) inst->bevelDirty = TRUE;
        if (changeTag)            inst->measuredFont = NULL;
        if (closeTag)
        {
            struct Image *img  = (struct Image *)closeTag->ti_Data;
            inst->closeImage   = img;
            inst->closeW       = img ? img->Width  : KCT_CLOSESIZE;
            inst->closeH       = img ? img->Height : KCT_CLOSESIZE;
            inst->measuredFont = NULL;
        }
        if (labelsTag)
        {
            oldSet             = inst->set;
            chooserOwnsOld     = (BOOL)(oldSet == inst->chooserSet);
            inst->set          = newSet;
            inst->labels       = (struct List *)labelsTag->ti_Data;
            inst->measuredFont = NULL;
            /* what was pressed or hovered may not exist anymore */
            inst->hotIndex     = -1;
            inst->closeIndex   = -1;
            inst->hoverIndex   = -1;
            inst->closedNode   = NULL;
            inst->closedNumber = -1;
        }

        if (currentTag) inst->current = (LONG)(WORD)currentTag->ti_Data;
        if (labelsTag || currentTag) kct_resolve_current(inst);
        if (nodeTag && inst->set)
        {
            WORD i;
            for (i = 0; i < inst->set->count; i++)
                if (inst->set->tabs[i].node == (struct Node *)nodeTag->ti_Data)
                {
                    inst->curIndex = i;
                    inst->current  = inst->set->tabs[i].number;
                }
        }
        inst->placedW = -1; /* kct_place_tabs() to be done again */

        ReleaseSemaphore(&inst->sem);
    }

    if (oldFont) CloseFont(oldFont);

    if (labelsTag || inst->chooserStale) kct_chooser_update(inst);
    /* A set the chooser was using is freed by kct_chooser_update(): maybe not
     * now but later, if the chooser is open. */
    if (oldSet && !chooserOwnsOld) FreeVec(oldSet);

    if (backFillChanged)
        kct_chooser_forward(inst, GA_BackFill, (ULONG)inst->backFill);
    if (pensTag)
        kct_chooser_forward(inst, REACTION_SpecialPens,
                            inst->hasSpecialPens ? (ULONG)&inst->specialPens : 0);
    if (prefsFontTag)
        kct_chooser_forward(inst, REACTION_TextAttr,
                            inst->prefsFont ? (ULONG)&inst->prefsAttr : 0);
    if (changeTag)
        kct_chooser_forward(inst, REACTION_ChangePrefs, changeTag->ti_Data);
    /* after the chooser had the new one */
    if (oldPrefsFont) CloseFont(oldPrefsFont);
    if (disableChanged)
        kct_chooser_disable(inst, (BOOL)((G(o)->Flags & GFLG_DISABLED) != 0));

    /* embedded page: what layout.gadget gives its children goes to it too */
    if (parentTag)
    {
        inst->layoutParent = (Object *)parentTag->ti_Data;
        if (!pageTag) kct_page_forward(inst, LAYOUT_Parent, parentTag->ti_Data);
    }
    if (pageFillTag)
    {
        ObtainSemaphore(&inst->sem);
        inst->pageBackFill = (struct Hook *)pageFillTag->ti_Data;
        ReleaseSemaphore(&inst->sem);
    }
    if (pageTag)
        kct_page_set(cl, o, (Object *)pageTag->ti_Data); /* forwards all */
    else
    {
        if (pageFillTag || (backFillChanged && !inst->pageBackFill))
            kct_page_forward(inst, GA_BackFill, inst->pageBackFill ?
                             (ULONG)inst->pageBackFill : (ULONG)inst->backFill);
        if (pensTag)
            kct_page_forward(inst, REACTION_SpecialPens,
                             inst->hasSpecialPens ? (ULONG)&inst->specialPens : 0);
        if (prefsFontTag)
            kct_page_forward(inst, REACTION_TextAttr,
                             inst->prefsFont ? (ULONG)&inst->prefsAttr : 0);
        if (disableChanged)
            kct_page_forward(inst, GA_Disabled,
                             (ULONG)((G(o)->Flags & GFLG_DISABLED) != 0));
    }
    if (changeTag)
        kct_page_forward(inst, REACTION_ChangePrefs, changeTag->ti_Data);

    /* the bar first, then the page that goes with the new current tab */
    if (redraw && msg->ops_GInfo && G(o)->Width > 0)
    {
        kct_render_self(cl, o, msg->ops_GInfo, TRUE);
        kct_page_sync(cl, o, msg->ops_GInfo);
        return 0; /* no refresh needed */
    }
    kct_page_sync(cl, o, (G(o)->Width > 0) ? msg->ops_GInfo : NULL);

    return redraw;
}

/* =========================================================================
 * OM_GET
 * ========================================================================= */
ULONG KClickTab_OnGet(Class *cl, Object *o, struct opGet *msg)
{
    KClickTabData *inst = KCT_DATA(cl, o);
    ULONG         *store = msg->opg_Storage;
    ULONG          result = TRUE;

    ObtainSemaphore(&inst->sem);
    switch (msg->opg_AttrID)
    {
        case CLICKTAB_Labels:
            *store = (ULONG)inst->labels;
            break;
        case CLICKTAB_Current:
            *store = (ULONG)inst->current;
            break;
        case CLICKTAB_CurrentNode:
            *store = (inst->set && inst->curIndex >= 0) ?
                        (ULONG)inst->set->tabs[inst->curIndex].node : 0;
            break;
        case CLICKTAB_Total:
            *store = inst->set ? (ULONG)inst->set->count : 0;
            break;
        case CLICKTAB_AutoFit:
            *store = (ULONG)inst->autoFit;
            break;
        case CLICKTAB_PageGroup:
            *store = (ULONG)inst->page;
            break;
        case CLICKTAB_PageGroupBorder:
            *store = (ULONG)inst->pageBorder;
            break;
        case CLICKTAB_PageGroupBackFill:
            *store = (ULONG)inst->pageBackFill;
            break;
        case LAYOUT_Parent:
            *store = (ULONG)inst->layoutParent;
            break;
        /* G(o)->GadgetID can be the one of a gadget of the page */
        case GA_ID:
            *store = (ULONG)inst->ownID;
            break;

        /* reading one of them resets both, as documented for clicktab */
        case CLICKTAB_NodeClosed:
            *store = (ULONG)inst->closedNode;
            inst->closedNode   = NULL;
            inst->closedNumber = -1;
            break;
        case CLICKTAB_Closed:
            *store = (ULONG)inst->closedNumber;
            inst->closedNode   = NULL;
            inst->closedNumber = -1;
            break;

        default:
            result = FALSE;
            break;
    }
    ReleaseSemaphore(&inst->sem);

    if (!result) return DoSuperMethodA(cl, o, (Msg)msg);
    return TRUE;
}

/* OS3.2 window.class asks for the tooltip this way, after GM_HELPTEST */
ULONG KClickTab_OnQueryHovered(Class *cl, Object *o, struct opGet *msg)
{
    KClickTabData *inst = KCT_DATA(cl, o);

    if (msg->opg_AttrID == GA_GadgetHelpText)
    {
        STRPTR help = NULL;
        ObtainSemaphore(&inst->sem);
        if (inst->set && inst->hoverIndex >= 0)
            help = inst->set->tabs[inst->hoverIndex].helpText;
        ReleaseSemaphore(&inst->sem);
        if (help)
        {
            *msg->opg_Storage = (ULONG)help;
            return TRUE;
        }
    }
    return DoSuperMethodA(cl, o, (Msg)msg);
}
