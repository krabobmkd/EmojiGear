/* Automatically generated header (sfdc 1.11f)! Do not edit! */

#ifndef CLIB_KCLICKTAB_PROTOS_H
#define CLIB_KCLICKTAB_PROTOS_H

/*
**   $VER: kclicktab_protos.h $VER: kclicktab_lib.sfd 1.0 $VER: kclicktab_lib.sfd 1.0
**
**   C prototypes. For use with 32 bit integers only.
**
**   Copyright (c) 2001 Amiga, Inc.
**       All Rights Reserved
*/

#include <exec/libraries.h>
#include <intuition/intuition.h>
#include <intuition/classes.h>
#include <utility/tagitem.h>
#include <gadgets/kclicktab.h>

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */


/*--- functions in V40 or higher ---*/

/* "kclicktab.gadget" */
/* Same offsets and registers as clicktab_lib.sfd, on purpose. */
Class * KCLICKTAB_GetClass(void);
struct Node * AllocKClickTabNodeA(struct TagItem * tags);
struct Node * AllocKClickTabNode(Tag firstTag, ...);
VOID FreeKClickTabNode(struct Node * node);
VOID SetKClickTabNodeAttrsA(struct Node * node, struct TagItem * tags);
VOID SetKClickTabNodeAttrs(struct Node * node, Tag _tag1, ...);
VOID GetKClickTabNodeAttrsA(struct Node * node, struct TagItem * tags);
VOID GetKClickTabNodeAttrs(struct Node * node, Tag _tag1, ...);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CLIB_KCLICKTAB_PROTOS_H */
