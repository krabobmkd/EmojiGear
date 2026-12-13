/*
 * KClickTab gadget - method dispatcher.
 */
#include <proto/intuition.h>
#include <proto/alib.h>

#include "kclicktab_private.h"

ULONG ASM SAVEDS KClickTab_Dispatch(
    REG(a0, Class  *cl),
    REG(a2, Object *o),
    REG(a1, Msg     msg))
{
    switch (msg->MethodID)
    {
        case OM_NEW:
            return KClickTab_OnNew(cl, o, (struct opSet *)msg);

        case OM_DISPOSE:
            return KClickTab_OnDispose(cl, o, msg);

        case OM_SET:
        case OM_UPDATE:
        {
            ULONG result = DoSuperMethodA(cl, o, msg);
            return result | KClickTab_OnSet(cl, o, (struct opSet *)msg);
        }

        case OM_GET:
            return KClickTab_OnGet(cl, o, (struct opGet *)msg);

        case GM_QUERYHOVERED:
            return KClickTab_OnQueryHovered(cl, o, (struct opGet *)msg);

        case GM_DOMAIN:
            return KClickTab_OnDomain(cl, o, (struct gpDomain *)msg);

        case GM_LAYOUT:
            return KClickTab_OnLayout(cl, o, (struct gpLayout *)msg);

        case GM_RENDER:
        {
            struct gpRender *r = (struct gpRender *)msg;
            if (r->gpr_RPort)
                kct_render(cl, o, r->gpr_GInfo, r->gpr_RPort, TRUE);
            return TRUE;
        }

        case GM_HITTEST:
            return GMR_GADGETHIT;

        case GM_HELPTEST:
            return KClickTab_OnHelpTest(cl, o, (struct gpHitTest *)msg);

        case GM_GOACTIVE:
            return KClickTab_OnGoActive(cl, o, (struct gpInput *)msg);

        case GM_HANDLEINPUT:
            return KClickTab_OnHandleInput(cl, o, (struct gpInput *)msg);

        case GM_GOINACTIVE:
            return KClickTab_OnGoInactive(cl, o, (struct gpGoInactive *)msg);

        default:
            return DoSuperMethodA(cl, o, msg);
    }
}
