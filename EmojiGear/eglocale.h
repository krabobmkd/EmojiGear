/*
 * Eglocale.h – localization support for Eg UTF-8 text editor.
 *
 * Uses locale.library catalog if available, falls back to built-in
 * English strings.  LocaleBase must be declared in main.c.
 */

#ifndef EgLOCALE_H
#define EgLOCALE_H

#include <exec/types.h>

/*
 * The translations are in catalogs/<language>/EmojiGear.ct. After any change
 * of the messages here or in eglocale.c, run catalogs/mkcatalogs.py: it writes
 * EmojiGear.cd and the .catalog files, and tells which keys lack a translation.
 *
 * Encoding: the texts of menus, ReAction gadgets, requesters, window titles,
 * tabs and status bar are drawn by the system, so they are in the 8-bit
 * charset of the language. Only the texts shown by the Unicode gadgets are in
 * UTF-8: they have [UTF8] in their comment, mkcatalogs.py reads it. Never use
 * the same message on both sides.
 */

/* Version of the .catalog files, must match exactly (OC_Version). To increase
 * when the number of an existing message changes: older catalogs are then
 * ignored, instead of giving the wrong texts. */
#define EG_CATALOG_VERSION 7

/* String IDs – must stay in the same order as defaultStrings[] in Eglocale.c */
enum {
    /* Window */
    MSG_WINDOW_TITLE = 0, /* default window title */
    MSG_WINDOW_TITLE_WITHFILE,  /*  window title with %s for file name */

    /* Menu: Project */
    MSG_MENU_PROJECT,
    MSG_FILE_NEW,
    MSG_FILE_LOAD_UTF8,
    MSG_FILE_LOAD_LEGACY,   /* submenu branch */

    MSG_FILE_CLOSE,

    MSG_FILE_SAVE,
    MSG_FILE_SAVE_ALL,
    MSG_FILE_SAVE_UTF8,
    MSG_FILE_SAVE_ESCAPED,
    MSG_FILE_SAVE_LEGACY,   /* submenu branch */
    /* items of the 4 legacy submenus, EG_ENC_LATIN1.. order, no "...":
     * Load/Save add it, they open a file requester */
    MSG_ENC_LATIN1,
    MSG_ENC_LATIN2,
    MSG_ENC_GREEK,
    MSG_ENC_TURKISH,
    MSG_ENC_AMIGA1251,
    MSG_ENC_WIN1251,
    MSG_FILE_ABOUT,
    MSG_FILE_ABOUT_KEYMAP,
    MSG_MENU_QUIT,

    /* Close/Quit confirmation requesters */
    MSG_CLOSE_CONFIRM_TITLE,
    MSG_CLOSE_CONFIRM_BODY,    /* format: %s = file path */
    MSG_CLOSE_CONFIRM_GADGETS,
    MSG_QUIT_CONFIRM_TITLE,
    MSG_QUIT_CONFIRM_BODY,
    MSG_QUIT_CONFIRM_GADGETS,

    /* Status bar */
    MSG_STATUS_READY,
    MSG_STATUS_MODIFIED,
    MSG_STATUS_SAVED,       /* format: "Saved: %s" */
    MSG_STATUS_SAVE_FAILED, /* format: "Save failed: %s" */
    MSG_STATUS_SAVE_ALL_NONE, /* nothing modified/on-disk to save */
    MSG_STATUS_SAVE_ALL_DONE, /* format: "Saved %ld/%ld file(s)" */

    /* Error messages */
    MSG_ERROR_NOMEMORY,
    MSG_ERROR_OPENFILE,
    MSG_ERROR_SAVEFILE,
    MSG_ERROR_MENU,

    /* Menu: Edit */
    MSG_MENU_EDIT,
    MSG_EDIT_CUT,
    MSG_EDIT_COPY,
    MSG_EDIT_COPY_LEGACY,   /* submenu branch */
    MSG_EDIT_PASTE,
    MSG_EDIT_PASTE_LEGACY,  /* submenu branch */
    MSG_EDIT_UNDO,
    MSG_EDIT_REDO,
    MSG_EDIT_EMOJIBOX,

    /**/
    MSG_MENU_NAVIGATE,
    MSG_NAV_FIND,
    MSG_NAV_FINDANDR,
    MSG_NAV_FINDNEXT,
    MSG_NAV_FINDPREV,
    MSG_NAV_GOTOL,

