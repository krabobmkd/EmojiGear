/* Automatically generated header (sfdc 1.11f)! Do not edit! */

#ifndef _INLINE_KEYMAPCODES_H
#define _INLINE_KEYMAPCODES_H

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

#ifndef KEYMAPCODES_BASE_NAME
#define KEYMAPCODES_BASE_NAME KeymapCodesBase
#endif /* !KEYMAPCODES_BASE_NAME */

#define KMC_GetKeymapCodeSet(___keyMap) \
      LP1(0x1e, ULONG, KMC_GetKeymapCodeSet , CONST struct KeyMap *, ___keyMap, a0,\
      , KEYMAPCODES_BASE_NAME)

#define KMC_CodeToUnicode(___codeSet, ___code) \
      LP2(0x24, ULONG, KMC_CodeToUnicode , ULONG, ___codeSet, d0, ULONG, ___code, d1,\
      , KEYMAPCODES_BASE_NAME)

#define KMC_UnicodeToCode(___codeSet, ___unicode) \
      LP2(0x2a, ULONG, KMC_UnicodeToCode , ULONG, ___codeSet, d0, ULONG, ___unicode, d1,\
      , KEYMAPCODES_BASE_NAME)

#define KMC_CodeSetName(___codeSet) \
      LP1(0x30, CONST_STRPTR, KMC_CodeSetName , ULONG, ___codeSet, d0,\
      , KEYMAPCODES_BASE_NAME)

#define KMC_CodeSetFromName(___name) \
      LP1(0x36, ULONG, KMC_CodeSetFromName , CONST_STRPTR, ___name, a0,\
      , KEYMAPCODES_BASE_NAME)

#define KMC_GetKeymapCodeSetInfo(___keyMap, ___info) \
      LP2(0x3c, ULONG, KMC_GetKeymapCodeSetInfo , CONST struct KeyMap *, ___keyMap, a0, struct KmcDetectInfo *, ___info, a1,\
      , KEYMAPCODES_BASE_NAME)

#endif /* !_INLINE_KEYMAPCODES_H */
