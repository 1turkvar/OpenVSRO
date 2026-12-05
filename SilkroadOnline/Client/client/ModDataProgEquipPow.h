#pragma once

#include "IModData.h"

class CPrim;

// ModDataProgEquipPow (RTTI .?AUModDataProgEquipPow@@; vftable 0xE0C4C8). An IModData payload for a
// "programmed equipment power" modifier. Only the destructor is overridden (vslot 0); Serialize,
// DeserializePayload, CopyPayload and OnSlot1 are inherited from IModData unchanged. The payload owns a
// pooled resource handle at +0x2C that is released at teardown. The 8 bytes at +0x24 and anything past
// +0x2C are not touched by the ported methods, so they are not modelled (bytes absent from the dump).
struct ModDataProgEquipPow : public IModData
{
    // 0xC03C40 (body) / 0xC03CA0 (scalar-deleting thunk): release the +0x2C resource, then the base
    // vptr reset (compiler-emitted).
    virtual ~ModDataProgEquipPow();

    // 0xC5B8F0: release the +0x2C primitive (CResourceMgr::ReleasePrimitiveRef) and clear it.
    void ReleaseResource();

    unsigned char m_reserved24[8];   // +0x24: not referenced by the ported methods
    CPrim*        m_pResource;       // +0x2C: pooled primitive, released at teardown via 0xC5B8F0
};

C_ASSERT(offsetof(ModDataProgEquipPow, m_pResource) == 0x2C);
