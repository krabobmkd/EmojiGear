/*
 * egemojisearch.c - one-line emoji search editor of the status bar.
 * See egemojisearch.h
 */
#include <string.h>
#include <stdio.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/alib.h>
#include <proto/locale.h>

#include <dos/dosextens.h>
#include <libraries/locale.h>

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

/* Start of the language names of locale.library, native or English, before the
 * first accent. Same languages as in catalogs/. */
static const struct { const char *start; const char *code; } languages[] = {
    { "english", "en" },
    { "fran",    "fr" }, { "french",  "fr" },
    { "deutsch", "de" }, { "german",  "de" },
    { "espa",    "es" }, { "spanish", "es" },
    { "italian", "it" },
    { "pols",    "pl" }, { "polish",  "pl" },
    { "svensk",  "sv" }, { "swedish", "sv" },
    { "dansk",   "da" }, { "danish",  "da" },
    { "nederl",  "nl" }, { "dutch",   "nl" },
    { "norsk",   "no" }, { "norweg",  "no" },
    { "portug",  "pt" },
    { "greek",   "el" },
    { "russian", "ru" },
    { "t\xFCrk", "tr" }, { "turk",    "tr" },  /* t\xFC: ISO-8859-9 */
};

static const char *LanguageCode(const char *language)
{
    unsigned int i;

    for (i = 0; i < sizeof(languages) / sizeof(languages[0]); i++)
        if (Strnicmp((STRPTR)language, (STRPTR)languages[i].start,
                     strlen(languages[i].start)) == 0)
            return languages[i].code;
    return NULL;
}

/* The program's own drawer first, like OpenCatalog() */
static EmojiNames *LoadLanguage(const char *code)
{
    static const char *const drawers[] = { "PROGDIR:locale/", "LOCALE:" };
    EmojiNames *names = NULL;
    char        path[64];
    int         i;

    for (i = 0; i < 2 && !names; i++) {
        sprintf(path, "%sEmojiNames/%s.emojidx", drawers[i], code);
        names = EmojiNames_Load(path);
    }
    return names;
}

/* First of the user's preferred languages that has an index, else English */
static void LoadMainNames(EgEmojiSearch *es)
{
    struct Locale *locale = LocaleBase ? OpenLocale(NULL) : NULL;
    const char    *code = NULL;

    if (locale) {
        int i;
        for (i = 0; i < 10 && locale->loc_PrefLanguages[i] && !es->names; i++) {
            code = LanguageCode((char *)locale->loc_PrefLanguages[i]);
            if (code) es->names = LoadLanguage(code);
        }
        CloseLocale(locale);
    }
    if (!es->names) {
        code = "en";
        es->names = LoadLanguage(code);
    }
    es->namesAreEnglish = (BOOL)(strcmp(code, "en") == 0);
}

/* Load what is needed and was not tried yet */
static void LoadNames(EgEmojiSearch *es)
{
    struct Process *process = (struct Process *)FindTask(NULL);
    APTR            oldWindowPtr = process->pr_WindowPtr;

    /* no "please insert volume" requester if LOCALE: doesn't exist */
    process->pr_WindowPtr = (APTR)-1;

    if (!es->namesTried) {
        es->namesTried = TRUE;
        LoadMainNames(es);
    }
    if (app->appSettings.emojiSearchEnglish && !es->namesAreEnglish &&
        !es->englishTried) {
        es->englishTried = TRUE;
        es->englishNames = LoadLanguage("en");
    }

    process->pr_WindowPtr = oldWindowPtr;
}

/* a[0], b[0], a[1], b[1]... without the emojis already there. Returns how many
 * were written. */
static int MixMatches(const EmojiNameMatch *a, int aCount,
                      const EmojiNameMatch *b, int bCount,
                      EmojiNameMatch *out, int maxOut)
{
    int i, j, count = 0;

    for (i = 0; i < 2 * maxOut && count < maxOut; i++) {
        const EmojiNameMatch *from  = (i & 1) ? b : a;
        int                   fromCount = (i & 1) ? bCount : aCount;

        if (i / 2 >= fromCount) continue;
        from += i / 2;
        for (j = 0; j < count && strcmp(out[j].utf8, from->utf8) != 0; j++)
            ;
        if (j == count) out[count++] = *from;
    }
    return count;
}

/* Id of a match for the status bar: the same emoji has another number in
 * each index, and the results may change before a click arrives. Not 0. */
static ULONG MatchId(const EmojiNameMatch *match)
{
    const UBYTE *p = (const UBYTE *)match->utf8;
    ULONG        h = 2166136261UL;         /* FNV-1a */

    while (*p) h = (h ^ *p++) * 16777619UL;
    return h ? h : 1;
}

static void PutMatch(char *out, ULONG outSize, const EmojiNameMatch *match)
{
    strncpy(out, match->utf8, outSize - 1);
    out[outSize - 1] = 0;
}

static void ShowMatches(EgEmojiSearch *es)
{
    EgStatusEmojis shown;
    int            i;

    if (!app->statusBar) return;
    /* the gadget compares the whole structure */
    memset(&shown, 0, sizeof(shown));
    shown.count = es->matchCount;
    for (i = 0; i < es->matchCount; i++) {
        shown.emojis[i].id = MatchId(&es->matches[i]);
        PutMatch(shown.emojis[i].utf8, sizeof(shown.emojis[i].utf8),
                 &es->matches[i]);
    }
    SetGdAttrs(app->statusBar, ESB_Emojis, (ULONG)&shown, TAG_END);
}

