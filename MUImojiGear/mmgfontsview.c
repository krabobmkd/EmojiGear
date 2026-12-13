/*
 * mmgfontsview.c – MUImojiGear Font Settings window.
 *
 * Ported from EmojiGear/egfontsview.c with MUI API.
 * No antialias checkbox (Settings menu handles it).
 * Presets do not touch emojiQuality per user spec.
 */

#include <string.h>
#include <stdio.h>

#include <exec/memory.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/dos.h>
#include <proto/alib.h>
#include <proto/asl.h>
#include <libraries/mui.h>
#include <libraries/iffparse.h>   /* MAKE_ID */
#include <libraries/asl.h>

#include "mmgfontsview.h"
#include "muimojiGear.h"    /* struct App *app, App_GetRawEditorWin */
#include "mmgsettings.h"    /* AppSettings_ApplyToEditor */
#include "mmgemojibox.h"    /* MmgEmojiBox_RefreshGrid */

/* MUI_NewObjectB from muimojiGear.c */
Object *MUI_NewObjectB(const char *cl, Tag tags, ...);

extern struct Library *AslBase;  /* opened by muimojiGear.c */

/* =========================================================================
 * Module state
 * =========================================================================
 */
static Object *s_fontStr[MMG_FONTS_SLOTS];   /* MUIC_String per slot     */
static Object *s_browseBtn[MMG_FONTS_SLOTS]; /* "..."  buttons            */
static Object *s_clearBtn[MMG_FONTS_SLOTS];  /* "X"    buttons            */
static Object *s_presetBtn[MMG_FONTS_PRESETS];

static const char * const s_slotLabels[MMG_FONTS_SLOTS] = {
    "Primary Font:", "Fallback 1:", "Fallback 2:", "Emoji Font:"
};
static const char * const s_presetLabels[MMG_FONTS_PRESETS] = {
    "Low-end (2 colors)", "High Quality", "High Monospace"
};

/* =========================================================================
 * Internal helpers
 * =========================================================================
 */

static char *mmgfv_strdup(const char *s)
{
    char *p;
    ULONG len;
    if (!s || !s[0]) return NULL;
    len = (ULONG)strlen(s) + 1;
    p = (char *)AllocVec(len, MEMF_ANY);
    if (p) strcpy(p, s);
    return p;
}

static char **mmgfv_path_ptr(int slot)
{
    if (!app) return NULL;
    switch (slot) {
    case 0: return &app->settings.primaryFontPath;
    case 1: return &app->settings.fallback1FontPath;
    case 2: return &app->settings.fallback2FontPath;
    case 3: return &app->settings.emojiFontPath;
    default: return NULL;
    }
}

static void mmgfv_set_path(int slot, const char *newval)
{
    char **pp = mmgfv_path_ptr(slot);
    if (!pp) return;
    FreeVec(*pp);
    *pp = mmgfv_strdup(newval);
}

/* Push current settings to the editor gadget and trigger a redraw. */
static void mmgfv_apply(void)
{
    struct Gadget *g = NULL; struct Window *w = NULL;
    App_GetRawEditorWin(&g, &w);
    AppSettings_ApplyToEditor(&app->settings, app->editorObj, g, w);
    AppSettings_ApplyToEmojiButton(&app->settings, app->emojiBtnObj);
    MmgEmojiBox_RefreshGrid();
}

/* Sync all four MUIC_String gadgets from app->settings. */
static void mmgfv_sync_strings(void)
{
    int i;
    for (i = 0; i < MMG_FONTS_SLOTS; i++) {
        char **pp = mmgfv_path_ptr(i);
        const char *val = (pp && *pp) ? *pp : "";
        if (s_fontStr[i])
            SetAttrs(s_fontStr[i], MUIA_String_Contents, (ULONG)val, TAG_DONE);
    }
}

/* Clear all four font paths in settings. */
static void mmgfv_clear_all_paths(void)
{
    int i;
    for (i = 0; i < MMG_FONTS_SLOTS; i++) {
        char **pp = mmgfv_path_ptr(i);
        if (pp) { FreeVec(*pp); *pp = NULL; }
    }
}

