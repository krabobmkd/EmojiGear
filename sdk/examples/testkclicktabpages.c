/*
 * testkclicktabpages.c - kclicktab.gadget with an embedded page group.
 *
 * Usage:
 *   testkclicktabpages             use gadgets/kclicktab.gadget
 *   testkclicktabpages ORIGINAL    use the gadgets/clicktab.gadget of the system
 *
 * Like the OS3.2 NDK Page.c example: a page.gadget (PAGE_GetClass() of
 * layout.gadget) is given to the tabs with CLICKTAB_PageGroup. Clicking a tab
 * shows its page, which is the one numbered like the TNA_Number of the tab.
 * Nothing else to do in the program: the gadget does the switching.
 *
 * What to check:
 *  - clicking tabs switches the pages, and the old page is fully erased.
 *  - "Previous" and "Next" change CLICKTAB_Current from the program, which
 *    must also switch the page.
 *  - gadgets in the pages work, and their GADGETUP comes with their own ID
 *    (printed in the shell), not the one of the tabs.
 *  - keyboard shortcuts of gadgets in the visible page (_One, _Two...) work.
 *  - resizing the window resizes the page and the frame around it.
 *
 * It is written for the regular <proto/clicktab.h>: only the name of the
 * library opened changes, which is all an existing application has to do.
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
#include <proto/string.h>
#include <proto/checkbox.h>
#include <proto/label.h>
#include <proto/clicktab.h>

#include <classes/window.h>
#include <gadgets/layout.h>
#include <gadgets/button.h>
#include <gadgets/string.h>
#include <gadgets/checkbox.h>
#include <images/label.h>
#include <gadgets/kclicktab.h> /* includes clicktab.h, completed for old NDKs */

struct IntuitionBase *IntuitionBase = NULL;
struct Library *WindowBase   = NULL;
struct Library *LayoutBase   = NULL;
struct Library *ButtonBase   = NULL;
struct Library *StringBase   = NULL;
struct Library *CheckBoxBase = NULL;
struct Library *LabelBase    = NULL;
struct Library *ClickTabBase = NULL;

enum {
    GID_TABS = 1,
    /* page 0 */
    GID_NAME, GID_CITY,
    /* page 1 */
    GID_FAST, GID_LOUD,
    /* page 2 */
    GID_ONE, GID_TWO, GID_THREE,
    /* under the tabs */
    GID_PREV, GID_NEXT, GID_QUIT,
    GID_LAST
};

static const char *gadgetNames[GID_LAST] = {
    "?", "tabs", "Name", "City", "Fast", "Loud", "One", "Two", "Three",
    "Previous", "Next", "Quit"
};

#define NB_PAGES 3

static struct List    tabs;
static Object        *tabObj = NULL;
static Object        *gads[GID_LAST];
static struct Window *win    = NULL;

static Object *makeLabel(const char *text)
{
    return (Object *)NewObject(LABEL_GetClass(), NULL,
        LABEL_Text, (ULONG)text,
        TAG_END);
}

static Object *makeButton(const char *text, ULONG id)
{
    return gads[id] = (Object *)NewObject(BUTTON_GetClass(), NULL,
        GA_ID,        id,
        GA_Text,      (ULONG)text,
        GA_RelVerify, TRUE,
        TAG_END);
}

static Object *makeString(const char *text, ULONG id)
{
    return gads[id] = (Object *)NewObject(STRING_GetClass(), NULL,
        GA_ID,            id,
        GA_RelVerify,     TRUE,
        GA_TabCycle,      TRUE,
        STRINGA_MaxChars, 64,
        STRINGA_TextVal,  (ULONG)text,
        TAG_END);
}

static Object *makeCheckBox(const char *text, ULONG id)
{
    return gads[id] = (Object *)NewObject(CHECKBOX_GetClass(), NULL,
        GA_ID,        id,
        GA_Text,      (ULONG)text,
        GA_RelVerify, TRUE,
        TAG_END);
}

