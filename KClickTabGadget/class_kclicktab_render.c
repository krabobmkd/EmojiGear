/*
 * KClickTab gadget - measuring and drawing: GM_DOMAIN, GM_LAYOUT, GM_RENDER.
 *
 * Text is drawn with graphics.library Text() for the moment. To use
 * utf8rastport.library one day: text_width() and draw_text() are the only
 * two places to change (but mind that GM_RENDER can be on input.device task).
 */
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/layers.h>
#include <proto/alib.h>
#include <graphics/gfxbase.h>
#include <graphics/gfxmacros.h>
#include <graphics/layers.h>

#include "kclicktab_private.h"

static const UWORD ghostPattern[2] = { 0x4444, 0x1111 };

static WORD text_width(struct TextFont *font, STRPTR text, UWORD len)
{
    struct RastPort rp;
    if (len == 0) return 0;
    InitRastPort(&rp);
    SetFont(&rp, font);
    return (WORD)TextLength(&rp, text, len);
}

/* rp: font, pen and mode already set. Ends with "..." if larger than room. */
static void draw_text(struct RastPort *rp, STRPTR text, UWORD len,
                      WORD x, WORD topY, WORD room)
{
    if (len == 0 || room <= 0) return;

    Move(rp, x, topY + rp->TxBaseline);
    if (TextLength(rp, text, len) > room)
    {
        struct TextExtent te;
        WORD dots = (WORD)TextLength(rp, (STRPTR)"...", 3);
        if (dots > room) return;
        len = (room > dots) ?
            (UWORD)TextFit(rp, text, len, &te, NULL, 1, room - dots, 32767) : 0;
        if (len) Text(rp, text, len);
        Text(rp, (STRPTR)"...", 3);
    }
    else Text(rp, text, len);
}

static struct TextFont *find_font(KClickTabData *inst, struct GadgetInfo *gi,
                                  struct RastPort *rp)
{
    if (inst->ownFont)   return inst->ownFont;
    if (inst->prefsFont) return inst->prefsFont;
    if (gi && gi->gi_DrInfo && gi->gi_DrInfo->dri_Font) return gi->gi_DrInfo->dri_Font;
    if (rp && rp->Font) return rp->Font;
    return GfxBase->DefaultFont;
}

/* Compute the natural size of each tab, if needed. Caller owns inst->sem.
 * gi and rp are only used to find the font, and can be NULL. */
void kct_measure(KClickTabData *inst, struct GadgetInfo *gi, struct RastPort *rp)
{
    struct TextFont *font = find_font(inst, gi, rp);
    WORD i;

    if (font == inst->measuredFont) return;
    inst->measuredFont = font;
    inst->placedW      = -1; /* kct_place_tabs() to be done again */
    inst->itemH        = font->tf_YSize;
    if (!inst->set) return;

    for (i = 0; i < inst->set->count; i++)
    {
        struct KTab *tab = &inst->set->tabs[i];
        LONG w = 0;

        tab->textW = text_width(font, tab->text, tab->textLen);
        if (tab->closable)
        {
            w += inst->closeW + KCT_GAP;
            if (inst->closeH > inst->itemH) inst->itemH = inst->closeH;
        }
        if (tab->image)
        {
            w += tab->image->Width + KCT_GAP;
            if (tab->image->Height > inst->itemH) inst->itemH = tab->image->Height;
        }
        if (tab->textW > 0) w += tab->textW + KCT_GAP;
        if (w > 0) w -= KCT_GAP;    /* only gaps between things */
        w += KCT_PADX * 2;
        tab->naturalW = (WORD)(w > 16000 ? 16000 : w);
    }
}

/* =========================================================================
 * Drawing. All of this with layer locked and inst->sem owned.
 * ========================================================================= */

static void draw_line(struct RastPort *rp, WORD x1, WORD y1, WORD x2, WORD y2)
{
    Move(rp, x1, y1);
    Draw(rp, x2, y2);
}

/* RectFill() trashes memory if right<left */
static void fill(struct RastPort *rp, UWORD pen, WORD x1, WORD y1, WORD x2, WORD y2)
{
    if (x2 < x1 || y2 < y1) return;
    SetAPen(rp, pen);
    RectFill(rp, x1, y1, x2, y2);
}

