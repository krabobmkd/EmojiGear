#ifndef EGEMOJISEARCH_H
#define EGEMOJISEARCH_H
/*
 * egemojisearch.h - the small one-line emoji search editor, in the status bar.
 *
 * Who gets the keys in the main window:
 *  - while this editor is active (clicked), it takes them itself
 *    (UKM_Internal) and the window never sees them.
 *  - else the window gets them and sends them to the main editor, which
 *    doesn't need to be active.
 * Escape, Return, or a click elsewhere give the keys back to the main editor.
 * Menus, function keys and the emoji box always act on the main editor.
 */
#include <exec/types.h>
#include <intuition/classusr.h>
#include <utility/tagitem.h>

typedef struct EgEmojiSearch {
    Object *editor;
} EgEmojiSearch;

/* vanillaAnsiCode is for UTED_VanillaKeyAnsiCode. The created editor must be
 * attached to a layout, which disposes it. */
BOOL EgEmojiSearch_Create(EgEmojiSearch *es, ULONG vanillaAnsiCode);

/* Fonts from the settings. layout is the parent of the editor: its width
 * there is updated too if the window is closed. */
void EgEmojiSearch_UpdateFonts(EgEmojiSearch *es, Object *layout,
                               ULONG pointSize, ULONG urpFlags);

/* For the delayed messages from ID_EMOJISEARCH_EDITOR */
void EgEmojiSearch_HandleBoopsiMessages(EgEmojiSearch *es, struct TagItem *msg);

#endif
