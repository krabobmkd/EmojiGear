/*
 * KClickTab gadget - get the button look configured in ReAction preferences.
 *
 * bevel.image knows how to draw all the styles (GadTools, Thin, Thick, XEN...)
 * but only as rectangles. So we make it draw a little button in a private
 * bitmap, and look at the pens it used at left, top and right. draw_tab() then
 * draws its own shape with the same lines.
 *
 * The XEN styles also have their own color inside. bevel.image uses it when
 * BEVEL_FillPen is BACKGROUNDPEN and BEVEL_Flags has BFLG_XENFILL; the border
 * also depends on that flag. This was checked to be the same in bevel.image 45
 * (OS3.9) and 47 (OS3.2). With other styles the flag changes nothing for us.
 */
#include <string.h>
#include <graphics/gfx.h>
#include <dos/dosextens.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/bevel.h>
#include <proto/alib.h>
#include <images/bevel.h>

#include "kclicktab_private.h"

#define SAMPLE_W 32
#define SAMPLE_H 24

/* what is in the bitmap before drawing. As any pen could be one really used by
 * the bevel, it's done with 2 values: a pixel is untouched if it has both. */
static const UBYTE sentinels[2] = { 0x55, 0xAA };

struct samples {
    UBYTE left [2][KCT_MAXBEVEL + 1];
    UBYTE top  [2][KCT_MAXBEVEL + 1];
    UBYTE right[2][KCT_MAXBEVEL + 1];
};

/* Number of lines, and their pens from the outside to the inside */
static WORD get_lines(UBYTE px[2][KCT_MAXBEVEL + 1], UWORD *pens)
{
    WORD i;
    for (i = 0; i <= KCT_MAXBEVEL; i++)
    {
        if (px[0][i] == sentinels[0] && px[1][i] == sentinels[1]) return i;
        if (i < KCT_MAXBEVEL) pens[i] = px[0][i];
    }
    return 0; /* no end: the inside was filled too, so we know nothing */
}

void kct_default_bevel(struct KBevel *b, const UWORD *pens)
{
    b->sideN = 1;
    b->topN  = 1;
    b->left[0]  = pens[SHINEPEN];
    b->top[0]   = pens[SHINEPEN];
    b->right[0] = pens[SHADOWPEN];
    b->fill     = pens[BACKGROUNDPEN];
}

/* Does nothing if the look is already known. To be called without inst->sem.
 * Only works on a real process: when not, the previous look is kept. */
void kct_update_bevel(KClickTabData *inst, struct GadgetInfo *gi)
{
    struct DrawInfo *dri = gi ? gi->gi_DrInfo : NULL;
    struct KBevel    b;
    struct BitMap   *bm;
    Object          *img;

    if (!inst->bevelDirty || !dri || !dri->dri_Pens) return;
    if (FindTask(NULL)->tc_Node.ln_Type != NT_PROCESS)
    {
        /* input.device: the next refresh will do it */
        ObtainSemaphore(&inst->sem);
        if (!inst->bevelKnown) kct_default_bevel(&inst->bevel, dri->dri_Pens);
        ReleaseSemaphore(&inst->sem);
        return;
    }

    inst->bevelDirty = FALSE; /* even if it fails, do not retry at each draw */
    memset(&b, 0, sizeof(b));
    kct_default_bevel(&b, dri->dri_Pens);

    /* 8 planes and no friend bitmap: pens are read back as they are, also when
     * the screen is hicolor. */
    bm = BevelBase ? AllocBitMap(SAMPLE_W, SAMPLE_H, 8, BMF_CLEAR, NULL) : NULL;
    if (bm)
    {
        /* No BEVEL_ColorMap: bevel.image would allocate pens with it, that
         * are released with the object when we still want to use them.
         * The good ones are the special pens, owned by the window. */
        img = (Object *)NewObject(BEVEL_GetClass(), NULL,
            BEVEL_Style,       BVS_BUTTON,
            BEVEL_Transparent, TRUE,
            BEVEL_Flags,       BFLG_XENFILL,
            IA_Width,          SAMPLE_W,
            IA_Height,         SAMPLE_H,
            inst->hasSpecialPens ? REACTION_SpecialPens : TAG_IGNORE,
                               (ULONG)&inst->specialPens,
            TAG_END);
        if (img)
        {
            struct RastPort rp;
            struct samples  s;
            UBYTE           inside[2];
            WORD pass, i, sideL, sideR, top;
            UWORD l[KCT_MAXBEVEL], t[KCT_MAXBEVEL], r[KCT_MAXBEVEL];

            InitRastPort(&rp);
            rp.BitMap = bm;
            if (dri->dri_Font) SetFont(&rp, dri->dri_Font);

            for (pass = 0; pass < 2; pass++)
            {
                SetRast(&rp, sentinels[pass]);
                DrawImageState(&rp, (struct Image *)img, 0, 0, IDS_NORMAL, dri);
                for (i = 0; i <= KCT_MAXBEVEL; i++)
                {
                    s.left [pass][i] = (UBYTE)ReadPixel(&rp, i, SAMPLE_H / 2);
                    s.right[pass][i] = (UBYTE)ReadPixel(&rp, SAMPLE_W - 1 - i, SAMPLE_H / 2);
                    s.top  [pass][i] = (UBYTE)ReadPixel(&rp, SAMPLE_W / 2, i);
                }
            }

            /* now the same with the inside */
            SetAttrs(img, BEVEL_Transparent, FALSE,
                          BEVEL_FillPen, (ULONG)dri->dri_Pens[BACKGROUNDPEN],
                          TAG_END);
            for (pass = 0; pass < 2; pass++)
            {
                SetRast(&rp, sentinels[pass]);
                DrawImageState(&rp, (struct Image *)img, 0, 0, IDS_NORMAL, dri);
                inside[pass] = (UBYTE)ReadPixel(&rp, SAMPLE_W / 2, SAMPLE_H / 2);
            }
            if (inside[0] == inside[1]) b.fill = inside[0]; /* else not filled */
            DisposeObject(img);

            sideL = get_lines(s.left,  l);
            sideR = get_lines(s.right, r);
            top   = get_lines(s.top,   t);
            if (sideL > 0 && sideR > 0 && top > 0)
            {
                b.sideN = (sideL < sideR) ? sideL : sideR;
                b.topN  = top;
                memcpy(b.left,  l, sizeof(b.left));
                memcpy(b.top,   t, sizeof(b.top));
                memcpy(b.right, r, sizeof(b.right));
            }
        }
        WaitBlit();
        FreeBitMap(bm);
    }

    ObtainSemaphore(&inst->sem);
    inst->bevel = b;
    inst->bevelKnown = TRUE;
    ReleaseSemaphore(&inst->sem);
}
