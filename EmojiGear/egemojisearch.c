/*
 * egemojisearch.c - one-line emoji search editor of the status bar.
 * See egemojisearch.h
 */
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/alib.h>

#include <intuition/intuition.h>
#include <intuition/gadgetclass.h>
#include <intuition/icclass.h>

#include <proto/layout.h>
#include <gadgets/layout.h>
#include <images/bevel.h>

#include <proto/unitexteditor.h>
#include <gadgets/unitexteditor.h>

#include "gadgetid.h"
#include "boopsimessage.h"
#include "boopsimainwindow.h"
#include "emojibox.h"
#include "emojigear.h"
#include "egemojisearch.h"

#define VISIBLE_LETTERS 12
#define SIDE_MARGIN     2

#define KEY_F1      0x50
#define KEY_F10     0x59
#define KEY_ESC     0x45

BOOL EmojiBox_HandleFKey(struct App *ctx, ULONG code, ULONG qualifiers,
                         struct Window *win);

BOOL EgEmojiSearch_Create(EgEmojiSearch *es, ULONG vanillaAnsiCode)
{
    /* fonts are set by EgEmojiSearch_UpdateFonts() when the screen is known */
    es->editor = (Object *)NewObject(UNITEXTEDITOR_GetClass(), NULL,
        GA_ID,                  (ULONG)ID_EMOJISEARCH_EDITOR,
        ICA_TARGET,             (ULONG)TargetInstance,
        UTED_KeyMessageMode,    UKM_Internal,
        UTED_InternalRawKey_SendBack, TRUE,
        UTED_VanillaKeyAnsiCode, vanillaAnsiCode,
        UTED_BevelStyle,        BVS_FIELD,
        UTED_TextPen,           1UL,
        UTED_BgPen,             0UL,
        UTED_MaxDisplayLines,   1UL,
        UTED_NoLineFeed,        TRUE,
        UTED_WordWrap,          FALSE,
        UTED_LeftMargin,        SIDE_MARGIN,
        UTED_TopMargin,         3,
        UTED_BottomMargin,      1,
        UTED_LineSpacing,       0,
        /* without this, Tab goes to the window and is typed in the main text */
        GA_TabCycle,            TRUE,
        TAG_END);
    return (BOOL)(es->editor != NULL);
}

void EgEmojiSearch_UpdateFonts(EgEmojiSearch *es, Object *layout,
                               ULONG pointSize, ULONG urpFlags)
{
    if (!es->editor) return;

    SetGdAttrs(es->editor,
        UTED_FlushFonts, TRUE,
        UTED_URPPrefs,   urpFlags,
        UTED_PointSize,  pointSize,
        UTED_AddFont,    (ULONG)app->appSettings.primaryFontPath,
        UTED_AddFont,    (ULONG)app->appSettings.fallback1FontPath,
        UTED_AddFont,    (ULONG)app->appSettings.fallback2FontPath,
        UTED_AddFont,    (ULONG)app->appSettings.fallback3FontPath,
        UTED_AddFont,    (ULONG)app->appSettings.emojiFontPath,
        TAG_END);

    /* pointSize only depends on the screen font: no change while open */
    if (layout && !CurrentMainWindow)
    {
        /* a letter is about 0.6 * pointSize wide, even in a monospace font */
        ULONG width = (VISIBLE_LETTERS * pointSize * 6) / 10 + 2 * SIDE_MARGIN;

        SetAttrs(layout,
            LAYOUT_ModifyChild, (ULONG)es->editor,
                CHILD_WeightedWidth, 0,
                CHILD_MinWidth, width,
                CHILD_MaxWidth, width,
            TAG_END);
    }
}

void EgEmojiSearch_HandleBoopsiMessages(EgEmojiSearch *es, struct TagItem *msg)
{
    struct TagItem *ptag;

    if (!es->editor) return;

    ptag = FindTagItem(UTED_InternalRawKey_Code, msg);
    if (ptag)
    {
        ULONG key        = ptag->ti_Data & 0x00FF;    /* 0x80: key up */
        ULONG qualifiers = ptag->ti_Data >> 16;

        if (key >= KEY_F1 && key <= KEY_F10)
        {
            EmojiBox_HandleFKey(app, key, qualifiers, CurrentMainWindow);
        }
        else if (key == KEY_ESC)
        {
            /* An application can't deactivate a gadget: ActivateGadget() is
             * refused while another one is in use. But in external mode, the
             * editor deactivates itself at the next key event, which is the
             * release of Escape. */
            SetAttrs(es->editor, UTED_KeyMessageMode, UKM_External, TAG_END);
        }
    }
    else if (!(((struct Gadget *)es->editor)->Activation & GACT_ACTIVEGADGET))
    {
        /* Deactivated: ready for the next click */
        SetAttrs(es->editor, UTED_KeyMessageMode, UKM_Internal, TAG_END);
    }

    /* Typed keys and clicks are applied by the editor when it is drawn */
    if (CurrentMainWindow)
        RefreshGList((struct Gadget *)es->editor, CurrentMainWindow, NULL, 1);
}
