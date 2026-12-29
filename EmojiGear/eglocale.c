/*
 * Eglocale.c – localization support for Eg UTF-8 text editor.
 */

#include "eglocale.h"
#include <stdio.h>
#include <proto/locale.h>
#include <libraries/locale.h>

/*
 * Default English strings – MUST stay in the same order as the MSG_* enum.
 */
static const char *defaultStrings[MSG_COUNT] = {
    /* MSG_WINDOW_TITLE */
    "EmojiGear - Unicode Text Editor",

    /* MSG_WINDOW_TITLE_WITH_FILE */
    "EmojiGear - %s",

    /* MSG_MENU_PROJECT */
    "Project",
    /* MSG_FILE_NEW */
    "New",
    /* MSG_FILE_LOAD_UTF8 */
    "Load UTF-8 Text...",
    /* MSG_FILE_LOAD_LEGACY */
    "Load Legacy",

    /* MSG_FILE_CLOSE */
    "Close",

    /* MSG_FILE_SAVE */
    "Save",
    /* MSG_FILE_SAVE_ALL */
    "Save All",
    /* MSG_FILE_SAVE_UTF8 */
    "Save As UTF-8 Text...",
    /* MSG_FILE_SAVE_ESCAPED */
    "Save UTF-8 As Escaped ASCII...",
    /* MSG_FILE_SAVE_LEGACY */
    "Save Legacy",
    /* MSG_ENC_LATIN1 */
    "ISO-8859-1 Latin-1 (en,fr,de,es)",
    /* MSG_ENC_LATIN2 */
    "ISO-8859-2 Latin-2 (pl,cs,hu,sl)",
    /* MSG_ENC_GREEK */
    "ISO-8859-7 Greek (el)",
    /* MSG_ENC_TURKISH */
    "ISO-8859-9 Latin-5 Turkish (tr)",
    /* MSG_ENC_AMIGA1251 */
    "Amiga-1251 Cyrillic (ru)",
    /* MSG_ENC_WIN1251 */
    "Windows-1251 Cyrillic (ru,uk,be,bg)",
    /* MSG_FILE_ABOUT */
    "About EmojiGear...",
    /* MSG_FILE_ABOUT_KEYMAP */
    "About keymap...",
    /* MSG_MENU_QUIT */
    "Quit",

    /* MSG_CLOSE_CONFIRM_TITLE */
    "EmojiGear - Close",
    /* MSG_CLOSE_CONFIRM_BODY */
    "This file has unsaved changes:\n%s\n\nSave before closing?",
    /* MSG_CLOSE_CONFIRM_GADGETS */
    "Save|Don't Save",
    /* MSG_QUIT_CONFIRM_TITLE */
    "EmojiGear - Quit",
    /* MSG_QUIT_CONFIRM_BODY */
    "One or more files have unsaved changes.\n\nSave them all before quitting?",
    /* MSG_QUIT_CONFIRM_GADGETS */
    "Save All|Quit Without Saving",

    /* MSG_STATUS_READY */
    "Ready",
    /* MSG_STATUS_MODIFIED */
    "Modified",
    /* MSG_STATUS_SAVED */
    "Saved: %s",
    /* MSG_STATUS_SAVE_FAILED */
    "Save failed: %s",
    /* MSG_STATUS_SAVE_ALL_NONE */
    "Nothing to save",
    /* MSG_STATUS_SAVE_ALL_DONE */
    "Saved %ld/%ld file(s)",

    /* MSG_ERROR_NOMEMORY */
    "Out of memory",
    /* MSG_ERROR_OPENFILE */
    "Cannot open file",
    /* MSG_ERROR_SAVEFILE */
    "Cannot save file",
    /* MSG_ERROR_MENU */
    "Menu creation failed",

    /* MSG_MENU_EDIT */
    "Edit",
    /* MSG_EDIT_CUT */
    "Cut",
    /* MSG_EDIT_COPY */
    "Copy UTF-8",
    /* MSG_EDIT_COPY_LEGACY */
    "Copy Legacy",
    /* MSG_EDIT_PASTE */
    "Paste UTF-8",
    /* MSG_EDIT_PASTE_LEGACY */
    "Paste Legacy",
    /* MSG_EDIT_UNDO */
    "Undo",
    /* MSG_EDIT_REDO */
    "Redo",
    /* MSG_EDIT_EMOJIBOX */
    "Emoji Box...",

    /*MSG_MENU_NAVIGATE,*/
    "Navigate",
    /*MSG_NAV_FIND,*/
    "Find...",
    /*MSG_NAV_FINDANDR,*/
    "Find & Replace...",
    /*MSG_NAV_FINDNEXT,*/
    "Find Next",
    /*MSG_NAV_FINDPREV,*/
    "Find Previous",
    /*MSG_NAV_GOTOL,*/
    "Go to Line...",

    /*MSG_GOTOL_TITLE*/
    "Go to Line",
    /*MSG_GOTOL_PROMPT*/
    "Enter line number (1-%lu):",
    /*MSG_GOTOL_OK*/
    "OK",
    /*MSG_GOTOL_CANCEL,*/
    "Cancel",

     /*MSG_NAV_PREVTEXT*/
    "Previous Text",
    /*MSG_NAV_NEXTTEXT*/
    "Next Text",

    /* MSG_SETTINGS */
    "Settings",

    /* MSG_SETTINGS_DOTS */
    "Settings...",

    "Word Wrap",
    "Force Monospace",
    "ANSI Escape Rendering",
    "Use ANSI Unix Colors",
    "Display Unicode Info",
    "Font Size +",
    "Font Size -",

    /* MSG_SETTINGS_EDITORDISPLAY */
    "Editor display:",
    /* MSG_SETTINGS_EDITORBGCOLOR */
    "Background Color",
    /* MSG_SETTINGS_EDITORPENCOLOR */
    "Pen Color",
    /* MSG_SETTINGS_TABSPACES */
    "Tab Spaces",
    /* MSG_SETTINGS_VISUALIZETABS */
    "Visualize Tabs",
    /* MSG_SETTINGS_TABSARESPACES */
    "Tab key does spaces",

    /* MSG_OPEN_RECENT */
    "Open Recent",

    /* MSG_SEARCH_LABEL */
    "Search :",
    /* MSG_REPLACE_LABEL */
    "Replace :",
    /* MSG_SEARCH_ERASE */
    "X",
    /* MSG_SEARCH_FIND_NEXT */
    "Find Next",
    /* MSG_SEARCH_FIND_PREV */
    "Find Previous",
    /* MSG_SEARCH_REPLACE */
    "Replace",
    /* MSG_SEARCH_REPLACE_ALL */
    "Replace All",
    /* MSG_SEARCH_CASE_SENS */
    "Case sensitive",
    /* MSG_SEARCH_CLOSE */
    "Close",

    /* MSG_FONTSETTINGS */
    "Font Settings",
    /* MSG_FONTSETTINGS_DOTS */
    "Font Settings...",
    /* MSG_FONTSETTINGS_ANTIALIAS */
    "Antialias when possible",
    /* MSG_FONTSETTINGS_EMOJIQUALITY */
    "Emoji quality",
    /* MSG_FONTSETTINGS_EMOJIQ_LOW */
    "Low",
    /* MSG_FONTSETTINGS_EMOJIQ_SCALING */
    "Better scaling",
    /* MSG_FONTSETTINGS_EMOJIQ_FULLBLEND */
    "Better & Full blend",
    /* MSG_FONTSETTINGS_OPTIONS_GROUP */
    "Options",
    /* MSG_FONTSETTINGS_FONTS_GROUP */
    "Fonts",
    /* MSG_FONTSETTINGS_PRIMARY */
    "Primary Font:",
    /* MSG_FONTSETTINGS_FALLBACK1 */
    "Fallback Font 1:",
    /* MSG_FONTSETTINGS_FALLBACK2 */
    "Fallback Font 2:",
    /* MSG_FONTSETTINGS_FALLBACK3 */
    "Fallback Font 3:",
    /* MSG_FONTSETTINGS_EMOJIFONT */
    "Emoji Font:",
    /* MSG_FONTSETTINGS_PRESETS_GROUP */
    "Presets",
    /* MSG_FONTSETTINGS_PRESET_LOW */
    "Low-end 2 colors",
    /* MSG_FONTSETTINGS_PRESET_HQ */
    "High Quality",
    /* MSG_FONTSETTINGS_PRESET_MONO */
    "High Monospace",

    /* MSG_TAB_NEW_FILE */
    "New File",

    /* MSG_FILE_EXTERNAL_CHANGE_TITLE */
    "EmojiGear - File Changed",
    /* MSG_FILE_EXTERNAL_CHANGE_BODY */
    "This file was changed by another program:\n%s\n\nReload it from disk? Unsaved changes in this tab will be lost.",
    /* MSG_FILE_EXTERNAL_CHANGE_GADGETS */
    "Reload|Cancel",

    /* MSG_SETTINGS_EMOJISEARCH */
    "Emoji search",
    /* MSG_SETTINGS_EMOJISEARCH_ENGLISH */
    "Also search English",

    /* MSG_EDIT_EMOJISEARCH */
    "Emoji Search",

    /* MSG_STATUS_POSITION */
    " Line %lu, Col %lu  |  %lu lines",
    /* MSG_WINDOW_SUBTITLE */
    "Unicode Text Editor v%s",
    /* MSG_ABOUT_TITLE */
    "About EmojiGear",
    /* MSG_KEYMAP_TITLE */
    "About keymap",
    /* MSG_ENCSHORT_GREEK */
    "Greek",
    /* MSG_ENCSHORT_TURKISH */
    "Turkish",
    /* MSG_EMOJIBOX_TITLE */
    "Emoji Box",
    /* MSG_EMOJIBOX_SET */
    "Set:",
    /* MSG_EMOJIBOX_UNICODEHEX */
    "Unicode Hex:",
    /* MSG_EMOJISET_POPULAR */
    "Popular Emojis",
    /* MSG_EMOJISET_URBAN */
    "Urban Emojis",
    /* MSG_EMOJISET_NATURE */
    "Nature Emojis",
    /* MSG_EMOJISET_SYMBOLS */
    "Symbols",
    /* MSG_EMOJISET_SPORTS */
    "Sports",
    /* MSG_EMOJISET_KATAKANA */
    "Katakana",
    /* MSG_EMOJISET_COOKING */
    "Cooking",
    /* MSG_EMOJISET_CULTURE */
    "Culture",
    /* MSG_EMOJISET_YEAREVENTS */
    "Year Events",
    /* MSG_EMOJISET_BUSINESS */
    "Business",
    /* MSG_EMOJISET_ANIMALS */
    "Animals",
    /* MSG_EMOJISET_DIACRITICS */
    "Diacritics",
    /* MSG_ANSI_GROUP */
    "ANSI Escape Modifiers",
    /* MSG_ANSI_BOLD */
    "Bold",
    /* MSG_ANSI_ITALIC */
    "Italic",
    /* MSG_ANSI_UNDERLINE */
    "Underline",
    /* MSG_ANSI_INVERSE */
    "Inverse",
    /* MSG_ANSI_BLUE */
    "Blue",
    /* MSG_ANSI_RED */
    "Red",
    /* MSG_ANSI_GREEN */
    "Green",
    /* MSG_ANSI_YELLOW */
    "Yellow",
    /* MSG_ANSI_WHITE */
    "White",
    /* MSG_ANSI_BLACK */
    "Black",
    /* MSG_ANSI_NORMAL */
    "Normal",
    /* MSG_ABOUT_POEM */
    "  At long last, upon the ancient Amiga screen,\n"
    "  words of every tongue now bloom and gleam.\n"
    "  A Unicode text editor \xE2\x80\x94 here, at last \xE2\x80\x94\n"
    "  where every glyph and emoji holds fast. \xF0\x9F\x8C\xB7\n",
    /* MSG_ABOUT_SUBTITLE */
    "UTF-8 Unicode Text Editor for AmigaOS 3",
    /* MSG_ABOUT_CREDITS */
    "  Author  : Krb\n"
    "  License : Package is GPL, App and libs are LGPL since v5.2\n"
    "\n"
    "  Built upon open roots, free as the spring breeze:\n",
    /* MSG_ABOUT_FONTS */
    " This app install those fonts, you may install other ones:\n",
    /* MSG_ABOUT_TOOTGLYPHS */
    "missing characters selected and mixed from:",
    /* MSG_ABOUT_SOURCES */
    "Source code blossoms at:",
    /* MSG_ABOUT_ISSUES */
    "Plant your bugs and feature wishes here:",
    /* MSG_ABOUT_FOOTER */
    "May your words fly on the Amiga breeze forever.",
    /* MSG_KEYMAP_HEADER */
    "About keymap",
    /* MSG_KEYMAP_INTRO */
    "On AmigaOS 3 no official function returns the text encoding of the\n"
    "current keymap, so EmojiGear uses keymapcodes.library to guess it.\n"
    "Since OS3.2 it can be guessed from the keymap name (keymap.resource)\n"
    "for the Russian, Greek, Turkish, Polish and Slovenian keymaps of the\n"
    "install disks, else from the charset of the locale. On AROS the environment variable Charset\n"
    "(ENV:Charset) gives it; keymapcodes.library also reads it on the\n"
    "other systems when present. ENV:KeymapCodeSet forces the encoding\n"
    "on every system, for example:\n"
    "    SetEnv SAVE KeymapCodeSet Amiga-1251\n"
    "If you have a specific encoding and keymap, you may just patch your\n"
    "own keymapcodes.library (sources in KeymapCodes/ of EmojiGear).\n",
    /* MSG_KEYMAP_NOLIBRARY */
    "keymapcodes.library is not installed: keys are read as\n"
    "   ISO-8859-1 (Latin-1). Install it in LIBS: for other keymaps.\n",
    /* MSG_KEYMAP_OLDLIBRARY */
    "This keymapcodes.library is too old to tell how it\n"
    "   detects the encoding. Install the one of this EmojiGear.\n",
    /* MSG_KEYMAP_DETECTION */
    "Detection, in order, the first answer wins:",
    /* MSG_KEYMAP_COL_STEP */
    "Step",
    /* MSG_KEYMAP_COL_VALUE */
    "Value",
    /* MSG_KEYMAP_COL_ENCODING */
    "Encoding",
    /* MSG_KEYMAP_NOTREAD */
    "(not read)",
    /* MSG_KEYMAP_NOTSET */
    "(not set)",
    /* MSG_KEYMAP_NOTFOUND */
    "(not found)",
    /* MSG_KEYMAP_NOLOCALE */
    "(no locale)",
    /* MSG_KEYMAP_STEP_NAME */
    "Keymap name",
    /* MSG_KEYMAP_STEP_LOCALE */
    "Locale CodeSet",
    /* MSG_KEYMAP_STEP_DEFAULT */
    "Default",
    /* MSG_KEYMAP_CODESET0 */
    "Locale CodeSet 0 means not set (before OS3.2, AROS).",
    /* MSG_KEYMAP_CODESETUNKNOWN */
    "Locale CodeSet %lu is not supported by keymapcodes.library.",
    /* MSG_KEYMAP_RESULT */
    "Result:",
    /* MSG_KEYMAP_KEYMAP */
    "Keymap",
    /* MSG_KEYMAP_DETECTEDBY */
    "Detected by",
    /* MSG_KEYMAP_BY_DEFAULT */
    "default, nothing found",
    /* MSG_KEYMAP_BY_NAME */
    "keymap name",
    /* MSG_KEYMAP_BY_LOCALE */
    "locale CodeSet",
    /* MSG_KEYMAP_EDITORUSES */
    "Editor uses",
    /* MSG_KEYMAP_CHANGED */
    "(detected at startup: the keymap or locale changed since)",
    /* MSG_KEYMAP_LIBRARIES */
    "Libraries:",
    /* MSG_KEYMAP_NOTOPENED */
    "not opened",
    /* MSG_KEYMAP_UNSUPPORTED */
    "unsupported",
    /* MSG_KEYMAP_CHARACTERS */
    "Characters of %s, bytes 0x80-0xFF (\xC2\xB7 = none or control):",
};

/* LocaleBase declared in main.c */
extern struct LocaleBase *LocaleBase;

static struct Catalog *catalog = NULL;

BOOL EgLocale_Init(const char *catalogName, ULONG version)
{
    if (LocaleBase && catalogName) {
        catalog = OpenCatalog(NULL, (STRPTR)catalogName,
                              OC_Version, version,
                              OC_BuiltInLanguage, (ULONG)"english",
                              TAG_DONE);
    }
    return TRUE;
}

void EgLocale_Close(void)
{
    if (catalog) {
        CloseCatalog(catalog);
        catalog = NULL;
    }
}

const char *EgLocale_GetString(ULONG stringID)
{
    if (stringID >= MSG_COUNT) return "???";

    if (LocaleBase && catalog)
        return GetCatalogStr(catalog, stringID, (STRPTR)defaultStrings[stringID]);

    return defaultStrings[stringID];
}
