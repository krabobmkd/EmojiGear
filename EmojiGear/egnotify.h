/*
 * Egnotify.h - external file-change detection for Eg UTF-8 text editor.
 *
 * Wraps dos.library StartNotify()/EndNotify() so every tab backed by a real
 * file on disk gets its own watch.  When another program changes/saves that
 * file, the user is asked whether to reload it.
 */

#ifndef EGNOTIFY_H
#define EGNOTIFY_H

#include <exec/types.h>

/* Create the dedicated message port used for dos.library notifications.
 * Call once at startup, before the first EgNotify_Arm(). */
void EgNotify_Init(void);

/* Arm (or re-arm) the external-change watch for tab slot idx on 'path'.
 * Ends any watch already on that slot first, so it is always safe to call
 * again (e.g. after a reload).  No-op if path is NULL/empty, a synthetic
 * (':'-prefixed) tab key, or if the filesystem doesn't support notification -
 * per the AmigaDOS docs, no application should require it to function. */
void EgNotify_Arm(int idx, const char *path);

/* Tear down the watch on tab slot idx, if any is armed. Safe no-op otherwise. */
void EgNotify_End(int idx);

/* Tear down every armed watch (all tab slots) and forget them. */
void EgNotify_EndAll(void);

/* Signal mask to fold into the main event loop's Wait(). Returns 0 if the
 * notify port hasn't been created. */
ULONG EgNotify_GetSignalMask(void);

/* Drain the notification port: for each pending message, find the owning
 * tab and ask the user whether to reload it from disk. */
void EgNotify_HandleInput(void);

#endif /* EGNOTIFY_H */