/* Fill the shape of a tab: a rectangle with cut upper corners. Rectangles do it
 * exactly, AreaMove()/AreaDraw() would need a TmpRas in chip memory.
 * Uses current pen and pattern. */
static void fill_tab_shape(struct RastPort *rp, WORD left, WORD top, WORD right, WORD bottom)
{
    WORD i;
    for (i = 0; i <= KCT_CORNER; i++)
    {
        WORD cut = KCT_CORNER + 1 - i;
        if (top + i > bottom || left + cut > right - cut) return;
        RectFill(rp, left + cut, top + i, right - cut, top + i);
    }
    if (top + i <= bottom) RectFill(rp, left, top + i, right, bottom);
}

/* EraseRect() draws the background with the hook of the layer */
static void erase(struct RastPort *rp, const UWORD *pens, WORD x1, WORD y1, WORD x2, WORD y2)
{
    if (x2 < x1 || y2 < y1) return;
    if (rp->Layer && rp->Layer->BackFill == LAYERS_NOBACKFILL)
        fill(rp, pens[BACKGROUNDPEN], x1, y1, x2, y2); /* nobody else would */
    else
        EraseRect(rp, x1, y1, x2, y2);
}

/* Erase with a backfill hook given by the application or layout.gadget.
 * The layer must be locked. NULL hook: the one of the layer. */
void kct_erase_hook(struct RastPort *rp, const UWORD *pens, struct Hook *hook,
                    WORD x1, WORD y1, WORD x2, WORD y2)
{
    struct Hook *oldHook = NULL;
    BOOL         installed = FALSE;

    if (rp->Layer && hook != LAYERS_BACKFILL && hook != LAYERS_NOBACKFILL)
    {
        oldHook   = InstallLayerHook(rp->Layer, hook);
        installed = TRUE;
    }
    erase(rp, pens, x1, y1, x2, y2);
    if (installed) InstallLayerHook(rp->Layer, oldHook);
}

/* Draw the user's background everywhere there is no tab: between tabs, above
 * those that are not selected, and around their cut corners. The inside of
 * the tabs is not touched, so it doesn't blink.
 * right, bottom: last pixels to erase. */
static void draw_background(KClickTabData *inst, struct RastPort *rp, const UWORD *pens,
                            struct Gadget *g, WORD selected, WORD right, WORD bottom)
{
    const WORD   top    = g->TopEdge;
    struct Hook *hook   = inst->backFill;
    struct Hook *oldHook = NULL;
    BOOL         installed = FALSE;
    WORD         i, x = g->LeftEdge;

    /* With no GA_BackFill, the layer may have its own hook: let it. */
    if (rp->Layer && hook != LAYERS_BACKFILL && hook != LAYERS_NOBACKFILL)
    {
        oldHook   = InstallLayerHook(rp->Layer, hook);
        installed = TRUE;
    }

    if (inst->set)
        for (i = 0; i < inst->set->count; i++)
        {
            struct KTab *tab = &inst->set->tabs[i];
            WORD tl, tr, tt, cb;

            if (tab->w <= 0) continue;
            tl = g->LeftEdge + tab->x;
            tr = tl + tab->w - 1;
            tt = top + (i == selected ? 0 : KCT_RAISE);
            cb = tt + KCT_CORNER;           /* bottom of the corners */
            if (cb > bottom) cb = bottom;

            erase(rp, pens, x, top, tl - 1, bottom);             /* before it */
            erase(rp, pens, tl, top, tr, tt - 1);                /* above */
            erase(rp, pens, tl, tt, tl + KCT_CORNER, cb);        /* corners */
            erase(rp, pens, tr - KCT_CORNER, tt, tr, cb);
            x = tr + 1;
        }
    erase(rp, pens, x, top, right, bottom);

    /* NULL is a valid old hook: the default one */
    if (installed) InstallLayerHook(rp->Layer, oldHook);
}