/* Open an ASL requester for font files (starting in Fonts:).
 * Returns a newly AllocVec'd copy of just the filename, or NULL on cancel. */
static char *mmgfv_browse_font(void)
{
    struct FileRequester *req;
    struct Window *rawWin = NULL;
    char *result = NULL;
    BOOL ok;

    if (!AslBase) return NULL;

    if (app && app->fontViewWinObj)
        GetAttr(MUIA_Window_Window, app->fontViewWinObj, (ULONG *)&rawWin);

    req = (struct FileRequester *)AllocAslRequestTags(ASL_FileRequest, TAG_END);
    if (!req) return NULL;

    ok = (BOOL)AslRequestTags(req,
        rawWin ? ASLFR_Window      : TAG_IGNORE, (ULONG)rawWin,
        ASLFR_TitleText,     (ULONG)"Select font file",
        ASLFR_DoSaveMode,    FALSE,
        ASLFR_InitialDrawer, (ULONG)"Fonts:",
        ASLFR_InitialPattern,(ULONG)"#?(ttf|otf)",
        ASLFR_DoPatterns,    TRUE,
        ASLFR_RejectIcons,   TRUE,
        ASLFR_PrivateIDCMP,  TRUE,
        TAG_END);

    if (ok && req->fr_File && req->fr_File[0]) {
        const char *fname = (const char *)FilePart((STRPTR)req->fr_File);
        result = mmgfv_strdup(fname);
    }

    FreeAslRequest(req);

    /* Nudge the window to force MUI to re-draw after ASL closes */
    if (rawWin) {
        SizeWindow(rawWin, -1, -1);
        SizeWindow(rawWin,  1,  1);
        ActivateWindow(rawWin);
    }
    return result;
}

/* =========================================================================
 * MmgFontsView_BuildWindow
 * =========================================================================
 */
