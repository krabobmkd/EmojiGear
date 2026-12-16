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
        char  utf8[8];  /* zero-terminated */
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

/* NULL if it can't be created. Created at the first call. */
Class *EgStatusBar_GetClass(void);
/* Once the gadget is disposed */
void EgStatusBar_FreeClass(void);

/* Call it from the main task at SIGBREAKF_CTRL_F: does the drawing that was
 * asked from another task. */
void EgStatusBar_FlushPendingRender(Object *o, struct Window *window);

#endif
