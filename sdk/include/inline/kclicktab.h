/* Automatically generated header (sfdc 1.11f)! Do not edit! */

#ifndef _INLINE_KCLICKTAB_H
#define _INLINE_KCLICKTAB_H

#ifndef _SFDC_VARARG_DEFINED
#define _SFDC_VARARG_DEFINED
#ifdef __HAVE_IPTR_ATTR__
typedef APTR _sfdc_vararg __attribute__((iptr));
#else
typedef ULONG _sfdc_vararg;
#endif /* __HAVE_IPTR_ATTR__ */
#endif /* _SFDC_VARARG_DEFINED */

#ifndef __INLINE_MACROS_H
#include <inline/macros.h>
#endif /* !__INLINE_MACROS_H */

#ifndef KCLICKTAB_BASE_NAME
#define KCLICKTAB_BASE_NAME KClickTabBase
#endif /* !KCLICKTAB_BASE_NAME */

#define KCLICKTAB_GetClass() \
      LP0(0x1e, Class *, KCLICKTAB_GetClass ,\
      , KCLICKTAB_BASE_NAME)

#define AllocKClickTabNodeA(___tags) \
      LP1(0x24, struct Node *, AllocKClickTabNodeA , struct TagItem *, ___tags, a0,\
      , KCLICKTAB_BASE_NAME)

#ifndef NO_INLINE_STDARG
#define AllocKClickTabNode(___firstTag, ...) \
    ({_sfdc_vararg _tags[] = { ___firstTag, __VA_ARGS__ }; AllocKClickTabNodeA((struct TagItem *) _tags); })
#endif /* !NO_INLINE_STDARG */

#define FreeKClickTabNode(___node) \
      LP1NR(0x2a, FreeKClickTabNode , struct Node *, ___node, a0,\
      , KCLICKTAB_BASE_NAME)

#define SetKClickTabNodeAttrsA(___node, ___tags) \
      LP2NR(0x30, SetKClickTabNodeAttrsA , struct Node *, ___node, a0, struct TagItem *, ___tags, a1,\
      , KCLICKTAB_BASE_NAME)

#ifndef NO_INLINE_STDARG
#define SetKClickTabNodeAttrs(___node, ____tag1, ...) \
    ({_sfdc_vararg _tags[] = { ____tag1, __VA_ARGS__ }; SetKClickTabNodeAttrsA((___node), (struct TagItem *) _tags); })
#endif /* !NO_INLINE_STDARG */

#define GetKClickTabNodeAttrsA(___node, ___tags) \
      LP2NR(0x36, GetKClickTabNodeAttrsA , struct Node *, ___node, a0, struct TagItem *, ___tags, a1,\
      , KCLICKTAB_BASE_NAME)

#ifndef NO_INLINE_STDARG
#define GetKClickTabNodeAttrs(___node, ____tag1, ...) \
    ({_sfdc_vararg _tags[] = { ____tag1, __VA_ARGS__ }; GetKClickTabNodeAttrsA((___node), (struct TagItem *) _tags); })
#endif /* !NO_INLINE_STDARG */

#endif /* !_INLINE_KCLICKTAB_H */
