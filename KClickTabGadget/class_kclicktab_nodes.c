/*
 * KClickTab gadget - the tab node functions of the library, and the private
 * copy the gadget makes of a list of nodes.
 */
#include <string.h>
#include <exec/memory.h>
#include <proto/exec.h>
#include <proto/utility.h>

#include "kclicktab_private.h"

static STRPTR copy_string(CONST_STRPTR s)
{
    STRPTR copy;
    if (!s) return NULL;
    copy = (STRPTR)AllocVec(strlen((const char *)s) + 1, MEMF_PUBLIC);
    if (copy) strcpy((char *)copy, (const char *)s);
    return copy;
}

static void replace_string(STRPTR *dest, CONST_STRPTR s)
{
    /* copy first: s could be the string we already own */
    STRPTR old = *dest;
    *dest = copy_string(s);
    if (old) FreeVec(old);
}

void SAVEDS SetKClickTabNodeAttrsA(REG(a0, struct Node *node),
                                   REG(a1, struct TagItem *tags))
{
    struct KClickTabNode *n = (struct KClickTabNode *)node;
    struct TagItem *tag;

    if (!n) return;

    while ((tag = NextTagItem(&tags)) != NULL)
    {
        switch (tag->ti_Tag)
        {
            case TNA_Text:
                replace_string(&n->ktn_Text, (CONST_STRPTR)tag->ti_Data);
                n->ktn_Node.ln_Name = (char *)n->ktn_Text;
                break;
            case TNA_HelpText:
                replace_string(&n->ktn_HelpText, (CONST_STRPTR)tag->ti_Data);
                break;
            case TNA_Number:
                n->ktn_Number    = (LONG)(WORD)tag->ti_Data;
                n->ktn_HasNumber = TRUE;
                break;
            case TNA_UserData:
                n->ktn_UserData = (APTR)tag->ti_Data;
                break;
            case TNA_Image:
                n->ktn_Image = (struct Image *)tag->ti_Data;
                break;
            case TNA_SelImage:
                n->ktn_SelImage = (struct Image *)tag->ti_Data;
                break;
            case TNA_TextPen:
                n->ktn_TextPen = (LONG)(WORD)tag->ti_Data;
                break;
            case TNA_Disabled:
                n->ktn_Disabled = (tag->ti_Data != 0);
                break;
            case TNA_CloseGadget:
                n->ktn_CloseGadget = (tag->ti_Data != 0);
                break;
        }
    }
}

void SAVEDS GetKClickTabNodeAttrsA(REG(a0, struct Node *node),
                                   REG(a1, struct TagItem *tags))
{
    struct KClickTabNode *n = (struct KClickTabNode *)node;
    struct TagItem *tag;

    if (!n) return;

    while ((tag = NextTagItem(&tags)) != NULL)
    {
        ULONG *store = (ULONG *)tag->ti_Data;
        if (!store) continue;
        switch (tag->ti_Tag)
        {
            case TNA_Text:        *store = (ULONG)n->ktn_Text;        break;
            case TNA_HelpText:    *store = (ULONG)n->ktn_HelpText;    break;
            case TNA_Number:      *store = (ULONG)n->ktn_Number;      break;
            case TNA_UserData:    *store = (ULONG)n->ktn_UserData;    break;
            case TNA_Image:       *store = (ULONG)n->ktn_Image;       break;
            case TNA_SelImage:    *store = (ULONG)n->ktn_SelImage;    break;
            case TNA_TextPen:     *store = (ULONG)n->ktn_TextPen;     break;
            case TNA_Disabled:    *store = (ULONG)n->ktn_Disabled;    break;
            case TNA_CloseGadget: *store = (ULONG)n->ktn_CloseGadget; break;
        }
    }
}

void SAVEDS FreeKClickTabNode(REG(a0, struct Node *node))
{
    struct KClickTabNode *n = (struct KClickTabNode *)node;
    if (!n) return;
    if (n->ktn_Text)     FreeVec(n->ktn_Text);
    if (n->ktn_HelpText) FreeVec(n->ktn_HelpText);
    FreeVec(n);
}