    MSG_GOTOL_TITLE,
    MSG_GOTOL_PROMPT,  /* format: "Enter line number (1-%lu):" */
    MSG_GOTOL_OK,
    MSG_GOTOL_CANCEL,

    MSG_NAV_PREVTEXT,
    MSG_NAV_NEXTTEXT,
    /* */
    MSG_SETTINGS,

    MSG_SETTINGS_DOTS,

    MSG_SETTINGS_WORDWRAP,
    MSG_SETTINGS_FORCEMONOSPACE,
    MSG_SETTINGS_APPLYANSI,
    MSG_SETTINGS_ANSI_UNIX_COLORS,
    MSG_SETTINGS_DISPLAYUNICODEINFO,
    MSG_SETTING_FONTSIZEP,
    MSG_SETTING_FONTSIZEM,

    /* editor display panel */
    MSG_SETTINGS_EDITORDISPLAY,
    MSG_SETTINGS_EDITORBGCOLOR,
    MSG_SETTINGS_EDITORPENCOLOR,
    MSG_SETTINGS_TABSPACES,
    MSG_SETTINGS_VISUALIZETABS,
    MSG_SETTINGS_TABSARESPACES,

    /* Project menu: Open Recent */
    MSG_OPEN_RECENT,

    /* Search & Replace box */
    MSG_SEARCH_LABEL,
    MSG_REPLACE_LABEL,
    MSG_SEARCH_ERASE,
    MSG_SEARCH_FIND_NEXT,
    MSG_SEARCH_FIND_PREV,
    MSG_SEARCH_REPLACE,
    MSG_SEARCH_REPLACE_ALL,
    MSG_SEARCH_CASE_SENS,
    MSG_SEARCH_CLOSE,

    /* Font Settings window */
    MSG_FONTSETTINGS,
    MSG_FONTSETTINGS_DOTS,
    MSG_FONTSETTINGS_ANTIALIAS,
    MSG_FONTSETTINGS_EMOJIQUALITY,
    MSG_FONTSETTINGS_EMOJIQ_LOW,
    MSG_FONTSETTINGS_EMOJIQ_SCALING,
    MSG_FONTSETTINGS_EMOJIQ_FULLBLEND,
    MSG_FONTSETTINGS_OPTIONS_GROUP,
    MSG_FONTSETTINGS_FONTS_GROUP,
    MSG_FONTSETTINGS_PRIMARY,
    MSG_FONTSETTINGS_FALLBACK1,
    MSG_FONTSETTINGS_FALLBACK2,
    MSG_FONTSETTINGS_FALLBACK3,
    MSG_FONTSETTINGS_EMOJIFONT,
    MSG_FONTSETTINGS_PRESETS_GROUP,
    MSG_FONTSETTINGS_PRESET_LOW,
    MSG_FONTSETTINGS_PRESET_HQ,
    MSG_FONTSETTINGS_PRESET_MONO,




    /* Tab bar */
    MSG_TAB_NEW_FILE,

    /* External file-change notification (dos.library StartNotify) */
    MSG_FILE_EXTERNAL_CHANGE_TITLE,
    MSG_FILE_EXTERNAL_CHANGE_BODY,    /* RawDoFmt style: %s for the file path */
    MSG_FILE_EXTERNAL_CHANGE_GADGETS,

    /* From here, not in the order of the UI: new messages are added at the end,
     * to keep the numbers of the others in the existing catalogs. If a number
     * does change, increase EG_CATALOG_VERSION. */

    /* Settings window: "Emoji search" group */
    MSG_SETTINGS_EMOJISEARCH,
    MSG_SETTINGS_EMOJISEARCH_ENGLISH,

    /* Menu: Edit */
    MSG_EDIT_EMOJISEARCH,

    /* Status bar, cursor position: line, column, line count */
    MSG_STATUS_POSITION,

    /* Main window title at startup, goes into MSG_WINDOW_TITLE_WITHFILE. %s = version */
    MSG_WINDOW_SUBTITLE,

    /* Tab and window titles of the two About pages */
    MSG_ABOUT_TITLE,
    MSG_KEYMAP_TITLE,

    /* Short encoding names in Open Recent, the others are not translated */
    MSG_ENCSHORT_GREEK,
    MSG_ENCSHORT_TURKISH,

