/*
 * egstatusbar.c - status text and clickable emojis in one private gadget.
 * See egstatusbar.h
 */
#include <string.h>

#include <exec/memory.h>
#include <dos/dos.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/layers.h>
#include <graphics/layers.h>
#include <proto/utility.h>
#include <proto/alib.h>

#include <proto/bevel.h>
#include <images/bevel.h>

#include <devices/inputevent.h>
#include <intuition/gadgetclass.h>
#include <intuition/cghooks.h>
#include <intuition/icclass.h>
#include <intuition/imageclass.h>
#include <intuition/screens.h>

#include <libraries/utf8rastport.h>
#include <proto/utf8rastport.h>

#include "compilers.h"
#include "boopsimainwindow.h"
#include "egstatusbar.h"

#define TEXT_LEFT_MARGIN 4

/* Extra size around the screen font, to estimate the size of a button */
#define BUTTON_EXTRA     10

/* What to draw. The low bits: one emoji each. */
#define DRAW_EMOJI(i)   (1UL << (i))
#define DRAW_EMOJIS     ((1UL << EGSTATUSBAR_MAX_EMOJIS) - 1)
#define DRAW_TEXT       (1UL << EGSTATUSBAR_MAX_EMOJIS)
#define DRAW_ALL        (DRAW_EMOJIS | DRAW_TEXT)

typedef struct {
    /* main task */
    char            text[160];
    struct URPDrawContext *dc;
    Object         *bevel;
    WORD            bevelW;             /* thickness of its vertical lines */
    ULONG           pressed;            /* index + 1, or 0 */
    volatile BOOL   pendingRender;

    /* GA_BackFill given by layout.gadget, or NULL. It can be set at any time:
     * the semaphore is so that it's not changed while drawing. */
    struct Hook    *backFill;
    struct SignalSemaphore backFillSem;

    /* written by the main task, read by the input methods */
    EgStatusEmojis  shown;
    volatile WORD   buttonW;
    volatile WORD   nbButtons;          /* those with enough room */

    /* input methods. held is also reset by the main task. */
    volatile WORD   held;               /* index, or -1 */
    ULONG           heldId;
    BOOL            pressedSent;

    /* kept here because OM_NOTIFY and GetAttr(GA_ID) fail on OS3.9 */
    Object         *target;
    ULONG           id;
} StatusBarInst;

#define INST(cl, o) ((StatusBarInst *)INST_DATA((cl), (o)))
#define G(o)        ((struct Gadget *)(o))

extern struct Task *myTask;

static Class *statusBarClass = NULL;

/* ---- Drawing: main task only --------------------------------------------- */

static WORD ButtonLeft(StatusBarInst *inst, struct Gadget *g, int index)
{
    return (WORD)(g->LeftEdge + g->Width - (index + 1) * inst->buttonW);
}

/* Square buttons, unless an emoji is larger */
static void UpdateButtonSizes(StatusBarInst *inst, struct Gadget *g)
{
    WORD  width = g->Height, count;
    ULONG i;

    for (i = 0; i < inst->shown.count; i++) {
        struct URPTextMetric m;
        URPDC_TextSizeUTF8(inst->dc, inst->shown.emojis[i].utf8, -1, &m);
        if (m.width + 2 * inst->bevelW > width)
            width = m.width + 2 * inst->bevelW;
    }
    count = (width > 0) ? g->Width / width : 0;
    if (count > (WORD)inst->shown.count) count = (WORD)inst->shown.count;

    inst->buttonW   = width;
    inst->nbButtons = count;
}

/* Draw the background of the user's ReAction preferences. layout.gadget only
 * installs its hook in the layer while it draws the whole window, so we do it
 * ourselves, then put the previous one back. Same as in KClickTabGadget. */
