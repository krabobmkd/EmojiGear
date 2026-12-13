/* Automatically generated function table (sfdc 1.11f)! Do not edit! */

#ifndef UNIBUTTON_INTERFACE_DEF_H
#define UNIBUTTON_INTERFACE_DEF_H

#include <exec/libraries.h>
#include <intuition/intuition.h>
#include <intuition/classes.h>
#include <gadgets/button.h>
#include <gadgets/unibutton.h>

#include <exec/interfaces.h>

struct UniButtonIFace
{
  struct InterfaceData Data;

#ifdef __cplusplus
  static struct UniButtonIFace* CreateIFace(struct Library * _UniButtonBase) {
    return (struct UniButtonIFace*) GetInterface((struct Library*) _UniButtonBase, "main", 1, NULL);
  }

  static void DestroyIFace(struct UniButtonIFace* _iface) {
      DropInterface((struct Interface*) _iface);
  }
#endif

  ULONG APICALL (*Obtain)(struct UniButtonIFace *Self);
  ULONG APICALL (*Release)(struct UniButtonIFace *Self);
  void APICALL (*Expunge)(struct UniButtonIFace *Self);
  struct Interface * APICALL (*Clone)(struct UniButtonIFace *Self);
  Class * APICALL (*UNIBUTTON_GetClass)(struct UniButtonIFace* Self);
};

#endif /* UNIBUTTON_INTERFACE_DEF_H */
