#include "CCOSDataMgr.h"

#include <intrin.h>                 // __debugbreak
#include <utility>                  // std::make_pair

#include "EngineCommon/MemPool.h"   // CMemPool
#include "client/MsgStreamBuffer.h" // CMsgStreamBuffer (ReadBytes 0x4F7220, already ported)
#include "client/StringConvert.h"   // MultiToWide (0x4FC700, already ported)

// ===================================================================================================
// Foreign dependencies (owners not yet ported; typed views / externs, address in a comment). Each is
// unresolved in the FAST client_lib until its owner lands, matching the rest of the client port.
// ===================================================================================================

// The global COS001 object pool. ReadCosInfo takes records from it with New(); the destructor,
// DeleteCos and DeleteAllCos return them with Delete(). Its own static ctor/dtor are the pool's, not
// this class's.
extern CMemPool<0x434F533030310000ui64, SCOSInfo, 1, 1> g_poolCosInfo;   // 0xEEEF18

// 0x49E490: the client assert dialog (printf-style; returns nonzero to continue, zero to break).
extern char BSAssertDialog(int nLine, const char* pszFile, const char* pszExpr, ...);
// 0x49D640: the BSTrace diagnostic logger (variadic; routes to the callback at 0x111A048). The index
// name is sub_49D640 and the owner is the free BSTrace logger; renamed here for readability only.
extern int BSTrace_Log(const char* pszFormat, ...);

// --- The global game-data manager (sro_client 0xEEDF08); CMessageTipManager views its +0x44C map.
// Owner not yet ported; the three table lookups COS uses are typed __thiscall externs at their
// addresses. (ecx = &the object, confirmed from the call-site asm.)
extern char g_gameDataManager;   // 0xEEDF08

// A character-data record (returned by the lookup below). Partial view: only the fields the COS
// readers touch are named, the rest is reserved filler out to the last offset used. The full record
// is larger (no sizeof assert).
struct SCharDataRecord
{
    WORD  wTypeFlags;             // +000  COS-type classification bits
    BYTE  _pad002[0x60 - 0x02];
    DWORD dwNameRef;              // +060  name-reference block (input to the default-name lookup)
    BYTE  _pad064[0x1C8 - 0x64];
    DWORD dwParam1C8;             // +1C8  -> SCOSInfo.dwField08
    DWORD dwParam1CC;             // +1CC  -> SCOSInfo.dwField0C
    BYTE  _pad1D0[0x1E0 - 0x1D0];
    DWORD dwStat1E0;             // +1E0  -> wStat48
    DWORD dwStat1E4;             // +1E4  -> wStat4A
    BYTE  _pad1E8[0x1F0 - 0x1E8];
    DWORD dwStat1F0;             // +1F0  -> wStat4E
    BYTE  _pad1F4[0x1F8 - 0x1F4];
    DWORD dwStat1F8;             // +1F8  -> wStat4C
    BYTE  _pad1FC[0x210 - 0x1FC];
    DWORD adwItemList[10];        // +210  contributing item ids (0 terminates, max 10)
    BYTE  _pad238[0x270 - 0x238];
    DWORD dwHungerDivisorRef;     // +270  hunger-rate basis (cd[156]); 0 -> rate 0
};
C_ASSERT(FIELD_OFFSET(SCharDataRecord, dwNameRef) == 0x60);
C_ASSERT(FIELD_OFFSET(SCharDataRecord, dwParam1C8) == 0x1C8);
C_ASSERT(FIELD_OFFSET(SCharDataRecord, adwItemList) == 0x210);
C_ASSERT(FIELD_OFFSET(SCharDataRecord, dwHungerDivisorRef) == 0x270);

// An item-data record (its stat flags and two contributing values).
struct SItemDataRecord
{
    DWORD dwFlags;    // +00  bit 2 (0x4) -> dwField38/3C, bit 3 (0x8) -> dwField40/44
    DWORD field04;    // +04
    DWORD dwValue2;   // +08
    DWORD dwValue3;   // +0C
};
// The item-data table entry; its record pointer lives at +0x04.
struct SItemDataEntry
{
    DWORD            field00;   // +00
    SItemDataRecord* pRecord;   // +04
};
// A COS-type table row; only +0x08/+0x0C are read (into dwField58/dwField5C).
struct SCosTypeRow
{
    DWORD field00;    // +00
    DWORD field04;    // +04
    DWORD dwValue2;   // +08
    DWORD dwValue3;   // +0C
};

