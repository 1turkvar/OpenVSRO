#pragma once

#include <windows.h>

// CObj (RTTI .?AVCObj@@, vftable 0xD94894). Polymorphic root class with no base. The object is a
// bare 4-byte vptr; G19 proves only +0x00, and the exact full object size beyond that vptr prefix
// is unresolved, so the 4-byte layout is the working hypothesis. The vftable has three slots, in
// this declaration order: two class-metadata accessors, then the (scalar deleting) destructor.
class CObj
{
public:
    // 0x5CD460: return the address of the global class-metadata record (0x0110F8FC). No object access.
    virtual void* GetClassMetadataAddress();                    // vslot 0  (entry 0xD94894)
    // 0x5CD470: return the global class-metadata value dword (0x0110F908). No object access.
    virtual int GetClassMetadataValue();                        // vslot 1  (entry 0xD94898)
    // 0x5CD450 (scalar deleting destructor 0x5CD480, entry 0xD9489C): reset the vftable only; no
    // field cleanup and no free. The compiler-emitted scalar deleting thunk additionally frees this
    // through the BSLib pool (operator delete -> MemCacheFree 0xB96130) when its flags bit 0 is set,
    // and returns the original this.
    virtual ~CObj();                                            // vslot 2

public:
    // 0xB92870: install the CObj vftable and return this. (The copy-constructor candidate 0x5CD4A0
    // only installs the vftable too, but is dead/unreferenced in G19 and is omitted.)
    CObj();
};

C_ASSERT(sizeof(CObj) == 4);
