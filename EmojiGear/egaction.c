/*
 * Egaction.c – action implementations for Eg UTF-8 text editor.
 *
 * File I/O actions (Load/Save) use an ASL file requester.
 * AslBase must be opened in main.c before EgAction_Execute is called.
 */

#include "egaction.h"
#include "eglocale.h"
#include "emojigear.h"
#include "egmenu.h"

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <intuition/intuition.h>
#include <proto/asl.h>
#include <libraries/asl.h>
#include <dos/dos.h>
#include <devices/clipboard.h>
#include <clib/alib_protos.h>
#include <stdlib.h>
#include "egsettingsview.h"
#include "egfontsview.h"
#include <gadgets/unitexteditor.h>
#include <proto/keymap.h>
#include <proto/locale.h>
#include <proto/keymapcodes.h>
#include <libraries/keymapcodes.h>
#include <proto/requester.h>
#include <classes/requester.h>
#include "egtabs.h"
#include "egencodings.h"
#include "egnotify.h"


extern struct Library *AslBase;

/* -------------------------------------------------------------------------
 * Action table
 * -------------------------------------------------------------------------*/
static EgAction s_actions[ACTION_COUNT] = {
    /* ACTION_FILE_NEW       */ { Action_FileNew,        MSG_FILE_NEW,          NULL },
    /* ACTION_FILE_LOAD_UTF8 */ { Action_FileLoadUTF8,   MSG_FILE_LOAD_UTF8,    NULL },
    /* ACTION_FILE_LOAD_LATIN1   */ { Action_FileLoadLatin1,    MSG_ENC_LATIN1,    NULL },
    /* ACTION_FILE_LOAD_LATIN2   */ { Action_FileLoadLatin2,    MSG_ENC_LATIN2,    NULL },
    /* ACTION_FILE_LOAD_GREEK    */ { Action_FileLoadGreek,     MSG_ENC_GREEK,     NULL },
    /* ACTION_FILE_LOAD_TURKISH  */ { Action_FileLoadTurkish,   MSG_ENC_TURKISH,   NULL },
    /* ACTION_FILE_LOAD_AMIGA1251*/ { Action_FileLoadAmiga1251, MSG_ENC_AMIGA1251, NULL },
    /* ACTION_FILE_LOAD_WIN1251  */ { Action_FileLoadWin1251,   MSG_ENC_WIN1251,   NULL },
    /* ACTION_FILE_CLOSE         */ { Action_FileClose, MSG_FILE_CLOSE,  NULL },
    /* ACTION_FILE_SAVE         */ { Action_FileSave,        MSG_FILE_SAVE,         NULL },
    /* ACTION_FILE_SAVE_ALL     */ { Action_FileSaveAll,     MSG_FILE_SAVE_ALL,     NULL },
    /* ACTION_FILE_SAVE_UTF8    */ { Action_FileSaveUTF8,    MSG_FILE_SAVE_UTF8,    NULL },
    /* ACTION_FILE_SAVE_ESCAPED */ { Action_FileSaveEscaped, MSG_FILE_SAVE_ESCAPED, NULL },
    /* ACTION_FILE_SAVE_LATIN1   */ { Action_FileSaveLatin1,    MSG_ENC_LATIN1,    NULL },
    /* ACTION_FILE_SAVE_LATIN2   */ { Action_FileSaveLatin2,    MSG_ENC_LATIN2,    NULL },
    /* ACTION_FILE_SAVE_GREEK    */ { Action_FileSaveGreek,     MSG_ENC_GREEK,     NULL },
    /* ACTION_FILE_SAVE_TURKISH  */ { Action_FileSaveTurkish,   MSG_ENC_TURKISH,   NULL },
    /* ACTION_FILE_SAVE_AMIGA1251*/ { Action_FileSaveAmiga1251, MSG_ENC_AMIGA1251, NULL },
    /* ACTION_FILE_SAVE_WIN1251  */ { Action_FileSaveWin1251,   MSG_ENC_WIN1251,   NULL },
    /* ACTION_FILE_ABOUT        */ { Action_FileAbout,       MSG_FILE_ABOUT,        NULL },
    /* ACTION_FILE_ABOUT_KEYMAP */ { Action_FileAboutKeymap, MSG_FILE_ABOUT_KEYMAP, NULL },
    /* ACTION_FILE_QUIT         */ { Action_FileQuit,        MSG_MENU_QUIT,         NULL },
    /* ACTION_EDIT_CUT          */ { Action_EditCut,         MSG_EDIT_CUT,          NULL },
    /* ACTION_EDIT_COPY         */ { Action_EditCopy,        MSG_EDIT_COPY,         NULL },
    /* ACTION_EDIT_COPY_LATIN1   */ { Action_EditCopyLatin1,    MSG_ENC_LATIN1,    NULL },
    /* ACTION_EDIT_COPY_LATIN2   */ { Action_EditCopyLatin2,    MSG_ENC_LATIN2,    NULL },
    /* ACTION_EDIT_COPY_GREEK    */ { Action_EditCopyGreek,     MSG_ENC_GREEK,     NULL },
    /* ACTION_EDIT_COPY_TURKISH  */ { Action_EditCopyTurkish,   MSG_ENC_TURKISH,   NULL },
    /* ACTION_EDIT_COPY_AMIGA1251*/ { Action_EditCopyAmiga1251, MSG_ENC_AMIGA1251, NULL },
    /* ACTION_EDIT_COPY_WIN1251  */ { Action_EditCopyWin1251,   MSG_ENC_WIN1251,   NULL },
    /* ACTION_EDIT_PASTE        */ { Action_EditPaste,       MSG_EDIT_PASTE,        NULL },
    /* ACTION_EDIT_PASTE_LATIN1   */ { Action_EditPasteLatin1,    MSG_ENC_LATIN1,    NULL },
    /* ACTION_EDIT_PASTE_LATIN2   */ { Action_EditPasteLatin2,    MSG_ENC_LATIN2,    NULL },
    /* ACTION_EDIT_PASTE_GREEK    */ { Action_EditPasteGreek,     MSG_ENC_GREEK,     NULL },
    /* ACTION_EDIT_PASTE_TURKISH  */ { Action_EditPasteTurkish,   MSG_ENC_TURKISH,   NULL },
    /* ACTION_EDIT_PASTE_AMIGA1251*/ { Action_EditPasteAmiga1251, MSG_ENC_AMIGA1251, NULL },
    /* ACTION_EDIT_PASTE_WIN1251  */ { Action_EditPasteWin1251,   MSG_ENC_WIN1251,   NULL },
    /* ACTION_EDIT_UNDO         */ { Action_EditUndo,        MSG_EDIT_UNDO,         NULL },
    /* ACTION_EDIT_REDO         */ { Action_EditRedo,        MSG_EDIT_REDO,         NULL },

    /* ACTION_EDIT_OPEN_EMOJIBOX         */ { Action_EditOpenEmojiBox,        MSG_EDIT_EMOJIBOX,         NULL },
    /* ACTION_EDIT_EMOJISEARCH           */ { Action_EditEmojiSearch,         MSG_EDIT_EMOJISEARCH,      NULL },


    /* ACTION_FIND_WINDOW   */ { Action_NavFindOpen,  MSG_NAV_FIND,         NULL },
    /* ACTION_FIND_NEXT   */ { Action_NavFindNext,  MSG_NAV_FINDNEXT,         NULL },
    /* ACTION_FIND_PREVIOUS   */ { Action_NavFindPrev,  MSG_NAV_FINDPREV,         NULL },
    /* ACTION_GOTO_LINE   */ { Action_NavGotoLine,  MSG_NAV_GOTOL,         NULL },

    /* ACTION_PREVTEXT   */ { Action_PrevText,  MSG_NAV_PREVTEXT,         NULL },
    /* ACTION_NEXTTEXT   */ { Action_NextText,  MSG_NAV_NEXTTEXT,         NULL },


    /* ACTION_SETTINGS_WINDOW        */ { Action_SettingsWindow,        MSG_SETTINGS_DOTS,          NULL },
    /* ACTION_FONTS_WINDOW           */ { Action_FontsWindow,           MSG_FONTSETTINGS_DOTS,      NULL },
    /* ACTION_SETTINGS_WORDWRAP      */ { Action_SettingWordWrap,        MSG_SETTINGS_WORDWRAP,      NULL },
    /* ACTION_SETTINGS_FORCEMONOSPACE*/ { Action_SettingForceMonospace,  MSG_SETTINGS_FORCEMONOSPACE,NULL },
    /* ACTION_SETTINGS_APPLYANSI     */ { Action_SettingApplyAnsi,       MSG_SETTINGS_APPLYANSI,          NULL },
    /* ACTION_SETTINGS_DISPLAYUNICODEINFO */ { Action_SettingDisplayUnicodeInfo, MSG_SETTINGS_DISPLAYUNICODEINFO, NULL },
    /* ACTION_SETTINGS_FONTSIZEP     */ { Action_SettingsFontSizePlus,   MSG_SETTING_FONTSIZEP,      NULL },
    /* ACTION_SETTINGS_FONTSIZEM     */ { Action_SettingsFontSizeMinus,  MSG_SETTING_FONTSIZEM,      NULL },


    /* ACTION_OPEN_RECENT_0 */ { Action_OpenRecent0, MSG_OPEN_RECENT, NULL },
    /* ACTION_OPEN_RECENT_1 */ { Action_OpenRecent1, MSG_OPEN_RECENT, NULL },
    /* ACTION_OPEN_RECENT_2 */ { Action_OpenRecent2, MSG_OPEN_RECENT, NULL },
    /* ACTION_OPEN_RECENT_3 */ { Action_OpenRecent3, MSG_OPEN_RECENT, NULL },

    /* ACTION_OPEN_RECENT_0 */ { Action_OpenRecent4, MSG_OPEN_RECENT, NULL },
    /* ACTION_OPEN_RECENT_1 */ { Action_OpenRecent5, MSG_OPEN_RECENT, NULL },
    /* ACTION_OPEN_RECENT_2 */ { Action_OpenRecent6, MSG_OPEN_RECENT, NULL },
    /* ACTION_OPEN_RECENT_3 */ { Action_OpenRecent7, MSG_OPEN_RECENT, NULL },
};
void EgAction_Init(void)
{
    ULONG i;
    for (i = 0; i < ACTION_COUNT; i++)
        s_actions[i].name = LOC(s_actions[i].nameStringID);
}

EgAction *EgAction_Get(ULONG actionID)
{
    if (actionID >= ACTION_COUNT) return NULL;
    return &s_actions[actionID];
}

BOOL EgAction_Execute(ULONG actionID, struct App *ctx)
{
    EgAction *a = EgAction_Get(actionID);
    if (!a || !a->func) return FALSE;
    return a->func(ctx);
}

/* -------------------------------------------------------------------------
 * Action: New – clear the editor buffer
 * -------------------------------------------------------------------------*/
BOOL Action_FileNew(struct App *ctx)
{
    if (!ctx || !ctx->textEditorObj) return FALSE;
    EgTabs_NewTab();
    BMainWindow_SetTitleLoc(&app->mainwindow, MSG_WINDOW_TITLE);
    UpdateStatusBar();
    return TRUE;
}

/* -------------------------------------------------------------------------
 * Helper: ask ASL for a file path.
 * Returns a newly AllocVec'd string on success, NULL on cancel/error.
 * Caller must FreeVec the result.
 * -------------------------------------------------------------------------*/
static char *asl_request_file(struct Window *win, const char *title, BOOL saveMode)
{
    struct FileRequester *req;
    char *result = NULL;

    if (!AslBase) return NULL;

    {
        const char *initDir = (app && app->appSettings.lastDir) ?
                               app->appSettings.lastDir : NULL;
        req = (struct FileRequester *)AllocAslRequestTags(ASL_FileRequest,
                  ASLFR_Window,       (ULONG)win,
                  ASLFR_TitleText,    (ULONG)title,
                  ASLFR_DoSaveMode,   (ULONG)saveMode,
                  ASLFR_RejectIcons,  TRUE,
                  initDir ? ASLFR_InitialDrawer : TAG_IGNORE,
                  initDir ? (ULONG)initDir       : 0UL,
                  TAG_DONE);
    }
    if (!req) return NULL;

    if (AslRequest(req, NULL)) {
        ULONG dirLen  = strlen(req->fr_Drawer);
        ULONG fileLen = strlen(req->fr_File);
        ULONG totalLen = dirLen + 1 + fileLen + 1; /* slash + NUL */

        if (app)
            AppSettings_SetLastDir(&app->appSettings, req->fr_Drawer);

        result = (char *)AllocVec(totalLen, MEMF_ANY);
        if (result) {
            strcpy(result, req->fr_Drawer);
            if (dirLen > 0 && result[dirLen - 1] != '/' && result[dirLen - 1] != ':')
                strcat(result, "/");
            strcat(result, req->fr_File);
        }
    }

    FreeAslRequest(req);
    return result;
}

/* -------------------------------------------------------------------------
 * User-facing error/result reporting: the status bar (SetTransientStatusBarMessage),
 * never stdout - printf output isn't visible when the app is launched from
 * Workbench, which is the common case.
 * -------------------------------------------------------------------------*/