    /* Emoji Box window */
    MSG_EMOJIBOX_TITLE,
    MSG_EMOJIBOX_SET,
    MSG_EMOJIBOX_UNICODEHEX,
    MSG_EMOJISET_POPULAR,
    MSG_EMOJISET_URBAN,
    MSG_EMOJISET_NATURE,
    MSG_EMOJISET_SYMBOLS,
    MSG_EMOJISET_SPORTS,
    MSG_EMOJISET_KATAKANA,
    MSG_EMOJISET_COOKING,
    MSG_EMOJISET_CULTURE,
    MSG_EMOJISET_YEAREVENTS,
    MSG_EMOJISET_BUSINESS,
    MSG_EMOJISET_ANIMALS,
    MSG_EMOJISET_DIACRITICS,
    MSG_ANSI_GROUP,
    MSG_ANSI_BOLD,
    MSG_ANSI_ITALIC,
    MSG_ANSI_UNDERLINE,
    MSG_ANSI_INVERSE,
    MSG_ANSI_BLUE,
    MSG_ANSI_RED,
    MSG_ANSI_GREEN,
    MSG_ANSI_YELLOW,
    MSG_ANSI_WHITE,
    MSG_ANSI_BLACK,
    MSG_ANSI_NORMAL,

    /* "About EmojiGear" page, shown in the editor */
    MSG_ABOUT_POEM, /* [UTF8] */
    MSG_ABOUT_SUBTITLE, /* [UTF8] */
    MSG_ABOUT_CREDITS, /* [UTF8] */
    MSG_ABOUT_FONTS, /* [UTF8] */
    MSG_ABOUT_TOOTGLYPHS, /* [UTF8] */
    MSG_ABOUT_SOURCES, /* [UTF8] */
    MSG_ABOUT_ISSUES, /* [UTF8] */
    MSG_ABOUT_FOOTER, /* [UTF8] */

    /* "About keymap" page, shown in the editor */
    MSG_KEYMAP_HEADER, /* [UTF8] */
    MSG_KEYMAP_INTRO, /* [UTF8] */
    MSG_KEYMAP_NOLIBRARY, /* [UTF8] */
    MSG_KEYMAP_OLDLIBRARY, /* [UTF8] */
    MSG_KEYMAP_DETECTION, /* [UTF8] */
    /* table columns: step 20 characters max, value 18 max */
    MSG_KEYMAP_COL_STEP, /* [UTF8] */
    MSG_KEYMAP_COL_VALUE, /* [UTF8] */
    MSG_KEYMAP_COL_ENCODING, /* [UTF8] */
    MSG_KEYMAP_NOTREAD, /* [UTF8] */
    MSG_KEYMAP_NOTSET, /* [UTF8] */
    MSG_KEYMAP_NOTFOUND, /* [UTF8] */
    MSG_KEYMAP_NOLOCALE, /* [UTF8] */
    /* steps: 17 characters max, the code adds "2. " */
    MSG_KEYMAP_STEP_NAME, /* [UTF8] */
    MSG_KEYMAP_STEP_LOCALE, /* [UTF8] */
    MSG_KEYMAP_STEP_DEFAULT, /* [UTF8] */
    MSG_KEYMAP_CODESET0, /* [UTF8] */
    MSG_KEYMAP_CODESETUNKNOWN, /* [UTF8] */
    MSG_KEYMAP_RESULT, /* [UTF8] */
    /* labels: 22 characters max */
    MSG_KEYMAP_KEYMAP, /* [UTF8] */
    MSG_KEYMAP_DETECTEDBY, /* [UTF8] */
    MSG_KEYMAP_BY_DEFAULT, /* [UTF8] */
    MSG_KEYMAP_BY_NAME, /* [UTF8] */
    MSG_KEYMAP_BY_LOCALE, /* [UTF8] */
    MSG_KEYMAP_EDITORUSES, /* [UTF8] */
    MSG_KEYMAP_CHANGED, /* [UTF8] */
    MSG_KEYMAP_LIBRARIES, /* [UTF8] */
    MSG_KEYMAP_NOTOPENED, /* [UTF8] */
    MSG_KEYMAP_UNSUPPORTED, /* [UTF8] */
    MSG_KEYMAP_CHARACTERS, /* [UTF8] */

    /* Must be last */
    MSG_COUNT
};

/* Initialize locale system.  catalogName may be NULL (English only). */
BOOL EgLocale_Init(const char *catalogName, ULONG version);

/* Close catalog and free resources. */
void EgLocale_Close(void);

/* Return localized string by ID.  Falls back to built-in English. */
const char *EgLocale_GetString(ULONG stringID);

/* Convenience macro */
#define LOC(id) EgLocale_GetString(id)

#endif /* EgLOCALE_H */
