#pragma once

#include <winsock2.h>
#include <windows.h>
#include <hash_map>
#include <map>
#include <vector>

#include "BSLib/ChunkAllocator.h"
#include "GameServer/CharData.h"
#include "GameServer/GObjNPCStub.h"     // Provided by GS29 (CGObjNPC)
#include "GameServer/GStorage.h"
#include "ServerCommon/InstanceRecords.h"

class CDBRecord;
class CGItem;
class CGameReferenceData;
class CSilkmallItem;

// The price data of one item an NPC buys at a fluctuating price (the map +0x1CE8, by the
// RefItemID; built by LoadQuotations from the _ItemQuotation rows of the NPC). The bounds are the
// stock amounts at which the rate reaches Quot_UB / Quot_LB (LoadQuotations 0x4C8220, the
// clamps of 0x4C8B90 and 0x4C8D10 compare them signed).
struct NPC_ITEM_QUOTATION
{
    CInstanceQuot*  pRecord;        // +00 the _ItemQuotation row (released to table 9)
    DWORD           dwBasePrice;    // +04 the price of the reference item (1 when it has none)
    DWORD           dwPrice;        // +08 the current price (UpdateQuotationPrice)
    int             nLowerStock;    // +0C the lowest CurStockAmount (the rate at Quot_UB)
    int             nUpperStock;    // +10 the highest CurStockAmount (the rate at Quot_LB)
};

C_ASSERT(sizeof(NPC_ITEM_QUOTATION) == 0x14);

typedef std::vector<CGStorage>                          NPCStorageVector;
typedef std::map<DWORD, NPC_ITEM_QUOTATION>             NPCQuotationMap;
typedef stdext::hash_map<DWORD, std::vector<CharData> > NPCCharDataHashMap;

// CGObjNPCNPC (vftable 0xAEF674, 401 slots; CBase vftable 0xAEFCBC with CGObjNPC's runtime class
// 0x4C3430 and the deleting destructor 0x4CC310; 0x1D34 bytes; TypeID 1-2-2): the town NPCs. Pool
// s_Pool (0xCD3540, CChunkAllocatorST<CGObjNPCNPC>, 500, "CGObjNPCNPC"), getter
// GObjPool_New1_2_2 (sub_4C5DC0, GObjFactory.h). The ctor (0x4C5E60) and the dtor (0x4C5FB0)
// only build and destroy the members.
class CGObjNPCNPC : public CGObjNPC
{
public:
    CGObjNPCNPC() : m_pShop(NULL), m_dwTalkMenuTitle(0) {}
    virtual ~CGObjNPCNPC() {}