static void EraseBackground(StatusBarInst *inst, struct RastPort *rp,
                            struct DrawInfo *dri,
                            WORD x1, WORD y1, WORD x2, WORD y2)
{
    struct Hook *hook, *oldHook = NULL;
    BOOL         installed = FALSE;

    if (x2 < x1 || y2 < y1) return;

    ObtainSemaphore(&inst->backFillSem);
    hook = inst->backFill;
    /* With no GA_BackFill, the layer may have its own hook: let it. */
    if (rp->Layer && hook != LAYERS_BACKFILL && hook != LAYERS_NOBACKFILL) {
        oldHook   = InstallLayerHook(rp->Layer, hook);
        installed = TRUE;
    }

    if (rp->Layer && rp->Layer->BackFill == LAYERS_NOBACKFILL) {
        /* EraseRect() would do nothing */
        SetAPen(rp, dri->dri_Pens[BACKGROUNDPEN]);
        SetDrMd(rp, JAM1);
        RectFill(rp, x1, y1, x2, y2);
    } else {
        EraseRect(rp, x1, y1, x2, y2);
    }

    /* NULL is a valid old hook: the default one */
    if (installed) InstallLayerHook(rp->Layer, oldHook);
    ReleaseSemaphore(&inst->backFillSem);
}

static void DrawStatusText(StatusBarInst *inst, struct Gadget *g,
                           struct RastPort *rp, struct DrawInfo *dri)
{
    WORD right = g->LeftEdge + g->Width - inst->nbButtons * inst->buttonW;
    WORD room  = right - g->LeftEdge - TEXT_LEFT_MARGIN;
    struct TextFont  *oldFont = rp->Font;
    struct TextExtent extent;
    ULONG length = strlen(inst->text);

    if (right <= g->LeftEdge) return;

    /* Up to the first emoji: behind the text, to remove the previous one, and
     * the space after it */
    EraseBackground(inst, rp, dri, g->LeftEdge, g->TopEdge, right - 1,
                    g->TopEdge + g->Height - 1);
    if (room <= 0 || !length) return;

    if (dri->dri_Font) SetFont(rp, dri->dri_Font);
    SetAPen(rp, dri->dri_Pens[TEXTPEN]);
    SetDrMd(rp, JAM1);
    length = TextFit(rp, inst->text, length, &extent, NULL, 1, room, 32767);
    if (length) {
        Move(rp, g->LeftEdge + TEXT_LEFT_MARGIN,
             g->TopEdge + (g->Height - rp->Font->tf_YSize) / 2
                        + rp->Font->tf_Baseline);
        Text(rp, inst->text, length);
    }
    if (oldFont) SetFont(rp, oldFont);
}

static void DrawEmojiButton(StatusBarInst *inst, struct Gadget *g, int index,
                            struct RastPort *rp, struct Screen *screen,
                            struct DrawInfo *dri)
{
    BOOL  pressed = (BOOL)(inst->pressed == (ULONG)index + 1);
    ULONG bgPen   = dri->dri_Pens[pressed ? FILLPEN : BACKGROUNDPEN];
    ULONG fgPen = dri->dri_Pens[pressed ? FILLTEXTPEN : TEXTPEN];
    WORD  left = ButtonLeft(inst, g, index);
    const char *utf8 = inst->shown.emojis[index].utf8;
    struct URPTextMetric m;
    struct URPTextPos    pos;

    SetAPen(rp, bgPen);
    SetDrMd(rp, JAM1);
    RectFill(rp, left, g->TopEdge, left + inst->buttonW - 1,
             g->TopEdge + g->Height - 1);

    URPDC_TextSizeUTF8(inst->dc, utf8, -1, &m);
    pos.x = left + (inst->buttonW - m.width) / 2;
    pos.y = g->TopEdge + (g->Height - m.height) / 2 + m.baseY;

    URPDC_SetDrawColorFromPen(inst->dc, screen, fgPen, bgPen);
    SetAPen(rp, fgPen);
    SetBPen(rp, bgPen);
    SetDrMd(rp, JAM2);
    URPDrawTextUTF8(rp, inst->dc, &pos, utf8, (ULONG)-1);

    /* last, in case the glyph is a little too high */
    if (inst->bevel) {
        SetAttrs(inst->bevel,
            IA_Left,   left,
            IA_Top,    g->TopEdge,
            IA_Width,  inst->buttonW,
            IA_Height, g->Height,
            TAG_END);
        DrawImageState(rp, (struct Image *)inst->bevel, 0, 0,
                       pressed ? IDS_SELECTED : IDS_NORMAL, dri);
    }
}