// 0x93F630: char-data record by id. 0x93F250: item-data entry by id. 0x937F20: COS-type row by byte.
// All three are __thiscall on the game-data manager (index names are sub_*, owner resolved).
extern SCharDataRecord* (__thiscall* GameData_GetCharData)(void* pMgr, DWORD dwRefId);    // 0x93F630
extern SItemDataEntry*  (__thiscall* GameData_GetItemData)(void* pMgr, DWORD dwItemId);   // 0x93F250
extern SCosTypeRow*     (__thiscall* GameData_GetCosTypeRow)(void* pMgr, BYTE byIndex);   // 0x937F20

// 0x666C40 / 0x666C00 / 0x69A470: CharData predicates classifying the COS type (pet / guard / trade).
// Index names sub_*, owner resolved to CharData.
extern bool (__thiscall* CharData_IsCosTypePet)(SCharDataRecord* pCharData);     // 0x666C40 -> type 2
extern bool (__thiscall* CharData_IsCosTypeGuard)(SCharDataRecord* pCharData);   // 0x666C00 -> type 3
extern bool (__thiscall* CharData_IsCosTypeTrade)(SCharDataRecord* pCharData);   // 0x69A470 -> type 4

// 0x8C9BB0: default display name from the name/text table (sro_client unk_EEDE90) given a name-ref.
extern char g_nameTextTable;   // 0xEEDE90
extern const LWString* (__thiscall* NameTable_GetDisplayName)(void* pTable, const DWORD* pNameRef);  // 0x8C9BB0

// 0x4F7A70: CMsgStreamBuffer -- read a WORD-length-prefixed narrow string into pOut. Not yet declared
// in MsgStreamBuffer.h, so externed as the one method at its address; the object stays a real
// CMsgStreamBuffer*.
extern void (__thiscall* MsgStream_ReadStringW16)(CMsgStreamBuffer* pMsg, LString* pOut);   // 0x4F7A70

// 0x99DBD0: SCOSInfo item-slot accessor (maps a linear index to page/slot). 0x8BE4F0: CSOItem::Read
// from the stream. Owners (SCOSInfo item helpers / CSOItem) not yet ported.
extern CSOItem* (__thiscall* SCOSInfo_GetItemSlot)(SCOSInfo* pCos, int nIndex);                 // 0x99DBD0
extern void     (__thiscall* CSOItem_Read)(CSOItem* pItem, CMsgStreamBuffer* pMsg, int nFlag);  // 0x8BE4F0

// 0x4F9CA0: the client display-config singleton; +0x160 selects the display mode (3 = fixed rate).
struct SClientDisplayConfig
{
    BYTE  _pad[0x160];
    DWORD dwMode;   // +160
};
extern SClientDisplayConfig* (__cdecl* ClientConfig_Get)();   // 0x4F9CA0

// 0x9C3220: entity-by-id lookup (sro_client entity map unk_EEF5F8); NULL when absent. The two setters
// take the packet's dwField08 value; +0x454 takes dwField0C.
extern void* (__cdecl* Entity_FindById)(DWORD dwId);                         // 0x9C3220
extern void  (__thiscall* Entity_SetField450)(void* pEntity, DWORD dwValue); // 0x9C7870
extern void  (__thiscall* Entity_SetField460)(void* pEntity, DWORD dwValue); // 0x9C78A0
struct SCosEntityView
{
    BYTE  _pad[0x454];
    DWORD dwField454;   // +454
};
C_ASSERT(FIELD_OFFSET(SCosEntityView, dwField454) == 0x454);

// 0x798D00 / 0x6A1D20: the inventory/job popup path. g_pUiManager is the UI manager singleton pointer
// read from 0x110F80C.
extern void* g_pUiManager;   // 0x110F80C
extern void* (__thiscall* UiMgr_GetWindowGroup)(void* pUiManager);     // 0x798D00
extern DWORD (__thiscall* UiPopup_GetBaseSlot)(void* pWindowGroup);    // 0x6A1D20

// 0x6B43E0 -- CIFInventory (index name UpdateItemOptions): the job/trade-COS popup notifier. The call
// site passes the COS name by value, which the decompiler renders as a 10-int call; the symbol is kept
// (not wired to a named CIFInventory method) because the full signature is unverified at the call site.
extern void sub_6B43E0(BYTE byPopupSlot, DWORD dwCosId, DWORD dwRefId, LWString strName);

// ===================================================================================================

