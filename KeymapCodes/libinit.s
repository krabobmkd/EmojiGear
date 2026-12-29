;---------------------------------------------------------------------------
; libinit.s - romtag, function table and open/close/expunge of
; keymapcodes.library. Same scheme as libutf8rastport/libinit.s.
;---------------------------------------------------------------------------

        NOLIST

        INCLUDE "exec/types.i"
        INCLUDE "exec/libraries.i"
        INCLUDE "exec/lists.i"
        INCLUDE "exec/alerts.i"
        INCLUDE "exec/initializers.i"
        INCLUDE "exec/resident.i"

        LIST

_LVORemove      EQU     -252
_LVOFreeMem     EQU     -210

        ; what is allocated as the library base
        STRUCTURE KmcLib,0
                STRUCT  kb_Lib,LIB_SIZE
                ULONG   kb_SysBase
                ULONG   kb_SegList
        LABEL KmcLib_SIZEOF

; must be the same as VersionString in keymapcodes_lib.c
VERSION         EQU     1
REVISION        EQU     0

CALL    MACRO
        jsr     _LVO\1(a6)
        ENDM

;---------------------------------------------------------------------------

        XREF    _KMC_GetKeymapCodeSet
        XREF    _KMC_CodeToUnicode
        XREF    _KMC_UnicodeToCode
        XREF    _KMC_CodeSetName
        XREF    _KMC_CodeSetFromName
        XREF    _KMC_GetKeymapCodeSetInfo

        XREF    _CLibInit
        XREF    _CLibClose
        XREF    _CLibExpunge

        XREF    _Lib_ID
        XREF    _VersionString

;---------------------------------------------------------------------------

        ; first in the output, see amiga_library.ld
        SECTION __libinit,CODE

        XDEF    __start

; running the library as a program does nothing
__start:
        moveq   #-1,d0
        rts

;---------------------------------------------------------------------------

RomTag:
        DC.W    RTC_MATCHWORD
        DC.L    RomTag
        DC.L    EndCode
        DC.B    RTF_AUTOINIT
        DC.B    VERSION
        DC.B    NT_LIBRARY
        DC.B    0
        DC.L    _Lib_ID
        DC.L    _VersionString
        DC.L    LibInitTable

        CNOP    0,4

LibInitTable:
        DC.L    KmcLib_SIZEOF
        DC.L    LibFuncTable
        DC.L    0
        DC.L    LibInit

LibFuncTable:
        DC.L    LibOpen
        DC.L    LibClose
        DC.L    LibExpunge
        DC.L    0               ; reserved
        ; V1, same order as sdk/sfd/keymapcodes_lib.sfd
        DC.L    _KMC_GetKeymapCodeSet
        DC.L    _KMC_CodeToUnicode
        DC.L    _KMC_UnicodeToCode
        DC.L    _KMC_CodeSetName
        DC.L    _KMC_CodeSetFromName
        DC.L    _KMC_GetKeymapCodeSetInfo
        DC.L    -1

;---------------------------------------------------------------------------
        XDEF    _SysBase
_SysBase:
SysBase:        DC.L 0

; D0 = library base, A0 = seglist, A6 = SysBase. Returns the base.
LibInit:
        movem.l a5,-(sp)
        move.l  d0,a5
        move.l  a6,kb_SysBase(a5)
        move.l  a6,SysBase
        move.l  a0,kb_SegList(a5)
        move.w  #VERSION,LIB_VERSION(a5)
        move.w  #REVISION,LIB_REVISION(a5)
        clr.w   LIB_OPENCNT(a5)
        move.l  a5,d0
        movem.l (sp)+,a5
        rts

;---------------------------------------------------------------------------

; A6 = library base, under Forbid(). Returns the base, or 0 on failure.
LibOpen:
        tst.w   LIB_OPENCNT(a6)
        bne.s   .opened
        jsr     _CLibInit
        tst.l   d0
        beq.s   .opened         ; 0 is success
        moveq   #0,d0
        rts
.opened:
        addq.w  #1,LIB_OPENCNT(a6)
        bclr    #LIBB_DELEXP,LIB_FLAGS(a6)
        move.l  a6,d0
        rts

;---------------------------------------------------------------------------

; A6 = library base. Returns the seglist if expunged, else 0.
LibClose:
        subq.w  #1,LIB_OPENCNT(a6)
        bne.s   .users
        jsr     _CLibClose
.users:
        btst    #LIBB_DELEXP,LIB_FLAGS(a6)
        bne.s   .delayed
        moveq   #0,d0
        rts
.delayed:
        tst.w   LIB_OPENCNT(a6)
        beq.s   DoExpunge
        bclr    #LIBB_DELEXP,LIB_FLAGS(a6)
        moveq   #0,d0
        rts

;---------------------------------------------------------------------------

; A6 = library base. Returns the seglist if no users, else 0 and delays.
LibExpunge:
        tst.w   LIB_OPENCNT(a6)
        beq.s   DoExpunge
        bset    #LIBB_DELEXP,LIB_FLAGS(a6)
        moveq   #0,d0
        rts

DoExpunge:
        movem.l d2/a5/a6,-(sp)
        jsr     _CLibExpunge
        move.l  a6,a5
        move.l  kb_SysBase(a5),a6
        move.l  kb_SegList(a5),d2
        move.l  a5,a1
        CALL    Remove
        move.l  a5,a1
        moveq   #0,d0
        move.w  LIB_NEGSIZE(a5),d0
        sub.l   d0,a1
        add.w   LIB_POSSIZE(a5),d0
        CALL    FreeMem
        move.l  d2,d0
        movem.l (sp)+,d2/a5/a6
        rts

;---------------------------------------------------------------------------
EndCode:
        END