static void RenderParts(Class *cl, Object *o, struct GadgetInfo *gi,
                        struct RastPort *rp, ULONG what)
{
    StatusBarInst *inst = INST(cl, o);
    struct Gadget *g = G(o);
    WORD oldWidth = inst->nbButtons * inst->buttonW;
    int  i;

    if (FindTask(NULL) != myTask) {
        /* FreeType and the glyph cache need our own task */
        inst->pendingRender = TRUE;
        if (myTask) Signal(myTask, SIGBREAKF_CTRL_F);
        return;
    }
    if (!rp || !gi || !gi->gi_Screen || !gi->gi_DrInfo ||
        g->Width <= 0 || g->Height <= 0) return;

    if (inst->dc && inst->shown.count) {
        /* before asking for sizes */
        URPDC_SetDrawScreen(inst->dc, gi->gi_Screen);
        UpdateButtonSizes(inst, g);
    } else {
        inst->nbButtons = 0;
    }
    /* the text has more or less room */
    if (inst->nbButtons * inst->buttonW != oldWidth) what |= DRAW_TEXT;

    if (what & DRAW_TEXT) DrawStatusText(inst, g, rp, gi->gi_DrInfo);

    for (i = 0; i < inst->nbButtons; i++)
        if (what & DRAW_EMOJI(i))
            DrawEmojiButton(inst, g, i, rp, gi->gi_Screen, gi->gi_DrInfo);
}

/* ---- Input: no drawing here ---------------------------------------------- */

/* Index of the emoji under the mouse, or -1 */
static WORD EmojiUnderMouse(StatusBarInst *inst, struct Gadget *g,
                            struct gpInput *msg)
{
    /* relative to the gadget */
    WORD x = msg->gpi_Mouse.X, y = msg->gpi_Mouse.Y;
    WORD buttonW = inst->buttonW, index;

    if (x < 0 || x >= g->Width || y < 0 || y >= g->Height || buttonW <= 0)
        return -1;
    index = (g->Width - 1 - x) / buttonW;
    return (index < inst->nbButtons) ? index : -1;
}

static void Notify(StatusBarInst *inst, struct GadgetInfo *gi,
                         ULONG pressed, ULONG clickedId)
{
    struct TagItem  tags[4];
    struct opUpdate msg;

    inst->pressedSent = (BOOL)(pressed != 0);
    if (!inst->target) return;

    tags[0].ti_Tag  = GA_ID;
    tags[0].ti_Data = inst->id;
    tags[1].ti_Tag  = ESBN_Pressed;
    tags[1].ti_Data = pressed;
    tags[2].ti_Tag  = clickedId ? ESBN_Clicked : TAG_IGNORE;
    tags[2].ti_Data = clickedId;
    tags[3].ti_Tag  = TAG_END;
    tags[3].ti_Data = 0;

    msg.MethodID     = OM_UPDATE;
    msg.opu_AttrList = tags;
    msg.opu_GInfo    = gi;
    msg.opu_Flags    = 0;
    DoMethodA(inst->target, (Msg)&msg);
}

static ULONG OnGoActive(Class *cl, Object *o, struct gpInput *msg)
{
    StatusBarInst *inst = INST(cl, o);
    WORD index;

    /* NULL: ActivateGadget() or Tab */
    if (!msg->gpi_IEvent) return GMR_NOREUSE;
    index = EmojiUnderMouse(inst, G(o), msg);
    if (index < 0) return GMR_NOREUSE;

    inst->heldId = inst->shown.emojis[index].id;
    inst->held   = index;
    Notify(inst, msg->gpi_GInfo, (ULONG)index + 1, 0);
    return GMR_MEACTIVE;
}

static ULONG OnHandleInput(Class *cl, Object *o, struct gpInput *msg)
{
    StatusBarInst     *inst = INST(cl, o);
    struct InputEvent *ie = msg->gpi_IEvent;
    WORD held = inst->held;
    BOOL over;

    if (!ie || ie->ie_Class != IECLASS_RAWMOUSE) return GMR_MEACTIVE;

    /* GM_GOINACTIVE releases the button */
    if (ie->ie_Code == MENUDOWN) return GMR_REUSE;

    over = (BOOL)(held >= 0 && EmojiUnderMouse(inst, G(o), msg) == held);

    if (ie->ie_Code == SELECTUP) {
        if (over) Notify(inst, msg->gpi_GInfo, 0, inst->heldId);
        return GMR_NOREUSE;
    }
    if (over != inst->pressedSent)
        Notify(inst, msg->gpi_GInfo, over ? (ULONG)held + 1 : 0, 0);
    return GMR_MEACTIVE;
}

