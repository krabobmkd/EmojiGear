/*
 * egkeys.c - same keyboard events from window.class on OS3.9 and OS3.2.
 * See egkeys.h
 */
#include <string.h>

#include <clib/alib_protos.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/keymap.h>

#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <devices/inputevent.h>
#include <utility/hooks.h>
#include <classes/window.h>

#include "compilers.h"
#include "bdbprintf.h"
#include "egkeys.h"

extern struct IntuitionBase *IntuitionBase;

/* Last raw key seen by the hook. The hook is called inside WM_HANDLEINPUT, on
 * our own process, so one for all windows is enough. */
static BOOL  keySeen;
static UWORD keyCode;
static UWORD keyQualifier;
static UBYTE keyChar;
static BOOL  keyIsChar;     /* the key gives exactly one character: keyChar */

BOOL EgKeys_IsOldOS(void)
{
    return (BOOL)(IntuitionBase->LibNode.lib_Version < 47);
}

/* Only installed on old OS. Must return 0: before window.class 47.6 the result
 * is always interpreted, even without WINDOW_InterpretIDCMPHook. */
static ULONG keysHookFunc(
    REG(a0, struct Hook *hook),
    REG(a2, APTR object),
    REG(a1, struct IntuiMessage *msg))
{
    struct InputEvent ie;
    UBYTE  buf[1];

    (void)hook;
    (void)object;

    bdbprintf("hook: class %08lx code %04lx qual %04lx\n", (unsigned long)msg->Class,
              (unsigned long)msg->Code, (unsigned long)msg->Qualifier);

    /* do not count on WINDOW_IDCMPHookBits to filter */
    if (msg->Class != IDCMP_RAWKEY) return 0;

    /* Same as window.class 47. Caps lock is not given to MapRawKey() there,
     * EmojiGear applies it later. */
    memset(&ie, 0, sizeof(ie));
    ie.ie_Class     = IECLASS_RAWKEY;
    ie.ie_Code      = msg->Code & ~IECODE_UP_PREFIX;
    ie.ie_Qualifier = msg->Qualifier & 0x00FF & ~IEQUALIFIER_CAPSLOCK;
    if (msg->IAddress) /* previous keys, for dead keys */
        ie.ie_EventAddress = *(APTR *)msg->IAddress;

    keyCode      = msg->Code;
    keyQualifier = msg->Qualifier;
    keyIsChar    = (BOOL)(MapRawKey(&ie, (STRPTR)buf, 1, NULL) == 1);
    keyChar      = buf[0];
    keySeen      = TRUE;
    return 0;
}

struct Hook EgKeys_Hook = {
    {NULL, NULL}, (ULONG (*)())keysHookFunc, NULL, NULL
};

ULONG EgKeys_HandleInput(Object *windowObj)
{
    ULONG result;

    keySeen = FALSE;
    result = DoMethod(windowObj, WM_HANDLEINPUT, NULL);

    /* keySeen is always FALSE on OS3.2 */
    if (keySeen && keyIsChar &&
        (result & WMHI_CLASSMASK) == WMHI_RAWKEY &&
        (result & 0xFF) == (ULONG)(keyCode & 0xFF) &&
        !(keyCode & IECODE_UP_PREFIX))
    {
        result = WMHI_VANILLAKEY | keyChar;
    }
    if (keySeen) bdbprintf("  result %08lx\n", (unsigned long)result);
    return result;
}

ULONG EgKeys_GetQualifier(Object *windowObj)
{
    ULONG qualifiers = 0;

    if (EgKeys_IsOldOS()) return keyQualifier;

    GetAttr(WINDOW_Qualifier, windowObj, &qualifiers);
    return qualifiers;
}
