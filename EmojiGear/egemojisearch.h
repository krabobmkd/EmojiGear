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
 *
 * Emojis are searched while typing, and shown by the status bar gadget at the
 * left. Return inserts the best one in the main editor and clears the field.
 * A click inserts any of them, and keeps the search and its results.
 *
 * With two languages, their results are mixed: best of the first, best of the
 * second, second of the first...
 */
#include <exec/types.h>
#include <intuition/classusr.h>
#include <utility/tagitem.h>

#include "emojinames.h"
#include "egstatusbar.h"

#define EGEMOJISEARCH_MAX_MATCHES EGSTATUSBAR_MAX_EMOJIS

typedef struct EgEmojiSearch {
    Object *editor;

    /* Loaded at first use, and only tried once */
    EmojiNames *names;       /* index of the user's language, else English, or NULL */
    BOOL        namesTried;
    BOOL        namesAreEnglish;
    /* Second index if names is another language, with the setting
     * emojiSearchEnglish. */
    EmojiNames *englishNames;
    BOOL        englishTried;

    char           text[64]; /* what matches[] was searched for */
    EmojiNameMatch matches[EGEMOJISEARCH_MAX_MATCHES];  /* best first */
    int            matchCount;
} EgEmojiSearch;

/* vanillaAnsiCode is for UTED_VanillaKeyAnsiCode. The created editor must be
 * attached to a layout, which disposes it. */
BOOL EgEmojiSearch_Create(EgEmojiSearch *es, ULONG vanillaAnsiCode);

/* Frees the indexes. The editor is disposed by its layout. */
void EgEmojiSearch_Close(EgEmojiSearch *es);

/* To be called when the setting emojiSearchEnglish changes */
void EgEmojiSearch_LanguagesChanged(EgEmojiSearch *es);

/* Give it the keyboard, as a click does */
void EgEmojiSearch_Activate(EgEmojiSearch *es);

/* Fonts from the settings. layout is the parent of the editor: its width
 * there is updated too if the window is closed. */
void EgEmojiSearch_UpdateFonts(EgEmojiSearch *es, Object *layout,
                               ULONG pointSize, ULONG urpFlags);

/* For the delayed messages from ID_EMOJISEARCH_EDITOR */
void EgEmojiSearch_HandleBoopsiMessages(EgEmojiSearch *es, struct TagItem *msg);

/* For the delayed messages from ID_STATUSBAR: clicks on the found emojis */
void EgEmojiSearch_HandleStatusBarMessages(EgEmojiSearch *es, struct TagItem *msg);

#endif