    // CGObjNPCNPC::vf00 (0x4C6310)
    virtual void Reset();                                   // 0
    // CGObjNPCNPC::vf160 (0x4C92B0): the title of the first talk menu (asserted to be set).
    virtual BOOL SetTalkMenuTitle(DWORD dwTitle);           // 160
    // CGObjNPCNPC::vf161 (0x4C92D0): one item of the first talk menu.
    virtual BOOL RegisterTalkMenuItem(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3); // 161
    // CGObjNPCNPC::vf162 (0x4C9390): a title and at least one item.
    virtual int IsFirstTalkMenuEnable();                    // 162
    // CGObjNPCNPC::vf211 (0x4C7910): only CGObj's update.
    virtual void Update(float fElapsed);                    // 211
    // CGObjNPCNPC::vf212 (0x4C6350): the shop and the interactions of the code name.
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);    // 212
    // CGObjNPCNPC::vf213 (0x4C5E00)
    virtual void FreeToPool(CGObj** ppObj);                 // 213
    // CGObjNPCNPC::vf214 (0x4C6070)
    virtual void Release();                                 // 214
    virtual void SetID64(__int64 nID64) {}                  // 223 (nullsub 0x9371F0)
    virtual __int64 GetID64() { return 0; }                 // 224 (0x52DB70)
    // CGObjNPCNPC::vf294 (0x4C79E0): a thunk to CGObjNPC's.
    virtual void WriteToStream(CByteStream* pStream, int nMode); // 294
    // CGObjNPCNPC::vf310 (0x4C79F0): one BYTE 0.
    virtual void WriteVitalInfo(BYTE byMode, CMsg* pMsg);   // 310
    virtual BYTE SendVitalChange() { return 0; }            // 313 (0x4C5D50)
    // CGObjNPCNPC::vf400 (0x4C9310): interaction 2 is dropped for a talker without a first
    // talk menu.
    virtual void OnTalkStart(CGObj* pTalker);               // 400

    // sub_4C7920 (NPC in esi; slot 212): the shop of the NPC (reference data), interaction 1;
    // with the shop child 0x46C also interaction 12 and the quotations. 0 when the shop cannot
    // be made.
    BOOL InitShop();
    // sub_4C8220 (__thiscall; InitShop): the _ItemQuotation rows of the NPC (instance table 9,
    // "WHERE AssocNPC=%d"). A row without Service or BaseStockAmount goes back to the table; the
    // others become quotations (bounds and prices asserted). An item of the reference set +0x22C
    // without a quotation that the shop does not list (SilkmallItem_Sub867660 0) shows a
    // message box and ends the process (line 1596).
    void LoadQuotations();
    // sub_4C5D60 (NPC in eax, RefItemID pushed; sub_4C8D10): the quotation of the item, NULL
    // without one.
    NPC_ITEM_QUOTATION* FindQuotation(DWORD dwRefItemID);
    // sub_4C81F0 (NPC in eax, item in ecx; sub_4C8D10): SilkmallItem_Sub867660 of the shop and
    // the RefObjID of the item (1: the price is the normal one); 0 without an item or a shop.
    BOOL IsShopItem(CGItem* pItem);
    // sub_4C8810 (quotation in esi): the price of the rate of the stock (BaseQuot minus 0.01 per
    // FluctuateAmount above BaseStockAmount, clamped to Quot_LB .. Quot_UB, line 1617), cut to
    // two decimals. TRUE when the price changed.
    static BOOL UpdateQuotationPrice(NPC_ITEM_QUOTATION* pQuot);
    // sub_4C8950 (__stdcall; sub_4C8B90): every price, then all quotations to the observers.
    void UpdateAllQuotationPrices();
    // sub_4C89D0 (__stdcall; sub_4C8950, sub_4C8D10): the quotation (NULL: all) to every
    // player observing the NPC (the observer set of the relation manager).
    void BroadcastQuotation(NPC_ITEM_QUOTATION* pQuot);
    // sub_4C8A60 (quotation in eax, NPC in ecx, target pushed; sub_4C89D0, sub_510250): 0x30E0
    // to the target when slot 186 allows: the count BYTE, then per quotation the RefItemID and
    // the price (NULL: all of the map).
    void SendQuotation(CGObjChar* pTarget, NPC_ITEM_QUOTATION* pQuot);
    // sub_4C8B90 (__stdcall; sub_413FB0, the periodic update): each stock drops by
    // FluctuateAmount (not below 0) and is clamped to the bounds (line 1759); then the prices
    // and the save.
    void UpdateQuotationStock();
    // sub_4C8F90 (__stdcall; sub_4C8B90): the UPDATE of every changed row (group 2) is posted.
    void SaveQuotations();
    // sub_4C8D10 (item in eax; NPC, seller, count, two out pointers pushed; sub_6194E0): what the
    // seller gets for nCount of the item, the fortress tax already taken (*pnTax). A specialty
    // gets 75% of its reference price at an NPC with interaction 13, the quotation price at
    // another NPC unless the shop lists it (*pnProfit: the part above the base price). An equip
    // with an 'nrep' parameter returns 1 (*pnTax untouched); otherwise the reference sell price
    // (+0xB0) times the count. 0 without an item.
    __int64 CalcSellPrice(CGItem* pItem, CGObjChar* pSeller, int nCount, __int64* pnProfit,
                          __int64* pnTax);

    static CChunkAllocatorST<CGObjNPCNPC> s_Pool;