/* Search es->text */
static void Search(EgEmojiSearch *es)
{
    const char *p;
    int         letters = 0, length = strlen(es->text);

    es->matchCount = 0;
    for (p = es->text; *p; p++)
        if ((*p & 0xC0) != 0x80) letters++;

    if (letters >= EMOJINAMES_MIN_LETTERS) {
        LoadNames(es);
        es->matchCount = EmojiNames_Search(es->names, es->text, length,
                                           es->matches,
                                           EGEMOJISEARCH_MAX_MATCHES);
        if (es->englishNames) {
            EmojiNameMatch first[EGEMOJISEARCH_MAX_MATCHES];
            EmojiNameMatch english[EGEMOJISEARCH_MAX_MATCHES];
            int            englishCount;

            memcpy(first, es->matches, sizeof(first));
            englishCount = EmojiNames_Search(es->englishNames, es->text, length,
                                             english, EGEMOJISEARCH_MAX_MATCHES);
            es->matchCount = MixMatches(first, es->matchCount,
                                        english, englishCount,
                                        es->matches, EGEMOJISEARCH_MAX_MATCHES);
        }
    }
    ShowMatches(es);
}

/* Search again if the text has changed */
static void UpdateMatches(EgEmojiSearch *es)
{
    const char *text = NULL;

    /* this is the buffer of the gadget: don't keep the pointer */
    SetAttrs(es->editor, UTED_LineTextToGet, 0, TAG_END);
    GetAttr(UTED_LineUTF8TextBuffer, es->editor, (ULONG *)&text);
    /* too long to be a word */
    if (!text || strlen(text) >= sizeof(es->text)) text = "";

    /* cursor moves send messages too */
    if (strcmp(text, es->text) == 0) return;
    strcpy(es->text, text);
    Search(es);
}

/* Insert a found emoji in the main editor */
/* tone: 0 for the emoji alone, 1 to 5 for skin tone U+1F3FB to U+1F3FF */
static void InsertMatch(EgEmojiSearch *es, int index, ULONG tone)
{
    char utf8[40];

    if (index >= es->matchCount || !app->textEditorObj) return;

    if (!tone || !EgStatusBar_AddTone(utf8, sizeof(utf8),
                                      es->matches[index].utf8, tone))
        PutMatch(utf8, sizeof(utf8), &es->matches[index]);
    SetGdAttrs(app->textEditorObj, UTED_InsertText, (ULONG)utf8, TAG_END);
    UpdateStatusBar();
}

/* Get ready for another search */
static void ClearSearch(EgEmojiSearch *es)
{
    SetGdAttrs(es->editor, UTED_Text, (ULONG)"", TAG_END);
    es->text[0] = 0;
    es->matchCount = 0;
    ShowMatches(es);
}

void EgEmojiSearch_Close(EgEmojiSearch *es)
{
    EmojiNames_Free(es->names);
    es->names = NULL;
    EmojiNames_Free(es->englishNames);
    es->englishNames = NULL;
    es->matchCount = 0;
}

void EgEmojiSearch_LanguagesChanged(EgEmojiSearch *es)
{
    /* loaded again by the next search, if it's needed */
    EmojiNames_Free(es->englishNames);
    es->englishNames = NULL;
    es->englishTried = FALSE;

    if (es->editor) Search(es);
}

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

void EgEmojiSearch_Activate(EgEmojiSearch *es)
{
    if (!es->editor || !CurrentMainWindow) return;

    /* it may still be in external mode after Escape */
    SetAttrs(es->editor, UTED_KeyMessageMode, UKM_Internal, TAG_END);
    /* and not ActivateGadget(): the layout must know which child is active */
    ActivateLayoutGadget((struct Gadget *)app->mainvlayout, CurrentMainWindow,
                         NULL, (ULONG)es->editor);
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

    UpdateMatches(es);
    /* nothing found: keep the text, to let the user correct it */
    if (FindTagItem(UTEDN_EnterPressed, msg) && es->matchCount > 0) {
        InsertMatch(es, 0, 0);
        ClearSearch(es);
    }
}

void EgEmojiSearch_HandleStatusBarMessages(EgEmojiSearch *es, struct TagItem *msg)
{
    struct TagItem *ptag;
    int             i;

    ptag = FindTagItem(ESBN_Pressed, msg);
    if (ptag) SetGdAttrs(app->statusBar, ESB_Pressed, ptag->ti_Data, TAG_END);

    ptag = FindTagItem(ESBN_Clicked, msg);
    if (!ptag) return;
    /* an id and not an index: the results may have changed since the
     * click. If it's not there anymore, nothing is inserted. */
    for (i = 0; i < es->matchCount; i++) {
        if (MatchId(&es->matches[i]) == ptag->ti_Data) {
            /* the search stays, to let the user click others */
            InsertMatch(es, i, GetTagData(ESBN_Tone, 0, msg));
            break;
        }
    }
}
