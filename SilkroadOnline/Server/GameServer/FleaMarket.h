#pragma once

#include <winsock2.h>
#include <windows.h>

#include <string>
#include <vector>

#include <hash_map>

#include "BSLib/BSDebug.h"
#include "BSLib/ChunkAllocator.h"
#include "GameServer/AQItemXChanger.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameSingleton.h"
#include "GameServer/GObj.h"

class CMsg;
class CGObjPC;
class CGObjChar;
class CGItem;
class CByteStream;
class CPCInventory;
struct FMARKET_INFO;

// The flea market (the stall of a player) of the game server (FleaMarket.cpp of
// SR_GameServer in the original source tree). The stalls are pool objects of the
// flea market manager (CFMarketManager, 0xCCECC8); the owner and every visitor point to
// the stall (+0x1CC4 of the player).

// One item offered by a stall (0x20 bytes).
struct FMARKET_SLOT
{
    // Inlined in the constructor of FMARKET_INFO.
    FMARKET_SLOT()
    {
        Reset();
    }

    // sub_4717B0 (slot in eax; also inlined in sub_4719C0 and FMARKET_INFO::Reset). +0C is
    // never touched.
    void Reset()
    {
        nSerial = 0;
        bySlot = 0xFF;
        wCount = 0;
        nPrice = 0;
        pItem = NULL;
        dw1C = 0;
    }

    // sub_4719C0 (inventory slot in al, owner in ecx; slot, stall data and request pushed): the
    // item of the inventory slot with the count, the price and the DWORD of the request. 1 on
    // success; otherwise the slot is reset and the error returned (0x3C55 returns without the
    // reset).
    WORD Set(CGObjPC* pOwner, BYTE byInvSlot, const FMARKET_INFO* pInfo, CMsg* pMsg);

    __int64     nSerial;    // +00 slot 224 of the item
    BYTE        bySlot;     // +08 the inventory slot, 0xFF when the slot is empty
    WORD        wCount;     // +0A
    DWORD       dw0C;       // +0C
    __int64     nPrice;     // +10 0 .. 9,999,999,999
    CGItem*     pItem;      // +18
    DWORD       dw1C;       // +1C read from the request, never 0 for a used slot
};

C_ASSERT(FIELD_OFFSET(FMARKET_SLOT, bySlot) == 0x08);
C_ASSERT(FIELD_OFFSET(FMARKET_SLOT, wCount) == 0x0A);
C_ASSERT(FIELD_OFFSET(FMARKET_SLOT, nPrice) == 0x10);
C_ASSERT(FIELD_OFFSET(FMARKET_SLOT, pItem) == 0x18);
C_ASSERT(sizeof(FMARKET_SLOT) == 0x20);

// The data of a stall (0x190 bytes, CFleaMarket + 0x10).
struct FMARKET_INFO
{
    typedef std::vector<CGObjPC*> ParticipantVector;

    enum { SLOT_COUNT = 10 };

    // sub_4717D0 (__stdcall): the members, then Reset.
    FMARKET_INFO();
    // sub_472290 (__stdcall)
    ~FMARKET_INFO() {}

    // sub_471B70 (data in esi)
    void Reset();
    // sub_471D90 (data in ebx, request in ecx, owner pushed): the title of the request (1 ..
    // 64 characters, 0x3C09 otherwise); for the owners of sub_4F0A00 the name of the owner and
    // a random suffix of the manager instead. The owner becomes the first participant (asserted
    // to be the only one). 1.
    WORD Open(CMsg* pMsg, CGObjPC* pOwner);
    // sub_471E80 (data in eax, slot in dl): 1 when a used slot offers the inventory slot.
    BOOL IsSlotListed(BYTE byInvSlot) const;
    // sub_471EB0 (packet in eax; data, excluded participant pushed): the message, the two
    // BYTEs, the slots and the IDs of the visitors (the count is the participants less two).
    void Write(CMsg* pMsg, CGObjPC* pExclude);
    // sub_471F90 (__stdcall): the used slots (index, the item through the stream 0xCD3A80,
    // inventory slot, count, price), then 0xFF.
    void WriteSlots(CMsg* pMsg);
    // sub_4721B0 (data in eax, owner in ebx): every slot takes the item of its inventory slot
    // again when the serial still matches, NULL otherwise.
    void RelinkItems(CGObjPC* pOwner);

    // Inlined in sub_472E20 (case 2): the first empty slot, 0xFF without one.
    BYTE FindFreeSlot() const
    {
        for (int i = 0; i < SLOT_COUNT; ++i)
        {
            if (!m_aSlot[i].pItem)
                return (BYTE)i;
        }
        return 0xFF;
    }

