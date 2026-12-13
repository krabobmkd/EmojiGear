/*
 * mmgfontsview.h – MUImojiGear Font Settings window.
 *
 * Layout:
 *   Fonts group (framed, vertical):
 *     Primary Font:    [editable string................] [...] [X]
 *     Fallback 1:      [editable string................] [...] [X]
 *     Fallback 2:      [editable string................] [...] [X]
 *     Emoji Font:      [editable string................] [...] [X]
 *   Presets group (framed, horizontal):
 *     [Low-end (2 colors)]  [High Quality]  [High Monospace]
 *
 * No antialias checkbox (handled via Settings menu).
 * No emoji quality flag (not set by presets either).
 *
 * Font slot indices: 0=primary, 1=fallback1, 2=fallback2, 3=emoji.
 */

#ifndef MMGFONTSVIEW_H
#define MMGFONTSVIEW_H

#include <exec/types.h>
#include <intuition/classusr.h>

/* =========================================================================
 * MUI Application ReturnID values owned by this module
 * =========================================================================
 */
#define RID_FONTS_WIN          65   /* toggle open/close from Settings menu  */
#define RID_FONTS_BROWSE_BASE  66   /* 66-69: browse "..." for 4 font slots  */
#define RID_FONTS_CLEAR_BASE   70   /* 70-73: clear "X"  for 4 font slots    */
#define RID_FONTS_PRESET_BASE  74   /* 74-76: 3 preset buttons               */
#define RID_FONTS_STR_BASE     77   /* 77-80: string acknowledge (4 slots)   */
#define MMG_FONTS_SLOTS         4
#define MMG_FONTS_PRESETS       3

/* =========================================================================
 * Public API
 * =========================================================================
 */

/* Build the MUIC_Window; call BEFORE MUI Application creation.
 * Stores the result in app->fontViewWinObj and returns it. */
Object *MmgFontsView_BuildWindow(void);

/* Wire notifications; call AFTER app->appObj is created. */
void MmgFontsView_Init(void);

/* Free internal class/state; call AFTER MUI_DisposeObject(appObj). */
void MmgFontsView_Dispose(void);

void MmgFontsView_Open(void);
void MmgFontsView_Close(void);

/* Called from the event loop when the matching RID fires. */
void MmgFontsView_HandleBrowse(int slot);      /* "..." button */
void MmgFontsView_HandleClear(int slot);       /* "X"  button  */
void MmgFontsView_HandlePreset(int idx);       /* preset button */
void MmgFontsView_HandleStrEdit(int slot);     /* string acknowledge */

#endif /* MMGFONTSVIEW_H */