// 0x9a1610
CCOSDataMgr::CCOSDataMgr()
    : m_dwCurrentCosId(0)
{
    // m_mapCos default-constructs (allocates its tree head node, size 0). m_dwField14 (+0x14) is
    // deliberately left uninitialised to match the original ctor, which never writes it; the value is
    // read later by the CIFMain handler 0x8116F0.
}

// 0x9a1720 (scalar deleting dtor 0x9a2030 = this body then free(this) when flags & 1).
CCOSDataMgr::~CCOSDataMgr()
{
    // Unlike CPartyRegDataMgr, this destructor DOES return every owned record to the pool.
    for (CosMap::iterator it = m_mapCos.begin(); it != m_mapCos.end(); ++it)
    {
        if (it->second)
            g_poolCosInfo.Delete(it->second);
        // quirk: the trace runs for every node, even a NULL value.
        BSTrace_Log("g_sPoolSCOSInfo Free(");
    }
    m_mapCos.clear();
}

// 0x9a1900
DWORD* CCOSDataMgr::ReadCosInfo(DWORD* pCosIdOut, CMsgStreamBuffer* pMsg)
{
    pMsg->ReadBytes(pCosIdOut, 4);
    DWORD dwRefId = 0;
    pMsg->ReadBytes(&dwRefId, 4);

    SCharDataRecord* pCharData = GameData_GetCharData(&g_gameDataManager, dwRefId);
    if (!pCharData &&
        !BSAssertDialog(569, "D:\\vss-od\\Silkroad\\Client\\client\\COSDataMgr.cpp", "pCharData"))
    {
        __debugbreak();
    }

    // COS type from the CharData classification flags (+0x00).
    BYTE byType = 0;
    {
        WORD f = pCharData->wTypeFlags;
        bool bClassified = false;
        if ((f & 2) != 0 && (f & 0x1C) == 4 && (f & 0x60) == 0x40 && (f & 0x780) == 0x180)
        {
            if ((f & 0xF800) == 0x1000) { byType = 1; bClassified = true; }
            else if ((f & 0xF800) == 0x800) { byType = 0; bClassified = true; }
        }
        if (!bClassified)
        {
            if (CharData_IsCosTypePet(pCharData))        byType = 2;
            else if (CharData_IsCosTypeGuard(pCharData)) byType = 3;
            else if (CharData_IsCosTypeTrade(pCharData)) byType = 4;
        }
    }

    DWORD dwField08 = 0;
    DWORD dwField0C = 0;
    pMsg->ReadBytes(&dwField08, 4);
    pMsg->ReadBytes(&dwField0C, 4);

    DWORD dwQwordLo = 0;
    DWORD dwQwordHi = 0;
    BYTE  byField12 = 0;
    WORD  wHunger = 0;
    LWString strName;   // wide COS name (default lookup or packet-supplied)
    LString  strNarrow; // packet narrow name (type 2/3), converted into strName

    if (byType == 3)
    {
        pMsg->ReadBytes(&dwQwordLo, 8);   // qword into dwQwordLo/dwQwordHi
        pMsg->ReadBytes(&byField12, 1);
        pMsg->ReadBytes(&wHunger, 2);
    }
    else
    {
        wHunger = 10000;
        if (byType != 2)
            strName.assign(*NameTable_GetDisplayName(&g_nameTextTable, &pCharData->dwNameRef),
                           0, LWString::npos);
    }

    // High-flag (type 3/4) extra dword, else 0.
    DWORD dwField163A8 = 0;
    {
        WORD f = pCharData->wTypeFlags;
        if ((f & 2) != 0 && (f & 0x1C) == 4 && (f & 0x60) == 0x40 && (f & 0x780) == 0x180 &&
            ((f >> 11) == 3 || (f >> 11) == 4))
        {
            pMsg->ReadBytes(&dwField163A8, 4);
        }
    }

    if (byType == 2 || byType == 3)
    {
        MsgStream_ReadStringW16(pMsg, &strNarrow);
        MultiToWide(strNarrow.c_str(), &strName);
    }

    BYTE byItemCount = 0;
    pMsg->ReadBytes(&byItemCount, 1);

    if (FindCos(*pCosIdOut) == NULL)
    {
        SCOSInfo* pCos = g_poolCosInfo.New();
        pCos->dwRefId     = dwRefId;
        pCos->dwCosId     = *pCosIdOut;
        pCos->byType      = byType;
        pCos->dwField08   = dwField08;
        pCos->dwField0C   = dwField0C;
        pCos->wHunger     = wHunger;
        pCos->dwItemCount = byItemCount;
        pCos->strName.assign(strName, 0, LWString::npos);
        pCos->dwField163A8 = dwField163A8;
        pCos->byField12    = byField12;
        pCos->dwField50    = dwQwordLo;
        pCos->dwField54    = dwQwordHi;
        if (byType == 3)
        {
            SCosTypeRow* pRow = GameData_GetCosTypeRow(&g_gameDataManager, byField12);
            pCos->dwField58 = pRow->dwValue2;
            pCos->dwField5C = pRow->dwValue3;
        }

        m_mapCos.insert(std::make_pair(*pCosIdOut, pCos));

        // Item slots: the item-count byte only gates; the slot loop uses its own count.
        if (byItemCount != 0)
        {
            BYTE byNumSlots = 0;
            pMsg->ReadBytes(&byNumSlots, 1);
            for (int i = 0; i < byNumSlots; ++i)
            {
                BYTE bySlotIndex = 0;
                pMsg->ReadBytes(&bySlotIndex, 1);
                CSOItem* pItem = SCOSInfo_GetItemSlot(pCos, bySlotIndex);
                CSOItem_Read(pItem, pMsg, 1);
            }
        }

        // Types 1/2/3 carry one extra dword that is consumed but dropped.
        if (pCos->byType != 0 && pCos->byType != 4)
        {
            DWORD dwDropped = 0;
            pMsg->ReadBytes(&dwDropped, 4);
        }

        // Job / trade COS (type 2 or 3): raise the inventory-options popup.
        if (pCos->byType == 2 || pCos->byType == 3)
        {
            void* pWindowGroup = UiMgr_GetWindowGroup(g_pUiManager);
            UiPopup_GetBaseSlot(pWindowGroup);   // called for its assert side effect; result unused
            BYTE byPopupSlot = 0;
            pMsg->ReadBytes(&byPopupSlot, 1);
            byPopupSlot -= 13;
            sub_6B43E0(byPopupSlot, pCos->dwCosId, pCos->dwRefId, pCos->strName);
        }
    }
    // quirk: for an already-known id the item list and the fields above are NOT re-consumed (the reads
    // live inside the create branch), so the stream cursor is left where it was; only the refresh below
    // runs. Reproduced faithfully.

    SetCosRefId(*pCosIdOut, dwRefId);

    if (void* pEntity = Entity_FindById(*pCosIdOut))
    {
        Entity_SetField450(pEntity, dwField08);
        Entity_SetField460(pEntity, dwField08);
        static_cast<SCosEntityView*>(pEntity)->dwField454 = dwField0C;
    }

    return pCosIdOut;
}

