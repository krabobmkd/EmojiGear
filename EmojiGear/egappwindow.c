/*
 * Egappwindow.c - see egappwindow.h for the overview.
 */

#include <exec/types.h>
#include <exec/ports.h>
#include <dos/dos.h>
#include <workbench/workbench.h>
#include <workbench/startup.h>
#include <intuition/intuition.h>
#include <classes/window.h>

#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/wb.h>
#include <proto/window.h>

#include "emojigear.h"
#include "egaction.h"
#include "egmenu.h"
#include "boopsimainwindow.h"
#include "egappwindow.h"

extern struct Library *WorkbenchBase;

/* Arbitrary - this app only ever registers one AppWindow, so am_ID isn't
 * needed to tell several apart, but AddAppWindowA still wants a value. */
#define EGAPPWINDOW_ID 1

static struct MsgPort   *s_port      = NULL;
static struct AppWindow *s_appWindow = NULL;

void EgAppWindow_Init(void)
{
    struct Window *win = NULL;

    if (s_appWindow) return; /* already registered */
    if (!WorkbenchBase || !app || !app->window_obj) return;

    GetAttr(WINDOW_Window, app->window_obj, (ULONG *)&win);
    if (!win) return;

    if (!s_port) {
        s_port = CreateMsgPort();
        if (!s_port) return;
    }

    /* NULL if Workbench isn't running or under low memory - silently do
     * without drag & drop then, same "never required" spirit as EgNotify. */
    s_appWindow = AddAppWindowA((ULONG)EGAPPWINDOW_ID, 0, win, s_port, NULL);
}

void EgAppWindow_Exit(void)
{
    if (s_appWindow) {
        RemoveAppWindow(s_appWindow);
        s_appWindow = NULL;
    }
    if (s_port) {
        DeleteMsgPort(s_port);
        s_port = NULL;
    }
}

ULONG EgAppWindow_GetSignalMask(void)
{
    if (!s_port) return 0;
    return 1L << s_port->mp_SigBit;
}

/* Resolve one dropped icon to a full path and load it. wa_Lock is a lock on
 * the containing directory, owned by Workbench for the lifetime of this
 * AppMessage (valid until it's replied) - never UnLock() it ourselves. A
 * NULL or empty wa_Name means a drawer/volume was dropped rather than a
 * file; silently skipped. */
static void loadDroppedArg(const struct WBArg *arg)
{
    char pathBuf[512];

    if (!arg->wa_Lock || !arg->wa_Name || !arg->wa_Name[0]) return;

    if (!NameFromLock(arg->wa_Lock, pathBuf, sizeof(pathBuf))) return;
    if (!AddPart(pathBuf, (STRPTR)arg->wa_Name, sizeof(pathBuf))) return;

    {
        int encoding_used = 0;
        if (load_utf8_from_path(app, pathBuf, &encoding_used)) {
            AppSettings_AddRecentFile(&app->appSettings, pathBuf, encoding_used);
            EgMenu_Rebuild(&app->mainwindow.menu, CurrentMainScreen, CurrentMainWindow,
                           &app->appSettings);
        }
    }
}

void EgAppWindow_HandleInput(void)
{
    struct AppMessage *msg;

    if (!s_port) return;

    while ((msg = (struct AppMessage *)GetMsg(s_port)) != NULL) {
        if (msg->am_Type == AMTYPE_APPWINDOW) {
            LONG i;
            struct WBArg *arg = msg->am_ArgList;
            for (i = 0; i < msg->am_NumArgs; i++, arg++)
                loadDroppedArg(arg);
        }
        ReplyMsg((struct Message *)msg);
    }
}
