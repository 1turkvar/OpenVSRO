#pragma once

#include <list>
#include <string>

#include "SR_GameServer/AQBase.h"
#include "SR_GameServer/StorageUpdate.h"
#include "SR_GameServer/GStorageOP.h"

class CMsg;

// One item of a trade side (RTTI trade_item, vftable 0xAE3508, 0x18 bytes; deleting destructor
// 0x43bff0). The copy made for a job (inlined in TRADE_SIDE::CopyTo) takes +08, +09 and +10
// only; +04 and +0C are never set.
class trade_item
{
public:
    trade_item() {}
    trade_item(const trade_item& src)
    {
        m_bySlot = src.m_bySlot;
        m_byDestSlot = src.m_byDestSlot;
        m_nDBID = src.m_nDBID;
    }
    virtual ~trade_item() {}                                                // 0

public:
    DWORD       m_dw04;         // +04
    BYTE        m_bySlot;       // +08
    BYTE        m_byDestSlot;   // +09 the slot in the receiver's inventory
    DWORD       m_dw0C;         // +0C
    __int64     m_nDBID;        // +10 the DBID of the item
};

C_ASSERT(FIELD_OFFSET(trade_item, m_bySlot) == 0x08);
C_ASSERT(FIELD_OFFSET(trade_item, m_nDBID) == 0x10);
C_ASSERT(sizeof(trade_item) == 0x18);

// What one player of a trade gives (0x40 bytes): the player, a name, the gold and the items.
struct TRADE_SIDE
{
    typedef std::list<trade_item*> ItemList;

    // sub_43C010
    TRADE_SIDE();
    // sub_43C080
    ~TRADE_SIDE();

    // sub_43C110 (side in edi): the values, the items (deleted) and the name.
    void Clear();
    // trade_item::ctor of the analysis (0x43C170): the values and the name into *pDest and a
    // copy of every item appended to its list (the list is not emptied first). Returns false
    // (the result of the last loop compare).
    bool CopyTo(TRADE_SIDE* pDest) const;
    // sub_47EF00 (__stdcall; CTradeMgr::SendSideItems): the ID, the item count (BYTE) and per
    // item of the list (found by its DBID in the inventory of the side's player, asserted) the
    // inventory slot (only with bWithSlot), the index and the item (mode 1), through the
    // shared stream g_PCDataStream.
    void WriteItems(CMsg* pMsg, BOOL bWithSlot) const;

    DWORD           dwID;       // +00
    std::string     strName;    // +04
    DWORD           dwCharID;   // +20
    DWORD           dwStep;     // +24
    __int64         nGold;      // +28
    ItemList        listItem;   // +30
};

C_ASSERT(FIELD_OFFSET(TRADE_SIDE, strName) == 0x04);
C_ASSERT(FIELD_OFFSET(TRADE_SIDE, nGold) == 0x28);
C_ASSERT(FIELD_OFFSET(TRADE_SIDE, listItem) == 0x30);
C_ASSERT(sizeof(TRADE_SIDE) == 0x40);

// The two sides of a trade (0x90 bytes; AQ_ItemXChanger + 0x28, the exchange code of GS10 and
// later).
struct TRADE_INFO
{
    // sub_43C2B0 (__stdcall): the sides, then Reset.
    TRADE_INFO();
    // sub_43C7B0 (__stdcall): the sides.
    ~TRADE_INFO() {}

    // sub_43C320 (trade in ebx)
    void Reset();
    // sub_43C370 (trade in eax; Exchange): TRUE when a side gives gold or there are items.
    BOOL HasContent() const;
    // sub_43C3B0 (destination in eax, source in ecx): the result of the second side's copy.
    bool CopyTo(TRADE_INFO* pDest) const;
    // sub_471700 (trade in ecx, ID in edx; SellFMarketItem, the trade and the flea market
    // parts): appends the item to the list of the side of the ID (side 1 when the ID is its
    // dwID, side 0 otherwise; more than 12 items assert). *pbyIndex is the index of the new
    // entry, 0 when the item is in the list already (0xFF only while asserting).
    void AddItem(DWORD dwID, trade_item* pItem, BYTE* pbyIndex);

    // The trade helpers of TradeMgr.cpp (the trade_p2p of the log strings).
    // sub_47ED80 (trade in esi, ID in edx): the side of the ID, NULL when there is none.
    TRADE_SIDE* FindSide(DWORD dwID);
    // sub_47EDA0 (trade in esi, ID in edx): the item count of the side of the ID, 0 when there
    // is none.
    DWORD GetItemCount(DWORD dwID) const;
    // sub_47EDC0 (trade in eax, index in bl; ID, out pushed): the item at the index leaves the
    // list of the side of the ID (side 1 when it is its dwID, side 0 otherwise) and is
    // deleted; *pnDBID is its DBID. FALSE when the index is beyond the list (an index of 12
    // or more asserts).
    BOOL RemoveItem(DWORD dwID, BYTE byIndex, __int64* pnDBID);
    // sub_47EE70 (trade in ecx): the gold of the side of the ID; negative values are ignored.
    void SetGold(DWORD dwID, __int64 nGold);
    // sub_47EEB0 (trade in ecx, ID in edx; DBID pushed): an item with the DBID is in the list
    // of the side of the ID.
    BOOL HasItem(DWORD dwID, __int64 nDBID) const;
    // sub_47F0B0 (trade in esi): both sides have an ID and both players are present.
    BOOL BothPresent() const;
    // trade_p2p::VerifyLoadedItemValidity (sub_47F0F0, trade in eax; Exchange): every item of
    // both lists is in the inventory of its side's player with the same DBID, and no summoned
    // pet item (TypeID 3/2/1/1 or 3/2/1/2, not bionic) has its pet out (slot 375, logged to
    // InteractionAbuser.log). FALSE when a check fails.
    BOOL VerifyLoadedItemValidity() const;
    // sub_4801B0 (__stdcall; Exchange): the free inventory slots of the receiver from 13 on
    // become the destination slots (+09) of the items of each side. FALSE when the receiver
    // has too few empty slots or no free slot is found.
    BOOL AssignReceiverSlots();