static void report_error_path(ULONG msgID, const char *path)
{
    char msg[160];
    snprintf(msg, sizeof(msg), "%s: %s", LOC(msgID), path);
    SetTransientStatusBarMessage(msg);
}

/* Shows just the filename (FilePart), not the full path, to keep the
 * status bar compact. Shared by every save action's success/failure path. */
static void report_save_result(const char *path, BOOL ok)
{
    char msg[160];
    const char *fname = (const char *)FilePart((STRPTR)path);
    snprintf(msg, sizeof(msg), LOC(ok ? MSG_STATUS_SAVED : MSG_STATUS_SAVE_FAILED),
             fname ? fname : path);
    SetTransientStatusBarMessage(msg);
}

/* -------------------------------------------------------------------------
 * Normalize line endings in-place: \r\n → \n, lone \r → \n.
 * Updates *len to the new (possibly shorter) byte count.
 * The buffer must be writable and have room for a NUL at position *len.
 * -------------------------------------------------------------------------*/
static void normalize_line_endings(char *buf, LONG *len)
{
    LONG r, w;
    for (r = 0, w = 0; r < *len; r++) {
        if (buf[r] == '\r') {
            buf[w++] = '\n';
            if (r + 1 < *len && buf[r + 1] == '\n')
                r++; /* absorb the LF of a CRLF pair */
        } else {
            buf[w++] = buf[r];
        }
    }
    buf[w] = '\0';
    *len = w;
}

/* -------------------------------------------------------------------------
 * Convert a UTF-16 buffer (BE or LE, BOM already stripped) to a freshly
 * AllocVec'd NUL-terminated UTF-8 string.
 *   be=1  → big-endian (byte order: high, low)
 *   be=0  → little-endian (byte order: low, high)
 * Surrogate pairs are handled for code points above U+FFFF.
 * Invalid surrogates are replaced with U+FFFD.
 * Returns NULL on allocation failure. *outLen is set to the UTF-8 byte count.
 * Caller must FreeVec() the result.
 * -------------------------------------------------------------------------*/
