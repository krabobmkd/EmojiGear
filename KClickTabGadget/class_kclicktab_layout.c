/*
 * KClickTab gadget - where are the tabs.
 *
 * Only computing here: no OS call at all, so this file can also be compiled
 * and tested on any computer.
 * Callers must own inst->sem.
 */
#include "kclicktab_private.h"

/* width needed to show all tabs */
LONG kct_total_width(KClickTabData *inst)
{
    LONG total = KCT_MARGIN * 2;
    WORD i;
    if (inst->set)
        for (i = 0; i < inst->set->count; i++)
            total += inst->set->tabs[i].naturalW + (i > 0 ? KCT_SPACING : 0);
    return total;
}

/* Find curIndex from the CLICKTAB_Current value after the tabs changed.
 * If there is no such tab anymore, use the one that took its place. */
void kct_resolve_current(KClickTabData *inst)
{
    WORD i, old = inst->curIndex;

    inst->curIndex = -1;
    if (!inst->set) return; /* list detached: keep ->current for the next list */

    for (i = 0; i < inst->set->count; i++)
        if (inst->set->tabs[i].number == inst->current)
        {
            inst->curIndex = i;
            return;
        }

    if (old < 0)                 old = 0;
    if (old >= inst->set->count) old = inst->set->count - 1;
    inst->curIndex = old;
    inst->current  = inst->set->tabs[old].number;
}

/* Set x and w of each tab. When there is not enough room for all, show the
 * chooser, and only the tabs from ->first. ->first moves as little as
 * possible, just enough for the current tab to be visible. */
void kct_place_tabs(KClickTabData *inst, WORD gadgetW)
{
    struct KTab *tabs;
    WORD count, i;
    LONG avail, room, x, sum;

    inst->placedW  = gadgetW;
    inst->overflow = FALSE;
    if (!inst->set)
    {
        inst->first = 0;
        return;
    }
    tabs  = inst->set->tabs;
    count = inst->set->count;
    avail = (LONG)gadgetW - KCT_MARGIN * 2;

    if (count == 1 || kct_total_width(inst) <= gadgetW)
    {
        inst->first = 0;
    }
    else
    {
        WORD cur = inst->curIndex;

        inst->overflow = TRUE;
        avail -= KCT_CHOOSERW + KCT_CHOOSERGAP;
        /* each tab counted with the space after it, also the last one */
        room = avail + KCT_SPACING;

        if (inst->first >= count) inst->first = count - 1;
        if (inst->first < 0)      inst->first = 0;

        if (cur >= 0)
        {
            if (inst->first > cur) inst->first = cur;

            for (sum = 0, i = inst->first; i <= cur; i++)
                sum += tabs[i].naturalW + KCT_SPACING;
            while (inst->first < cur && sum > room)
            {
                sum -= tabs[inst->first].naturalW + KCT_SPACING;
                inst->first++;
            }
        }
        /* do not leave free room at right when there are hidden tabs at left */
        for (sum = 0, i = inst->first; i < count; i++)
            sum += tabs[i].naturalW + KCT_SPACING;
        while (inst->first > 0 && sum + tabs[inst->first - 1].naturalW + KCT_SPACING <= room)
        {
            inst->first--;
            sum += tabs[inst->first].naturalW + KCT_SPACING;
        }
    }

    for (i = 0; i < count; i++) { tabs[i].x = 0; tabs[i].w = 0; }

    for (x = 0, i = inst->first; i < count; i++)
    {
        LONG w = tabs[i].naturalW;
        if (x + w > avail)
        {
            /* a single tab larger than the bar is shown truncated */
            if (i != inst->first) break;
            w = avail;
            if (w < KCT_PADX * 2) break;
        }
        tabs[i].x = (WORD)(KCT_MARGIN + x);
        tabs[i].w = (WORD)w;
        x += w + KCT_SPACING;
    }
}

/* left of the close button of a tab, from gadget left.
 * FALSE if this tab shows no close button. */
BOOL kct_close_pos(KClickTabData *inst, struct KTab *tab, WORD *x)
{
    WORD cw = inst->closeW;

    if (!tab->closable || tab->w < KCT_PADX * 2 + cw) return FALSE;

    if (inst->closePlacement == PLACECLOSE_RIGHT)
        *x = tab->x + tab->w - KCT_PADX - cw;
    else
        *x = tab->x + KCT_PADX;
    return TRUE;
}

/* index of the tab at mx, from gadget left. Or -1 */
WORD kct_tab_at(KClickTabData *inst, WORD mx)
{
    WORD i;
    if (inst->set)
        for (i = 0; i < inst->set->count; i++)
        {
            struct KTab *tab = &inst->set->tabs[i];
            if (tab->w > 0 && mx >= tab->x && mx < tab->x + tab->w) return i;
        }
    return -1;
}

BOOL kct_is_on_close(KClickTabData *inst, WORD index, WORD mx)
{
    WORD x;
    if (!inst->set || index < 0 || index >= inst->set->count) return FALSE;
    if (!kct_close_pos(inst, &inst->set->tabs[index], &x)) return FALSE;
    /* a bit of tolerance, these buttons are tiny */
    return (BOOL)(mx >= x - 2 && mx < x + inst->closeW + 2);
}
