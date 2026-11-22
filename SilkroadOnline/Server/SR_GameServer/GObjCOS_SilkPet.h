#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/ChunkAllocator.h"
#include "SR_GameServer/TJ_CompositeItemKeeperForPet.h"

// GObjCOS_SilkPet.cpp: the pick-up pet of the item mall (TypeID 1-2-3, the factory's fourth COS
// pool): a fixed inventory of 28 slots and a rent end.

// ---------------------------------------------------------------------------------------------
// CGObjCOS_SilkPet (vftable 0xAF270C, 403 slots; CBase part vftable_4 0xAF2D5C): runtime class
// 0xADEAE8 ("CGObjCOS_SilkPet", 0x1E08 bytes, no factory, base CGObjCOS_Pet).

class CGObjCOS_SilkPet : public CGObjCOS_Pet
{
    BS_DECLARE_RUNTIME_CLASS(CGObjCOS_SilkPet)          // CBase slot 0 (0x4D48D0)

public:
    // CGObjCOS_SilkPet::ctor (0x4D6E70)
    CGObjCOS_SilkPet();
    // sub_4D6ED0 (CBase slot 1 0x4D9410, the deleting destructor)
    virtual ~CGObjCOS_SilkPet();

    // sub_4D6F20: jumps to CGObjCOS_Pet::Reset.
    virtual void Reset();                                   // 0
    // 0x4D6FE0: CGObjCOS::Update.
    virtual void Update(float fElapsed);                    // 211
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);    // 212 (0x4D6F40)
    virtual void FreeToPool(CGObj** ppObj);                 // 213 (0x4D6E10)
    // j_CGObjCOS_Pet::vf214 (0x4D6F30, folded with CGObjCOS_GoldPet's slot 214).
    virtual void Release();                                 // 214
    // 0x4D6F70: 28 usable slots of the reference inventory size.
    virtual int CreateInventory(DWORD dwArg1);              // 349
    // 0x4D6FF0: the rent of the pet ends: logged (0xD5) and despawned.
    virtual void OnTick30s();                               // 368

    static CChunkAllocatorST<CGObjCOS_SilkPet> s_Pool;      // 0xCD3840
};

C_ASSERT(sizeof(CGObjCOS_SilkPet) == 0x1E08);
