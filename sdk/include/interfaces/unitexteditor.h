/* Automatically generated function table (sfdc 1.11f)! Do not edit! */

#ifndef UNITEXTEDITOR_INTERFACE_DEF_H
#define UNITEXTEDITOR_INTERFACE_DEF_H

#include <exec/libraries.h>
#include <intuition/intuition.h>
#include <intuition/classes.h>
#include <gadgets/button.h>
#include <gadgets/unitexteditor.h>

#include <exec/interfaces.h>

struct UniTextEditorIFace
{
  struct InterfaceData Data;

#ifdef __cplusplus
  static struct UniTextEditorIFace* CreateIFace(struct Library * _UniTextEditorBase) {
    return (struct UniTextEditorIFace*) GetInterface((struct Library*) _UniTextEditorBase, "main", 1, NULL);
  }

  static void DestroyIFace(struct UniTextEditorIFace* _iface) {
      DropInterface((struct Interface*) _iface);
  }
#endif

  ULONG APICALL (*Obtain)(struct UniTextEditorIFace *Self);
  ULONG APICALL (*Release)(struct UniTextEditorIFace *Self);
  void APICALL (*Expunge)(struct UniTextEditorIFace *Self);
  struct Interface * APICALL (*Clone)(struct UniTextEditorIFace *Self);
  Class * APICALL (*UNITEXTEDITOR_GetClass)(struct UniTextEditorIFace* Self);
};

#endif /* UNITEXTEDITOR_INTERFACE_DEF_H */