Object *MmgFontsView_BuildWindow(void)
{
    Object *fontsGroup = NULL, *presetsGroup = NULL, *win = NULL;
    Object *fontRows[MMG_FONTS_SLOTS];
    int i;

    memset(s_fontStr,    0, sizeof(s_fontStr));
    memset(s_browseBtn,  0, sizeof(s_browseBtn));
    memset(s_clearBtn,   0, sizeof(s_clearBtn));
    memset(s_presetBtn,  0, sizeof(s_presetBtn));
    memset(fontRows,     0, sizeof(fontRows));

    /* Build one row per font slot: [label] [string] [...] [X] */
    for (i = 0; i < MMG_FONTS_SLOTS; i++) {
        char **pp  = mmgfv_path_ptr(i);
        const char *cur = (pp && *pp) ? *pp : "";

        s_fontStr[i] = MUI_NewObjectB(MUIC_String,
            MUIA_String_Contents, (ULONG)cur,
            MUIA_String_MaxLen,   256,
            MUIA_Frame,           MUIV_Frame_String,
            TAG_DONE);

        s_browseBtn[i] = MUI_NewObjectB(MUIC_Text,
            MUIA_Text_Contents, (ULONG)"...",
            MUIA_Text_PreParse, (ULONG)"\033c",
            MUIA_Frame,         MUIV_Frame_Button,
            MUIA_InputMode,     MUIV_InputMode_RelVerify,
            MUIA_Background,    MUII_ButtonBack,
            MUIA_Weight,        0UL,
            TAG_DONE);

        s_clearBtn[i] = MUI_NewObjectB(MUIC_Text,
            MUIA_Text_Contents, (ULONG)"X",
            MUIA_Text_PreParse, (ULONG)"\033c",
            MUIA_Frame,         MUIV_Frame_Button,
            MUIA_InputMode,     MUIV_InputMode_RelVerify,
            MUIA_Background,    MUII_ButtonBack,
            MUIA_Weight,        0UL,
            TAG_DONE);

        fontRows[i] = MUI_NewObjectB(MUIC_Group,
            MUIA_Group_Horiz,   TRUE,
            MUIA_Group_Spacing, 1,
            MUIA_Group_Child, (ULONG)MUI_NewObjectB(MUIC_Text,
                MUIA_Text_Contents, (ULONG)s_slotLabels[i],
                MUIA_Weight, 0UL,
                TAG_DONE),
            MUIA_Group_Child, (ULONG)s_fontStr[i],
            MUIA_Group_Child, (ULONG)s_browseBtn[i],
            MUIA_Group_Child, (ULONG)s_clearBtn[i],
            TAG_DONE);
    }

    fontsGroup = MUI_NewObjectB(MUIC_Group,
        MUIA_Group_Spacing, 2,
        MUIA_Frame,         MUIV_Frame_Group,
        MUIA_FrameTitle,    (ULONG)"Fonts",
        MUIA_Group_Child,   (ULONG)fontRows[0],
        MUIA_Group_Child,   (ULONG)fontRows[1],
        MUIA_Group_Child,   (ULONG)fontRows[2],
        MUIA_Group_Child,   (ULONG)fontRows[3],
        TAG_DONE);

    /* Preset buttons */
    for (i = 0; i < MMG_FONTS_PRESETS; i++) {
        s_presetBtn[i] = MUI_NewObjectB(MUIC_Text,
            MUIA_Text_Contents, (ULONG)s_presetLabels[i],
            MUIA_Text_PreParse, (ULONG)"\033c",
            MUIA_Frame,         MUIV_Frame_Button,
            MUIA_InputMode,     MUIV_InputMode_RelVerify,
            MUIA_Background,    MUII_ButtonBack,
            TAG_DONE);
    }

    presetsGroup = MUI_NewObjectB(MUIC_Group,
        MUIA_Group_Horiz,   TRUE,
        MUIA_Group_SameSize, TRUE,
        MUIA_Group_Spacing, 2,
        MUIA_Frame,         MUIV_Frame_Group,
        MUIA_FrameTitle,    (ULONG)"Presets",
        MUIA_Group_Child,   (ULONG)s_presetBtn[0],
        MUIA_Group_Child,   (ULONG)s_presetBtn[1],
        MUIA_Group_Child,   (ULONG)s_presetBtn[2],
        TAG_DONE);

    win = MUI_NewObjectB(MUIC_Window,
        MUIA_Window_Title,  (ULONG)"Font Settings",
        MUIA_Window_ID,     MAKE_ID('F','N','T','S'),
        MUIA_Window_RootObject, (ULONG)MUI_NewObjectB(MUIC_Group,
            MUIA_Group_Spacing, 3,
            MUIA_Group_Child,   (ULONG)fontsGroup,
            MUIA_Group_Child,   (ULONG)presetsGroup,
            TAG_DONE),
        TAG_DONE);

    if (!win) return NULL;

    if (app) app->fontViewWinObj = win;
    return win;
}

/* =========================================================================
 * MmgFontsView_Init – wire notifications after appObj exists
 * =========================================================================
 */
void MmgFontsView_Init(void)
{
    int i;
    if (!app || !app->fontViewWinObj || !app->appObj) return;

    /* Close gadget hides window */
    DoMethod(app->fontViewWinObj, MUIM_Notify,
             MUIA_Window_CloseRequest, TRUE,
             app->fontViewWinObj, 3, MUIM_Set, MUIA_Window_Open, FALSE);

    /* Browse buttons */
    for (i = 0; i < MMG_FONTS_SLOTS; i++) {
        if (s_browseBtn[i])
            DoMethod(s_browseBtn[i], MUIM_Notify,
                     MUIA_Pressed, FALSE,
                     app->appObj, 2, MUIM_Application_ReturnID,
                     (ULONG)(RID_FONTS_BROWSE_BASE + i));
        if (s_clearBtn[i])
            DoMethod(s_clearBtn[i], MUIM_Notify,
                     MUIA_Pressed, FALSE,
                     app->appObj, 2, MUIM_Application_ReturnID,
                     (ULONG)(RID_FONTS_CLEAR_BASE + i));
        if (s_fontStr[i])
            DoMethod(s_fontStr[i], MUIM_Notify,
                     MUIA_String_Acknowledge, MUIV_EveryTime,
                     app->appObj, 2, MUIM_Application_ReturnID,
                     (ULONG)(RID_FONTS_STR_BASE + i));
    }

    /* Preset buttons */
    for (i = 0; i < MMG_FONTS_PRESETS; i++) {
        if (s_presetBtn[i])
            DoMethod(s_presetBtn[i], MUIM_Notify,
                     MUIA_Pressed, FALSE,
                     app->appObj, 2, MUIM_Application_ReturnID,
                     (ULONG)(RID_FONTS_PRESET_BASE + i));
    }
}