/* The 3 pages. A NULL child makes layout.gadget fail, so does the page. */
static Object *makePages(void)
{
    Object *page0, *page1, *page2;

    page0 = (Object *)NewObject(LAYOUT_GetClass(), NULL,
        LAYOUT_Orientation, LAYOUT_ORIENT_VERT,
        LAYOUT_SpaceOuter,  TRUE,
        LAYOUT_SpaceInner,  TRUE,
        LAYOUT_AddChild,    (ULONG)makeString("Amiga", GID_NAME),
            CHILD_Label,    (ULONG)makeLabel("_Name"),
        LAYOUT_AddChild,    (ULONG)makeString("Los Gatos", GID_CITY),
            CHILD_Label,    (ULONG)makeLabel("_City"),
        LAYOUT_AddImage,    (ULONG)makeLabel("First page: text"),
        TAG_END);

    page1 = (Object *)NewObject(LAYOUT_GetClass(), NULL,
        LAYOUT_Orientation, LAYOUT_ORIENT_VERT,
        LAYOUT_SpaceOuter,  TRUE,
        LAYOUT_SpaceInner,  TRUE,
        LAYOUT_AddChild,    (ULONG)makeCheckBox("_Fast", GID_FAST),
        LAYOUT_AddChild,    (ULONG)makeCheckBox("_Loud", GID_LOUD),
        LAYOUT_AddImage,    (ULONG)makeLabel("Second page: options"),
        TAG_END);

    page2 = (Object *)NewObject(LAYOUT_GetClass(), NULL,
        LAYOUT_Orientation, LAYOUT_ORIENT_HORIZ,
        LAYOUT_SpaceOuter,  TRUE,
        LAYOUT_SpaceInner,  TRUE,
        LAYOUT_AddChild,    (ULONG)makeButton("_One",   GID_ONE),
        LAYOUT_AddChild,    (ULONG)makeButton("_Two",   GID_TWO),
        LAYOUT_AddChild,    (ULONG)makeButton("T_hree", GID_THREE),
        TAG_END);

    if (!page0 || !page1 || !page2)
    {
        if (page0) DisposeObject(page0);
        if (page1) DisposeObject(page1);
        if (page2) DisposeObject(page2);
        return NULL;
    }

    /* page n is shown for the tab with TNA_Number n */
    return (Object *)NewObject(PAGE_GetClass(), NULL,
        PAGE_Add, (ULONG)page0,
        PAGE_Add, (ULONG)page1,
        PAGE_Add, (ULONG)page2,
        TAG_END);
}

static BOOL addTab(const char *text, LONG number)
{
    struct Node *node = AllocClickTabNode(
        TNA_Text,   (ULONG)text,
        TNA_Number, (ULONG)number,
        TAG_END);
    if (!node) return FALSE;
    AddTail(&tabs, node);
    return TRUE;
}

/* change the current tab from the program: the page must follow */
static void moveTab(LONG delta)
{
    ULONG current = 0;
    GetAttr(CLICKTAB_Current, tabObj, &current);
    current = (ULONG)(((LONG)current + delta + NB_PAGES) % NB_PAGES);
    SetGadgetAttrs((struct Gadget *)tabObj, win, NULL,
                   CLICKTAB_Current, current, TAG_END);
    printf("program sets tab %ld\n", (long)current);
}

static void printGadgetUp(ULONG id, UWORD code)
{
    const char *name = (id < GID_LAST) ? gadgetNames[id] : "?";

    printf("GADGETUP id=%ld (%s) code=%ld", (long)id, name, (long)code);
    if ((id == GID_NAME || id == GID_CITY) && gads[id])
    {
        ULONG text = 0;
        GetAttr(STRINGA_TextVal, gads[id], &text);
        printf(" text=\"%s\"", text ? (char *)text : "");
    }
    if ((id == GID_FAST || id == GID_LOUD) && gads[id])
    {
        ULONG checked = 0;
        GetAttr(GA_Selected, gads[id], &checked);
        printf(" checked=%ld", (long)checked);
    }
    printf("\n");
}

