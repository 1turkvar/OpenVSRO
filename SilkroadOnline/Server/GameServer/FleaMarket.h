#pragma once

#include <winsock2.h>
#include <windows.h>

#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "GameServer/AQItemXChanger.h"

class CMsg;
class CGObjPC;
class CGObjChar;
class CGItem;
class CByteStream;
class CPCInventory;
struct FMARKET_INFO;

// The flea market (the stall of a player) of the game server (D:\WORK2005\Source\
// SilkroadOnline\Server\SR_GameServer\FleaMarket.cpp). The stalls are pool objects of the
// flea market manager (CFMarketManager, 0xCCECC8, GS17); the owner and every visitor point to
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

    // CFleaMarket::BroadcastToParticipants (0x473C60, stall in edi; GS17).
    void BroadcastToParticipants(CMsg* pMsg);

public:
    DWORD           m_dw04;         // +004
    DWORD           m_dwOwnerID;    // +008 the object ID of the owner
    CGObjPC*        m_pOwner;       // +00C
    FMARKET_INFO    m_Info;         // +010
    TRADE_INFO      m_Trade;        // +1A0 the running sale (dw04 5)
    DWORD           m_dw230;        // +230
    DWORD           m_dw234;        // +234
};

C_ASSERT(FIELD_OFFSET(CFleaMarket, m_dwOwnerID) == 0x008);
C_ASSERT(FIELD_OFFSET(CFleaMarket, m_Info) == 0x010);
C_ASSERT(FIELD_OFFSET(CFleaMarket, m_Trade) == 0x1A0);
C_ASSERT(FIELD_OFFSET(CFleaMarket, m_dw230) == 0x230);
C_ASSERT(sizeof(CFleaMarket) == 0x238);

// A table of FleaMarket.cpp (0xA004 bytes): no code of the binary refers to its constructor
// sub_4718C0 or its destructor sub_471960.
struct FMARKET_TABLE
{
    // sub_4718C0 (__stdcall): every vector reserves 1000 entries.
    FMARKET_TABLE();
    // sub_471960 (__stdcall): the vectors.
    ~FMARKET_TABLE() {}

    DWORD               m_adw[0x800];   // +0000
    std::vector<DWORD>  m_aVec[0x800];  // +2000
    DWORD               m_dwCount;      // +A000
};

C_ASSERT(FIELD_OFFSET(FMARKET_TABLE, m_aVec) == 0x2000);
C_ASSERT(sizeof(FMARKET_TABLE) == 0xA004);

// ---------------------------------------------------------------------------------------------
// Provided by GS17 (CFMarketManager)

// 0xCCECB4: the suffixes of the generated stall titles (" ^_^;", "'s Shop", ...; filled by
// sub_473D20 when the manager is created).
extern std::vector<std::string> g_vecFMarketTitleSuffix;

// ---------------------------------------------------------------------------------------------
// Provided by GS42 (the stall requests of CGObjPC)

// sub_515D40 (player in ecx): the player owns his stall (+0x1CC4 set, state block +6 == 4 and
// the owner of the stall).
BOOL GObjPC_IsFMarketOwner(CGObjPC* pPC);
// sub_515E90 (stall in eax, owner flag in ecx, player in edi): the stall of the player
// (+0x1CC4) and the state block +6 (4 owner, 2 visitor, 0 none).
void GObjPC_SetFMarket(CGObjPC* pPC, CFleaMarket* pMarket, BOOL bOwner);

// ---------------------------------------------------------------------------------------------
// Provided by GS36 / GS34 (CGObjPC, CGObjChar, CGItem)

// sub_4F0A00 (player in edi, BYTE pushed): 1 for the players whose stall title is generated.
int GObjPC_4F0A00(CGObjPC* pPC, BYTE byKind);
// sub_4F0F00 (player in edx): the DWORD of the 0x30B8 notice (+0x21D4 when set).
DWORD GObjPC_4F0F00(CGObjPC* pPC);
// Obj::SetField_0x21D4 (0x4F0F20, player in eax, value in ecx)
void GObjPC_SetField21D4(CGObjPC* pPC, DWORD dwValue);
void GObjPC_Slot426(CGObjPC* pPC);                              // slot 426 (+0x6A8)
// slot 81 (+0x144): (0x21, 0, item) for the items of a sale with slot 46 set.
void GObjChar_Slot81(CGObjChar* pChar, int nKind, int nZero, CGItem* pItem);
// slot 303 (+0x4BC): an object whose +4 points to a block with the flags BYTE +0x38.
void* GItem_Slot303(CGItem* pItem);
int GItem_Slot284(CGItem* pItem);                               // slot 284 (+0x470)
int GItem_Slot49(CGItem* pItem);                                // slot 49 (+0xC4)
// slot 294 (+0x498): the item into the stream (mode 1 for the stall slots).
void GItem_WriteToStream(CGItem* pItem, CByteStream* pStream, int nMode);

// ---------------------------------------------------------------------------------------------
// Provided by GS19 / GS22 / GS28 / GS194

// sub_484D90 (object in esi, packet in edi): the packet to the clients around the object.
void GObj_SendToRegion(CGObjChar* pObj, CMsg* pMsg);
// sub_4802A0 (__cdecl): the checks of a trade (InteractionAbuser.log); FALSE when they fail.
BOOL TradeInfo_Verify(TRADE_INFO* pTrade);
// sub_498610 (item in eax)
BOOL GItem_498610(CGItem* pItem);
// sub_4B87F0 (inventory in eax; 13, -1 pushed): FALSE when the inventory has no free slot.
BOOL Inventory_HasFreeSlot(CPCInventory* pInventory, int nKind, int nMinusOne);
// sub_9378C0 (file name in esi, __cdecl): appends the formatted line to the file.
void File_LogPrintf(const char* pszFile, const char* pszFormat, ...);