static void draw_close(KClickTabData *inst, struct RastPort *rp, struct DrawInfo *dri,
                       const UWORD *pens, WORD x, WORD y, BOOL pressed)
{
    if (inst->closeImage)
    {
        DrawImageState(rp, inst->closeImage, x, y,
                       pressed ? IDS_SELECTED : IDS_NORMAL, dri);
    }
    else
    {
        const WORD m = KCT_CLOSESIZE - 1;

        fill(rp, pressed ? pens[FILLPEN] : inst->bevel.fill, x, y, x + m, y + m);
        /* little button frame */
        SetAPen(rp, pens[pressed ? SHADOWPEN : SHINEPEN]);
        draw_line(rp, x, y + m, x, y);
        draw_line(rp, x, y, x + m, y);
        SetAPen(rp, pens[pressed ? SHINEPEN : SHADOWPEN]);
        draw_line(rp, x + m, y + 1, x + m, y + m);
        draw_line(rp, x + m, y + m, x + 1, y + m);
        /* cross */
        SetAPen(rp, pens[pressed ? FILLTEXTPEN : TEXTPEN]);
        draw_line(rp, x + 2, y + 2, x + m - 2, y + m - 2);
        draw_line(rp, x + 2, y + m - 2, x + m - 2, y + 2);
    }
}

static void draw_tab(KClickTabData *inst, struct RastPort *rp, struct DrawInfo *dri,
                     const UWORD *pens, struct Gadget *g, WORD index, BOOL selected,
                     WORD barBottom)
{
    const struct KBevel *b = &inst->bevel;
    struct KTab  *tab    = &inst->set->tabs[index];
    struct Image *img    = tab->image;
    WORD          left   = g->LeftEdge + tab->x;
    WORD          right  = left + tab->w - 1;
    WORD          top    = g->TopEdge;
    WORD          bottom = barBottom;
    WORD          baseY  = bottom - b->topN + 1;        /* of the base line */
    WORD          itemY, itemH, x, end, closeX, i;
    UWORD         labelPen;

    /* content area, the same for all tabs, 1 pixel higher for the selected one */
    itemY = top + KCT_RAISE + b->topN;
    itemH = baseY - itemY;
    if (selected) itemY--;

    x   = left + KCT_PADX;
    end = right - KCT_PADX; /* included */

    if (!selected)
    {
        top += KCT_RAISE;
        bottom = baseY - 1;
    }

    SetAPen(rp, b->fill);
    fill_tab_shape(rp, left, top, right, bottom);

    /* Border with cut corners. Each line is inside the previous one: all
     * diagonals go from the same row to the same column, shifted by one. */
    for (i = 0; i < b->topN; i++)
    {
        SetAPen(rp, b->top[i]);
        draw_line(rp, left + KCT_CORNER + 1, top + i, right - KCT_CORNER - 1, top + i);
    }
    for (i = 0; i < b->sideN; i++)
    {
        SetAPen(rp, b->left[i]);
        draw_line(rp, left + i, bottom, left + i, top + KCT_CORNER + 1);
        draw_line(rp, left + i, top + KCT_CORNER + 1, left + KCT_CORNER, top + i + 1);
        SetAPen(rp, b->right[i]);
        draw_line(rp, right - i, bottom, right - i, top + KCT_CORNER + 1);
        draw_line(rp, right - i, top + KCT_CORNER + 1, right - KCT_CORNER, top + i + 1);
    }

    /* each thing is only drawn if the gadget is high enough for it */
    if (inst->closeH <= itemH && kct_close_pos(inst, tab, &closeX))
    {
        BOOL pressed = (BOOL)(inst->closeIndex == index && inst->closeOver);
        draw_close(inst, rp, dri, pens, g->LeftEdge + closeX,
                   itemY + (itemH - inst->closeH) / 2, pressed);
        if (inst->closePlacement == PLACECLOSE_RIGHT)
            end = g->LeftEdge + closeX - KCT_GAP - 1;
        else
            x = g->LeftEdge + closeX + inst->closeW + KCT_GAP;
    }

    if (selected && tab->selImage) img = tab->selImage;
    if (tab->image && img->Height <= itemH && x + img->Width - 1 <= end)
    {
        DrawImageState(rp, img, x, itemY + (itemH - img->Height) / 2,
                       selected ? IDS_SELECTED : IDS_NORMAL, dri);
        x += tab->image->Width + KCT_GAP;
    }

    /* a pen given by the application for this tab is always respected */
    labelPen = (tab->labelPen >= 0) ? (UWORD)tab->labelPen
                                    : pens[selected ? HIGHLIGHTTEXTPEN : TEXTPEN];
    SetDrMd(rp, JAM1);
    if (rp->TxHeight <= itemH)
    {
        WORD textY = itemY + (itemH - rp->TxHeight) / 2;
        SetAPen(rp, labelPen);
        draw_text(rp, tab->text, tab->textLen, x, textY, end - x + 1);
    }

    /* not over the background: when disabled, only tabs are ghosted */
    if (tab->disabled || (g->Flags & GFLG_DISABLED))
    {
        SetAPen(rp, pens[SHADOWPEN]);
        SetAfPt(rp, (UWORD *)ghostPattern, 1);
        fill_tab_shape(rp, left, top, right, bottom);
        SetAfPt(rp, NULL, 0);
    }
}