    std::string         m_strTitle;             // +000 shown above the stall (0x30B8 / 0x30BB)
    std::string         m_strMessage;           // +01C
    BYTE                m_byOpen;               // +038 the stall sells (no changes while set)
    BYTE                m_by39;                 // +039 0 .. 2 (request 4)
    BYTE                m_by3A;                 // +03A
    FMARKET_SLOT        m_aSlot[SLOT_COUNT];    // +040
    ParticipantVector   m_vecParticipant;       // +180 the owner first, then the visitors
};

C_ASSERT(FIELD_OFFSET(FMARKET_INFO, m_strMessage) == 0x01C);
C_ASSERT(FIELD_OFFSET(FMARKET_INFO, m_byOpen) == 0x038);
C_ASSERT(FIELD_OFFSET(FMARKET_INFO, m_aSlot) == 0x040);
C_ASSERT(FIELD_OFFSET(FMARKET_INFO, m_vecParticipant) == 0x180);
C_ASSERT(sizeof(FMARKET_INFO) == 0x190);

// A stall (RTTI CFleaMarket, vftable 0xAE68B0, 0x238 bytes).
class CFleaMarket
{
public:
    // sub_472210 (+04 / +08 are left alone)
    CFleaMarket();
    // sub_472350 (deleting vf00 0x476040)
    virtual ~CFleaMarket();                                                 // 0

    // Inlined in Open, Close and the manager (sub_474210 / sub_474320).
    void Clear()
    {
        m_dwOwnerID = 0;
        m_pOwner = NULL;
        m_Info.Reset();
        m_Trade.Reset();
    }

    // sub_4723C0 (owner in eax; stall, request pushed): the stall of the owner (asserted to be
    // free) and the 0x30B8 notice around the owner. 1 or the error of FMARKET_INFO::Open.
    WORD Open(CGObjPC* pOwner, CMsg* pMsg);
    // sub_472490 (stall in eax, player pushed): a visitor leaves; the others get 0x30B7 (1, ID).
    void RemoveParticipant(CGObjPC* pPC);
    // sub_4725D0 (stall in eax, player pushed): a visitor enters (5 when he is in already); the
    // others get 0x30B7 (2, ID) first. 1.
    WORD AddParticipant(CGObjPC* pPC);
    // SellFMarketItem (0x472700, __stdcall): the buyer buys the item of the slot; the trade
    // goes to an AQ_ItemXChanger. 1 when the job is posted.
    WORD SellFMarketItem(BYTE byIndex, CGObjPC* pBuyer);
    // sub_472CF0 (__stdcall): the stall closes with the reason (0x30B9 around the owner); the
    // players of a running sale (or of the reasons 0x3C2F / 0x3C48) are disconnected.
    void Close(WORD wReason);
    // sub_472E20 (stall in ecx, request in edx, answer in ebx): the change requests of the
    // owner (1 price, 2 add, 3 remove, 4 / 5 the BYTEs, 6 message, 7 title). 1, 5 or the error.
    WORD OnChangeRequest(CMsg* pReq, CMsg* pAns);
    // sub_4734E0 (stall in ecx, player in edi): 0x3C18 with 8 participants, 0x3C19 when the
    // player is one, 1 otherwise.
    WORD CanEnter(CGObjPC* pPC);
    // sub_473560 (stall in eax, packet in esi, excluded participant pushed): the owner ID and
    // the stall data.
    void WriteInfo(CMsg* pMsg, CGObjPC* pExclude);
    // sub_4735A0 (sub_4743E0, the AQ_ItemXChanger of a sale completed): the buyer gets 0xB0B4,
    // the participants 0x30B7 (3, slot, buyer name, slots).
    void OnSold();

    // sub_473880 (sub_474430, the AQ_ItemXChanger of TRADE_CONTEXT_FMARKET_BUY completed): side
    // 0 gets 0xB463 (1) and the slot 46 items of side 1 the slot 81 call (0x21) at both sides;
    // when side 0 paid 100,000 or more, each side gets an ITEM_ETC_WARENETWORK_EVENT with the
    // chance 1/1000; the participants get 0x30B7 (4, slot, name, slots).
    void OnBought();
    // sub_473BF0 (message in eax, sender name in ecx, stall pushed; CGObjChar::vf382): the
    // stall chat 0x3026 (9, sender, message) to the participants.
    void SendChat(const std::string& strSender, const std::string& strMessage);
    // CFleaMarket::BroadcastToParticipants (0x473C60, stall in edi, packet pushed): the packet to
    // the client of every participant through the agent message 0xCC4CB0 (a participant without
    // a client context is logged), then the packet is released.
    void BroadcastToParticipants(CMsg* pMsg);

public:
    DWORD           m_dw04;         // +004
    DWORD           m_dwOwnerID;    // +008 the object ID of the owner
    CGObjPC*        m_pOwner;       // +00C
    FMARKET_INFO    m_Info;         // +010
    TRADE_INFO      m_Trade;        // +1A0 the running sale (dwStep 5)
    DWORD           m_dw230;        // +230
    DWORD           m_dw234;        // +234
};

