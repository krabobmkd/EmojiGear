/*
 * Egnotify.c - external file-change detection for Eg UTF-8 text editor.
 *
 * See egnotify.h for the overview. Implementation notes:
 *
 * - One struct NotifyRequest per tab slot (app->tabNotify[]), all sharing a
 *   single dedicated MsgPort (app->notifyPort) with NRF_SEND_MESSAGE. The
 *   NotifyMessage's nm_NReq pointer is compared against tabNotify[] to find
 *   which tab a given notification belongs to.
 * - NRF_WAIT_REPLY holds back further notifications about a file until we
 *   reply the previous one, so no explicit re-arm is needed after a "don't
 *   reload" answer - only after a reload (which goes through the normal
 *   load path, which itself re-arms).
 * - Every save action must EndNotify() the tab's old watch *before* writing
 *   the file and re-arm only *after* the write completes, otherwise the
 *   app would receive - and prompt about - its own save.
 */

#include <stdio.h>
#include <string.h>

#include <exec/types.h>
#include <exec/ports.h>
#include <dos/dos.h>
#include <dos/notify.h>
#include <intuition/intuition.h>

#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>

#include "emojigear.h"
#include "eglocale.h"
#include "boopsimainwindow.h"
#include "egaction.h"
#include "egnotify.h"

void EgNotify_Init(void)
{
    if (!app) return;
    if (!app->notifyPort)
        app->notifyPort = CreateMsgPort();
}

/* Free one armed NotifyRequest at slot idx, including its owned name copy. */
static void endNotifySlot(int idx)
{
    struct NotifyRequest *nr;

    if (!app || idx < 0 || idx >= EG_MAX_TABS) return;

    nr = app->tabNotify[idx];
    if (!nr) return;

    EndNotify(nr); /* safe even if StartNotify had failed; replies/removes any pending message */
    if (nr->nr_Name) FreeVec(nr->nr_Name);
    FreeVec(nr);
    app->tabNotify[idx] = NULL;
}

void EgNotify_End(int idx)
{
    endNotifySlot(idx);
}

void EgNotify_EndAll(void)
{
    int i;
    if (!app) return;
    for (i = 0; i < EG_MAX_TABS; i++)
        endNotifySlot(i);
}

void EgNotify_Arm(int idx, const char *path)
{
    struct NotifyRequest *nr;
    char *nameCopy;

    if (!app || idx < 0 || idx >= EG_MAX_TABS) return;

    /* A slot must never carry two live requests; re-arming on reload/save
     * is the normal path here, so always drop the old one first. */
    endNotifySlot(idx);

    /* Synthetic contexts (":n:N" new-file tabs, ":About EmojiGear") are not
     * real files on disk - nothing to watch. */
    if (!path || !path[0] || path[0] == ':' || !app->notifyPort)
        return;

    nr = (struct NotifyRequest *)AllocVec(sizeof(struct NotifyRequest), MEMF_CLEAR);
    if (!nr) return;

    nameCopy = (char *)AllocVec((ULONG)strlen(path) + 1, MEMF_ANY);
    if (!nameCopy) { FreeVec(nr); return; }
    strcpy(nameCopy, path);

    nr->nr_Name  = (UBYTE *)nameCopy;
    nr->nr_Flags = NRF_SEND_MESSAGE | NRF_WAIT_REPLY;
    nr->nr_stuff.nr_Msg.nr_Port = app->notifyPort;
    nr->nr_UserData = (ULONG)idx;

    /* Not every filesystem supports notification (network filesystems in
     * particular); the AmigaDOS docs are explicit that no application
     * should require it, so a StartNotify() failure is silently ignored. */
    if (StartNotify(nr)) {
        app->tabNotify[idx] = nr;
    } else {
        FreeVec(nameCopy);
        FreeVec(nr);
    }
}

ULONG EgNotify_GetSignalMask(void)
{
    if (!app || !app->notifyPort) return 0;
    return 1L << app->notifyPort->mp_SigBit;
}

/* Reload tab idx's content from disk using the encoding it was last loaded
 * or saved with, switching to it first if it isn't the visible tab.
 * Reuses the normal load path, which re-arms the watch on success. */
static void reloadTabFromDisk(int idx)
{
    char *path;

    if (!app || idx < 0 || idx >= app->tabCount) return;
    path = app->tabContextNames[idx];
    if (!path || !path[0] || path[0] == ':') return;

    if (idx != app->tabCurrentIndex)
        EgTabs_SwitchTo(idx);

    if (app->tabEncoding[idx] == 0)
        load_utf8_from_path(app, path, NULL);
    else
        load_encoded_from_path(app, path, app->tabEncoding[idx]);
}

/* Ask the user whether to reload tab idx after its file changed on disk. */
static void askReload(int idx)
{
    struct EasyStruct es;
    ULONG argArray[1];
    LONG  choice;
    char *path;

    if (!app || idx < 0 || idx >= app->tabCount) return;
    path = app->tabContextNames[idx];
    if (!path || !path[0] || path[0] == ':') return;

    argArray[0] = (ULONG)path;

    es.es_StructSize   = sizeof(struct EasyStruct);
    es.es_Flags        = 0;
    es.es_Title        = (UBYTE *)LOC(MSG_FILE_EXTERNAL_CHANGE_TITLE);
    es.es_TextFormat   = (UBYTE *)LOC(MSG_FILE_EXTERNAL_CHANGE_BODY);
    es.es_GadgetFormat = (UBYTE *)LOC(MSG_FILE_EXTERNAL_CHANGE_GADGETS);

    choice = EasyRequestArgs(CurrentMainWindow, &es, NULL, argArray);
    if (choice == 1) /* "Reload" is the leftmost of 2 gadgets -> id 1 */
        reloadTabFromDisk(idx);
}

void EgNotify_HandleInput(void)
{
    struct NotifyMessage *nm;

    if (!app || !app->notifyPort) return;

    while ((nm = (struct NotifyMessage *)GetMsg(app->notifyPort)) != NULL) {
        int idx = -1, i;

        for (i = 0; i < app->tabCount; i++) {
            if (app->tabNotify[i] == nm->nm_NReq) { idx = i; break; }
        }

        /* Reply first: askReload() may pump a blocking requester, and
         * NRF_WAIT_REPLY means the filesystem won't send further
         * notifications about this file until we do. Replying up front
         * lets a rapid second external change queue up normally instead of
         * being silently held back for the whole duration of the dialog. */
        ReplyMsg((struct Message *)nm);

        if (idx >= 0)
            askReload(idx);
    }
}
