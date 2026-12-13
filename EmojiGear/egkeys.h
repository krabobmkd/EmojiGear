#ifndef EGKEYS_H
#define EGKEYS_H
/*
 * egkeys.h - same keyboard events from window.class on OS3.9 and OS3.2.
 *
 * Three things are different in window.class 45 (OS3.9):
 *  - no WINDOW_Qualifier attribute (V47).
 *  - with IDCMP_VANILLAKEY, a character key gives WMHI_RAWKEY when pressed
 *    and WMHI_VANILLAKEY when *released*: no repeat, and the qualifiers of
 *    the wrong moment. V47 gives WMHI_VANILLAKEY when pressed.
 *  - so there, we don't ask for IDCMP_VANILLAKEY, and an IDCMP hook does what
 *    V47 does.
 * On OS3.2 nothing is changed: no hook, window.class does everything.
 */
#include <exec/types.h>
#include <intuition/classusr.h>

/* TRUE before OS3.2. IntuitionBase must be open. */
BOOL  EgKeys_IsOldOS(void);

/* For NewObject() of a window that reads keys:
 *    WA_IDCMP, IDCMP_xxx | IDCMP_RAWKEY | EGKEYS_VANILLA_IDCMP,
 *    EGKEYS_WINDOW_TAGS, */
#define EGKEYS_VANILLA_IDCMP (EgKeys_IsOldOS() ? 0 : IDCMP_VANILLAKEY)
#define EGKEYS_WINDOW_TAGS \
    EgKeys_IsOldOS() ? WINDOW_IDCMPHook     : TAG_IGNORE, (ULONG)&EgKeys_Hook, \
    EgKeys_IsOldOS() ? WINDOW_IDCMPHookBits : TAG_IGNORE, IDCMP_RAWKEY
extern struct Hook EgKeys_Hook;

/* Instead of DoMethod(windowObj, WM_HANDLEINPUT, NULL) */
ULONG EgKeys_HandleInput(Object *windowObj);

/* Qualifiers of the key just returned by EgKeys_HandleInput() */
ULONG EgKeys_GetQualifier(Object *windowObj);

#endif