C_ASSERT(FIELD_OFFSET(CFleaMarket, m_dwOwnerID) == 0x008);
C_ASSERT(FIELD_OFFSET(CFleaMarket, m_Info) == 0x010);
C_ASSERT(FIELD_OFFSET(CFleaMarket, m_Trade) == 0x1A0);
C_ASSERT(FIELD_OFFSET(CFleaMarket, m_dw230) == 0x230);
C_ASSERT(sizeof(CFleaMarket) == 0x238);

// The flea market manager (0xCCECC8, a static object of FleaMarket.cpp; g_pFMarketManager
// 0xD6A954): the stalls are pool objects (CChunkAllocatorST, 500 per block, "Unknown"), the map
// finds them by the object ID of their owner.
class CFMarketManager : public CGameSingletonT<CFMarketManager, &g_pFMarketManager>
{
public:
    typedef stdext::hash_map<DWORD, CFleaMarket*> MarketMap;

    // sub_473D20 (the static initializer of 0xCCECC8): the pool, the map and the suffixes of the
    // generated stall titles (g_vecFMarketTitleSuffix).
    CFMarketManager();
    // sub_4741A0 (atexit): the map, then the pool.
    ~CFMarketManager() {}

    // sub_474210 (owner in eax; manager, request, stall pointer pushed): 0x3C14 when the owner
    // has a stall already; otherwise a stall from the pool (*ppMarket asserted to be NULL) is
    // opened (CFleaMarket::Open). On success it goes into the map; on failure it is cleared
    // and freed (*ppMarket keeps pointing to it). The result of CFleaMarket::Open.
    WORD Open(CGObjPC* pOwner, CMsg* pMsg, CFleaMarket** ppMarket);
    // sub_474320 (__stdcall): the stall of the owner ID closes with the reason, is cleared and
    // goes back to the pool (no NULL assert). Nothing when there is none.
    void Close(DWORD dwOwnerID, WORD wReason);
    // sub_4743E0 / sub_474430 (manager in edi): CFleaMarket::OnSold / OnBought of the stall of
    // the owner ID, nothing when there is none.
    void OnSold(DWORD dwOwnerID);
    void OnBought(DWORD dwOwnerID);

public:
    CChunkAllocatorST<CFleaMarket>  m_Pool;         // +00
    MarketMap                       m_mapMarket;    // +5C
};

C_ASSERT(FIELD_OFFSET(CFMarketManager, m_mapMarket) == 0x5C);

// 0xCCECB4: the suffixes of the generated stall titles (" ^_^;", "'s Shop", ...; filled by the
// manager's constructor).
extern std::vector<std::string> g_vecFMarketTitleSuffix;

// ---------------------------------------------------------------------------------------------
// The stall of CGObjPC (GObjPC_FMarket.cpp, part 42; GObjPC_CloseOwnFMarket / _LeaveFMarket are
// declared in GObjPCProvidedA.h)

