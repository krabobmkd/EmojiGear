/* Automatically generated header (sfdc 1.11f)! Do not edit! */

#ifndef CLIB_KEYMAPCODES_PROTOS_H
#define CLIB_KEYMAPCODES_PROTOS_H

/*
**   $VER: keymapcodes_protos.h $VER: keymapcodes_lib.sfd 1.0 (27.12.2026) $VER: keymapcodes_lib.sfd 1.0 (27.12.2026)
**
**   C prototypes. For use with 32 bit integers only.
**
**   Copyright (c) 2001 Amiga, Inc.
**       All Rights Reserved
*/

#include <exec/libraries.h>
#include <exec/types.h>
#include <devices/keymap.h>
#include <libraries/keymapcodes.h>

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */


/* "keymapcodes.library" */
/*
------ Detection (call it from a Process) ------
*/

ULONG KMC_GetKeymapCodeSet(CONST struct KeyMap * keyMap);

/*------ Conversions (pure, callable from any task) ------*/

ULONG KMC_CodeToUnicode(ULONG codeSet, ULONG code);
ULONG KMC_UnicodeToCode(ULONG codeSet, ULONG unicode);

/*------ Charset names ------*/

CONST_STRPTR KMC_CodeSetName(ULONG codeSet);
ULONG KMC_CodeSetFromName(CONST_STRPTR name);

/*------ Detection details (call it from a Process) ------*/

ULONG KMC_GetKeymapCodeSetInfo(CONST struct KeyMap * keyMap, struct KmcDetectInfo * info);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CLIB_KEYMAPCODES_PROTOS_H */
