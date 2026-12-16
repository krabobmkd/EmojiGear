/*
 * testkclicktab.c - test for kclicktab.gadget, the clicktab.gadget replacement.
 *
 * Usage:
 *   testkclicktab             use gadgets/kclicktab.gadget
 *   testkclicktab ORIGINAL    use the gadgets/clicktab.gadget of the system
 *
 * It is written for the regular <proto/clicktab.h>: only the name of the
 * library opened changes, which is all an existing application has to do.
 *
 * "Add" adds a tab, "Rename" changes the label of the current one, "Disable"
 * disables the bar. Tabs are removed with their close button. Add tabs or
 * make the window smaller until they don't fit: the list of all tabs appears
 * at right. Events are printed in the shell.
 */
#include <stdio.h>
#include <string.h>

#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <intuition/intuition.h>
#include <intuition/classusr.h>
#include <intuition/gadgetclass.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/alib.h>
#include <proto/window.h>
#include <proto/layout.h>
#include <proto/button.h>
#include <proto/clicktab.h>

#include <classes/window.h>
#include <gadgets/layout.h>
#include <gadgets/button.h>
#include <gadgets/kclicktab.h> /* includes clicktab.h, completed for old NDKs */

struct IntuitionBase *IntuitionBase = NULL;
struct Library *WindowBase   = NULL;
struct Library *LayoutBase   = NULL;
struct Library *ButtonBase   = NULL;
struct Library *ClickTabBase = NULL;

enum { GID_TABS = 1, GID_ADD, GID_RENAME, GID_DISABLE };

static struct List    tabs;
static Object        *tabObj = NULL;
static struct Window *win    = NULL;
static int            serial = 0;

static void addTab(void)
{
    static const char *names[] = { "Startup-Sequence", "a_b.c", "Read me first.txt", "x", "ClickTab.doc" };
    char label[64];
    struct Node *node;

    serial++;
    sprintf(label, "%d %s", serial, names[serial % 5]);
    node = AllocClickTabNode(
        TNA_Text,        (ULONG)label,
        TNA_CloseGadget, TRUE,
        TNA_HelpText,    (ULONG)"This is a tab",
        TAG_END);
    if (node) AddTail(&tabs, node);
}

/* To call after any change in the list. Tabs are numbered by the gadget, with
 * CLICKTAB_AutoTabNumbering. */
static void attachTabs(void)
{
    SetGadgetAttrs((struct Gadget *)tabObj, win, NULL,
                   CLICKTAB_Labels, (ULONG)&tabs, TAG_END);
}

static void detachTabs(void)
{
    SetGadgetAttrs((struct Gadget *)tabObj, win, NULL,
                   CLICKTAB_Labels, ~0UL, TAG_END);
}

static void tabsEvent(void)
{
    ULONG closed = 0, current = 0;

    GetAttr(CLICKTAB_NodeClosed, tabObj, &closed);
    if (closed)
    {
        ULONG text = 0;
        GetClickTabNodeAttrs((struct Node *)closed, TNA_Text, (ULONG)&text, TAG_END);
        printf("close \"%s\"\n", text ? (char *)text : "");

        detachTabs();
        Remove((struct Node *)closed);
        FreeClickTabNode((struct Node *)closed);
        attachTabs();
    }
    GetAttr(CLICKTAB_Current, tabObj, &current);
    printf("current tab: %ld\n", (long)current);
}

/* Diagnostic, printed from the main loop only: what the bar looks like for
 * the gadget. Sizes are read in struct Gadget, GetAttr(GA_Width) doesn't
 * work on OS3.9. */
static void printState(const char *why)
{
    struct Gadget *g = (struct Gadget *)tabObj;
    struct Node   *node;
    ULONG total = 0, current = 0;
    int   i = 0;

    GetAttr(CLICKTAB_Total,   tabObj, &total);
    GetAttr(CLICKTAB_Current, tabObj, &current);
    printf("-- %s: bar left=%d top=%d width=%d height=%d flags=$%04x",
           why, g->LeftEdge, g->TopEdge, g->Width, g->Height, g->Flags);
    if (win) printf(", window %dx%d", win->Width, win->Height);
    printf(", total=%ld current=%ld\n", (long)total, (long)current);

    for (node = tabs.lh_Head; node->ln_Succ; node = node->ln_Succ, i++)
    {
        ULONG text = 0, number = 0;
        GetClickTabNodeAttrs(node, TNA_Text, (ULONG)&text,
                                   TNA_Number, (ULONG)&number, TAG_END);
        printf("   tab %d: number=%ld text=\"%s\"\n", i, (long)number,
               text ? (char *)text : "(NULL)");
    }
}

static Object *makeButton(const char *text, ULONG id, BOOL push)
{
    return (Object *)NewObject(BUTTON_GetClass(), NULL,
        GA_ID,             id,
        GA_Text,           (ULONG)text,
        GA_RelVerify,      TRUE,
        BUTTON_PushButton, (ULONG)push,
        TAG_END);
}