static ULONG OnGoInactive(Class *cl, Object *o, struct gpGoInactive *msg)
{
    StatusBarInst *inst = INST(cl, o);

    inst->held = -1;
    if (inst->pressedSent) Notify(inst, msg->gpgi_GInfo, 0, 0);
    return 0;
}

/* ---- Attributes ---------------------------------------------------------- */

/* Returns what must be drawn again */
static ULONG SetAttributes(StatusBarInst *inst, struct TagItem *tags)
{
    struct TagItem *tag;
    ULONG what = 0;

    while ((tag = NextTagItem(&tags)) != NULL) {
        switch (tag->ti_Tag) {
        case ESB_Text:
        {
            const char *text = tag->ti_Data ? (const char *)tag->ti_Data : "";
            if (strncmp(inst->text, text, sizeof(inst->text) - 1) != 0) {
                strncpy(inst->text, text, sizeof(inst->text) - 1);
                what |= DRAW_TEXT;
            }
            break;
        }
        case ESB_Emojis:
        {
            const EgStatusEmojis *src = (const EgStatusEmojis *)tag->ti_Data;
            EgStatusEmojis        none;

            if (!src) {
                memset(&none, 0, sizeof(none));
                src = &none;
            }
            if (memcmp(&inst->shown, src, sizeof(inst->shown)) != 0) {
                /* a click that began on the old ones is cancelled */
                inst->held    = -1;
                inst->pressed = 0;
                inst->shown   = *src;
                if (inst->shown.count > EGSTATUSBAR_MAX_EMOJIS)
                    inst->shown.count = EGSTATUSBAR_MAX_EMOJIS;
                what |= DRAW_EMOJIS;
            }
            break;
        }
        case ESB_Pressed:
            if (tag->ti_Data != inst->pressed) {
                if (inst->pressed) what |= DRAW_EMOJI(inst->pressed - 1);
                inst->pressed = (tag->ti_Data <= EGSTATUSBAR_MAX_EMOJIS)
                                ? tag->ti_Data : 0;
                if (inst->pressed) what |= DRAW_EMOJI(inst->pressed - 1);
            }
            break;
        case GA_BackFill:
            if ((struct Hook *)tag->ti_Data != inst->backFill) {
                ObtainSemaphore(&inst->backFillSem);
                inst->backFill = (struct Hook *)tag->ti_Data;
                ReleaseSemaphore(&inst->backFillSem);
                what |= DRAW_TEXT;
            }
            break;
        case ICA_TARGET:
            inst->target = (Object *)tag->ti_Data;
            break;
        case GA_ID:
            inst->id = tag->ti_Data;
            break;
        }
    }
    return what;
}

static ULONG OnNew(Class *cl, Object *o, struct opSet *msg)
{
    StatusBarInst *inst;
    Object *obj = (Object *)DoSuperMethodA(cl, o, (Msg)msg);

    if (!obj) return 0;
    inst = INST(cl, obj);
    memset(inst, 0, sizeof(*inst));
    inst->held = -1;
    InitSemaphore(&inst->backFillSem);

    inst->dc = (struct URPDrawContext *)GetTagData(ESB_URPDrawContext, 0,
                                                   msg->ops_AttrList);
    if (inst->dc) URPDC_Retain(inst->dc);

    /* follows the bevel preferences of the user */
    inst->bevel = (Object *)NewObject(BEVEL_GetClass(), NULL,
        BEVEL_Style,       BVS_BUTTON,
        BEVEL_Transparent, TRUE,
        TAG_END);
    if (inst->bevel) {
        ULONG size = 0;
        GetAttr(BEVEL_VertSize, inst->bevel, &size);
        inst->bevelW = (WORD)size;
    }
    SetAttributes(inst, msg->ops_AttrList);
    return (ULONG)obj;
}

