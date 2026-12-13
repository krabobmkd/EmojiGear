/*
 * Egappwindow.h - Workbench AppWindow support: drag & drop file icons from
 * Workbench onto the main window to load them.
 *
 * Uses workbench.library's AddAppWindowA(), which turns an already-open
 * Intuition window into a valid drop target for icons dragged from a
 * Workbench window - a separate mechanism from WINDOW_AppPort (which
 * window.class already uses for the iconify/AppIcon feature). Kept on its
 * own dedicated MsgPort, like egnotify.c, specifically to avoid any
 * ambiguity with window.class's own AppPort message handling.
 */

#ifndef EGAPPWINDOW_H
#define EGAPPWINDOW_H

#include <exec/types.h>

/* Registers the main window (must already be open) as a Workbench
 * AppWindow. Call once, after the window is shown. Harmless no-op if
 * workbench.library isn't available (e.g. no Workbench running) or the
 * window isn't open - drag & drop is a nice-to-have, never required. */
void EgAppWindow_Init(void);

/* Unregisters the AppWindow and frees its port. Call once at shutdown. */
void EgAppWindow_Exit(void);

/* Signal mask to fold into the main event loop's Wait(). Returns 0 if not
 * currently registered. */
ULONG EgAppWindow_GetSignalMask(void);

/* Drain the AppWindow message port: for every icon dropped, resolve its
 * full path and load it with the normal UTF-8/auto-encoding loader (same
 * one used by the "Load UTF-8..." menu action), each as its own tab -
 * dropping several icons at once loads them all. Directories/volumes
 * (no filename component) are silently skipped. */
void EgAppWindow_HandleInput(void);

#endif /* EGAPPWINDOW_H */