// 0x9a1e40
void CCOSDataMgr::DeleteCos(DWORD dwCosId)
{
    CosMap::iterator it = m_mapCos.find(dwCosId);
    if (it != m_mapCos.end())
    {
        if (it->second)
            g_poolCosInfo.Delete(it->second);
        BSTrace_Log("g_sPoolSCOSInfo Free (DelMyCos)");
    }
    // BUG(CL-0988): the erase runs unconditionally, so an absent id reaches erase(end()). Under the
    // repo's MSVC8 _SECURE_SCL=1 STL that throws std::out_of_range, which the caller 0x8116F0 relies on
    // (it calls DeleteCos after FindCos returned NULL). Preserved, not fixed.
    m_mapCos.erase(it);
}

// 0x9a1ec0
void CCOSDataMgr::DeleteAllCos()
{
    for (CosMap::iterator it = m_mapCos.begin(); it != m_mapCos.end(); ++it)
    {
        if (it->second)
            g_poolCosInfo.Delete(it->second);
        // quirk: the trace runs for every node, even a NULL value.
        BSTrace_Log("g_sPoolSCOSInfo Free (DelAllCOS)");
    }
    m_mapCos.clear();
    m_dwCurrentCosId = 0;
}

// 0x9a1010
void CCOSDataMgr::SetCosRefId(DWORD dwCosId, DWORD dwRefId)
{
    if (SCOSInfo* pCos = FindCos(dwCosId))
    {
        pCos->dwRefId = dwRefId;
        RefreshCosStats(dwCosId);
    }
}

// 0x99f890
SCOSInfo* CCOSDataMgr::FindCosByType(BYTE byType)
{
    for (CosMap::iterator it = m_mapCos.begin(); it != m_mapCos.end(); ++it)
    {
        SCOSInfo* pCos = it->second;
        if (pCos && pCos->byType == byType)
            return pCos;
    }
    return NULL;
}