static ULONG OnDispose(Class *cl, Object *o, Msg msg)
{
    StatusBarInst *inst = INST(cl, o);

    if (inst->bevel) DisposeObject(inst->bevel);
    inst->bevel = NULL;
    if (inst->dc) URPDC_Release(inst->dc);
    inst->dc = NULL;
    return DoSuperMethodA(cl, o, msg);
}

static ULONG OnSet(Class *cl, Object *o, struct opSet *msg)
{
    ULONG result = DoSuperMethodA(cl, o, (Msg)msg);
    ULONG what   = SetAttributes(INST(cl, o), msg->ops_AttrList);

    if (what && msg->ops_GInfo) {
        struct RastPort *rp = ObtainGIRPort(msg->ops_GInfo);
        if (rp) {
            RenderParts(cl, o, msg->ops_GInfo, rp, what);
            ReleaseGIRPort(rp);
        }
    }
    return result;
}

/* Must not depend on the text or on the emojis */
static ULONG OnDomain(Class *cl, Object *o, struct gpDomain *msg)
{
    struct IBox     *domain = &msg->gpd_Domain;
    struct TextFont *font = NULL;
    WORD fontH;

    if (msg->gpd_GInfo && msg->gpd_GInfo->gi_DrInfo)
        font = msg->gpd_GInfo->gi_DrInfo->dri_Font;
    if (!font && CurrentMainScreen) font = CurrentMainScreen->RastPort.Font;
    fontH = font ? font->tf_YSize : 8;

    domain->Left = 0;
    domain->Top  = 0;
    if (msg->gpd_Which == GDOMAIN_MAXIMUM) {
        domain->Width  = 32767;
        domain->Height = 32767;
    } else {
        /* the editor and the button of the bar are higher than that */
        domain->Width  = EGSTATUSBAR_MAX_EMOJIS * (fontH + BUTTON_EXTRA);
        domain->Height = fontH + 2;
    }
    return 1;
}

static ULONG ASM SAVEDS StatusBarDispatch(
    REG(a0, Class *cl), REG(a2, Object *o), REG(a1, Msg msg))
{
    switch (msg->MethodID) {
    case OM_NEW:         return OnNew(cl, o, (struct opSet *)msg);
    case OM_DISPOSE:     return OnDispose(cl, o, msg);
    case OM_SET:
    case OM_UPDATE:      return OnSet(cl, o, (struct opSet *)msg);
    case GM_DOMAIN:      return OnDomain(cl, o, (struct gpDomain *)msg);
    case GM_RENDER:
        RenderParts(cl, o, ((struct gpRender *)msg)->gpr_GInfo,
                    ((struct gpRender *)msg)->gpr_RPort, DRAW_ALL);
        return 0;
    case GM_HITTEST:     return GMR_GADGETHIT;
    case GM_GOACTIVE:    return OnGoActive(cl, o, (struct gpInput *)msg);
    case GM_HANDLEINPUT: return OnHandleInput(cl, o, (struct gpInput *)msg);
    case GM_GOINACTIVE:  return OnGoInactive(cl, o, (struct gpGoInactive *)msg);
    default:             return DoSuperMethodA(cl, o, msg);
    }
}

Class *EgStatusBar_GetClass(void)
{
    if (!statusBarClass) {
        statusBarClass = MakeClass(NULL, "gadgetclass", NULL,
                                   sizeof(StatusBarInst), 0);
        if (statusBarClass)
            statusBarClass->cl_Dispatcher.h_Entry = (ULONG (*)())StatusBarDispatch;
    }
    return statusBarClass;
}

void EgStatusBar_FreeClass(void)
{
    if (statusBarClass) FreeClass(statusBarClass);
    statusBarClass = NULL;
}

void EgStatusBar_FlushPendingRender(Object *o, struct Window *window)
{
    StatusBarInst *inst;

    if (!o || !statusBarClass) return;
    inst = INST(statusBarClass, o);
    if (!inst->pendingRender) return;
    inst->pendingRender = FALSE;
    if (window) RefreshGList(G(o), window, NULL, 1);
}