/* =========================================================================
 * MmgFontsView_Dispose
 * =========================================================================
 */
void MmgFontsView_Dispose(void)
{
    /* MUI_DisposeObject(appObj) already disposed the window and all children */
}

/* =========================================================================
 * Open / Close
 * =========================================================================
 */
void MmgFontsView_Open(void)
{
    if (!app || !app->fontViewWinObj) return;
    mmgfv_sync_strings();
    SetAttrs(app->fontViewWinObj, MUIA_Window_Open, TRUE, TAG_DONE);
}

void MmgFontsView_Close(void)
{
    if (app && app->fontViewWinObj)
        SetAttrs(app->fontViewWinObj, MUIA_Window_Open, FALSE, TAG_DONE);
}

/* =========================================================================
 * Event handlers – called from the MUI event loop
 * =========================================================================
 */

void MmgFontsView_HandleBrowse(int slot)
{
    char *fname;
    if (slot < 0 || slot >= MMG_FONTS_SLOTS || !app) return;
    fname = mmgfv_browse_font();
    if (!fname) return;
    mmgfv_set_path(slot, fname);
    FreeVec(fname);
    mmgfv_sync_strings();
    mmgfv_apply();
}

void MmgFontsView_HandleClear(int slot)
{
    if (slot < 0 || slot >= MMG_FONTS_SLOTS || !app) return;
    mmgfv_set_path(slot, NULL);
    if (s_fontStr[slot])
        SetAttrs(s_fontStr[slot], MUIA_String_Contents, (ULONG)"", TAG_DONE);
    mmgfv_apply();
}

void MmgFontsView_HandleStrEdit(int slot)
{
    ULONG strPtr = 0;
    if (slot < 0 || slot >= MMG_FONTS_SLOTS || !app) return;
    if (!s_fontStr[slot]) return;
    GetAttr(MUIA_String_Contents, s_fontStr[slot], &strPtr);
    mmgfv_set_path(slot, (const char *)strPtr);
    mmgfv_apply();
}

void MmgFontsView_HandlePreset(int idx)
{
    if (!app) return;
    switch (idx) {
    case 0: /* Low-end: no antialias, B&W mono-color emoji */
        app->settings.antialias = FALSE;
        mmgfv_clear_all_paths();
        app->settings.primaryFontPath = mmgfv_strdup("LiberationSans-Regular.ttf");
        app->settings.emojiFontPath   = mmgfv_strdup("OpenMoji-black-glyf.ttf");
        break;
    case 1: /* High Quality: antialias, color emoji */
        app->settings.antialias = TRUE;
        mmgfv_clear_all_paths();
        app->settings.primaryFontPath = mmgfv_strdup("LiberationSans-Regular.ttf");
        app->settings.emojiFontPath   = mmgfv_strdup("NotoColorEmoji32.ttf");
        break;
    case 2: /* High Monospace: antialias, monospace, color emoji */
        app->settings.antialias = TRUE;
        mmgfv_clear_all_paths();
        app->settings.primaryFontPath = mmgfv_strdup("UbuntuMono-Regular.ttf");
        app->settings.emojiFontPath   = mmgfv_strdup("NotoColorEmoji32.ttf");
        break;
    default: return;
    }
    mmgfv_sync_strings();
    mmgfv_apply();

    /* Sync the antialias toggle in the Settings menu (preset may change it). */
    if (app->miToggleAntialias)
        SetAttrs(app->miToggleAntialias,
                 MUIA_Menuitem_Checked, (ULONG)(app->settings.antialias ? TRUE : FALSE),
                 TAG_DONE);
}