int main(int argc, char **argv)
{
    const char *libName = "gadgets/kclicktab.gadget";
    Object *windowObj = NULL, *layout, *buttons;
    struct Node *node;
    ULONG sigMask = 0, result;
    UWORD code;
    BOOL  done = FALSE, disabled = FALSE;
    int   i;

    if (argc > 1) libName = "gadgets/clicktab.gadget";

    NewList(&tabs);

    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 39);
    WindowBase    = OpenLibrary("window.class", 42);
    LayoutBase    = OpenLibrary("gadgets/layout.gadget", 42);
    ButtonBase    = OpenLibrary("gadgets/button.gadget", 42);
    ClickTabBase  = OpenLibrary(libName, 0);
    if (!IntuitionBase || !WindowBase || !LayoutBase || !ButtonBase || !ClickTabBase)
    {
        printf("Can't open a library%s%s\n", ClickTabBase ? "" : ": ", ClickTabBase ? "" : libName);
        goto cleanup;
    }
    printf("using %s %d.%d\n", libName, ClickTabBase->lib_Version, ClickTabBase->lib_Revision);

    for (i = 0; i < 3; i++) addTab();

    tabObj = (Object *)NewObject(CLICKTAB_GetClass(), NULL,
        GA_ID,                     GID_TABS,
        GA_RelVerify,              TRUE,
        CLICKTAB_AutoTabNumbering, TRUE,
        CLICKTAB_AutoFit,          TRUE,
        CLICKTAB_Labels,           (ULONG)&tabs,
        CLICKTAB_Current,          0,
        TAG_END);
    if (!tabObj) { puts("Can't create the tabs"); goto cleanup; }

    buttons = (Object *)NewObject(LAYOUT_GetClass(), NULL,
        LAYOUT_Orientation, LAYOUT_ORIENT_HORIZ,
        LAYOUT_AddChild, (ULONG)makeButton("Add",     GID_ADD,     FALSE),
        LAYOUT_AddChild, (ULONG)makeButton("Rename",  GID_RENAME,  FALSE),
        LAYOUT_AddChild, (ULONG)makeButton("Disable", GID_DISABLE, TRUE),
        TAG_END);

    layout = (Object *)NewObject(LAYOUT_GetClass(), NULL,
        /* No LAYOUT_DeferLayout: on OS3.9 it blocks input after a resize */
        LAYOUT_Orientation, LAYOUT_ORIENT_VERT,
        LAYOUT_AddChild, (ULONG)tabObj,
            CHILD_WeightedHeight, 0,
        LAYOUT_AddChild, (ULONG)buttons,
        TAG_END);

    windowObj = (Object *)NewObject(WINDOW_GetClass(), NULL,
        WA_Title,       (ULONG)"testkclicktab",
        WA_Left,        40,
        WA_Top,         40,
        WA_Width,       400,
        WA_Height,      100,
        WA_Flags,       WFLG_CLOSEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET |
                        WFLG_SIZEGADGET | WFLG_ACTIVATE | WFLG_SMART_REFRESH,
        WA_IDCMP,       IDCMP_CLOSEWINDOW | IDCMP_GADGETUP,
        WINDOW_GadgetHelp, TRUE,
        WINDOW_ParentGroup, (ULONG)layout,
        TAG_END);
    if (!windowObj) { puts("Can't create the window"); goto cleanup; }

    win = (struct Window *)DoMethod(windowObj, WM_OPEN, NULL);
    if (!win) { puts("Can't open the window"); goto cleanup; }
    GetAttr(WINDOW_SigMask, windowObj, &sigMask);
    printState("window opened");

    while (!done)
    {
        if (Wait(sigMask | SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C) break;

        while ((result = DoMethod(windowObj, WM_HANDLEINPUT, &code)) != WMHI_LASTMSG)
        {
            switch (result & WMHI_CLASSMASK)
            {
                case WMHI_CLOSEWINDOW:
                    done = TRUE;
                    break;

                case WMHI_GADGETUP:
                    printf("GADGETUP id=%ld code=%ld\n",
                           (long)(result & WMHI_GADGETMASK), (long)code);
                    switch (result & WMHI_GADGETMASK)
                    {
                        case GID_TABS:
                            tabsEvent();
                            break;

                        case GID_ADD:
                            detachTabs();
                            addTab();
                            attachTabs();
                            break;

                        case GID_RENAME:
                        {
                            ULONG current = 0;
                            GetAttr(CLICKTAB_CurrentNode, tabObj, &current);
                            if (!current) break;
                            detachTabs();
                            SetClickTabNodeAttrs((struct Node *)current,
                                TNA_Text, (ULONG)"Renamed, and this is a rather long name", TAG_END);
                            attachTabs();
                            break;
                        }

                        case GID_DISABLE:
                            disabled = !disabled;
                            SetGadgetAttrs((struct Gadget *)tabObj, win, NULL,
                                           GA_Disabled, (ULONG)disabled, TAG_END);
                            break;
                    }
                    printState("after gadgetup");
                    break;
            }
        }
    }

cleanup:
    /* also disposes the layouts and all the gadgets */
    if (windowObj) DisposeObject(windowObj);

    if (ClickTabBase)
        while ((node = RemHead(&tabs)) != NULL) FreeClickTabNode(node);

    if (ClickTabBase)  CloseLibrary(ClickTabBase);
    if (ButtonBase)    CloseLibrary(ButtonBase);
    if (LayoutBase)    CloseLibrary(LayoutBase);
    if (WindowBase)    CloseLibrary(WindowBase);
    if (IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
    return 0;
}