int main(int argc, char **argv)
{
    const char *libName = "gadgets/kclicktab.gadget";
    Object *windowObj = NULL, *layout = NULL, *buttons, *pages;
    struct Node *node;
    ULONG sigMask = 0, result;
    UWORD code;
    BOOL  done = FALSE;

    if (argc > 1) libName = "gadgets/clicktab.gadget";

    NewList(&tabs);
    memset(gads, 0, sizeof(gads));

    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 39);
    WindowBase    = OpenLibrary("window.class", 42);
    LayoutBase    = OpenLibrary("gadgets/layout.gadget", 42);
    ButtonBase    = OpenLibrary("gadgets/button.gadget", 42);
    StringBase    = OpenLibrary("gadgets/string.gadget", 42);
    CheckBoxBase  = OpenLibrary("gadgets/checkbox.gadget", 42);
    LabelBase     = OpenLibrary("images/label.image", 42);
    ClickTabBase  = OpenLibrary(libName, 0);
    if (!IntuitionBase || !WindowBase || !LayoutBase || !ButtonBase ||
        !StringBase || !CheckBoxBase || !LabelBase || !ClickTabBase)
    {
        printf("Can't open a library%s%s\n", ClickTabBase ? "" : ": ", ClickTabBase ? "" : libName);
        goto cleanup;
    }
    printf("using %s %d.%d\n", libName, ClickTabBase->lib_Version, ClickTabBase->lib_Revision);

    if (!addTab("Text", 0) || !addTab("Options", 1) || !addTab("Buttons", 2))
    {
        puts("Can't create the tab nodes");
        goto cleanup;
    }

    pages = makePages();
    if (!pages) { puts("Can't create the pages"); goto cleanup; }

    /* The page goes inside the tabs: they surround it with a frame, and
     * dispose it with themselves. */
    tabObj = (Object *)NewObject(CLICKTAB_GetClass(), NULL,
        GA_ID,              GID_TABS,
        GA_RelVerify,       TRUE,
        CLICKTAB_Labels,    (ULONG)&tabs,
        CLICKTAB_Current,   0,
        CLICKTAB_PageGroup, (ULONG)pages,
        TAG_END);
    if (!tabObj)
    {
        DisposeObject(pages);
        puts("Can't create the tabs");
        goto cleanup;
    }

    buttons = (Object *)NewObject(LAYOUT_GetClass(), NULL,
        LAYOUT_Orientation, LAYOUT_ORIENT_HORIZ,
        LAYOUT_AddChild, (ULONG)makeButton("_Previous", GID_PREV),
        LAYOUT_AddChild, (ULONG)makeButton("Ne_xt",     GID_NEXT),
        LAYOUT_AddChild, (ULONG)makeButton("_Quit",     GID_QUIT),
        TAG_END);

    /* No LAYOUT_DeferLayout: on OS3.9 it blocks input after a resize */
    layout = (Object *)NewObject(LAYOUT_GetClass(), NULL,
        LAYOUT_Orientation, LAYOUT_ORIENT_VERT,
        LAYOUT_SpaceOuter,  TRUE,
        LAYOUT_SpaceInner,  TRUE,
        LAYOUT_AddChild, (ULONG)tabObj,
        LAYOUT_AddChild, (ULONG)buttons,
            CHILD_WeightedHeight, 0,
        TAG_END);

    windowObj = (Object *)NewObject(WINDOW_GetClass(), NULL,
        WA_Title,       (ULONG)"testkclicktabpages",
        WA_Left,        40,
        WA_Top,         40,
        WA_Width,       360,
        WA_Flags,       WFLG_CLOSEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET |
                        WFLG_SIZEGADGET | WFLG_ACTIVATE | WFLG_SMART_REFRESH,
        WA_IDCMP,       IDCMP_CLOSEWINDOW | IDCMP_GADGETUP,
        WINDOW_ParentGroup, (ULONG)layout,
        TAG_END);
    if (!windowObj) { puts("Can't create the window"); goto cleanup; }

    win = (struct Window *)DoMethod(windowObj, WM_OPEN, NULL);
    if (!win) { puts("Can't open the window"); goto cleanup; }
    GetAttr(WINDOW_SigMask, windowObj, &sigMask);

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
                {
                    ULONG id = result & WMHI_GADGETMASK;
                    printGadgetUp(id, code);
                    switch (id)
                    {
                        case GID_TABS:
                        {
                            ULONG current = 0;
                            GetAttr(CLICKTAB_Current, tabObj, &current);
                            printf("current tab: %ld\n", (long)current);
                            break;
                        }
                        case GID_PREV: moveTab(-1); break;
                        case GID_NEXT: moveTab(1);  break;
                        case GID_QUIT: done = TRUE; break;
                    }
                    break;
                }
            }
        }
    }

cleanup:
    /* also disposes the layouts, the tabs, the page and all the gadgets */
    if (windowObj)   DisposeObject(windowObj);
    else if (layout) DisposeObject(layout);
    else if (tabObj) DisposeObject(tabObj);

    if (ClickTabBase)
        while ((node = RemHead(&tabs)) != NULL) FreeClickTabNode(node);

    if (ClickTabBase)  CloseLibrary(ClickTabBase);
    if (LabelBase)     CloseLibrary(LabelBase);
    if (CheckBoxBase)  CloseLibrary(CheckBoxBase);
    if (StringBase)    CloseLibrary(StringBase);
    if (ButtonBase)    CloseLibrary(ButtonBase);
    if (LayoutBase)    CloseLibrary(LayoutBase);
    if (WindowBase)    CloseLibrary(WindowBase);
    if (IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
    return 0;
}
