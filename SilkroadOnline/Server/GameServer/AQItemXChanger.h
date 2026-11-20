#pragma once

#include <list>
#include <string>

#include "GameServer/AQBase.h"
#include "GameServer/StorageUpdate.h"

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
        m_by09 = src.m_by09;
        m_n10 = src.m_n10;
    }
    virtual ~trade_item() {}                                                // 0

public:
    DWORD       m_dw04;         // +04
    BYTE        m_bySlot;       // +08
    BYTE        m_by09;         // +09
    DWORD       m_dw0C;         // +0C
    __int64     m_n10;          // +10
};

C_ASSERT(FIELD_OFFSET(trade_item, m_bySlot) == 0x08);
C_ASSERT(FIELD_OFFSET(trade_item, m_n10) == 0x10);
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

    DWORD           dwID;       // +00
    std::string     strName;    // +04
    DWORD           dw20;       // +20
    DWORD           dw24;       // +24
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

    DWORD           dw00;       // +00
    DWORD           dw04;       // +04
    TRADE_SIDE      aSide[2];   // +08
    int             n88;        // +88 -1 after Reset
    DWORD           dw8C;       // +8C
};

C_ASSERT(FIELD_OFFSET(TRADE_INFO, aSide) == 0x08);
C_ASSERT(FIELD_OFFSET(TRADE_INFO, n88) == 0x88);
C_ASSERT(sizeof(TRADE_INFO) == 0x90);

// The kinds of a trade (TRADE_INFO::n88 of an AQ_ItemXChanger).
enum
{
    TRADE_CONTEXT_EXCHANGE      = 0,    // two players (the trade manager 0xD6A95C)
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
    // context of the trade (m_Trade.n88): 0 the trade manager 0xD6A95C, 1 / 2 the flea market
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
// Provided by the trade (GS19) and flea market (GS17) parts

class CManager_D6A95C;
class CFMarketManager;
extern CManager_D6A95C* g_pManager_D6A95C;      // 0xD6A95C (the trade sessions)
// sub_480530 (__stdcall): the trade of the player ID ended with the exchange done.
void TradeManager_OnExchanged(CManager_D6A95C* pMgr, DWORD dwID);
// CloseTradeSession (0x4806d0, manager in eax): closes the session of the player with the error.
void TradeManager_CloseSession(CManager_D6A95C* pMgr, int nZero, DWORD dwID, WORD wError);
// sub_4743E0 / sub_474430 (manager in edi): the flea market sale / purchase of the player ID
// was saved.
void FMarketManager_OnSold(CFMarketManager* pMgr, DWORD dwID);
void FMarketManager_OnBought(CFMarketManager* pMgr, DWORD dwID);
// sub_474320 (__stdcall): the flea market operation of the player ID failed with the error.
void FMarketManager_OnFailed(CFMarketManager* pMgr, DWORD dwID, WORD wError);

// ---------------------------------------------------------------------------------------------
// Provided by GS15 (the manager 0xD6A94C) and the storage part

// sub_468A80 (character in ecx, other character in edx, the rest on the stack): an _LogItem
// row of the character (only for players): the operation, the from / to slots, the 64-bit
// value (the item's slot 1 or a gold amount), the item. The caller asserts the manager first;
// the manager itself is not passed (dropped by the optimizer).
class CManager_D6A94C;
class CGObjChar;
class CGItem;
void Manager_D6A94C_LogItem(CManager_D6A94C* pMgr, CGObjChar* pChar, CGObjChar* pOther,
                            BYTE byOperation, BYTE byFrom, BYTE byTo, DWORD dwZero,
                            __int64 nValue, CGItem* pItem, const char* pszDesc, DWORD dw11,
                            DWORD dw12);
// CGStorage::FindItemByDBID (0x4B85F0, storage in esi): the item with the DBID, NULL when
// there is none.
class CPCInventory;
CGItem* Storage_FindItemByDBID(CPCInventory* pStorage, __int64 nDBID);
