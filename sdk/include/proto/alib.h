#ifndef EG_SDK_PROTO_ALIB_H
#define EG_SDK_PROTO_ALIB_H
/* This project's sdk/include is prepended to the search path ahead of the
 * NDK/SDK for the custom utf8rastport/unitexteditor/unibutton headers, so
 * this file shadows the real proto/alib.h on every target. On AmigaOS3
 * the m68k NDK ships proto/alib.h (CallHookPkt() etc); on AmigaOS4 the SDK
 * only ships clib/alib_protos.h under that name - use #include_next to
 * fall through to whichever one the current toolchain actually provides.
 */
#ifdef __amigaos4__
# include <clib/alib_protos.h>
#else
# include_next <proto/alib.h>
#endif
#endif /* EG_SDK_PROTO_ALIB_H */
