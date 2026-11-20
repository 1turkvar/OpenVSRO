#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>

#include "BSLib/ChunkAllocator.h"
#include "GameServer/CharData.h"
#include "GameServer/GItem.h"

class CInstanceCOS;
class RefObjCommon;

// The item that summons a COS (RTTI CGItemCOSSummoner, vftable 0xAE9E5C, 329 slots, 0x200 bytes;
// TypeID 3-2-1, pool getter sub_492B70): the summoned COS is the character data at +0x190 (its
// record is the CInstanceCOS whose ID the item record keeps in Data).
class CGItemCOSSummoner : public CGItemContainer
{
public:
    // Provided by GS21: CGItemCOSSummoner::ctor (0x492C10), sub_492C80 (deleting 0x495670 through
    // the vector deleting destructor sub_494B80).
    CGItemCOSSummoner();
    virtual ~CGItemCOSSummoner();

    // Provided by GS24: sub_4A2EF0 (shared with CGItemMonsterCapsule).
    virtual void Reset();                                                   // 0
    // Provided by GS21 (0x492BB0): back to s_Pool.
    virtual void vf213(CGObj** ppObj);                                      // 213
    // Provided by GS21 (0x492CF0): an empty character data is released, then CGItem's slot.
    virtual void Release();                                                 // 214
    // 0x492D40
    virtual void WriteToStream(CByteStream* pStream, int nMode);            // 294
    // Provided by GS21 (0x4929F0): &m_CharData.
    virtual CharData* vf303();                                              // 303
    // 0x493790
    virtual void vf304(std::vector<CharData>* pvecData);                    // 304
    // 0x4939F0
    virtual void vf305();                                                   // 305
    // 0x493070
    virtual WORD vf306(DWORD* pdwResult, int nArg2, int nArg3);             // 306
    // 0x493100
    virtual void vf307(int nArg1, WORD* pwResult, int nArg3);               // 307
    // 0x493960
    virtual int SendStateToOwner();                                         // 325
    // 0x493440
    virtual void SetEngagedCOS(CInstanceCOS* pCOS);                         // 326
    // 0x493590
    virtual void SetEngagedCOSforOpenMarket(CInstanceCOS* pCOS);            // 327
    // Provided by GS21 (0x492D20): the state byte the client gets for the COS state bits.
    virtual BYTE GetSummonState(BYTE byState);                              // 328

    // sub_493650 (item in eax; sub_4FB490): takes the lists of pData (the data is cleared).
    void TakeCharData(CharData* pData);

public:
    CharData        m_CharData;     // +190 the summoned COS (m_pRecord: CInstanceCOS)
    DWORD           m_dw1FC;        // +1FC

    // 0xCCEED0 (dynamic initializer: CChunkAllocatorST ctor sub_493DC0, exit function
    // sub_493E90).
    static CChunkAllocatorST<CGItemCOSSummoner> s_Pool;
};

C_ASSERT(FIELD_OFFSET(CGItemCOSSummoner, m_CharData) == 0x190);
C_ASSERT(sizeof(CGItemCOSSummoner) == 0x200);
C_ASSERT(FIELD_OFFSET(CChunkAllocatorST<CGItemCOSSummoner>, m_FreeQue) == 0x10);

// ---------------------------------------------------------------------------------------------
// Provided by the player parts (CGObjPC, GS35 and later)

// sub_4B84F0 (inventory in esi, __stdcall): the slot of the item in the inventory (+0x1C10 of
// the player) from byFirstSlot on, 0xFF without one.
BYTE Inventory_FindItemSlot(void* pInventory, CGItem* pItem, BYTE byFirstSlot);
// sub_4EFA00: the item update of the slot to the player (byMask selects the field: 0x40 the
// COS state byte, 0x80 the remaining seconds).
int GObjPC_SendItemUpdate(CGObjPC* pPC, BYTE bySlot, BYTE byMask, BYTE byValue, DWORD dwValue);
// sub_4EB2C0 (player in ecx, reference object in eax): 1 when the player may summon the COS of
// the reference object, otherwise the error code.
WORD GObjPC_CanSummonCOS(CGObjPC* pPC, const RefObjCommon* pRefCOS);
// slot 329 (+0x524): summons a new COS of the reference object for the item.
BOOL GObjPC_SummonNewCOS(CGObjPC* pPC, const RefObjCommon* pRefCOS, CGItem* pItem,
                         WORD* pwResult);
// slot 330 (+0x528): summons the COS of the character data for the item.
void GObjPC_SummonCOS(CGObjPC* pPC, CharData* pData, CGItem* pItem, WORD* pwResult);
// slot 360 (+0x5A0)
int GObjPC_Slot360(CGObjPC* pPC);
// +0xC0C of the player (non-zero blocks the summon).
inline DWORD GObjPC_GetC0C(CGObjPC* pPC)
{
    return *(DWORD*)((BYTE*)pPC + 0xC0C);
}