struct Node * SAVEDS AllocKClickTabNodeA(REG(a0, struct TagItem *tags))
{
    struct KClickTabNode *n = (struct KClickTabNode *)
        AllocVec(sizeof(struct KClickTabNode), MEMF_PUBLIC | MEMF_CLEAR);
    if (!n) return NULL;
    n->ktn_TextPen = -1;
    SetKClickTabNodeAttrsA((struct Node *)n, tags);
    return (struct Node *)n;
}

/* =========================================================================
 * KTabSet. One single memory block, so FreeVec() is enough to free it.
 * ========================================================================= */

static struct KTabSet *alloc_set(ULONG count, ULONG stringBytes)
{
    struct KTabSet *set;

    if (count == 0 || count > 32767) return NULL;

    set = (struct KTabSet *)AllocVec(
            sizeof(struct KTabSet) + (count - 1) * sizeof(struct KTab) + stringBytes,
            MEMF_PUBLIC | MEMF_CLEAR);
    if (set) set->count = (WORD)count;
    return set;
}

static ULONG string_bytes(CONST_STRPTR s)
{
    return s ? (ULONG)strlen((const char *)s) + 1 : 0;
}

/* append s to the string space */
static STRPTR push_string(STRPTR *space, CONST_STRPTR s)
{
    STRPTR dest = *space;
    strcpy((char *)dest, (const char *)s);
    *space += strlen((const char *)s) + 1;
    return dest;
}

static void set_text(struct KTab *tab, STRPTR *space, CONST_STRPTR s)
{
    if (s)
    {
        ULONG len    = (ULONG)strlen((const char *)s);
        tab->text    = push_string(space, s);
        tab->textLen = (UWORD)(len > 1024 ? 1024 : len); /* Text() has limits */
    }
    else tab->text = (STRPTR)"";
}

struct KTabSet *kct_new_set(struct List *labels, BOOL autoNumber)
{
    struct KTabSet *set;
    struct Node    *node;
    STRPTR          space;
    ULONG           count = 0, bytes = 0;
    WORD            i;

    if (!labels || labels == (struct List *)~0UL) return NULL;

    for (node = labels->lh_Head; node->ln_Succ; node = node->ln_Succ)
    {
        struct KClickTabNode *n = (struct KClickTabNode *)node;
        bytes += string_bytes(n->ktn_Text) + string_bytes(n->ktn_HelpText);
        count++;
    }

    set = alloc_set(count, bytes);
    if (!set) return NULL;

    space = (STRPTR)&set->tabs[count];
    for (node = labels->lh_Head, i = 0; node->ln_Succ; node = node->ln_Succ, i++)
    {
        struct KClickTabNode *n   = (struct KClickTabNode *)node;
        struct KTab          *tab = &set->tabs[i];

        if (autoNumber)
        {
            n->ktn_Number    = i;
            n->ktn_HasNumber = TRUE;
        }
        tab->node     = node;
        tab->number   = n->ktn_HasNumber ? n->ktn_Number : (LONG)i;
        tab->image    = n->ktn_Image;
        tab->selImage = n->ktn_SelImage;
        tab->labelPen  = n->ktn_TextPen;
        tab->disabled = n->ktn_Disabled;
        tab->closable = n->ktn_CloseGadget;
        set_text(tab, &space, n->ktn_Text);
        if (n->ktn_HelpText) tab->helpText = push_string(&space, n->ktn_HelpText);
    }
    return set;
}

/* for GA_Text: NULL terminated array of strings */
struct KTabSet *kct_new_set_from_array(STRPTR *texts)
{
    struct KTabSet *set;
    STRPTR          space;
    ULONG           count = 0, bytes = 0;
    WORD            i;

    if (!texts) return NULL;

    while (texts[count]) { bytes += string_bytes(texts[count]); count++; }

    set = alloc_set(count, bytes);
    if (!set) return NULL;

    space = (STRPTR)&set->tabs[count];
    for (i = 0; i < set->count; i++)
    {
        set->tabs[i].number  = i;
        set->tabs[i].labelPen = -1;
        set_text(&set->tabs[i], &space, texts[i]);
    }
    return set;
}
