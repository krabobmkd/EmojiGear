#ifndef EGSTATUSBAR_H
#define EGSTATUSBAR_H
/*
 * egstatusbar.h - private BOOPSI gadget: the status text, with up to 8
 * clickable emojis drawn over its right end.
 *
 * Both share one gadget so that the layout never changes when emojis come and
 * go: the size asked to the layout is constant.
 *
 * The input methods run on the input.device task: they never draw, they only
 * send the ESBN_ messages to ICA_TARGET. The main task answers by setting
 * ESB_Pressed, which redraws the button.
 *
 * An emoji that the fonts also have with skin tones (utf8rastport.library V7,
 * URPDC_IsSingleGlyphUTF8) gets a 1.25 times wider button, with the 5 tones
 * drawn as a vertical strip on its right: clicking a tone sends it with
 * ESBN_Tone.
 */
#include <exec/types.h>
#include <intuition/classes.h>
#include <intuition/classusr.h>
#include <intuition/intuition.h>
#include <utility/tagitem.h>

#define EGSTATUSBAR_MAX_EMOJIS 8

typedef struct EgStatusEmojis {
    ULONG count;
    struct {
        ULONG id;       /* sent back by ESBN_Clicked, not 0 */
        char  utf8[32]; /* zero-terminated: one emoji, maybe a sequence */
    } emojis[EGSTATUSBAR_MAX_EMOJIS];   /* the first one is at the right */
} EgStatusEmojis;

#define ESB_Dummy           (TAG_USER | 0x7500)
/* (const char *) [IS] status text, copied */
#define ESB_Text            (ESB_Dummy + 1)
/* (const EgStatusEmojis *) [IS] copied, NULL for none */
#define ESB_Emojis          (ESB_Dummy + 2)
/* (ULONG) [S] which emoji is drawn pressed: index + 1, or 0 for none */
#define ESB_Pressed         (ESB_Dummy + 3)
/* (struct URPDrawContext *) [I] with the emoji font. Retained. */
#define ESB_URPDrawContext  (ESB_Dummy + 4)

/* Messages, to be listed in delayedAttribs[] of boopsimessage.c */
/* (ULONG) value to set to ESB_Pressed */
#define ESBN_Pressed        (ESB_Dummy + 0x40)
/* (ULONG) id of the emoji that was clicked */
#define ESBN_Clicked        (ESB_Dummy + 0x41)
/* (ULONG) sent with ESBN_Clicked: 0 for the emoji alone, 1 to 5 when a skin
 * tone was clicked: U+1F3FB (light) to U+1F3FF (dark) */
#define ESBN_Tone           (ESB_Dummy + 0x42)

/* The emoji utf8 with skin tone 1 to 5 (U+1F3FB to U+1F3FF) written in out:
 * the tone goes right after the first codepoint, in place of a U+FE0F there,
 * the rest of a sequence follows (singer + dark: U+1F9D1 U+1F3FF U+200D
 * U+1F3A4). FALSE if out is too small. Whether the fonts have the result is
 * another matter: see URPDC_IsSingleGlyphUTF8(). */
BOOL EgStatusBar_AddTone(char *out, ULONG outSize, const char *utf8, ULONG tone);

/* NULL if it can't be created. Created at the first call. */
Class *EgStatusBar_GetClass(void);
/* Once the gadget is disposed */
void EgStatusBar_FreeClass(void);

/* Call it from the main task at SIGBREAKF_CTRL_F: does the drawing that was
 * asked from another task. */
void EgStatusBar_FlushPendingRender(Object *o, struct Window *window);

#endif