static char *utf16_to_utf8(const char *src, LONG srcBytes, int be, LONG *outLen)
{
    /* Worst case: every UTF-16 unit encodes to 3 UTF-8 bytes. */
    LONG   maxOut = 3 * (srcBytes / 2) + 1;
    char  *out    = (char *)AllocVec((ULONG)maxOut, MEMF_ANY);
    char  *p;
    LONG   i;

    if (!out) return NULL;
    p = out;

    for (i = 0; i + 1 < srcBytes; i += 2) {
        unsigned int hi   = (unsigned char)src[i];
        unsigned int lo   = (unsigned char)src[i + 1];
        unsigned int unit = be ? ((hi << 8) | lo) : ((lo << 8) | hi);
        unsigned int cp;

        if (unit >= 0xD800 && unit <= 0xDBFF) {
            /* High surrogate: must be followed by a low surrogate */
            if (i + 3 < srcBytes) {
                unsigned int hi2    = (unsigned char)src[i + 2];
                unsigned int lo2    = (unsigned char)src[i + 3];
                unsigned int unit2  = be ? ((hi2 << 8) | lo2) : ((lo2 << 8) | hi2);
                if (unit2 >= 0xDC00 && unit2 <= 0xDFFF) {
                    cp  = 0x10000u + ((unit - 0xD800u) << 10) + (unit2 - 0xDC00u);
                    i  += 2; /* consume both units */
                } else {
                    cp = 0xFFFD; /* unpaired high surrogate */
                }
            } else {
                cp = 0xFFFD;
            }
        } else if (unit >= 0xDC00 && unit <= 0xDFFF) {
            cp = 0xFFFD; /* lone low surrogate */
        } else {
            cp = unit;
        }

        /* Encode cp to UTF-8 */
        if (cp < 0x80) {
            *p++ = (char)cp;
        } else if (cp < 0x800) {
            *p++ = (char)(0xC0 | (cp >> 6));
            *p++ = (char)(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            *p++ = (char)(0xE0 | (cp >> 12));
            *p++ = (char)(0x80 | ((cp >> 6) & 0x3F));
            *p++ = (char)(0x80 | (cp & 0x3F));
        } else {
            *p++ = (char)(0xF0 | (cp >> 18));
            *p++ = (char)(0x80 | ((cp >> 12) & 0x3F));
            *p++ = (char)(0x80 | ((cp >> 6)  & 0x3F));
            *p++ = (char)(0x80 | (cp & 0x3F));
        }
    }
    *p = '\0';
    if (outLen) *outLen = (LONG)(p - out);
    return out;
}

/* forward declaration – defined after the Latin table below */
char *convert_to_utf8(const char *src, LONG srcLen, int encoding);

/* Returns TRUE if buf[0..len-1] is valid UTF-8.
 * Any stray 0x80-0xFF byte that is not part of a legal multi-byte sequence
 * causes an immediate FALSE, which is exactly what Latin-1 files trigger. */
BOOL is_valid_utf8(const char *buf, LONG len)
{
    LONG i = 0;
    while (i < len) {
        unsigned char c = (unsigned char)buf[i++];
        int extra;
        if (c < 0x80) continue;
        if (c < 0xC2) return FALSE;       /* 0x80-0xC1: stray continuation or overlong */
        else if (c < 0xE0) extra = 1;
        else if (c < 0xF0) extra = 2;
        else if (c < 0xF5) extra = 3;
        else               return FALSE;  /* 0xF5-0xFF: invalid lead byte */
        while (extra--) {
            if (i >= len || ((unsigned char)buf[i] & 0xC0) != 0x80) return FALSE;
            i++;
        }
    }
    return TRUE;
}

/* Load a UTF-8/UTF-16 file from an already-known path into the editor.
 * If the file is not valid UTF-8 (e.g. a Latin-1 file opened by mistake),
 * falls back silently to Latin-1 decoding so the editor never sees broken bytes. */
BOOL load_utf8_from_path(struct App *ctx, const char *path, int *actual_encoding)
{
    BPTR   fh;
    char  *buf = NULL;
    char  *converted = NULL;
    LONG   size, got, textLen;
    char  *text;
    BOOL   ok = FALSE;

    if (actual_encoding) *actual_encoding = 0;
    if (!ctx || !ctx->textEditorObj) return FALSE;

    fh = Open((STRPTR)path, MODE_OLDFILE);
    if (!fh) {
        report_error_path(MSG_ERROR_OPENFILE, path);
        return FALSE;
    }

    Seek(fh, 0, OFFSET_END);
    size = Seek(fh, 0, OFFSET_BEGINNING);

    buf = (char *)AllocVec((ULONG)(size + 1), MEMF_ANY);
    if (!buf) {
        SetTransientStatusBarMessage(LOC(MSG_ERROR_NOMEMORY));
        Close(fh);
        return FALSE;
    }

    got = Read(fh, buf, size);
    Close(fh);

    if (got < 0) {
        report_error_path(MSG_ERROR_OPENFILE, path);
        FreeVec(buf);
        return FALSE;
    }

    buf[got] = '\0';
    text    = buf;
    textLen = got;

    /* --- BOM detection -------------------------------------------------- */
    if (got >= 2 &&
        (unsigned char)text[0] == 0xFE && (unsigned char)text[1] == 0xFF)
    {
        converted = utf16_to_utf8(text + 2, got - 2, 1, &textLen);
        if (!converted) {
            SetTransientStatusBarMessage(LOC(MSG_ERROR_NOMEMORY));
            FreeVec(buf);
            return FALSE;
        }
        text = converted;
    }
    else if (got >= 2 &&
             (unsigned char)text[0] == 0xFF && (unsigned char)text[1] == 0xFE)
    {
        converted = utf16_to_utf8(text + 2, got - 2, 0, &textLen);
        if (!converted) {
            SetTransientStatusBarMessage(LOC(MSG_ERROR_NOMEMORY));
            FreeVec(buf);
            return FALSE;
        }
        text = converted;
    }
    else if (got >= 3 &&
             (unsigned char)text[0] == 0xEF &&
             (unsigned char)text[1] == 0xBB &&
             (unsigned char)text[2] == 0xBF)
    {
        text    += 3;
        textLen -= 3;
    }

    normalize_line_endings(text, &textLen);

    /* UTF-16 BOM paths already produced valid UTF-8 via utf16_to_utf8().
     * For all other paths, validate before handing to the editor — a
     * Latin-1 file opened here would contain bare 0x80-0xFF bytes that
     * are illegal UTF-8 and crash the gadget.  Fall back to Latin-1. */
    if (!converted && !is_valid_utf8(text, textLen)) {
        char *latin1 = convert_to_utf8(text, textLen, 1);
        if (!latin1) {
            SetTransientStatusBarMessage(LOC(MSG_ERROR_NOMEMORY));
            FreeVec(buf);
            return FALSE;
        }
        if (actual_encoding) *actual_encoding = 1;
        SetGdAttrs(ctx->textEditorObj,
            UTED_CurrentContext, (ULONG)path,
            UTED_Text,           (ULONG)latin1,
            TAG_DONE);
        FreeVec(latin1);
    } else {
        SetGdAttrs(ctx->textEditorObj,
            UTED_CurrentContext, (ULONG)path,
            UTED_Text,           (ULONG)text,
            TAG_DONE);
    }
    EgTabs_AddOrSelectTab(path);
    BMainWindow_SetTitleLocS(&app->mainwindow, MSG_WINDOW_TITLE_WITHFILE, path);
    /* This is the UTF-8/auto-detect *load mode* - always record it as 0
     * regardless of whether the Latin-1 fallback fired this time around, so
     * a later external-change reload re-runs the same auto-detection
     * instead of getting stuck on whatever byte-level guess happened once.
     * (Distinct from *actual_encoding, which reports the guess itself for
     * the recent-files list - forcing Latin-1/Latin-2 is a separate,
     * explicit user choice tracked by load_encoded_from_path() below.) */
    app->tabEncoding[app->tabCurrentIndex] = 0;
    EgNotify_Arm(app->tabCurrentIndex, path);
    SetGdAttrs(ctx->textEditorObj, UTED_IsModified, FALSE, TAG_DONE);
    EgTabs_SyncModified(app->tabCurrentIndex, FALSE);
    ok = TRUE;

    if (converted) FreeVec(converted);
    FreeVec(buf);
    UpdateStatusBar();
    return ok;
}

BOOL Action_FileLoadUTF8(struct App *ctx)
{
    char *path;
    BOOL  ok;

    if (!ctx || !ctx->textEditorObj) return FALSE;

    path = asl_request_file(CurrentMainWindow, LOC(MSG_FILE_LOAD_UTF8), FALSE);
    if (!path) return FALSE;

    {
        int encoding_used = 0;
        ok = load_utf8_from_path(ctx, path, &encoding_used);
        if (ok) {
            AppSettings_AddRecentFile(&ctx->appSettings, path, encoding_used);
            EgMenu_Rebuild(&ctx->mainwindow.menu, CurrentMainScreen, CurrentMainWindow,
                           &ctx->appSettings);
        }
    }
    FreeVec(path);
    return ok;
}

/* -------------------------------------------------------------------------
 * Convert a single-byte legacy encoding buffer to a UTF-8 AllocVec string.
 * encoding: EG_ENC_xxx (egencodings.h), Latin-1 for anything else.
 * Bytes with no character in the encoding become U+FFFD.
 *
 * Code points are < U+10000, so each source byte expands to at most
 * 3 UTF-8 bytes.  Output buffer is AllocVec(srcLen*3+1, MEMF_ANY).
 * Caller must FreeVec() the result.  Returns NULL on allocation failure.
 * -------------------------------------------------------------------------*/
char *convert_to_utf8(const char *src, LONG srcLen, int encoding)
{
    char *out, *p;
    LONG  i;

    out = (char *)AllocVec((ULONG)(srcLen * 3 + 1), MEMF_ANY);
    if (!out) return NULL;

    p = out;
    for (i = 0; i < srcLen; i++) {
        unsigned int b  = (unsigned char)src[i];
        unsigned int cp = b;

        if (b >= 0x80) {
            cp = (unsigned int)EgEnc_ByteToUnicode(encoding, (UBYTE)b);
            if (cp == 0) cp = 0xFFFD;
        }

        if (cp < 0x80) {
            *p++ = (char)cp;
        } else if (cp < 0x800) {
            *p++ = (char)(0xC0 | (cp >> 6));
            *p++ = (char)(0x80 | (cp & 0x3F));
        } else {
            *p++ = (char)(0xE0 | (cp >> 12));
            *p++ = (char)(0x80 | ((cp >> 6) & 0x3F));
            *p++ = (char)(0x80 | (cp & 0x3F));
        }
    }
    *p = '\0';
    return out;
}

/* Load a single-byte encoded file from a known path into the editor.
 * encoding: EG_ENC_xxx, a legacy one */
BOOL load_encoded_from_path(struct App *ctx, const char *path, int encoding)
{
    BPTR   fh;
    char  *raw = NULL;
    char  *utf8 = NULL;
    LONG   size, got;
    BOOL   ok = FALSE;

    if (!ctx || !ctx->textEditorObj) return FALSE;

    fh = Open((STRPTR)path, MODE_OLDFILE);
    if (!fh) {
        report_error_path(MSG_ERROR_OPENFILE, path);
        return FALSE;
    }

    Seek(fh, 0, OFFSET_END);
    size = Seek(fh, 0, OFFSET_BEGINNING);

    raw = (char *)AllocVec((ULONG)(size + 1), MEMF_ANY);
    if (!raw) {
        SetTransientStatusBarMessage(LOC(MSG_ERROR_NOMEMORY));
        Close(fh);
        return FALSE;
    }

    got = Read(fh, raw, size);
    Close(fh);

    if (got >= 0) {
        raw[got] = '\0';
        normalize_line_endings(raw, &got);
        utf8 = convert_to_utf8(raw, got, encoding);
        if (utf8) {
            SetGdAttrs(ctx->textEditorObj,
                UTED_CurrentContext, (ULONG)path,
                UTED_Text,           (ULONG)utf8,
                TAG_DONE);
            EgTabs_AddOrSelectTab(path);
            BMainWindow_SetTitleLocS(&app->mainwindow, MSG_WINDOW_TITLE_WITHFILE, path);
            app->tabEncoding[app->tabCurrentIndex] = encoding;
            EgNotify_Arm(app->tabCurrentIndex, path);
            SetGdAttrs(ctx->textEditorObj, UTED_IsModified, FALSE, TAG_DONE);
            EgTabs_SyncModified(app->tabCurrentIndex, FALSE);
            FreeVec(utf8);
            ok = TRUE;
        } else {
            SetTransientStatusBarMessage(LOC(MSG_ERROR_NOMEMORY));
        }
    } else {
        report_error_path(MSG_ERROR_OPENFILE, path);
    }

    FreeVec(raw);
    UpdateStatusBar();
    return ok;
}

/* ASL title of a legacy load/save: "Load Legacy: ISO-8859-7 Greek (el)",
 * from the submenu name and the encoding label without its "...". */
static const char *legacy_title(ULONG branchMsg, int encoding)
{
    static char title[96];
    size_t n;

    snprintf(title, sizeof(title), "%s: %s",
             LOC(branchMsg), LOC(EgEnc_LabelMsg(encoding)));
    title[sizeof(title) - 1] = 0;
    n = strlen(title);
    while (n > 0 && title[n - 1] == '.') title[--n] = 0;
    return title;
}

static BOOL load_encoded(struct App *ctx, int encoding)
{
    char *path;
    BOOL  ok;

    if (!ctx || !ctx->textEditorObj) return FALSE;

    path = asl_request_file(CurrentMainWindow,
                            legacy_title(MSG_FILE_LOAD_LEGACY, encoding), FALSE);
    if (!path) return FALSE;

    ok = load_encoded_from_path(ctx, path, encoding);
    if (ok) {
        AppSettings_AddRecentFile(&ctx->appSettings, path, encoding);
        EgMenu_Rebuild(&ctx->mainwindow.menu, CurrentMainScreen, CurrentMainWindow,
                       &ctx->appSettings);
    }
    FreeVec(path);
    return ok;
}

BOOL Action_FileLoadLatin1(struct App *ctx)    { return load_encoded(ctx, EG_ENC_LATIN1); }
BOOL Action_FileLoadLatin2(struct App *ctx)    { return load_encoded(ctx, EG_ENC_LATIN2); }
BOOL Action_FileLoadGreek(struct App *ctx)     { return load_encoded(ctx, EG_ENC_GREEK); }
BOOL Action_FileLoadTurkish(struct App *ctx)   { return load_encoded(ctx, EG_ENC_TURKISH); }
BOOL Action_FileLoadAmiga1251(struct App *ctx) { return load_encoded(ctx, EG_ENC_AMIGA1251); }
BOOL Action_FileLoadWin1251(struct App *ctx)   { return load_encoded(ctx, EG_ENC_WIN1251); }

BOOL Action_FileClose(struct App *ctx)
{
    EgTabs_CloseCurrentTab();
    return TRUE;
}


/* -------------------------------------------------------------------------
 * Action: Open Recent file (by slot index in appSettings.recentFiles)
 * -------------------------------------------------------------------------*/
static BOOL open_recent_file(struct App *ctx, int slot)
{
    const char *path;
    int         encoding;
    BOOL        ok;

    if (!ctx || !ctx->textEditorObj) return FALSE;

    path = AppSettings_GetRecentFile(&ctx->appSettings, slot);
    if (!path) return FALSE;

    encoding = AppSettings_GetRecentEncoding(&ctx->appSettings, slot);

    if (encoding == 0)
        ok = load_utf8_from_path(ctx, path, &encoding);
    else
        ok = load_encoded_from_path(ctx, path, encoding);

    if (ok) {
        AppSettings_AddRecentFile(&ctx->appSettings, path, encoding);
        EgMenu_Rebuild(&ctx->mainwindow.menu, CurrentMainScreen, CurrentMainWindow,
                       &ctx->appSettings);
    }
    return ok;
}

BOOL Action_OpenRecent0(struct App *ctx) { return open_recent_file(ctx, 0); }
BOOL Action_OpenRecent1(struct App *ctx) { return open_recent_file(ctx, 1); }
BOOL Action_OpenRecent2(struct App *ctx) { return open_recent_file(ctx, 2); }
BOOL Action_OpenRecent3(struct App *ctx) { return open_recent_file(ctx, 3); }
BOOL Action_OpenRecent4(struct App *ctx) { return open_recent_file(ctx, 4); }
BOOL Action_OpenRecent5(struct App *ctx) { return open_recent_file(ctx, 5); }
BOOL Action_OpenRecent6(struct App *ctx) { return open_recent_file(ctx, 6); }
BOOL Action_OpenRecent7(struct App *ctx) { return open_recent_file(ctx, 7); }

/* -------------------------------------------------------------------------
 * Write the editor's current text as UTF-8 to an already-known path (no ASL
 * requester). Shared by Action_FileSaveUTF8 (path from a fresh requester)
 * and Action_FileSave (path already known from the tab's context).
 * -------------------------------------------------------------------------*/
static BOOL save_utf8_to_path(struct App *ctx, const char *path)
{
    BPTR        fh;
    char       *text = NULL;
    ULONG       textPtr = 0;
    BOOL        ok = FALSE;

    /* Get text from editor (AllocVec'd – must FreeVec) */
    GetAttr(UTED_Text, ctx->textEditorObj, &textPtr);
    text = (char *)textPtr;
    if (!text) {
        return FALSE;
    }

    /* Stop watching *before* writing, otherwise our own save (which closes
     * the file and triggers the filesystem's change notification) would
     * come right back to us as a bogus "changed externally, reload?". */
    EgNotify_End(ctx->tabCurrentIndex);

    fh = Open((STRPTR)path, MODE_NEWFILE);
    if (!fh) {
        report_save_result(path, FALSE);
        if (ctx->tabContextNames[ctx->tabCurrentIndex])
            EgNotify_Arm(ctx->tabCurrentIndex, ctx->tabContextNames[ctx->tabCurrentIndex]);
        FreeVec(text);
        return FALSE;
    }

    {
        LONG len     = (LONG)strlen(text);
        LONG written = Write(fh, text, len);

        /* Close *before* arming: notification on a file fires when it is
         * closed, so arming while fh is still open here would catch our
         * own Close() below as a bogus "changed externally" notification. */
        Close(fh);

        if (written == len) {
            SetGdAttrs(ctx->textEditorObj, UTED_Modified, FALSE, TAG_DONE);
            SetGdAttrs(ctx->textEditorObj, UTED_IsModified, FALSE, TAG_DONE);
            EgTabs_SyncModified(ctx->tabCurrentIndex, FALSE);
            EgTabs_RenameCurrentTab(path);
            BMainWindow_SetTitleLocS(&app->mainwindow, MSG_WINDOW_TITLE_WITHFILE, path);
            AppSettings_AddRecentFile(&ctx->appSettings, path, 0);
            EgMenu_Rebuild(&ctx->mainwindow.menu, CurrentMainScreen, CurrentMainWindow,
                           &ctx->appSettings);
            ctx->tabEncoding[ctx->tabCurrentIndex] = 0;
            EgNotify_Arm(ctx->tabCurrentIndex, path);
            ok = TRUE;
        } else {
            /* Write failed: the on-disk file is still whatever it was
             * before, so restore the watch on the tab's current (unchanged) path. */
            if (ctx->tabContextNames[ctx->tabCurrentIndex])
                EgNotify_Arm(ctx->tabCurrentIndex, ctx->tabContextNames[ctx->tabCurrentIndex]);
        }
    }

    FreeVec(text);
    report_save_result(path, ok);
    UpdateStatusBar();
    return ok;
}

/* Ask for a file via ASL, then write the editor's current text as UTF-8.
 * This is the "Save As UTF-8..." menu action. */
BOOL Action_FileSaveUTF8(struct App *ctx)
{
    char *path;
    BOOL  ok;

    if (!ctx || !ctx->textEditorObj) return FALSE;

    path = asl_request_file(CurrentMainWindow, LOC(MSG_FILE_SAVE_UTF8), TRUE);
    if (!path) return FALSE;

    ok = save_utf8_to_path(ctx, path);
    FreeVec(path);
    return ok;
}

/* -------------------------------------------------------------------------
 * Action: Save UTF-8 As Escaped ASCII
 *
 * All bytes < 0x80 are written as-is.
 * All bytes >= 0x80 are written as \xNN (lowercase hex, e.g. \xc3\xa9 for é).
 * Worst case: every byte expands to 4 chars, so we allocate srcLen*4+1.
 * -------------------------------------------------------------------------*/
BOOL Action_FileSaveEscaped(struct App *ctx)
{
    char       *path;
    BPTR        fh;
    char       *text = NULL;
    ULONG       textPtr = 0;
    char       *escaped = NULL;
    BOOL        ok = FALSE;
    static const char hex[] = "0123456789abcdef";

    if (!ctx || !ctx->textEditorObj) return FALSE;

    path = asl_request_file(CurrentMainWindow, LOC(MSG_FILE_SAVE_ESCAPED), TRUE);
    if (!path) return FALSE;

    GetAttr(UTED_Text, ctx->textEditorObj, &textPtr);
    text = (char *)textPtr;
    if (!text) { FreeVec(path); return FALSE; }

    {
        ULONG srcLen = (ULONG)strlen(text);
        escaped = (char *)AllocVec(srcLen * 4 + 1, MEMF_ANY);
        if (!escaped) {
            SetTransientStatusBarMessage(LOC(MSG_ERROR_NOMEMORY));
            FreeVec(text);
            FreeVec(path);
            return FALSE;
        }

        {
            const unsigned char *s = (const unsigned char *)text;
            char *d = escaped;
            while (*s) {
                if (*s < 0x80) {
                    *d++ = (char)*s;
                } else {
                    *d++ = '\\';
                    *d++ = 'x';
                    *d++ = hex[(*s >> 4) & 0x0F];
                    *d++ = hex[*s & 0x0F];
                }
                s++;
            }
            *d = '\0';
        }
    }

    /* Stop watching before writing - see Action_FileSaveUTF8 for why. */
    EgNotify_End(ctx->tabCurrentIndex);

    fh = Open((STRPTR)path, MODE_NEWFILE);
    if (!fh) {
        if (ctx->tabContextNames[ctx->tabCurrentIndex])
            EgNotify_Arm(ctx->tabCurrentIndex, ctx->tabContextNames[ctx->tabCurrentIndex]);
    } else {
        LONG len     = (LONG)strlen(escaped);
        LONG written = Write(fh, escaped, len);

        /* Close *before* arming - see Action_FileSaveUTF8 for why. */
        Close(fh);

        if (written == len) {
            SetGdAttrs(ctx->textEditorObj, UTED_Modified, FALSE, TAG_DONE);
            SetGdAttrs(ctx->textEditorObj, UTED_IsModified, FALSE, TAG_DONE);
            EgTabs_SyncModified(ctx->tabCurrentIndex, FALSE);
            EgTabs_RenameCurrentTab(path);
            BMainWindow_SetTitleLocS(&app->mainwindow, MSG_WINDOW_TITLE_WITHFILE, path);
            ctx->tabEncoding[ctx->tabCurrentIndex] = 0;
            EgNotify_Arm(ctx->tabCurrentIndex, path);
            ok = TRUE;
        } else {
            if (ctx->tabContextNames[ctx->tabCurrentIndex])
                EgNotify_Arm(ctx->tabCurrentIndex, ctx->tabContextNames[ctx->tabCurrentIndex]);
        }
    }

    FreeVec(escaped);
    FreeVec(text);
    report_save_result(path, ok);
    FreeVec(path);
    UpdateStatusBar();
    return ok;
}

/* -------------------------------------------------------------------------
 * Action: About – open (or switch to) a read-only about tab in the editor.
 * Text is UTF-8 so emojis render via UniTextEditor.
 * -------------------------------------------------------------------------*/
BOOL Action_FileAbout(struct App *ctx)
{
    static const char aboutKey[] = EG_TABKEY_ABOUT;
    int i;

    if (!ctx || !ctx->textEditorObj) return FALSE;

    /* If the about tab is already open, just switch to it */
    for (i = 0; i < ctx->tabCount; i++) {
        if (ctx->tabContextNames[i] &&
            strcmp(ctx->tabContextNames[i], aboutKey) == 0)
        {
            EgTabs_SwitchTo(i);
            return TRUE;
        }
    }

    /* Build the about text into the staging buffer */
    snprintf(ctx->aboutrequestertext, sizeof(ctx->aboutrequestertext) - 1,

    /* ---- header row ---- */
    "\xF0\x9F\x90\xA6 \xF0\x9F\x8C\xB8 \xF0\x9F\x90\xA6 \xF0\x9F\x8C\xB8"
    " \xF0\x9F\x90\xA6 \xF0\x9F\x8C\xB8 \xF0\x9F\x90\xA6 \xF0\x9F\x8C\xB8"
    " \xF0\x9F\x90\xA6\n\n"

    /* ---- poem ---- */
    "%s\n"

    /* ---- title ---- */
    "     \xe2\x9c\xa8  EmojiGear v%s  \xe2\x9c\xa8\n"
    "     %s\n\n"

    /* ---- credits ---- */
    "%s\n"
    "  \xF0\x9F\x8C\xBF utf8rastport.library  (LGPL)\n"
    "       embedding FreeType2 (FTL), libpng and zlib\n"
    "  \xF0\x9F\x8C\xBF UniTextEditor  (BOOPSI gadget, krb, License LGPL)\n"
    "  \xF0\x9F\x8C\xBF UniButton      (BOOPSI gadget, krb, License LGPL)\n"
    "  \xF0\x9F\x8C\xBF KClickTab      (BOOPSI gadget, krb, License LGPL)\n"
    "  \xF0\x9F\x8C\xBF keymapcodes.library  (krb, License LGPL)\n\n"
    "%s\n"
    "  LiberationSans-Regular.ttf Ascender Corporation, license GPL\n"
    "  NotoColorEmoji32.ttf       NoTo, SIL Open Font License 1.1\n"
    "  NotoSansJP-Regular.otf       NoTo, SIL Open Font License 1.1\n"
    "  UbuntuMono-Regular.ttf     Canonical Ltd, Ubuntu Font Licence Version 1.0 (UFL)\n"
    "  OpenMoji-black-glyf.ttf    HfG Schwäbisch Gmünd, Creative Commons Attribution-ShareAlike 4.0 International (CC BY-SA 4.0)\n"
    "  TootGlyphs.ttf  By krb - GPL-3.0, %s\n"
    "       fonts-freefont-ttf GPL-3.0\n"
    "       fonts-dejavu-core MIT like licence\n"
    "       fonts-tibetan-machine GPL-1.0\n"
    "       unifont_upper-17.0.05.otf GPL-2.0\n"
    "\n"

    /* ---- links ---- */
    "\xF0\x9F\x90\xA6 %s\n"
    "     https://github.com/krabobmkd/EmojiGear\n\n"
    "\xF0\x9F\x8C\xB1 %s\n"
    "     https://github.com/krabobmkd/EmojiGear/issues\n\n"

    /* ---- footer row ---- */
    "  \xF0\x9F\x8C\xB7 \xF0\x9F\x8C\xBC \xF0\x9F\x8C\xBB"
    " %s"
    " \xF0\x9F\x8C\xBB \xF0\x9F\x8C\xBC \xF0\x9F\x8C\xB7\n\n"
    "\xF0\x9F\x90\xA6 \xF0\x9F\x8C\xB8 \xF0\x9F\x90\xA6 \xF0\x9F\x8C\xB8"
    " \xF0\x9F\x90\xA6 \xF0\x9F\x8C\xB8 \xF0\x9F\x90\xA6 \xF0\x9F\x8C\xB8"
    " \xF0\x9F\x90\xA6\n",

    LOC(MSG_ABOUT_POEM), EMOJIGEAR_VERSION, LOC(MSG_ABOUT_SUBTITLE),
    LOC(MSG_ABOUT_CREDITS), LOC(MSG_ABOUT_FONTS), LOC(MSG_ABOUT_TOOTGLYPHS),
    LOC(MSG_ABOUT_SOURCES), LOC(MSG_ABOUT_ISSUES), LOC(MSG_ABOUT_FOOTER));

    EgTabs_AddOrSelectTab(aboutKey);
    SetGdAttrs(ctx->textEditorObj,
               UTED_CurrentContext, (ULONG)aboutKey,
               UTED_Text,           (ULONG)ctx->aboutrequestertext,
               TAG_END);
    if (CurrentMainWindow)
        RefreshGList(ctx->textEditorObj, CurrentMainWindow, NULL, 1);
    SyncVScroller();
    SyncHScroller();
    BMainWindow_SetTitleLocS(&app->mainwindow, MSG_WINDOW_TITLE_WITHFILE,
                             LOC(MSG_ABOUT_TITLE));
    UpdateStatusBar();
    return TRUE;
}

/* -------------------------------------------------------------------------
 * Action: About keymap – read-only tab telling how the charset of the
 * keymap bytes was found (keymapcodes.library), and what it contains.
 * -------------------------------------------------------------------------*/
static char  s_kmPage[8192];
static ULONG s_kmLen;

static void km_add(const char *fmt, ...)
{
    va_list args;
    int n;
    if (s_kmLen >= sizeof(s_kmPage) - 1) return;
    va_start(args, fmt);
    n = vsnprintf(s_kmPage + s_kmLen, sizeof(s_kmPage) - s_kmLen, fmt, args);
    va_end(args);
    if (n > 0) {
        s_kmLen += (ULONG)n;
        if (s_kmLen > sizeof(s_kmPage) - 1) s_kmLen = sizeof(s_kmPage) - 1;
    }
}

/* MIME name of a charset number, without the library: only Latin-1/2 */
static const char *km_codeset_name(ULONG cs)
{
    const char *n = NULL;
    if (cs == 0 || cs == UTED_VANILLAKEY_LATIN1) cs = KMC_CODESET_ISO_8859_1;
    if (cs == UTED_VANILLAKEY_LATIN2) cs = KMC_CODESET_ISO_8859_2;
    if (KeymapCodesBase) n = (const char *)KMC_CodeSetName(cs);
    if (!n && cs == KMC_CODESET_ISO_8859_1) n = "ISO-8859-1";
    if (!n && cs == KMC_CODESET_ISO_8859_2) n = "ISO-8859-2";
    return n ? n : LOC(MSG_KEYMAP_UNSUPPORTED);
}

/* Append s and pad with spaces to width characters (not bytes: s is
 * UTF-8, a 2-byte letter takes one column). */
static void km_pad(const char *s, int width)
{
    int n = 0;
    const unsigned char *p;
    for (p = (const unsigned char *)s; *p; p++)
        if ((*p & 0xC0) != 0x80) n++;
    km_add("%s", s);
    while (n++ < width) km_add(" ");
}

/* Start of a "label   value" line */
static void km_label(const char *label)
{
    km_add("  ");
    km_pad(label, 22);
    km_add(" ");
}

static void km_version(const char *label, struct Library *lib)
{
    km_label(label);
    if (lib)
        km_add("%ld.%ld\n", (long)lib->lib_Version, (long)lib->lib_Revision);
    else
        km_add("%s\n", LOC(MSG_KEYMAP_NOTOPENED));
}

/* One table row. win: this step gave the result. */
static void km_row(BOOL win, const char *step, const char *value, ULONG cs)
{
    km_add("%s ", win ? "\xe2\x9c\x85" : "  ");  /* ✅ */
    km_pad(step, 20);
    km_add(" ");
    km_pad(value, 18);
    km_add(" %s\n", cs ? km_codeset_name(cs) : "-");
}

/* Code point below 0x10000 to UTF-8, returns the byte count */
static ULONG km_cp_to_utf8(ULONG cp, char *out)
{
    if (cp < 0x80)  { out[0] = (char)cp; return 1; }
    if (cp < 0x800) {
        out[0] = (char)(0xC0 | (cp >> 6));
        out[1] = (char)(0x80 | (cp & 0x3F));
        return 2;
    }
    out[0] = (char)(0xE0 | ((cp >> 12) & 0x0F));
    out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
    out[2] = (char)(0x80 | (cp & 0x3F));
    return 3;
}

/* A name given by the system (keymap name, locale language, ENV: text):
 * 8-bit, ISO-8859-1 on AmigaOS 3 ("T\xfcrk\xe7e" keymap), to UTF-8 for the
 * page. Kept as is if already valid UTF-8 (ASCII, AROS). */
static void km_sys_to_utf8(const char *in, char *out, ULONG max)
{
    ULONG n = 0;
    if (is_valid_utf8(in, (LONG)strlen(in))) {
        strncpy(out, in, max - 1);
        out[max - 1] = 0;
        return;
    }
    for (; *in; in++) {
        char  u[4];
        ULONG ul, i, cp = (unsigned char)*in;
        if (cp >= 0x80) {
            cp = EgEnc_ByteToUnicode(EG_ENC_LATIN1, (UBYTE)cp);
            if (cp < 0xA0) cp = '?';  /* C1 control */
        }
        ul = km_cp_to_utf8(cp, u);
        if (n + ul >= max) break;
        for (i = 0; i < ul; i++) out[n++] = u[i];
    }
    out[n] = 0;
}

BOOL Action_FileAboutKeymap(struct App *ctx)
{
    static const char aboutKey[] = EG_TABKEY_ABOUTKEYMAP;
    struct KmcDetectInfo kdi;
    /* the kdi strings in UTF-8, up to 2 bytes per character */
    char  envCodeSetText[2 * KMC_INFO_NAMELEN];
    char  keymapName[2 * KMC_INFO_NAMELEN];
    char  localeLanguage[2 * KMC_INFO_NAMELEN];
    char  envCharsetText[2 * KMC_INFO_NAMELEN];
    ULONG editorCode = UTED_VANILLAKEY_LATIN1;
    ULONG cs;
    BOOL  haveInfo = FALSE;
    int   i, row, col;

    if (!ctx || !ctx->textEditorObj) return FALSE;

    for (i = 0; i < ctx->tabCount; i++) {
        if (ctx->tabContextNames[i] &&
            strcmp(ctx->tabContextNames[i], aboutKey) == 0)
        {
            EgTabs_SwitchTo(i);
            return TRUE;
        }
    }

    memset(&kdi, 0, sizeof(kdi));
    kdi.kdi_StructSize = sizeof(kdi);
    /* development builds of the V1 library may lack the last function:
     * 10 vectors (4 standard + 6) need a negative size of 60 */
    if (KeymapCodesBase && KeymapCodesBase->lib_NegSize >= 60) {
        KMC_GetKeymapCodeSetInfo(NULL, &kdi);
        haveInfo = TRUE;
        km_sys_to_utf8(kdi.kdi_EnvCodeSetText,  envCodeSetText,  sizeof(envCodeSetText));
        km_sys_to_utf8(kdi.kdi_KeymapName,      keymapName,      sizeof(keymapName));
        km_sys_to_utf8(kdi.kdi_LocaleLanguage,  localeLanguage,  sizeof(localeLanguage));
        km_sys_to_utf8(kdi.kdi_EnvCharsetText,  envCharsetText,  sizeof(envCharsetText));
    }
    GetAttr(UTED_VanillaKeyAnsiCode, ctx->textEditorObj, &editorCode);

    s_kmLen = 0;
    s_kmPage[0] = 0;

    km_add("\xe2\x8c\xa8\xef\xb8\x8f  %s  \xe2\x8c\xa8\xef\xb8\x8f\n\n", /* ⌨️ */
           LOC(MSG_KEYMAP_HEADER));
    km_add("%s\n", LOC(MSG_KEYMAP_INTRO));

    if (!KeymapCodesBase)
        km_add("\xe2\x9a\xa0\xef\xb8\x8f %s\n", LOC(MSG_KEYMAP_NOLIBRARY)); /* ⚠️ */
    else if (!haveInfo)
        km_add("\xe2\x9a\xa0\xef\xb8\x8f %s\n", LOC(MSG_KEYMAP_OLDLIBRARY));

    if (haveInfo) {
        const char *v;
        char buf[2 * KMC_INFO_NAMELEN + 16];
        char step[64];

        km_add("%s\n\n   ", LOC(MSG_KEYMAP_DETECTION));
        km_pad(LOC(MSG_KEYMAP_COL_STEP), 20);
        km_add(" ");
        km_pad(LOC(MSG_KEYMAP_COL_VALUE), 18);
        km_add(" %s\n", LOC(MSG_KEYMAP_COL_ENCODING));
        km_add("   -------------------- ------------------ ------------\n");

        if (!(kdi.kdi_Flags & KMCF_PROCESS))       v = LOC(MSG_KEYMAP_NOTREAD);
        else if (envCodeSetText[0])                v = envCodeSetText;
        else                                       v = LOC(MSG_KEYMAP_NOTSET);
        km_row(kdi.kdi_Method == KMC_METHOD_ENV_CODESET,
               "1. ENV:KeymapCodeSet", v, kdi.kdi_EnvCodeSet);

        v = (kdi.kdi_Flags & KMCF_KEYMAP_FOUND) ? keymapName : LOC(MSG_KEYMAP_NOTFOUND);
        snprintf(step, sizeof(step), "2. %s", LOC(MSG_KEYMAP_STEP_NAME));
        km_row(kdi.kdi_Method == KMC_METHOD_KEYMAP_NAME,
               step, v, kdi.kdi_KeymapCodeSet);

        if (!(kdi.kdi_Flags & KMCF_LOCALE_OPEN))
            v = LOC(MSG_KEYMAP_NOLOCALE);
        else {
            snprintf(buf, sizeof(buf), "%s %lu",
                     localeLanguage[0] ? localeLanguage : "?",
                     (unsigned long)kdi.kdi_LocaleRawCodeSet);
            v = buf;
        }
        snprintf(step, sizeof(step), "3. %s", LOC(MSG_KEYMAP_STEP_LOCALE));
        km_row(kdi.kdi_Method == KMC_METHOD_LOCALE,
               step, v, kdi.kdi_LocaleCodeSet);

        if (!(kdi.kdi_Flags & KMCF_PROCESS))       v = LOC(MSG_KEYMAP_NOTREAD);
        else if (envCharsetText[0])                v = envCharsetText;
        else                                       v = LOC(MSG_KEYMAP_NOTSET);
        km_row(kdi.kdi_Method == KMC_METHOD_ENV_CHARSET,
               "4. ENV:Charset", v, kdi.kdi_EnvCharset);

        snprintf(step, sizeof(step), "5. %s", LOC(MSG_KEYMAP_STEP_DEFAULT));
        km_row(kdi.kdi_Method == KMC_METHOD_DEFAULT,
               step, "-", KMC_CODESET_ISO_8859_1);

        if ((kdi.kdi_Flags & KMCF_LOCALE_OPEN) && kdi.kdi_LocaleRawCodeSet == 0)
            km_add("\n   %s\n", LOC(MSG_KEYMAP_CODESET0));
        else if (kdi.kdi_LocaleRawCodeSet && !kdi.kdi_LocaleCodeSet)
        {
            km_add("\n   ");
            km_add(LOC(MSG_KEYMAP_CODESETUNKNOWN),
                   (unsigned long)kdi.kdi_LocaleRawCodeSet);
            km_add("\n");
        }

        km_add("\n%s\n\n", LOC(MSG_KEYMAP_RESULT));
        km_label(LOC(MSG_KEYMAP_KEYMAP));
        km_add("%s\n", (kdi.kdi_Flags & KMCF_KEYMAP_FOUND) ? keymapName : "?");
        km_label(LOC(MSG_KEYMAP_COL_ENCODING));
        km_add("%s (IANA MIB %lu)\n",
               km_codeset_name(kdi.kdi_CodeSet), (unsigned long)kdi.kdi_CodeSet);

        switch (kdi.kdi_Method) {
        case KMC_METHOD_DEFAULT:     v = LOC(MSG_KEYMAP_BY_DEFAULT); break;
        case KMC_METHOD_ENV_CODESET: v = "ENV:KeymapCodeSet";        break;
        case KMC_METHOD_KEYMAP_NAME: v = LOC(MSG_KEYMAP_BY_NAME);    break;
        case KMC_METHOD_LOCALE:      v = LOC(MSG_KEYMAP_BY_LOCALE);  break;
        case KMC_METHOD_ENV_CHARSET: v = "ENV:Charset";              break;
        default:                     v = "?";                        break;
        }
        km_label(LOC(MSG_KEYMAP_DETECTEDBY));
        km_add("%s\n", v);
    }

    /* what the editor really uses, set at startup */
    cs = editorCode;
    if (cs == UTED_VANILLAKEY_LATIN1) cs = KMC_CODESET_ISO_8859_1;
    else if (cs == UTED_VANILLAKEY_LATIN2) cs = KMC_CODESET_ISO_8859_2;
    km_label(LOC(MSG_KEYMAP_EDITORUSES));
    km_add("%s (IANA MIB %lu)\n", km_codeset_name(cs), (unsigned long)cs);
    if (haveInfo && cs != kdi.kdi_CodeSet)
        km_add("  %s\n", LOC(MSG_KEYMAP_CHANGED));

    km_add("\n%s\n\n", LOC(MSG_KEYMAP_LIBRARIES));
    km_version("keymapcodes.library", KeymapCodesBase);
    km_version("keymap.library", KeymapBase);
    km_version("locale.library", (struct Library *)LocaleBase);

    /* the upper half of the charset, as the keys give it */
    km_add("\n");
    km_add(LOC(MSG_KEYMAP_CHARACTERS), km_codeset_name(cs));
    km_add("\n\n");
    km_add("      0 1 2 3 4 5 6 7 8 9 A B C D E F\n");
    for (row = 8; row < 16; row++) {
        km_add("  %X_  ", row);
        for (col = 0; col < 16; col++) {
            ULONG b = (ULONG)(row * 16 + col);
            ULONG cp;
            char  u[5];
            ULONG ul;

            if (KeymapCodesBase)              cp = KMC_CodeToUnicode(cs, b);
            else if (cs == KMC_CODESET_ISO_8859_1) cp = b;
            else                              cp = 0;

            if (cp < 0xA0)       cp = 0xB7;  /* none, or C1 control */
            else if (cp == 0xA0) cp = ' ';   /* no-break space */
            else if (cp == 0xAD) cp = '-';   /* soft hyphen, invisible */
            ul = km_cp_to_utf8(cp, u);
            u[ul] = 0;
            km_add("%s ", u);
        }
        km_add("\n");
    }
    km_add("\n");

    EgTabs_AddOrSelectTab(aboutKey);
    SetGdAttrs(ctx->textEditorObj,
               UTED_CurrentContext, (ULONG)aboutKey,
               UTED_Text,           (ULONG)s_kmPage,
               TAG_END);
    if (CurrentMainWindow)
        RefreshGList(ctx->textEditorObj, CurrentMainWindow, NULL, 1);
    SyncVScroller();
    SyncHScroller();
    BMainWindow_SetTitleLocS(&app->mainwindow, MSG_WINDOW_TITLE_WITHFILE,
                             LOC(MSG_KEYMAP_TITLE));
    UpdateStatusBar();
    return TRUE;
}

/* -------------------------------------------------------------------------
 * Action: Quit
 * -------------------------------------------------------------------------*/
BOOL Action_FileQuit(struct App *ctx)
{
    EgAction_ConfirmAndQuit(ctx);
    return TRUE; /* only reached if the user backed out (a save failed) */
}

void EgAction_ConfirmAndQuit(struct App *ctx)
{
    BOOL anyModified = FALSE;
    int  i;

    if (!ctx) exit(0);

    for (i = 0; i < ctx->tabCount; i++) {
        const char *key = ctx->tabContextNames[i];
        if (key && key[0] && key[0] != ':' && ctx->tabModified[i]) {
            anyModified = TRUE;
            break;
        }
    }

    if (anyModified) {
        struct EasyStruct es;
        LONG choice;

        es.es_StructSize   = sizeof(struct EasyStruct);
        es.es_Flags        = 0;
        es.es_Title        = (UBYTE *)LOC(MSG_QUIT_CONFIRM_TITLE);
        es.es_TextFormat   = (UBYTE *)LOC(MSG_QUIT_CONFIRM_BODY);
        es.es_GadgetFormat = (UBYTE *)LOC(MSG_QUIT_CONFIRM_GADGETS);

        choice = EasyRequestArgs(CurrentMainWindow, &es, NULL, NULL);
        if (choice == 1) {
            /* "Save All": don't quit if a save actually failed - the user
             * would silently lose those changes otherwise. */
            if (!Action_FileSaveAll(ctx)) return;
        }
        /* choice == 0 "Quit Without Saving": fall through and quit. */
    }

    exit(0);
}



/* Write exactly 4 bytes (chunk ID literal or big-endian ULONG) to the stream. */
static BOOL clip_write4(struct IOClipReq *ior, const void *data)
{
    ior->io_Data    = (STRPTR)data;
    ior->io_Length  = 4;
    ior->io_Command = CMD_WRITE;
    DoIO((struct IORequest *)ior);
    return (ior->io_Actual == 4 && !ior->io_Error);
}


/* =========================================================================
 * Clipboard helpers (Latin-encoding variants only)
 *
 * Standard UTF-8 copy/paste is now handled by the gadget via UTED_ApplyCopy
 * and UTED_ApplyPaste (class_unitexteditor_clipboard.c).  These static
 * helpers remain only for the encoding-conversion variants (CopyLatin1/2,
 * PasteLatin1/2) which must convert before writing or after reading.
 * =========================================================================
 */
static BOOL clipboard_write(const char *text, ULONG len)
{
    struct MsgPort   *port;
    struct IOClipReq  ior;
    ULONG             formBodyLen;
    BOOL              odd;
    const UBYTE       zero = 0;

    if (!text || len == 0) return FALSE;

    port = CreateMsgPort();
    if (!port) return FALSE;

    memset(&ior, 0, sizeof(ior));
    ior.io_Message.mn_ReplyPort = port;
    ior.io_Message.mn_Length    = sizeof(ior);

    if (OpenDevice("clipboard.device", 0, (struct IORequest *)&ior, 0) != 0) {
        DeleteMsgPort(port);
        return FALSE;
    }

    odd = (len & 1);
    /* FORM body = "FTXT"(4) + "CHRS"(4) + chunk-size(4) + data (+ optional pad) */
    formBodyLen = 12 + (odd ? len + 1 : len);

    ior.io_Offset = 0;
    ior.io_Error  = 0;
    ior.io_ClipID = 0;

    /* IFF FORM header */
    clip_write4(&ior, "FORM");
    clip_write4(&ior, &formBodyLen);   /* big-endian on 68k – correct for IFF */
    clip_write4(&ior, "FTXT");
    /* CHRS chunk */
    clip_write4(&ior, "CHRS");
    clip_write4(&ior, &len);

    /* text payload */
    ior.io_Data    = (STRPTR)text;
    ior.io_Length  = len;
    ior.io_Command = CMD_WRITE;
    DoIO((struct IORequest *)&ior);

    /* IFF pad byte for odd-length chunks */
    if (odd) {
        ior.io_Data   = (STRPTR)&zero;
        ior.io_Length = 1;
        DoIO((struct IORequest *)&ior);
    }

    /* Commit: CMD_UPDATE tells the clipboard the write is complete.
     * CBD_POST must NOT be used here – it is the deferred-post mechanism
     * and expects io_Data to point to a SatisfyMsg MsgPort, not our buffer. */
    ior.io_Command = CMD_UPDATE;
    DoIO((struct IORequest *)&ior);

    CloseDevice((struct IORequest *)&ior);
    DeleteMsgPort(port);
    return (ior.io_Error == 0);
}
/* Read exactly 4 bytes from the clipboard stream (the device advances). */
static BOOL clip_read4(struct IOClipReq *ior, ULONG *out)
{
    ior->io_Data    = (STRPTR)out;
    ior->io_Length  = 4;
    ior->io_Command = CMD_READ;
    DoIO((struct IORequest *)ior);
    return (ior->io_Actual == 4 && !ior->io_Error);
}

/* Read to the end of the clip: the device needs it to end the read, even
 * after an early exit (RKM cbio.c CBReadDone). */
static void clip_read_done(struct IOClipReq *ior)
{
    char buf[256];
    ior->io_Command = CMD_READ;
    ior->io_Data    = (STRPTR)buf;
    ior->io_Length  = sizeof(buf);
    while (ior->io_Actual)
        if (DoIO((struct IORequest *)ior)) break;
}

/* Read raw bytes from the clipboard CHRS chunk.
 * Same protocol as UniTextEditor class_unitexteditor_clipboard.c: sequential
 * CMD_READ, no io_Offset seeking, and always read to the end.
 * Returns an AllocVec'd NUL-terminated buffer, or NULL if the clipboard
 * is empty, not IFF FTXT, or on error.  Caller must FreeVec the result.
 * The bytes are returned verbatim - callers interpret the encoding. */
static char *clipboard_read(void)
{
    struct MsgPort   *port;
    struct IOClipReq  ior;
    ULONG             id, size;
    char             *result = NULL;

    port = CreateMsgPort();
    if (!port) return NULL;

    memset(&ior, 0, sizeof(ior));
    ior.io_Message.mn_ReplyPort = port;
    ior.io_Message.mn_Length    = sizeof(ior);

    if (OpenDevice("clipboard.device", 0, (struct IORequest *)&ior, 0)) {
        DeleteMsgPort(port);
        return NULL;
    }

    ior.io_Offset = 0;
    ior.io_Error  = 0;
    ior.io_ClipID = 0;

    if (!clip_read4(&ior, &id) || id != 0x464F524DUL) goto done; /* FORM */
    if (!clip_read4(&ior, &size))                      goto done;
    if (!clip_read4(&ior, &id) || id != 0x46545854UL) goto done; /* FTXT */

    for (;;) {
        ULONG chunkId, chunkSize, padded;
        if (!clip_read4(&ior, &chunkId))   break;
        if (!clip_read4(&ior, &chunkSize)) break;
        if (chunkSize > 4UL * 1024UL * 1024UL) break;
        padded = (chunkSize + 1) & ~1UL;

        if (chunkId == 0x43485253UL && chunkSize > 0) { /* CHRS */
            /* room for the pad byte too, then the NUL replaces it */
            result = (char *)AllocVec(padded + 1, MEMF_ANY);
            if (result) {
                ior.io_Data    = (STRPTR)result;
                ior.io_Length  = padded;
                ior.io_Command = CMD_READ;
                DoIO((struct IORequest *)&ior);
                if (ior.io_Actual >= chunkSize) {
                    result[chunkSize] = '\0';
                } else {
                    FreeVec(result);
                    result = NULL;
                }
            }
            break;
        }
        /* skip another chunk: the device only reads forward */
        ior.io_Offset += padded;
    }

done:
    clip_read_done(&ior);
    CloseDevice((struct IORequest *)&ior);
    DeleteMsgPort(port);
    return result;
}

/* =========================================================================
 * UTF-8 → single-byte encoding converters
 * =========================================================================
 */

/* Decode one UTF-8 codepoint from *pp (up to end), advance *pp.
 * Returns the codepoint, or '?' for invalid/overlong sequences. */
static unsigned int utf8_decode_one(const char **pp, const char *end)
{
    const unsigned char *p = (const unsigned char *)*pp;
    unsigned int cp;
    if (p >= (const unsigned char *)end) { (*pp)++; return '?'; }
    if (*p < 0x80) {
        cp = *p++;
    } else if (*p < 0xE0) {
        if (p+1 >= (const unsigned char *)end) { *pp = (const char *)p+1; return '?'; }
        cp = ((*p & 0x1F) << 6) | (p[1] & 0x3F);
        p += 2;
    } else if (*p < 0xF0) {
        if (p+2 >= (const unsigned char *)end) { *pp = (const char *)p+1; return '?'; }
        cp = ((*p & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
        p += 3;
    } else {
        if (p+3 >= (const unsigned char *)end) { *pp = (const char *)p+1; return '?'; }
        cp = ((*p & 0x07) << 18) | ((p[1] & 0x3F) << 12) |
             ((p[2] & 0x3F) <<  6)|  (p[3] & 0x3F);
        p += 4;
    }
    *pp = (const char *)p;
    return cp;
}

/* Convert UTF-8 to a legacy single-byte encoding (EG_ENC_xxx).
 * Code points not in the encoding become \xNN\xNN... (one \xNN per UTF-8
 * source byte), so nothing is lost.
 * Returns AllocVec'd NUL-terminated string; caller FreeVec's.
 * *outLen set to byte count (excluding NUL). */
static char *utf8_to_legacy(const char *src, ULONG srcLen, int encoding, ULONG *outLen)
{
    static const char hex[] = "0123456789ABCDEF";
    char       *out;
    const char *p   = src;
    const char *end = src + srcLen;
    ULONG       n   = 0;

    out = (char *)AllocVec(4 * srcLen + 1, MEMF_ANY); /* worst case 4:1 (\xNN per byte) */
    if (!out) return NULL;

    while (p < end) {
        const char  *p_start = p;
        unsigned int cp = utf8_decode_one(&p, end);
        ULONG        b  = (cp < 0x80) ? cp : EgEnc_UnicodeToByte(encoding, cp);
        if (b != 0 || cp == 0) {
            out[n++] = (char)(unsigned char)b;
        } else {
            const char *q;
            for (q = p_start; q < p; q++) {
                unsigned char c = (unsigned char)*q;
                out[n++] = '\\';
                out[n++] = 'x';
                out[n++] = hex[c >> 4];
                out[n++] = hex[c & 0xF];
            }
        }
    }
    out[n] = '\0';
    if (outLen) *outLen = n;
    return out;
}

/* =========================================================================
 * Save legacy encodings helper
 * =========================================================================
 */

/* Converts the editor's current text from UTF-8 to the target single-byte
 * encoding and writes it to an already-known path (no ASL requester).
 * encoding: EG_ENC_xxx, a legacy one.
 * Shared by save_encoded() (path from a fresh requester) and Action_FileSave
 * (path already known from the tab's context). */
static BOOL save_encoded_to_path(struct App *ctx, const char *path, int encoding)
{
    BPTR       fh;
    char      *text  = NULL;
    ULONG      textPtr = 0;
    char      *conv  = NULL;
    ULONG      convLen = 0;
    BOOL       ok = FALSE;

    GetAttr(UTED_Text, ctx->textEditorObj, &textPtr);
    text = (char *)textPtr;
    if (!text) return FALSE;

    conv = utf8_to_legacy(text, (ULONG)strlen(text), encoding, &convLen);

    FreeVec(text);

    if (!conv) {
        SetTransientStatusBarMessage(LOC(MSG_ERROR_NOMEMORY));
        return FALSE;
    }

    /* Stop watching before writing - see Action_FileSaveUTF8 for why. */
    EgNotify_End(ctx->tabCurrentIndex);

    fh = Open((STRPTR)path, MODE_NEWFILE);
    if (!fh) {
        if (ctx->tabContextNames[ctx->tabCurrentIndex])
            EgNotify_Arm(ctx->tabCurrentIndex, ctx->tabContextNames[ctx->tabCurrentIndex]);
    } else {
        LONG written = Write(fh, conv, (LONG)convLen);

        /* Close *before* arming - see Action_FileSaveUTF8 for why. */
        Close(fh);

        if (written == (LONG)convLen) {
            SetGdAttrs(ctx->textEditorObj, UTED_Modified, FALSE, TAG_DONE);
            SetGdAttrs(ctx->textEditorObj, UTED_IsModified, FALSE, TAG_DONE);
            EgTabs_SyncModified(ctx->tabCurrentIndex, FALSE);
            EgTabs_RenameCurrentTab(path);
            BMainWindow_SetTitleLocS(&app->mainwindow, MSG_WINDOW_TITLE_WITHFILE, path);
            AppSettings_AddRecentFile(&ctx->appSettings, path, encoding);
            EgMenu_Rebuild(&ctx->mainwindow.menu, CurrentMainScreen, CurrentMainWindow,
                           &ctx->appSettings);
            ctx->tabEncoding[ctx->tabCurrentIndex] = encoding;
            EgNotify_Arm(ctx->tabCurrentIndex, path);
            ok = TRUE;
        } else {
            if (ctx->tabContextNames[ctx->tabCurrentIndex])
                EgNotify_Arm(ctx->tabCurrentIndex, ctx->tabContextNames[ctx->tabCurrentIndex]);
        }
    }

    FreeVec(conv);
    report_save_result(path, ok);
    UpdateStatusBar();
    return ok;
}

/* Ask for a file via ASL, then write via save_encoded_to_path().
 * This is the "Save Legacy" submenu action. */
static BOOL save_encoded(struct App *ctx, int encoding)
{
    char *path;
    BOOL  ok;

    if (!ctx || !ctx->textEditorObj) return FALSE;

    path = asl_request_file(CurrentMainWindow,
                            legacy_title(MSG_FILE_SAVE_LEGACY, encoding), TRUE);
    if (!path) return FALSE;

    ok = save_encoded_to_path(ctx, path, encoding);
    FreeVec(path);
    return ok;
}

BOOL Action_FileSaveLatin1(struct App *ctx)    { return save_encoded(ctx, EG_ENC_LATIN1); }
BOOL Action_FileSaveLatin2(struct App *ctx)    { return save_encoded(ctx, EG_ENC_LATIN2); }
BOOL Action_FileSaveGreek(struct App *ctx)     { return save_encoded(ctx, EG_ENC_GREEK); }
BOOL Action_FileSaveTurkish(struct App *ctx)   { return save_encoded(ctx, EG_ENC_TURKISH); }
BOOL Action_FileSaveAmiga1251(struct App *ctx) { return save_encoded(ctx, EG_ENC_AMIGA1251); }
BOOL Action_FileSaveWin1251(struct App *ctx)   { return save_encoded(ctx, EG_ENC_WIN1251); }

/* -------------------------------------------------------------------------
 * Action: Save – write to the tab's existing file path/encoding with no
 * ASL requester, if it has one (loaded from disk or already saved once).
 * Untitled tabs (":n:N", ":About EmojiGear", ...) have no real path yet,
 * so this falls back to the "Save As UTF-8..." requester instead.
 * -------------------------------------------------------------------------*/
BOOL Action_FileSave(struct App *ctx)
{
    const char *ctxPath;
    char       *pathCopy;
    BOOL        ok;
    int         idx;

    if (!ctx || !ctx->textEditorObj) return FALSE;

    idx     = ctx->tabCurrentIndex;
    ctxPath = ctx->tabContextNames[idx];

    if (!ctxPath || !ctxPath[0] || ctxPath[0] == ':')
        return Action_FileSaveUTF8(ctx);

    /* Own copy: EgTabs_RenameCurrentTab() below frees/replaces
     * ctx->tabContextNames[idx], so the path handed to the save helpers
     * must not alias that pointer. */
    pathCopy = (char *)AllocVec((ULONG)strlen(ctxPath) + 1, MEMF_ANY);
    if (!pathCopy) return FALSE;
    strcpy(pathCopy, ctxPath);

    if (EgEnc_IsLegacy(ctx->tabEncoding[idx]))
        ok = save_encoded_to_path(ctx, pathCopy, ctx->tabEncoding[idx]);
    else
        ok = save_utf8_to_path(ctx, pathCopy);

    FreeVec(pathCopy);
    return ok;
}

/* -------------------------------------------------------------------------
 * Action: Save All - saves every tab that both has a real on-disk path and
 * is currently modified (the same tabs showing a "*" in the tab bar; see
 * app->tabModified[] / EgTabs_SyncModified()). Untitled tabs are skipped
 * outright (nothing to save them "as", same as Action_FileSave would fall
 * back to a requester for a single one - doing that N times unattended
 * here would be more surprising than useful).
 *
 * Each tab is saved via Action_FileSave() after switching to it (the editor
 * gadget only holds the *active* context's text - a background tab's
 * content lives in its own stash inside UniTextEditor until switched to),
 * then the originally active tab is restored. A single summary status
 * message replaces whatever per-file "Saved: ..." messages flashed by
 * during the loop.
 * -------------------------------------------------------------------------*/
BOOL Action_FileSaveAll(struct App *ctx)
{
    int  originalIdx, i;
    int  attempted = 0, saved = 0;

    if (!ctx || !ctx->textEditorObj) return FALSE;

    originalIdx = ctx->tabCurrentIndex;

    for (i = 0; i < ctx->tabCount; i++) {
        const char *key = ctx->tabContextNames[i];
        if (!key || !key[0] || key[0] == ':') continue; /* untitled: nothing to save to */
        if (!ctx->tabModified[i]) continue;              /* unmodified: nothing to do */

        if (i != ctx->tabCurrentIndex)
            EgTabs_SwitchTo(i);

        attempted++;
        if (Action_FileSave(ctx)) saved++;
    }

    if (ctx->tabCurrentIndex != originalIdx)
        EgTabs_SwitchTo(originalIdx);

    if (attempted == 0) {
        SetTransientStatusBarMessage(LOC(MSG_STATUS_SAVE_ALL_NONE));
    } else {
        char msg[80];
        snprintf(msg, sizeof(msg), LOC(MSG_STATUS_SAVE_ALL_DONE), (long)saved, (long)attempted);
        SetTransientStatusBarMessage(msg);
    }

    return (saved == attempted);
}

/* =========================================================================
 * Edit actions
 * =========================================================================
 */

/* get UniTextEditor that should receive the edition */
Object *GetActiveUTEDEditor()
{
    if(!app) return NULL;
    /* may be the seach or replace editor, if open */
    if(app->searchBox.window && (app->searchBox.window->Flags & WFLG_WINDOWACTIVE) !=0)
    {
        if( app->searchBox.searchEditor &&
        (((struct Gadget *)app->searchBox.searchEditor)->Activation & GACT_ACTIVEGADGET) != 0)
        {
            return app->searchBox.searchEditor;
        }
        if( app->searchBox.replaceEditor &&
        (((struct Gadget *)app->searchBox.replaceEditor)->Activation & GACT_ACTIVEGADGET) != 0)
        {
            return app->searchBox.replaceEditor;
        }
    }
    /* in emojibox case MainWindow dosnt even need activation */
    if(CurrentMainWindow /*&& (CurrentMainWindow->Flags & WFLG_WINDOWACTIVE) !=0*/)
    {
        return app->textEditorObj;
    }
    return NULL;
}

BOOL Action_EditCut(struct App *ctx)
{
    Object *editor = GetActiveUTEDEditor();
    if (!ctx || !editor) return FALSE;

    /* UTED_ApplyCut copies the selection to the clipboard and deletes it
     * atomically inside the gadget.  No-op if nothing is selected. */
    if (editor == app->textEditorObj) {
        SetGdAttrs(editor, UTED_ApplyCut, TRUE, TAG_END);
    } else if (app->searchBox.window) {
        SetGadgetAttrs(editor, app->searchBox.window, NULL,
            UTED_ApplyCut, TRUE, TAG_END);
    }
    UpdateStatusBar();
    return TRUE;
}

BOOL Action_EditCopy(struct App *ctx)
{
    Object *editor = GetActiveUTEDEditor();
    if (!ctx || !editor) return FALSE;
    /* UTED_ApplyCopy reads the selection and writes UTF-8 to the clipboard.
     * No rendering needed so SetAttrs (no window) is sufficient. */
    SetAttrs((Object *)editor, UTED_ApplyCopy, TRUE, TAG_END);
    return TRUE;
}

/* Copy the selection converted to a legacy encoding (EG_ENC_xxx).
 * Characters not in the encoding become \xNN, as when saving. */
static BOOL copy_encoded(struct App *ctx, int encoding)
{
    Object *editor = GetActiveUTEDEditor();
    char      *selText = NULL;
    char      *conv;
    ULONG      convLen = 0;
    BOOL       ok;

    if (!ctx || !editor) return FALSE;

    GetAttr(UTED_GetSelectedText, editor, (ULONG *)&selText);
    if (!selText) return FALSE;

    conv = utf8_to_legacy(selText, (ULONG)strlen(selText), encoding, &convLen);
    FreeVec(selText);
    if (!conv) return FALSE;

    ok = clipboard_write(conv, convLen);
    FreeVec(conv);
    return ok;
}

BOOL Action_EditCopyLatin1(struct App *ctx)    { return copy_encoded(ctx, EG_ENC_LATIN1); }
BOOL Action_EditCopyLatin2(struct App *ctx)    { return copy_encoded(ctx, EG_ENC_LATIN2); }
BOOL Action_EditCopyGreek(struct App *ctx)     { return copy_encoded(ctx, EG_ENC_GREEK); }
BOOL Action_EditCopyTurkish(struct App *ctx)   { return copy_encoded(ctx, EG_ENC_TURKISH); }
BOOL Action_EditCopyAmiga1251(struct App *ctx) { return copy_encoded(ctx, EG_ENC_AMIGA1251); }
BOOL Action_EditCopyWin1251(struct App *ctx)   { return copy_encoded(ctx, EG_ENC_WIN1251); }

BOOL Action_EditPaste(struct App *ctx)
{
    Object *editor = GetActiveUTEDEditor();
    if (!ctx || !editor) return FALSE;
    /* UTED_ApplyPaste reads clipboard, inserts at cursor and redraws.
     * SetGadgetAttrs/SetGdAttrs provides GadgetInfo so the gadget's
     * redraw runs immediately in the correct task context. */
    if (editor == app->textEditorObj) {
        SetGdAttrs(editor, UTED_ApplyPaste, TRUE, TAG_END);
    } else if (app->searchBox.window) {
        SetGadgetAttrs(editor, app->searchBox.window, NULL,
            UTED_ApplyPaste, TRUE, TAG_END);
    }
    UpdateStatusBar();
    return TRUE;
}

/* Paste the clipboard text read as a legacy encoding (EG_ENC_xxx). */
static BOOL paste_encoded(struct App *ctx, int encoding)
{
    Object *editor = GetActiveUTEDEditor();
    char      *raw;
    char      *utf8;

    if (!ctx || !editor) return FALSE;

    raw = clipboard_read();
    if (!raw) return FALSE;

    utf8 = convert_to_utf8(raw, (LONG)strlen(raw), encoding);
    FreeVec(raw);
    if (!utf8) return FALSE;

    if (editor == app->textEditorObj) {
        SetGdAttrs(editor, UTED_InsertText, (ULONG)utf8, TAG_END);
    } else if (app->searchBox.window) {
        /* those for the search box */
        SetGadgetAttrs(editor, app->searchBox.window, NULL,
                       UTED_InsertText, (ULONG)utf8, TAG_END);
    }
    FreeVec(utf8);
    UpdateStatusBar();
    return TRUE;
}

BOOL Action_EditPasteLatin1(struct App *ctx)    { return paste_encoded(ctx, EG_ENC_LATIN1); }
BOOL Action_EditPasteLatin2(struct App *ctx)    { return paste_encoded(ctx, EG_ENC_LATIN2); }
BOOL Action_EditPasteGreek(struct App *ctx)     { return paste_encoded(ctx, EG_ENC_GREEK); }
BOOL Action_EditPasteTurkish(struct App *ctx)   { return paste_encoded(ctx, EG_ENC_TURKISH); }
BOOL Action_EditPasteAmiga1251(struct App *ctx) { return paste_encoded(ctx, EG_ENC_AMIGA1251); }
BOOL Action_EditPasteWin1251(struct App *ctx)   { return paste_encoded(ctx, EG_ENC_WIN1251); }

BOOL Action_EditUndo(struct App *ctx)
{
    if (!ctx || !ctx->textEditorObj) return FALSE;
    SetGdAttrs(ctx->textEditorObj, UTED_Undo, 0UL, TAG_END);
    UpdateStatusBar();
    return TRUE;
}

BOOL Action_EditRedo(struct App *ctx)
{
    if (!ctx || !ctx->textEditorObj) return FALSE;
    SetGdAttrs(ctx->textEditorObj, UTED_Redo, 0UL, TAG_END);
    UpdateStatusBar();
    return TRUE;
}

BOOL Action_EditOpenEmojiBox(struct App *ctx)
{
    if (!ctx || !ctx->textEditorObj) return FALSE;


    OpenEmojiBoxWindow();
    return TRUE;
}

BOOL Action_EditEmojiSearch(struct App *ctx)
{
    if (!ctx) return FALSE;
    EgEmojiSearch_Activate(&ctx->emojiSearch);
    return TRUE;
}



/* this one just open the window, real Find operation is Action_NavFindNext() */
BOOL Action_NavFindOpen(struct App *ctx)
{

    OpenSearchBox();

    return TRUE;
}

const char *EgSearchBox_GetUTF8SearchString(EgSearchBox *sb);
const char *EgSearchBox_GetUTF8ReplaceString(EgSearchBox *sb);
int EgSearchBox_GetCaseSensitive(EgSearchBox *sb);

BOOL Action_NavFindNext(struct App *ctx)
{
    const char *searchString;
    char *searchStringCopy;
    ULONG searchIsCaseSensitive;
    ULONG lineBefore, colBefore, lineAfter, colAfter;

    if (!ctx || !ctx->textEditorObj) return FALSE;
    searchString = EgSearchBox_GetUTF8SearchString(&app->searchBox);
    if (!searchString || *searchString == 0) return TRUE;
    searchStringCopy = AllocVec(strlen(searchString) + 1, MEMF_ANY);
    if (!searchStringCopy) return FALSE;
    strcpy(searchStringCopy, searchString);
    searchString = searchStringCopy;

    searchIsCaseSensitive = EgSearchBox_GetCaseSensitive(&app->searchBox);
    SetGdAttrs(ctx->textEditorObj,
        UTED_SearchCaseSensitive, searchIsCaseSensitive, TAG_END);

    GetAttr(UTED_CursorLine, ctx->textEditorObj, &lineBefore);
    GetAttr(UTED_CursorColumn, ctx->textEditorObj, &colBefore);

    SetGdAttrs(ctx->textEditorObj, UTED_SearchNext, (ULONG)searchString, TAG_END);

    GetAttr(UTED_CursorLine, ctx->textEditorObj, &lineAfter);
    GetAttr(UTED_CursorColumn, ctx->textEditorObj, &colAfter);

    if (lineAfter == lineBefore && colAfter == colBefore) {
        /* Not found forward — wrap to start of document and try again */
        SetGdAttrs(ctx->textEditorObj,
            UTED_CursorLine, 0UL,
            UTED_CursorColumn, 0UL,
            TAG_END);
        GetAttr(UTED_CursorLine, ctx->textEditorObj, &lineBefore);
        GetAttr(UTED_CursorColumn, ctx->textEditorObj, &colBefore);
        SetGdAttrs(ctx->textEditorObj, UTED_SearchNext, (ULONG)searchString, TAG_END);
        GetAttr(UTED_CursorLine, ctx->textEditorObj, &lineAfter);
        GetAttr(UTED_CursorColumn, ctx->textEditorObj, &colAfter);
        if (lineAfter == lineBefore && colAfter == colBefore) {
            //DisplayBeep(CurrentMainScreen); /* not found anywhere */
            UpdateStatusBar();
            FreeVec(searchStringCopy);
            return TRUE;
        }
    }

    SetGdAttrs(ctx->textEditorObj,
        UTED_ScrollTo, lineAfter,
        UTED_ScrollToCenter, TRUE,
        TAG_END);
    SyncVScroller();
    UpdateStatusBar();
    FreeVec(searchStringCopy);
    return TRUE;
}

BOOL Action_NavFindPrev(struct App *ctx)
{
    const char *searchString;
    char *searchStringCopy;
    ULONG searchIsCaseSensitive;
    ULONG lineBefore, colBefore, lineAfter, colAfter;
    ULONG lineCount;

    if (!ctx || !ctx->textEditorObj) return FALSE;
    searchString = EgSearchBox_GetUTF8SearchString(&app->searchBox);
    if (!searchString || *searchString == 0) return TRUE;
    searchStringCopy = AllocVec(strlen(searchString) + 1, MEMF_ANY);
    if (!searchStringCopy) return FALSE;
    strcpy(searchStringCopy, searchString);
    searchString = searchStringCopy;

    searchIsCaseSensitive = EgSearchBox_GetCaseSensitive(&app->searchBox);
    SetGdAttrs(ctx->textEditorObj,
        UTED_SearchCaseSensitive, searchIsCaseSensitive, TAG_END);

    GetAttr(UTED_CursorLine, ctx->textEditorObj, &lineBefore);
    GetAttr(UTED_CursorColumn, ctx->textEditorObj, &colBefore);

    SetGdAttrs(ctx->textEditorObj, UTED_SearchPrevious, (ULONG)searchString, TAG_END);

    GetAttr(UTED_CursorLine, ctx->textEditorObj, &lineAfter);
    GetAttr(UTED_CursorColumn, ctx->textEditorObj, &colAfter);

    if (lineAfter == lineBefore && colAfter == colBefore) {
        /* Not found backward — wrap to end of document and try again */
        lineCount = 0;
        GetAttr(UTED_LineCount, ctx->textEditorObj, &lineCount);
        if (lineCount > 0) lineCount--;
        SetGdAttrs(ctx->textEditorObj,
            UTED_CursorLine, lineCount,
            UTED_CursorColumn, 999999UL,
            TAG_END);
        GetAttr(UTED_CursorLine, ctx->textEditorObj, &lineBefore);
        GetAttr(UTED_CursorColumn, ctx->textEditorObj, &colBefore);
        SetGdAttrs(ctx->textEditorObj, UTED_SearchPrevious, (ULONG)searchString, TAG_END);
        GetAttr(UTED_CursorLine, ctx->textEditorObj, &lineAfter);
        GetAttr(UTED_CursorColumn, ctx->textEditorObj, &colAfter);
        if (lineAfter == lineBefore && colAfter == colBefore) {
            //DisplayBeep(CurrentMainScreen); /* not found anywhere */
            UpdateStatusBar();
            FreeVec(searchStringCopy);
            return TRUE;
        }
    }

    SetGdAttrs(ctx->textEditorObj,
        UTED_ScrollTo, lineAfter,
        UTED_ScrollToCenter, TRUE,
        TAG_END);
    SyncVScroller();
    UpdateStatusBar();
    FreeVec(searchStringCopy);
    return TRUE;
}

BOOL Action_NavReplace(struct App *ctx)
{
    const char *searchString, *replaceString;
    char *searchStringCopy, *replaceStringCopy;
    ULONG searchIsCaseSensitive;
    ULONG lineBefore, colBefore, lineAfter, colAfter;

    if (!ctx || !ctx->textEditorObj) return FALSE;
    searchString = EgSearchBox_GetUTF8SearchString(&app->searchBox);
    if (!searchString || *searchString == 0) return TRUE;
    replaceString = EgSearchBox_GetUTF8ReplaceString(&app->searchBox);
    if (!replaceString) replaceString = "";

    searchStringCopy = AllocVec(strlen(searchString) + 1, MEMF_ANY);
    if (!searchStringCopy) return FALSE;
    strcpy(searchStringCopy, searchString);
    searchString = searchStringCopy;

    replaceStringCopy = AllocVec(strlen(replaceString) + 1, MEMF_ANY);
    if (!replaceStringCopy) { FreeVec(searchStringCopy); return FALSE; }
    strcpy(replaceStringCopy, replaceString);
    replaceString = replaceStringCopy;

    searchIsCaseSensitive = EgSearchBox_GetCaseSensitive(&app->searchBox);
    SetGdAttrs(ctx->textEditorObj,
        UTED_SearchCaseSensitive, searchIsCaseSensitive, TAG_END);

    /* Replace the currently highlighted match (no-op if none pending) */
    SetGdAttrs(ctx->textEditorObj, UTED_ReplaceString, (ULONG)replaceString, TAG_END);

    /* Find the next occurrence */
    GetAttr(UTED_CursorLine, ctx->textEditorObj, &lineBefore);
    GetAttr(UTED_CursorColumn, ctx->textEditorObj, &colBefore);

    SetGdAttrs(ctx->textEditorObj, UTED_SearchNext, (ULONG)searchString, TAG_END);

    GetAttr(UTED_CursorLine, ctx->textEditorObj, &lineAfter);
    GetAttr(UTED_CursorColumn, ctx->textEditorObj, &colAfter);

    if (lineAfter == lineBefore && colAfter == colBefore) {
        DisplayBeep(CurrentMainScreen);
    } else {
        SetGdAttrs(ctx->textEditorObj,
            UTED_ScrollTo, lineAfter,
            UTED_ScrollToCenter, TRUE,
            TAG_END);
        SyncVScroller();
    }
    UpdateStatusBar();
    FreeVec(searchStringCopy);
    FreeVec(replaceStringCopy);
    return TRUE;

}

BOOL Action_NavReplaceAll(struct App *ctx)
{
    const char *searchString, *replaceString;
    char *searchStringCopy, *replaceStringCopy;
    ULONG replaceCount = 0;
    ULONG searchIsCaseSensitive;
    ULONG lineBefore, colBefore, lineAfter, colAfter;

    if (!ctx || !ctx->textEditorObj) return FALSE;
    searchString = EgSearchBox_GetUTF8SearchString(&app->searchBox);
    if (!searchString || *searchString == 0) return TRUE;
    replaceString = EgSearchBox_GetUTF8ReplaceString(&app->searchBox);
    if (!replaceString) replaceString = "";

    searchStringCopy = AllocVec(strlen(searchString) + 1, MEMF_ANY);
    if (!searchStringCopy) return FALSE;
    strcpy(searchStringCopy, searchString);
    searchString = searchStringCopy;

    replaceStringCopy = AllocVec(strlen(replaceString) + 1, MEMF_ANY);
    if (!replaceStringCopy) { FreeVec(searchStringCopy); return FALSE; }
    strcpy(replaceStringCopy, replaceString);
    replaceString = replaceStringCopy;

    searchIsCaseSensitive = EgSearchBox_GetCaseSensitive(&app->searchBox);
    SetGdAttrs(ctx->textEditorObj,
        UTED_SearchCaseSensitive, searchIsCaseSensitive, TAG_END);

    /* Start from the beginning of the document */
    SetGdAttrs(ctx->textEditorObj,
        UTED_CursorLine, 0UL,
        UTED_CursorColumn, 0UL,
        TAG_END);

    while (replaceCount < 100000UL) {
        GetAttr(UTED_CursorLine, ctx->textEditorObj, &lineBefore);
        GetAttr(UTED_CursorColumn, ctx->textEditorObj, &colBefore);

        SetGdAttrs(ctx->textEditorObj, UTED_SearchNext, (ULONG)searchString, TAG_END);

        GetAttr(UTED_CursorLine, ctx->textEditorObj, &lineAfter);
        GetAttr(UTED_CursorColumn, ctx->textEditorObj, &colAfter);

        if (lineAfter == lineBefore && colAfter == colBefore)
            break; /* no more occurrences */

        SetGdAttrs(ctx->textEditorObj, UTED_ReplaceString, (ULONG)replaceString, TAG_END);
        replaceCount++;
    }

    if (replaceCount > 0) {
        GetAttr(UTED_CursorLine, ctx->textEditorObj, &lineAfter);
        SetGdAttrs(ctx->textEditorObj,
            UTED_ScrollTo, lineAfter,
            UTED_ScrollToCenter, TRUE,
            TAG_END);
        SyncVScroller();
        SyncHScroller();
        UpdateStatusBar();
    } else {
        DisplayBeep(CurrentMainScreen);
    }
    FreeVec(searchStringCopy);
    FreeVec(replaceStringCopy);
    return TRUE;
}

BOOL Action_NavGotoLine(struct App *ctx)
{
    ULONG lineCount = 0;
    ULONG returnCode = 0;
    ULONG number = 0;
    Object *req;
    char bodyBuf[80];
    char gadBuf[64];
    LONG line0;

    if (!ctx || !ctx->textEditorObj) return FALSE;
    if (!CurrentMainWindow) return FALSE;

    GetAttr(UTED_LineCount, ctx->textEditorObj, &lineCount);
    if (lineCount == 0) lineCount = 1;

    snprintf(bodyBuf,79, LOC(MSG_GOTOL_PROMPT), (unsigned long)lineCount);
    snprintf(gadBuf,63,  "%s|%s", LOC(MSG_GOTOL_OK), LOC(MSG_GOTOL_CANCEL));

    if(!app->gotoLineRequester)
    {

        app->gotoLineRequester = NewObject(REQUESTER_GetClass(), NULL,
            REQ_Type,      (ULONG)REQTYPE_INTEGER,
            REQ_TitleText, (ULONG)LOC(MSG_GOTOL_TITLE),
            REQ_BodyText,  (ULONG)bodyBuf,
            REQ_GadgetText,(ULONG)gadBuf,
            // REQI_Minimum,  1L,
            // REQI_Maximum,  (LONG)lineCount,
            // REQI_Number,   1L,
            TAG_END);
    }
    if (!app->gotoLineRequester) return FALSE;

    GetAttr(UTED_CursorLine,app->textEditorObj,(ULONG*)&line0);
    number = line0 +1;

    SetAttrs(app->gotoLineRequester,
        REQI_Minimum,  1L,
        REQI_Maximum,  (LONG)lineCount,
        REQI_Number,number,
        TAG_END);

    OpenRequester(app->gotoLineRequester, CurrentMainWindow);

    GetAttr(REQ_ReturnCode, app->gotoLineRequester, &returnCode);
    if (returnCode) {

        GetAttr(REQI_Number, app->gotoLineRequester, &number);
        if (number < 1)         number = 1;
        if (number > lineCount) number = lineCount;
        line0 = (LONG)number - 1; /* 0-based */
        SetGdAttrs(ctx->textEditorObj,
            UTED_CursorLine, (ULONG)line0,
            UTED_CursorColumn, 0UL,
            UTED_ScrollTo,   (ULONG)line0,
            TAG_DONE);
    }

    return (BOOL)(returnCode != 0);
}

BOOL Action_PrevText(struct App *ctx)
{
    if(ctx->tabCount<=1) return TRUE;
    EgTabs_SwitchTo((ctx->tabCurrentIndex - 1 +
                   ctx->tabCount) % ctx->tabCount);
    return TRUE;
}
BOOL Action_NextText(struct App *ctx)
{
    if(ctx->tabCount<=1) return TRUE;
    EgTabs_SwitchTo((app->tabCurrentIndex + 1) % app->tabCount);
    return TRUE;
}

BOOL Action_SettingsWindow(struct App *ctx)
{
    if (!ctx || !ctx->textEditorObj) return FALSE;

    EgSettingsView_Open(&app->settingsView);

    return TRUE;
}

BOOL Action_FontsWindow(struct App *ctx)
{
    if (!ctx) return FALSE;

    EgFontsView_Open(&app->fontsView);

    return TRUE;
}
BOOL Action_SettingWordWrap(struct App *ctx)
{
    struct MenuItem *item;
    BOOL newWrap;

    if (!ctx || !ctx->textEditorObj) return FALSE;

    /* MENUTOGGLE has already flipped the CHECKED bit; read the new state. */
    item    = EgMenu_FindItemByActionID(&ctx->mainwindow.menu, ACTION_SETTINGS_WORDWRAP);
    newWrap = item ? ((item->Flags & CHECKED) != 0) : FALSE;

    app->appSettings.wordWrap = newWrap ? 1 : 0;

    SetGadgetAttrs((struct Gadget *)ctx->textEditorObj,
        CurrentMainWindow, NULL,
        UTED_WordWrap, (ULONG)newWrap,
        TAG_END);
    if (CurrentMainWindow)
        RefreshGList(ctx->textEditorObj, CurrentMainWindow, NULL, 1);
    SyncVScroller();
    SyncHScroller();
    UpdateStatusBar();
    return TRUE;
}
BOOL Action_SettingForceMonospace(struct App *ctx)
{
    struct MenuItem *item;
    if (!ctx || !ctx->textEditorObj) return FALSE;

    /* MENUTOGGLE has already flipped the CHECKED bit; read the new state. */
    item = EgMenu_FindItemByActionID(&ctx->mainwindow.menu, ACTION_SETTINGS_FORCEMONOSPACE);
    app->appSettings.monospace = (item && (item->Flags & CHECKED)) ? 1 : 0;

    UpdateEditorFontsFromSettings();
    if (CurrentMainWindow)
        RefreshGList(ctx->textEditorObj, CurrentMainWindow, NULL, 1);
    SyncVScroller();
    SyncHScroller();
    return TRUE;
}
BOOL Action_SettingApplyAnsi(struct App *ctx)
{
    struct MenuItem *item;
    BOOL newVal;
    if (!ctx || !ctx->textEditorObj) return FALSE;

    /* MENUTOGGLE has already flipped the CHECKED bit; read the new state. */
    item   = EgMenu_FindItemByActionID(&ctx->mainwindow.menu, ACTION_SETTINGS_APPLYANSI);
    newVal = (item && (item->Flags & CHECKED)) ? TRUE : FALSE;
    ctx->appSettings.applyAnsi = newVal ? 1 : 0;

    SetGadgetAttrs((struct Gadget *)ctx->textEditorObj,
        CurrentMainWindow, NULL,
        UTED_ApplyAnsiEscapes, (ULONG)newVal,
        TAG_END);
    if (CurrentMainWindow)
        RefreshGList(ctx->textEditorObj, CurrentMainWindow, NULL, 1);
    SyncVScroller();
    SyncHScroller();
    return TRUE;
}
BOOL Action_SettingDisplayUnicodeInfo(struct App *ctx)
{
    struct MenuItem *item;
    if (!ctx) return FALSE;

    /* MENUTOGGLE has already flipped the CHECKED bit; read the new state. */
    item = EgMenu_FindItemByActionID(&ctx->mainwindow.menu, ACTION_SETTINGS_DISPLAYUNICODEINFO);
    ctx->appSettings.displayUnicodeInfo = (item && (item->Flags & CHECKED)) ? 1 : 0;

    UpdateStatusBar();
    return TRUE;
}
/*old, kept for archive
BOOL Action_SettingAnsiUnixColors(struct App *ctx)
{
    struct MenuItem *item;
    BOOL newVal;
    if (!ctx || !ctx->textEditorObj) return FALSE;

    item   = EgMenu_FindItemByActionID(&ctx->mainwindow.menu, ACTION_SETTINGS_ANSI_UNIX_COLORS);
    newVal = (item && (item->Flags & CHECKED)) ? TRUE : FALSE;
    ctx->appSettings.ansiUnixColors = newVal ? 1 : 0;

    SetGadgetAttrs((struct Gadget *)ctx->textEditorObj,
        CurrentMainWindow, NULL,
        UTED_AnsiUnixColors, (ULONG)newVal,
        TAG_END);
    if (CurrentMainWindow)
        RefreshGList(ctx->textEditorObj, CurrentMainWindow, NULL, 1);
    SyncVScroller();
    SyncHScroller();
    return TRUE;
}
*/
const int fontSizeTable[]      = { 8, 12, 16, 20, 24, 28, 32,36 };
const int fontSizeTableCount   = (int)(sizeof(fontSizeTable)/sizeof(fontSizeTable[0]));

BOOL Action_SettingsFontSizePlus(struct App *ctx)
{
    if (!ctx || !ctx->textEditorObj) return FALSE;
    if (ctx->appSettings.currentFontSizeIndex >= fontSizeTableCount - 1) return FALSE;
    ctx->appSettings.currentFontSizeIndex++;
    SetGdAttrs(ctx->textEditorObj, UTED_PointSize, (ULONG)fontSizeTable[ctx->appSettings.currentFontSizeIndex], TAG_END);
    SyncVScroller();
    SyncHScroller();
    return TRUE;
}

BOOL Action_SettingsFontSizeMinus(struct App *ctx)
{
    if (!ctx || !ctx->textEditorObj) return FALSE;
    if (ctx->appSettings.currentFontSizeIndex <= 0) return FALSE;
    ctx->appSettings.currentFontSizeIndex--;
    SetGdAttrs(ctx->textEditorObj, UTED_PointSize, (ULONG)fontSizeTable[ctx->appSettings.currentFontSizeIndex], TAG_END);
    SyncVScroller();
    SyncHScroller();
    return TRUE;
}

// BOOL Action_SettingsSwitchFullScreen(struct App *ctx)
// {
//     if (!ctx || !ctx->textEditorObj) return FALSE;

//     BMainWindow_Toggle(&app->mainwindow,app->window_obj,&app->appSettings);

//     return TRUE;
// }