public:
    NPCStorageVector                    m_vecStorage;       // +1CD8 slot 214
    NPCQuotationMap                     m_mapQuotation;     // +1CE8 by RefItemID
    NPCCharDataHashMap                  m_hashCharData;     // +1CF4 slot 214
    CSilkmallItem*                      m_pShop;            // +1D1C InitShop (+0x30: the NPC)
    DWORD                               m_dwTalkMenuTitle;  // +1D20 slot 160
    std::vector<GOBJ_TALK_MENU_ITEM>    m_vecTalkMenu;      // +1D24 slot 161
};

C_ASSERT(sizeof(NPCCharDataHashMap) == 0x28);
C_ASSERT(FIELD_OFFSET(CGObjNPCNPC, m_vecStorage) == 0x1CD8);
C_ASSERT(FIELD_OFFSET(CGObjNPCNPC, m_mapQuotation) == 0x1CE8);
C_ASSERT(FIELD_OFFSET(CGObjNPCNPC, m_hashCharData) == 0x1CF4);
C_ASSERT(FIELD_OFFSET(CGObjNPCNPC, m_pShop) == 0x1D1C);
C_ASSERT(FIELD_OFFSET(CGObjNPCNPC, m_vecTalkMenu) == 0x1D24);
C_ASSERT(sizeof(CGObjNPCNPC) == 0x1D34);

// ---------------------------------------------------------------------------------------------
// Provided by GS31 (reference data lookups after 0x4CAB10) and a later part (the shop).

// sub_4CCAA0 (reference data in eax, RefObjID in ebx): the shop entry of the NPC, NULL without.
const BYTE* GameReferenceData_FindNPCShop(CGameReferenceData* pRef, DWORD dwRefObjID);
// sub_4CCB70 (map in eax, RefObjID pushed): the entry of the map +0x110 of the reference data
// for the NPC (its BYTE +0 enables interaction 17), NULL without.
const BYTE* GameReferenceData_FindNPCEntry110(void* pMap, DWORD dwRefObjID);
// sub_867850 (shop in eax, key pushed): the shop has the child of the key.
BOOL SilkmallItem_HasChild(CSilkmallItem* pShop, const DWORD* pdwKey);

// sub_411BC0 (silkmall in eax; Game.cpp): the shop object of the reference entry, NULL when it
// cannot be made.
class CSilkmall;
CSilkmallItem* Silkmall_AddItem(CSilkmall* pMall, const BYTE* pRef);

// ---------------------------------------------------------------------------------------------
// Provided by GS31 and later parts (the quotations, GS30b).

// sub_4CC5A0 (record in eax, amount in ecx; sub_4C8D10): the CurStockAmount column (group 2).
void InstanceQuot_SetCurStockAmount(CInstanceQuot* pRecord, int nAmount);
// sub_867660 (shop in eax, RefItemID in ebx; sub_4C81F0, sub_4C8220): a search of the item in
// the lists of the shop's children; 1 makes the sell price the normal one.
BOOL SilkmallItem_Sub867660(CSilkmallItem* pShop, DWORD dwRefItemID);
// sub_60E520 (trijob block in eax, BYTE pushed; sub_4C8D10, sub_51A960): for a trader (type 1)
// the BYTE column +0x20 of the trijob record (+0x08, group 2); "I'm Not Trader" is logged for
// another type. Asserts without the player (+0x04).
void TrijobBlock_SetTraderValue20(void* pBlock, BYTE byValue);
// sub_51A960 (__stdcall player, mask; sub_4C8D10): the trijob state 0x34D5 of the mask to the
// player.
void GObjPC_SendTrijobState(CGObjChar* pPC, DWORD dwMask);
