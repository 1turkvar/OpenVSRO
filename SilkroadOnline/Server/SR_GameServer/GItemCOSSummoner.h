#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>

#include "BSLib/ChunkAllocator.h"
#include "SR_GameServer/InstanceCOS.h"
#include "SR_GameServer/GItemContainer.h"

class CInstanceCOS;
class RefObjCommon;

// The item that summons a COS (RTTI CGItemCOSSummoner, vftable 0xAE9E5C, 329 slots, 0x200 bytes;
// TypeID 3-2-1, pool getter sub_492B70): the summoned COS is the character data at +0x190 (its
// record is the CInstanceCOS whose ID the item record keeps in Data).
class CGItemCOSSummoner : public CGItemContainer
{
public:
    // CGItemCOSSummoner::ctor (0x492C10), sub_492C80 (deleting 0x495670 through the vector
    // deleting destructor sub_494B80); GItemContainer.cpp.
    CGItemCOSSummoner();
    virtual ~CGItemCOSSummoner();

    // sub_4A2EF0 (GItemStorage.cpp; shared with CGItemStorage and CGItemMonsterCapsule).
    virtual void Reset();                                                   // 0
    // CGItemCOSSummoner::vf213 (0x492BB0, GItemContainer.cpp): back to s_Pool.
    virtual void FreeToPool(CGObj** ppObj);                                 // 213
    // CGItemCOSSummoner::vf214 (0x492CF0, GItemContainer.cpp): a character data that is not
    // empty is released, then CGItemContainer's slot.
    virtual void Release();                                                 // 214
    // 0x492D40
    virtual void WriteToStream(CByteStream* pStream, int nMode);            // 294
    // CGItemCOSSummoner::vf303 (0x4929F0)
    virtual CharData* GetCharData() { return &m_CharData; }                 // 303
    // 0x493790
    virtual void RefreshEngagedCOS(std::vector<CharData>* pvecData);        // 304
    // 0x4939F0
    virtual void ReleaseCharData();                                         // 305
    // 0x493070
    virtual WORD DoJob(int* pnCount, CMsg* pMsg, DWORD nArg3);              // 306
    // 0x493100
    virtual void UseSummonOrScroll(CMsg* pMsg, WORD* pwResult, DWORD nArg3); // 307
    // 0x493960
    virtual int SendStateToOwner();                                         // 325
    // 0x493440
    virtual void SetEngagedCOS(CInstanceCOS* pCOS);                         // 326
    // 0x493590
    virtual void SetEngagedCOSforOpenMarket(CInstanceCOS* pCOS);            // 327
    // CGItemCOSSummoner::vf328 (0x492D20, GItemContainer.cpp): the state byte the client gets
    // for the COS state bits: 4 without bit 0, 2 with bits 0 and 1, otherwise 3.
    virtual BYTE GetSummonState(BYTE byState);                              // 328

    // sub_493650 (item in eax; sub_4FB490): takes the lists of pData (the data is cleared).
    void TakeCharData(CharData* pData);

public:
    CharData        m_CharData;     // +190 the summoned COS (m_pRecord: CInstanceCOS)
    DWORD           m_dw1FC;        // +1FC

    // 0xCCEED0 (dynamic initializer: CChunkAllocatorST ctor sub_493DC0, exit function
    // sub_493E90; Free sub_493F50, PopFree sub_494260, AllocItemBlock sub_494580).
    static CChunkAllocatorST<CGItemCOSSummoner> s_Pool;
};

C_ASSERT(FIELD_OFFSET(CGItemCOSSummoner, m_CharData) == 0x190);
C_ASSERT(sizeof(CGItemCOSSummoner) == 0x200);
C_ASSERT(FIELD_OFFSET(CChunkAllocatorST<CGItemCOSSummoner>, m_FreeQue) == 0x10);

// ---------------------------------------------------------------------------------------------
// Provided by the player parts (CGObjPC, GS35 and later)

// sub_4B84F0 (GStorage_FindItemSlotFrom): GStorageOP.h; sub_4EFA00 (GObjPC_SendItemChange):
// GItem.h.

// sub_4EB2C0 (player in ecx, reference object in eax): 1 when the player may summon the COS of
// the reference object, otherwise the error code.
WORD GObjPC_CanSummonCOS(CGObjPC* pPC, const RefObjCommon* pRefCOS);
// slot 329 (+0x524): summons a new COS of the reference object for the item.
BOOL GObjPC_SummonNewCOS(CGObjPC* pPC, const RefObjCommon* pRefCOS, CGItem* pItem,
                         WORD* pwResult);
// slot 330 (+0x528): summons the COS of the character data for the item.
void GObjPC_SummonCOS(CGObjPC* pPC, CharData* pData, CGItem* pItem, WORD* pwResult);
// slot 360 (+0x5A0)
int GObjPC_IsCasting(CGObjPC* pPC);
// +0xC0C of the player (non-zero blocks the summon).
inline DWORD GObjPC_GetC0C(CGObjPC* pPC)
{
    return *(DWORD*)((BYTE*)pPC + 0xC0C);
}