/* full: FALSE to only redraw tabs, leaving the chooser alone */
void kct_render(Class *cl, Object *o, struct GadgetInfo *gi,
                struct RastPort *rp, BOOL full)
{
    static const UWORD defaultPens[NUMDRIPENS] = { 0,1,1,2,1,3,1,0,2 };
    KClickTabData   *inst = KCT_DATA(cl, o);
    struct Gadget   *g    = G(o);
    struct DrawInfo *dri  = gi ? gi->gi_DrInfo : NULL;
    const UWORD     *pens = (dri && dri->dri_Pens) ? dri->dri_Pens : defaultPens;
    struct Layer    *layer = rp->Layer;
    struct TextFont *oldFont = rp->Font;
    BOOL             showChooser;
    WORD             i, selected, left, right, bottom, baseY;
    WORD             gapL, gapR, barBottom;

    /* before taking locks: it uses another object */
    kct_update_bevel(inst, gi);

    if (g->Width < KCT_MARGIN * 2 || g->Height < KCT_EXTRAH(inst)) return;

    left   = g->LeftEdge;
    right  = left + g->Width - 1;
    bottom = g->TopEdge + g->Height - 1;

    /* always in this order, see kclicktab_private.h */
    if (layer) LockLayerRom(layer);
    ObtainSemaphore(&inst->sem);

    kct_measure(inst, gi, rp);
    if (inst->placedW != g->Width) kct_place_tabs(inst, g->Width);
    /* with a page, the bar is only the top of the gadget */
    barBottom = g->TopEdge + KCT_BAR_H(inst, g) - 1;

    showChooser = (inst->overflow && inst->chooser && g->Width >= KCT_CHOOSERW) ? TRUE : FALSE;

    SetFont(rp, inst->measuredFont);
    SetDrMd(rp, JAM1);
    SetDrPt(rp, 0xFFFF);
    SetAfPt(rp, NULL, 0);

    selected = (inst->hotIndex >= 0) ? inst->hotIndex : inst->curIndex;

    /* when the chooser is not redrawn, do not erase it */
    if (showChooser && !full) right -= KCT_CHOOSERW;

    baseY = barBottom - inst->bevel.topN + 1;
    draw_background(inst, rp, pens, g, selected, right, baseY - 1);
    /* base line, like the top border of what is under the bar. It is
     * interrupted by the selected tab, from gapL to gapR. */
    gapL = right + 1;
    gapR = right;
    if (inst->set && selected >= 0 && selected < inst->set->count &&
        inst->set->tabs[selected].w > 0)
    {
        gapL = left + inst->set->tabs[selected].x;
        gapR = gapL + inst->set->tabs[selected].w - 1;
    }
    for (i = 0; i < inst->bevel.topN; i++)
    {
        SetAPen(rp, inst->bevel.top[i]);
        if (gapL > left)  draw_line(rp, left, baseY + i, gapL - 1, baseY + i);
        if (gapR < right) draw_line(rp, gapR + 1, baseY + i, right, baseY + i);
    }

    if (inst->set)
        for (i = 0; i < inst->set->count; i++)
            if (inst->set->tabs[i].w > 0)
                draw_tab(inst, rp, dri, pens, g, i, (BOOL)(i == selected), barBottom);

    /* Frame of the page: the base line is its top, add the sides and the
     * bottom, like the border of a button. The page fills the inside. */
    if (inst->page && inst->pageBorder && full && bottom > barBottom)
    {
        const struct KBevel *b = &inst->bevel;
        for (i = 0; i < b->sideN; i++)
        {
            SetAPen(rp, b->left[i]);
            draw_line(rp, left + i, barBottom + 1, left + i, bottom - i);
            SetAPen(rp, b->right[i]);
            draw_line(rp, right - i, barBottom + 1, right - i, bottom - i);
        }
        for (i = 0; i < b->topN; i++)
        {
            SetAPen(rp, b->right[i < b->sideN ? i : b->sideN - 1]);
            draw_line(rp, left + i + 1, bottom - i, right - i, bottom - i);
        }
    }