    DWORD           dwContextID; // +00
    DWORD           dwStep;     // +04
    TRADE_SIDE      aSide[2];   // +08
    int             nContext;   // +88 -1 after Reset
    DWORD           dwSlotIndex; // +8C
};

C_ASSERT(FIELD_OFFSET(TRADE_INFO, aSide) == 0x08);
C_ASSERT(FIELD_OFFSET(TRADE_INFO, nContext) == 0x88);
C_ASSERT(sizeof(TRADE_INFO) == 0x90);

// The kinds of a trade (TRADE_INFO::nContext of an AQ_ItemXChanger).
enum
{
    TRADE_CONTEXT_EXCHANGE      = 0,    // two players (CTradeMgr, 0xD6A95C)
    TRADE_CONTEXT_FMARKET_SELL  = 1,
    TRADE_CONTEXT_FMARKET_BUY   = 2,
    TRADE_CONTEXT_PC_3          = 3,    // answered to the player of side 1 (slot 373)
    TRADE_CONTEXT_PC_4          = 4,
};

// AQ_ItemXChanger (vftable 0xAE3544, 0x208 bytes): the database part of a trade between two
// players.
class AQ_ItemXChanger : public CGameAQJobT<AQ_ItemXChanger>
{
public:
    // AQ_ItemXChanger::ctor (0x43c6b0)
    AQ_ItemXChanger();
    // sub_43C730 (deleting vf00 0x4464b0): ReleaseId, then the members.
    virtual ~AQ_ItemXChanger();                                             // 0

    // AQ_ItemXChanger::vf02 (0x43f3b0)
    virtual void ReleaseId();                                               // 2
    // AQ_ItemXChanger::vf06 (0x43fb20): _STRG_MOVEITEM_NEW for every item of both sides
    // (looked up in the receiver's inventory), then the remaining gold of each side that gives
    // gold.
    virtual bool Execute();                                                 // 6
    // AQ_ItemXChanger::vf07 (0x43fe50) / vf08 (0x43ff40): OnUnpost, then the answer by the
    // context of the trade (m_Trade.nContext): 0 CTradeMgr (0xD6A95C), 1 / 2 the flea market
    // manager, 3 / 4 the player of side 1 (slot 373; false without one). True otherwise.
    virtual bool OnComplete();                                              // 7
    virtual bool OnFail();                                                  // 8
    // AQ_ItemXChanger::vf09 (0x43fa80): both players busy (slot 342 1).
    virtual void OnPost();                                                  // 9
    // AQ_ItemXChanger::vf10 (0x43fad0): both players free again (slot 342 0).
    virtual void OnUnpost();                                                // 10

    // sub_43F3F0 (update in eax; job, trade on the stack): the owner task, a copy of the
    // trade (and of the update for the contexts 3 / 4), the remaining gold of the sides that
    // give gold, the checks of every traded item (no equipment slot, found in the receiver's
    // inventory, a DBID) and the item logs of the exchange contexts. FALSE (logged) when a
    // check fails.
    BOOL Init(const STORAGE_UPDATE* pUpdate, const TRADE_INFO* pTrade);

public:
    TRADE_INFO      m_Trade;            // +028
    __int64         m_nResult;          // +0B8 the return value of _STRG_MOVEITEM_NEW
    __int64         m_anRemainGold[2];  // +0C0 per side, -1 when the side gives no gold
    STORAGE_UPDATE  m_Update;           // +0D0
};

C_ASSERT(FIELD_OFFSET(AQ_ItemXChanger, m_Trade) == 0x28);
C_ASSERT(FIELD_OFFSET(AQ_ItemXChanger, m_nResult) == 0xB8);
C_ASSERT(FIELD_OFFSET(AQ_ItemXChanger, m_anRemainGold) == 0xC0);
C_ASSERT(FIELD_OFFSET(AQ_ItemXChanger, m_Update) == 0xD0);
C_ASSERT(sizeof(AQ_ItemXChanger) == 0x208);

AQ_JOB_POOL_DECL(AQ_ItemXChanger);

// ---------------------------------------------------------------------------------------------
// CFMarketManager is in FleaMarket.h

class CFMarketManager;

// ---------------------------------------------------------------------------------------------
// Provided by the storage part

class CGObjChar;
class CGItem;
// CGStorage::FindItemByDBID (0x4B85F0, storage in esi; GStorageOP.cpp): the item with the
// DBID, NULL when there is none.
class CPCInventory;
inline CGItem* Storage_FindItemByDBID(CPCInventory* pStorage, __int64 nDBID)
{
    return GStorage_FindItemByDBID((CGStorage*)pStorage, nDBID);
}
