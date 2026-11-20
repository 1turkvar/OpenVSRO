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

class CDBRecord;
class CGameReferenceData;
class CSilkmallItem;

// The price data of one item an NPC buys and sells at a fluctuating price (the map +0x1CE8, by
// the RefItemID; built from the _ItemQuotation rows of the NPC, GS30b).
struct NPC_ITEM_QUOTATION
{
    CDBRecord*  pRecord;        // +00 the _ItemQuotation row (released to table 9)
    DWORD       dwBasePrice;    // +04 the price of the reference item (1 when it has none)
    DWORD       dwPrice;        // +08 the current price
    DWORD       dw0C;           // +0C
    DWORD       dw10;           // +10 the upper limit of the row's counter (+0x3C)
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
    // sub_4C8220 (__thiscall; InitShop): the _ItemQuotation rows of the NPC (GS30b, pending).
    void LoadQuotations();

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