    if (oldFont) SetFont(rp, oldFont);

    ReleaseSemaphore(&inst->sem);
    if (layer) UnlockLayerRom(layer);

    /* no lock owned here: it is another object */
    if (showChooser && full && gi)
    {
        struct gpRender r;
        kct_chooser_place(cl, o, gi, FALSE, FALSE);
        r.MethodID   = GM_RENDER;
        r.gpr_GInfo  = gi;
        r.gpr_RPort  = rp;
        r.gpr_Redraw = GREDRAW_REDRAW;
        DoMethodA(inst->chooser, (Msg)&r);
    }
}

void kct_render_self(Class *cl, Object *o, struct GadgetInfo *gi, BOOL full)
{
    struct RastPort *rp;
    if (!gi) return;
    rp = ObtainGIRPort(gi);
    if (rp)
    {
        kct_render(cl, o, gi, rp, full);
        ReleaseGIRPort(rp);
    }
}

/* =========================================================================
 * GM_LAYOUT
 * ========================================================================= */
ULONG KClickTab_OnLayout(Class *cl, Object *o, struct gpLayout *msg)
{
    KClickTabData *inst   = KCT_DATA(cl, o);
    ULONG          result = DoSuperMethodA(cl, o, (Msg)msg);

    if (msg->gpl_Initial) inst->bevelDirty = TRUE;
    kct_update_bevel(inst, msg->gpl_GInfo);

    ObtainSemaphore(&inst->sem);
    /* a new window may be on another screen, with another font that could
     * even be at the same address */
    if (msg->gpl_Initial) inst->measuredFont = NULL;
    kct_measure(inst, msg->gpl_GInfo, NULL);
    kct_place_tabs(inst, G(o)->Width);
    ReleaseSemaphore(&inst->sem);

    kct_chooser_place(cl, o, msg->gpl_GInfo, msg->gpl_Initial, TRUE);
    kct_page_layout(cl, o, msg->gpl_GInfo, msg->gpl_Initial);
    return result;
}

/* =========================================================================
 * GM_DOMAIN
 * ========================================================================= */
ULONG KClickTab_OnDomain(Class *cl, Object *o, struct gpDomain *msg)
{
    KClickTabData *inst = KCT_DATA(cl, o);
    LONG           total, small, screenW = 640;
    WORD           h;

    if (msg->gpd_GInfo && msg->gpd_GInfo->gi_Screen)
        screenW = msg->gpd_GInfo->gi_Screen->Width;
    kct_update_bevel(inst, msg->gpd_GInfo);

    ObtainSemaphore(&inst->sem);
    kct_measure(inst, msg->gpd_GInfo, msg->gpd_RPort);
    total = kct_total_width(inst);
    h     = inst->itemH + KCT_EXTRAH(inst);
    ReleaseSemaphore(&inst->sem);

    /* the chooser wants its GM_DOMAIN before being drawn */
    if (inst->chooser)
    {
        struct gpDomain d = *msg;
        d.gpd_Which = GDOMAIN_MINIMUM;
        DoMethodA(inst->chooser, (Msg)&d);
    }

    /* Without CLICKTAB_AutoFit the original clicktab claims room for all
     * the tabs. Do it too, but never force a window to be huge since there
     * is the chooser. */
    if (total > screenW / 2) total = screenW / 2;
    small = KCT_CHOOSERW * 5;
    if (small > total) small = total;

    msg->gpd_Domain.Left   = 0;
    msg->gpd_Domain.Top    = 0;
    msg->gpd_Domain.Height = h;
    switch (msg->gpd_Which)
    {
        case GDOMAIN_MAXIMUM:
            msg->gpd_Domain.Width = 32767;
            break;
        case GDOMAIN_MINIMUM:
            msg->gpd_Domain.Width = (WORD)(inst->autoFit ? small : total);
            break;
        default:
            msg->gpd_Domain.Width = (WORD)total;
            break;
    }
    /* the page under the bar, if any */
    kct_page_domain(cl, o, msg, h);
    return DoSuperMethodA(cl, o, (Msg)msg);
}