// sub_515D10 (player in eax; sub_515F10, sub_516270): slot 7 of the world context controller
// (asserted FALSE without one): a stall may be opened or visited here.
BOOL GObjPC_IsFMarketAllowed(CGObjPC* pPC);
// sub_515D40 (player in ecx): the player owns his stall (+0x1CC4 set, state block +6 == 4 and
// the owner of the stall).
BOOL GObjPC_IsFMarketOwner(CGObjPC* pPC);
// sub_515D70 (owner in ecx, visitor in edi; sub_516270): CFleaMarket::CanEnter of the stall of
// the owner, 3 when he does not own one.
WORD GObjPC_CanEnterFMarket(CGObjPC* pOwner, CGObjPC* pVisitor);
// sub_515E90 (stall in eax, owner flag in ecx, player in edi): the stall of the player
// (+0x1CC4) and the state block +6 (4 owner, 2 visitor, 0 none); the inventory of an owner is
// protected from the penalty drop while the stall is open.
void GObjPC_SetFMarket(CGObjPC* pPC, CFleaMarket* pMarket, BOOL bOwner);
// Request handlers (__thiscall player, request pushed; the player's message table):
// sub_515F10 the stall opens (0xB0B1), sub_5161B0 a change of the owner (0xB0BA, the answer
// goes to every participant), sub_516270 a visitor enters the stall of the target (0xB0B3),
// sub_5164C0 a visitor leaves (0xB0B5; a player who is no visitor is disconnected).
void GObjPC_OnFMarketOpenReq(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnFMarketChangeReq(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnFMarketEnterReq(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnFMarketLeaveReq(CGObjPC* pPC, CMsg* pMsg);
// sub_516250 (__stdcall request): the request is skipped (a handler of the message table).
void GObjPC_OnSkippedReq(CGObjPC* pPC, CMsg* pMsg);

// Provided by GS76 / GS77: slot 7 (+0x1C) of the world context controller (GameWorldContextEX
// +0x64).
int WorldContextController_Slot7(void* pController, CGObjChar* pChar);

// ---------------------------------------------------------------------------------------------
// Defined by GS36 / GS34 (CGObjPC, CGObjChar, CGItem)

// sub_4F0A00 (player in edi, BYTE pushed): 1 for the players whose stall title is generated.
int GObjPC_4F0A00(CGObjPC* pPC, BYTE byKind);
// sub_4F0F00 (player in edx): the DWORD of the 0x30B8 notice (+0x21D4 when set).
DWORD GObjPC_4F0F00(CGObjPC* pPC);
// Obj::SetField_0x21D4 (0x4F0F20, player in eax, value in ecx)
void GObjPC_SetField21D4(CGObjPC* pPC, DWORD dwValue);
void GObjPC_Slot426(CGObjPC* pPC);                              // slot 426 (+0x6A8)
// slot 81 (+0x144): (0x21, 0, item) for the items of a sale with slot 46 set.
inline void GObjChar_RaiseEvent2(CGObjChar* pChar, int nKind, int nZero, CGItem* pItem)
{
    GObj_Cast(pChar)->RaiseEvent2(nKind, nZero, pItem);
}
// slot 303 (+0x4BC): an object whose +4 points to a block with the flags BYTE +0x38.
void* GItem_GetCharData(CGItem* pItem);
// slot 284 (+0x470)
inline int GItem_IsDevilSpirit(CGItem* pItem)
{
    return GObj_Cast(pItem)->IsDevilSpirit();
}
// slot 49 (+0xC4)
inline int GItem_CanTrade(CGItem* pItem)
{
    return GObj_Cast(pItem)->CanTrade();
}
// slot 294 (+0x498): the item into the stream (mode 1 for the stall slots).
inline void GItem_WriteToStream(CGItem* pItem, CByteStream* pStream, int nMode)
{
    GObj_Cast(pItem)->WriteToStream(pStream, nMode);
}
// sub_4E00C0 (player in eax): the client context of the player (CAgentMsg), NULL without one.
struct AGENT_CLIENT_CONTEXT;
const AGENT_CLIENT_CONTEXT* GObjPC_GetClientContext(CGObjPC* pPC);
// slot 139 (+0x22C): creates the item of the code name for the player; *pdwResult is written.
// CFleaMarket::OnBought passes (0, "ITEM_ETC_WARENETWORK_EVENT", 1, &dw, 5, 0, 0, 0, 0, 1, 0, 0).
inline void GObjPC_CreateItemByCodeName(CGObjPC* pPC, int nArg1, const char* pszCodeName,
                                        int nCount, DWORD* pdwResult, int nArg5, int nArg6,
                                        int nArg7, int nArg8, int nArg9, int nArg10, int nArg11,
                                        int nArg12)
{
    GObj_Cast(pPC)->AddItem_EXT(nArg1, pszCodeName, nCount, pdwResult, nArg5, nArg6, nArg7,
                                nArg8, nArg9, nArg10, nArg11, nArg12);
}

// ---------------------------------------------------------------------------------------------
// Provided by GS19 / GS22 / GS28 / GS194

// sub_484D90 (object in esi, packet in edi; GObj.cpp): the packet to the region of the object
// (slot 6 of the object at +0x12C, when there is one), then the packet is marked read and
// released.
void GObj_SendToRegion(CGObjChar* pObj, CMsg* pMsg);
// sub_498610 (item in eax)
BOOL GItem_IsAvatarPeriodValid(CGItem* pItem);
// sub_9378C0 (file name in esi, __cdecl): appends the formatted line to the file.
void File_LogPrintf(const char* pszFile, const char* pszFormat, ...);
