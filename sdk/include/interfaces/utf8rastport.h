/* Automatically generated function table (sfdc 1.11f)! Do not edit! */

#ifndef UTF8RASTPORT_INTERFACE_DEF_H
#define UTF8RASTPORT_INTERFACE_DEF_H

#include <exec/libraries.h>
#include <exec/types.h>
#include <graphics/rastport.h>
#include <graphics/gfx.h>
#include <utility/tagitem.h>
#include <intuition/screens.h>
#include <libraries/utf8rastport.h>

#include <exec/interfaces.h>

struct URPIFace
{
  struct InterfaceData Data;

#ifdef __cplusplus
  static struct URPIFace* CreateIFace(struct Library * _URPBase) {
    return (struct URPIFace*) GetInterface((struct Library*) _URPBase, "main", 1, NULL);
  }

  static void DestroyIFace(struct URPIFace* _iface) {
      DropInterface((struct Interface*) _iface);
  }
#endif

  ULONG APICALL (*Obtain)(struct URPIFace *Self);
  ULONG APICALL (*Release)(struct URPIFace *Self);
  void APICALL (*Expunge)(struct URPIFace *Self);
  struct Interface * APICALL (*Clone)(struct URPIFace *Self);
  struct URPDrawContext * APICALL (*URPDC_Create)(struct URPIFace* Self, CONST STRPTR name);
  VOID APICALL (*URPDC_Retain)(struct URPIFace* Self, struct URPDrawContext * dc);
  VOID APICALL (*URPDC_Release)(struct URPIFace* Self, struct URPDrawContext * dc);
  LONG APICALL (*URPDC_AddFont)(struct URPIFace* Self, struct URPDrawContext * dc, CONST STRPTR fontPath, LONG pointSize, ULONG flags);
  VOID APICALL (*URPDC_RemoveFont)(struct URPIFace* Self, struct URPDrawContext * dc, CONST STRPTR fontPath, LONG pointSize);
  VOID APICALL (*URPDC_FlushFonts)(struct URPIFace* Self, struct URPDrawContext * dc);
  VOID APICALL (*URPDC_ChangeFontsSize)(struct URPIFace* Self, struct URPDrawContext * dc, ULONG nPointSize, ULONG fontMask);
  VOID APICALL (*URPDC_SetAttribsA)(struct URPIFace* Self, struct URPDrawContext * dc, ULONG * taglist);
  VOID APICALL (*URPDC_SetPreferenceFlags)(struct URPIFace* Self, struct URPDrawContext * dc, ULONG flags);
  ULONG APICALL (*URPDC_GetPreferenceFlags)(struct URPIFace* Self, CONST struct URPDrawContext * dc);
  VOID APICALL (*URPDC_FlushGlyphCache)(struct URPIFace* Self, struct URPDrawContext * dc);
  VOID APICALL (*URPDC_SetStyle)(struct URPIFace* Self, struct URPDrawContext * dc, ULONG styleBits);
  VOID APICALL (*URPDC_SetDrawColor)(struct URPIFace* Self, struct URPDrawContext * dc, ULONG textRGB, ULONG backgroundRGB);
  VOID APICALL (*URPDC_SetDrawColorFromPen)(struct URPIFace* Self, struct URPDrawContext * dc, struct Screen * screen, LONG txtPen, LONG bgPen);
  VOID APICALL (*URPDC_GetFontLineMetrics)(struct URPIFace* Self, struct URPDrawContext * dc, struct URPTextMetric * out);
  VOID APICALL (*URPDC_TextSizeUTF8)(struct URPIFace* Self, struct URPDrawContext * dc, CONST STRPTR utf8, LONG maxChars, struct URPTextMetric * out);
  VOID APICALL (*URPDC_HorizontalOffsetArrayUTF8)(struct URPIFace* Self, struct URPDrawContext * dc, CONST STRPTR utf8, LONG maxChars, LONG * arrayout);
  VOID APICALL (*URPDrawTextUTF8)(struct URPIFace* Self, struct RastPort * rp, struct URPDrawContext * dc, struct URPTextPos * pos, CONST STRPTR utf8, ULONG maxChars);
  VOID APICALL (*URPDC_SetDrawScreen)(struct URPIFace* Self, struct URPDrawContext * dc, struct Screen * screen);
  VOID APICALL (*URPDC_UpdateColorMap)(struct URPIFace* Self, struct URPDrawContext * dc, struct Screen * screen);
  ULONG APICALL (*URPDC_RemapRGB24ToPen8)(struct URPIFace* Self, struct URPDrawContext * dc, CONST UBYTE * srcRGB, UBYTE * dstPen, ULONG pixelCount);
};

#endif /* UTF8RASTPORT_INTERFACE_DEF_H */
