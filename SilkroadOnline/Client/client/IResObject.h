#pragma once

#include <windows.h>

// IResObject (RTTI .?AVIResObject@@, vftable 0x00E0B0F4, 5 slots). Abstract polymorphic root, no base
// (not derived from IUnknown / IResourceMgr / CResObject). vptr-only: proven extent 0x04, no fields.
// Base of CResObject and friends (their own batches).
class IResObject
{
public:
    // 0x00BC7F80: install the vftable. Returns this. (IDA marks the standalone copy dead.)
    IResObject();

    // 0x00BCA590 (slot 0 scalar deleting destructor 0x00BCA5A0): the ordinary destructor only
    // reinstalls the vftable. The scalar deleting thunk frees this when its flags bit 0 is set and
    // returns the original this.
    virtual ~IResObject();

    // slots 1..4 (0xB436FD __purecall): four distinct abstract virtuals. Slots 1 / 2 from their caller
    // SWorld::LoadObjectModel (0x9FE760): the packed type the resource manager makes a compound of
    // (CreateCompoundByType) and the general info the compound applies (ApplyGeneralInfo); slots 3 / 4
    // unknown.
    virtual int         GetPackedType() = 0;
    virtual const void* GetGeneralInfo() = 0;
    virtual void ResObjectVFunc3() = 0;
    virtual void ResObjectVFunc4() = 0;
};

C_ASSERT(sizeof(IResObject) == 0x04);
