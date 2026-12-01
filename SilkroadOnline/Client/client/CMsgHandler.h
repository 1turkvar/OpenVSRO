#pragma once

#include <windows.h>

// CMsgHandler (RTTI .?AVCMsgHandler@@, vftable 0x00E09140, 1 slot). Abstract root interface, no base.
// A one-slot message-handler interface: CGFXMainFrame derives from CObjChild and CMsgHandler and
// supplies the real handler body. The sole slot is pure (__purecall 0xB436FD in the base table), so
// CMsgHandler itself only installs its vptr. The object is a bare 4-byte vptr with no fields.
class CMsgHandler
{
public:
    // 0x00BA3BF0: install the CMsgHandler vftable and return this. The original body is an unreferenced
    // (dead) standalone constructor; a derived class reaches it through its own base-constructor call.
    CMsgHandler();

    // vslot 0: pure (__purecall). The declaring class supplies the body; the signature is not recovered
    // from the one-slot base table, so it is modelled as a no-argument pure virtual.
    virtual void HandleMessage() = 0;
};