// 0x99f900
BYTE CCOSDataMgr::CountCosByType(BYTE byType)
{
    BYTE byCount = 0;   // wraps at 256, as in the original
    for (CosMap::iterator it = m_mapCos.begin(); it != m_mapCos.end(); ++it)
    {
        SCOSInfo* pCos = it->second;
        if (pCos && pCos->byType == byType)
            ++byCount;
    }
    return byCount;
}

// 0x99f970
bool CCOSDataMgr::HasCosOfType(BYTE byType)
{
    for (CosMap::iterator it = m_mapCos.begin(); it != m_mapCos.end(); ++it)
    {
        SCOSInfo* pCos = it->second;
        if (pCos && pCos->byType == byType)
            return true;
    }
    return false;
}

// 0x9a0b80
SCOSInfo* CCOSDataMgr::FindCos(DWORD dwCosId)
{
    CosMap::iterator it = m_mapCos.find(dwCosId);
    if (it == m_mapCos.end())
        return NULL;
    return it->second;
}

// 0x9a0be0
void CCOSDataMgr::RefreshCosStats(DWORD dwCosId)
{
    SCOSInfo* pCos = FindCos(dwCosId);
    if (!pCos)
        return;
    if (pCos->byType != 3)   // only the type-3 COS carries these stats
        return;

    bool bHungry = (pCos->wHunger <= 3000);
    SCharDataRecord* pCharData = GameData_GetCharData(&g_gameDataManager, pCos->dwRefId);
    if (!pCharData)
        return;

    bool bFoundFlag4 = false;
    bool bFoundFlag8 = false;
    for (int i = 0; i < 10 && pCharData->adwItemList[i] != 0; ++i)
    {
        SItemDataRecord* pRecord = GameData_GetItemData(&g_gameDataManager, pCharData->adwItemList[i])->pRecord;
        if (pRecord)
        {
            if ((pRecord->dwFlags & 4) != 0)
            {
                DWORD dwA = pRecord->dwValue2; if (bHungry) dwA >>= 1; pCos->dwField38 = dwA;
                DWORD dwB = pRecord->dwValue3; if (bHungry) dwB >>= 1; pCos->dwField3C = dwB;
                bFoundFlag4 = true;
            }
            else if ((pRecord->dwFlags & 8) != 0)
            {
                DWORD dwA = pRecord->dwValue2; if (bHungry) dwA >>= 1; pCos->dwField40 = dwA;
                DWORD dwB = pRecord->dwValue3; if (bHungry) dwB >>= 1; pCos->dwField44 = dwB;
                bFoundFlag8 = true;
            }
        }
        if (bFoundFlag4 && bFoundFlag8)
            break;
    }

    int s48 = (int)pCharData->dwStat1E0; if (bHungry) s48 /= 2; pCos->wStat48 = (WORD)s48;
    int s4A = (int)pCharData->dwStat1E4; if (bHungry) s4A /= 2; pCos->wStat4A = (WORD)s4A;
    int s4C = (int)pCharData->dwStat1F8; if (bHungry) s4C /= 2; pCos->wStat4C = (WORD)s4C;
    int s4E = (int)pCharData->dwStat1F0; if (bHungry) s4E /= 2; pCos->wStat4E = (WORD)s4E;

    if (pCharData->dwHungerDivisorRef != 0)
    {
        if (ClientConfig_Get()->dwMode == 3)
            pCos->fHungerRate = 1.0f;
        else
            pCos->fHungerRate = 100.0f / (float)(60 * pCharData->dwHungerDivisorRef);
    }
    else
    {
        pCos->fHungerRate = 0.0f;
    }
    pCos->fHungerAccum = 0.0f;
}

// 0x9a0e00
void CCOSDataMgr::ResetCosFromCharData(DWORD dwCosId)
{
    SCOSInfo* pCos = FindCos(dwCosId);
    if (!pCos)
        return;
    SCharDataRecord* pCharData = GameData_GetCharData(&g_gameDataManager, pCos->dwRefId);
    if (!pCharData)
        return;
    pCos->dwField08 = pCharData->dwParam1C8;
    pCos->dwField0C = pCharData->dwParam1CC;
    if (pCos->byType == 3)
        pCos->wHunger = 10000;
}

// 0x9a0e50
bool CCOSDataMgr::IsCurrentCosType(BYTE byType)
{
    SCOSInfo* pCos = FindCos(m_dwCurrentCosId);
    return pCos != NULL && pCos->byType == byType;
}
