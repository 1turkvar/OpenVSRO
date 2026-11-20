#include "GameServer/OpenMarket.h"

#include <string.h>

#include <algorithm>

#include "BSLib/Util/DateTimeUtil.h"
#include "BSLib/Util/TimeSpan.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/ShardDB.h"
#include "GameServer/AQAvatarSpecial.h"
#include "GameServer/AQOpenMarket.h"
#include "GameServer/AQStorageUpdater.h"
#include "GameServer/BuyBackList.h"
#include "GameServer/CharData.h"
#include "GameServer/FleaMarket.h"
#include "GameServer/GItem.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/LogBuilder.h"

// The static objects of the open market, in the order of the binary.
CChunkAllocatorST<openmarket_goods> g_OpenMarketGoodsPool;           // 0xCCED50
CChunkAllocatorST<OpenMarketContext> g_OpenMarketContextPool;        // 0xCCEDB0
COpenMarketMgr* g_pOpenMarketMgr = NULL;                             // 0xD6A958
namespace
{
COpenMarketMgr s_OpenMarketMgr;                                      // 0xCCEE0C

// The records of a goods list go back to the instance table nIndex (asserted when it is
// missing; the list is detached anyway).
void DetachRecords(CDBRecordList* pList, unsigned int nIndex)
{
    if (!g_pShardDB)
        BSAssertFail();
    CDBTable* pTable = g_pShardDB->GetTable(nIndex);
    if (!pTable)
        BSAssertFail();
    CDBObjectList_DetachAndClear(pList, pTable);
}

// The (now - end) span in seconds of sub_477AA0 / sub_477B30.
LONG SecondsSinceEnd(const TIMESTAMP_STRUCT& end, const TIMESTAMP_STRUCT& now)
{
    CDateTime dtEnd(end.year, end.month, end.day, end.hour, end.minute, end.second);
    CDateTime dtNow(now.year, now.month, now.day, now.hour, now.minute, now.second);
    return (dtNow - dtEnd).GetTotalSeconds();
}

// The sale time of a new goods (3 days, plus slot 30 of the player's service) and the time a
// goods over its end is kept for its owner (28 days), in seconds.
const LONG OPEN_MARKET_SALE_SECONDS = 3 * 24 * 60 * 60;
const LONG OPEN_MARKET_KEEP_SECONDS = 28 * 24 * 60 * 60;

// The ID64 and serial of a goods taken out: 0 < value < 0x7FFFFFFFFFFFFFFF.
inline BOOL IsValidDBValue(__int64 nValue)
{
    return nValue > 0 && nValue < 0x7FFFFFFFFFFFFFFFi64;
}

// The predicate of the find_if of PutoutItemWithDBIDX (sub_47E7F0).
struct GoodsHasPersnalID
{
    explicit GoodsHasPersnalID(DWORD dwPersnalID) : m_dwPersnalID(dwPersnalID) {}
    bool operator()(const openmarket_goods* pGoods) const
    {
        return (DWORD)pGoods->PersnalID == m_dwPersnalID;
    }
    DWORD m_dwPersnalID;
};
}

// ---------------------------------------------------------------------------------------------
// openmarket_goods

void openmarket_goods::Release()
{
    if (m_byInUse)
    {
        m_byInUse = 0;
        g_OpenMarketGoodsPool.Free(this);
        return;
    }
    LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]",
              "openmarket_goods");
    BSAssertFail();
}

void openmarket_goods::Reset()
{
    m_bySlot = 0xFF;
    Status = 0xFF;
    SellFee = 0;
    m_dwSellerCharID = 0;
    JID = 0;
    PersnalID = 0;
    RefItemID = 0;
    TidGroupID = 0;
    ItemClass = 0;
    ItemID = 0;
    SellCnt = 0;
    Price = 0;
    Deposit = 0;
    UseCash = 0;
    Serial64 = 0;
    CharName16.clear();
    memset(&RegDate, 0, sizeof(RegDate));
    memset(&EndDate, 0, sizeof(EndDate));
    if (m_listItem.size())
        DetachRecords(&m_listItem, 4);
    if (m_listBindingOption.size())
        DetachRecords(&m_listBindingOption, 0x33);
    if (m_listCOS.size())
        DetachRecords(&m_listCOS, 7);
    m_listCOS.clear();
    m_listItem.clear();
    m_listBindingOption.clear();
    m_strC4.clear();
}

void openmarket_goods::CopyFromRecord(CGObjPC* pPC, const CInstanceOpenMarket* pRecord)
{
    if (!pPC)
        BSAssertFail();
    JID = pRecord->JID;
    PersnalID = pRecord->PersnalID;
    CharName16.assign(pRecord->CharName16, 0, std::string::npos);
    Status = pRecord->Status;
    RefItemID = pRecord->RefItemID;
    TidGroupID = pRecord->TidGroupID;
    ItemClass = pRecord->ItemClass;
    ItemID = pRecord->ItemID;
    SellCnt = pRecord->SellCnt;
    RegDate = pRecord->RegDate;
    EndDate = pRecord->EndDate;
    Price = pRecord->Price;
    Deposit = pRecord->Deposit;
    SellFee = pRecord->SellFee;
    UseCash = pRecord->UseCash;
    Serial64 = pRecord->Serial64;
    m_dwSellerCharID = GObjPC_GetCharID(pPC);
}

void openmarket_goods::CopyFromSearchRecord(const CInstanceOpenMarket* pRecord)
{
    JID = pRecord->JID;
    PersnalID = pRecord->PersnalID;
    CharName16.assign(pRecord->CharName16, 0, std::string::npos);
    Status = pRecord->Status;
    RefItemID = pRecord->RefItemID;
    TidGroupID = pRecord->TidGroupID;
    ItemClass = pRecord->ItemClass;
    ItemID = pRecord->ItemID;
    SellCnt = pRecord->SellCnt;
    RegDate = pRecord->RegDate;
    EndDate = pRecord->EndDate;
    Price = pRecord->Price;
    Deposit = pRecord->Deposit;
    UseCash = pRecord->UseCash;
    Serial64 = pRecord->Serial64;
    SellFee = 0;
}

BOOL openmarket_goods::IsBeforeEnd() const
{
    TIMESTAMP_STRUCT now;
    GM_GetLocalTimestamp(&now);
    return SecondsSinceEnd(EndDate, now) <= 1;
}

BOOL openmarket_goods::IsExpiredAt(const TIMESTAMP_STRUCT* pTime) const
{
    return SecondsSinceEnd(EndDate, *pTime) > 1;
}

openmarket_goods* OpenMarketGoods_Alloc()
{
    openmarket_goods* pGoods = g_OpenMarketGoodsPool.Alloc();
    pGoods->m_byInUse = 1;
    return pGoods;
}

void OpenMarketGoods_Release(openmarket_goods** ppGoods)
{
    if (!*ppGoods)
        return;
    if ((*ppGoods)->m_byInUse)
    {
        (*ppGoods)->m_byInUse = 0;
        g_OpenMarketGoodsPool.Free(*ppGoods);
    }
    *ppGoods = NULL;
}

void OpenMarket_ToTimestamp(TIMESTAMP_STRUCT* pStamp, CDateTime* pTime)
{
    pStamp->year = (SQLSMALLINT)pTime->GetYear();
    pStamp->month = (SQLUSMALLINT)pTime->GetMonth();
    pStamp->day = (SQLUSMALLINT)pTime->GetDay();
    pStamp->hour = (SQLUSMALLINT)pTime->GetHour();
    pStamp->minute = (SQLUSMALLINT)pTime->GetMinute();
    pStamp->second = (SQLUSMALLINT)pTime->GetSecond();
    pStamp->fraction = 0;
}

// ---------------------------------------------------------------------------------------------
// OpenMarketContext

OpenMarketContext::OpenMarketContext()
{
    Clear();
}

void OpenMarketContext::Release()
{
    if (m_byInUse)
    {
        m_byInUse = 0;
        g_OpenMarketContextPool.Free(this);
        return;
    }
    LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]",
              "OpenMarketContext");
    BSAssertFail();
}

void OpenMarketContext::Clear()
{
    m_by05 = 0;
    for (GoodsVector::iterator it = m_vecGoods.begin(); it != m_vecGoods.end(); ++it)
    {
        openmarket_goods* pGoods = *it;
        if (pGoods)
        {
            pGoods->Reset();
            OpenMarketGoods_Release(&pGoods);
        }
    }
    m_vecGoods.clear();
}

openmarket_goods* OpenMarketContext::FindItem(const std::string& strCharName, int nPersnalID)
{
    for (GoodsVector::iterator it = m_vecGoods.begin(); it != m_vecGoods.end(); ++it)
    {
        openmarket_goods* pGoods = *it;
        if (nPersnalID != pGoods->PersnalID)
            continue;
        const char* pszGoods = pGoods->CharName16.c_str();
        const char* pszName = strCharName.c_str();
        if (CompareStringA(0x400, 0, pszName, lstrlenA(pszName), pszGoods,
                           lstrlenA(pszGoods)) == CSTR_EQUAL)
            return *it;
    }
    return NULL;
}

BOOL OpenMarketContext::EraseItem(int nPersnalID, const std::string& strCharName)
{
    GoodsVector::iterator it = m_vecGoods.begin();
    for (; it != m_vecGoods.end(); ++it)
    {
        if (nPersnalID == (*it)->PersnalID)
            break;
    }
    if (it == m_vecGoods.end())
        return FALSE;

    const char* pszGoods = (*it)->CharName16.c_str();
    const char* pszName = strCharName.c_str();
    if (CompareStringA(0x400, 0, pszName, lstrlenA(pszName), pszGoods,
                       lstrlenA(pszGoods)) != CSTR_EQUAL)
    {
        openmarket_goods* pGoods = *it;
        LogPrintf(0x2000001,
                  "##%s %d## Invalid charname goods! [JID:%d] [PersnalID:%d] [CharName:%s] [Req "
                  "CharName:%s]",
                  "OpenMarketContext::EraseItem", 235, pGoods->JID, pGoods->PersnalID,
                  pGoods->CharName16.c_str(), pszName);
        return FALSE;
    }

    openmarket_goods* pGoods = *it;
    if (!pGoods)
        return FALSE;
    pGoods->Reset();
    OpenMarketGoods_Release(&pGoods);
    m_vecGoods.erase(it);
    return TRUE;
}

OpenMarketContext* OpenMarketContext_Alloc()
{
    OpenMarketContext* pContext = g_OpenMarketContextPool.Alloc();
    pContext->m_byInUse = 1;
    return pContext;
}

void OpenMarketContext_Release(OpenMarketContext** ppContext)
{
    if (!*ppContext)
        return;
    if ((*ppContext)->m_byInUse)
    {
        (*ppContext)->m_byInUse = 0;
        g_OpenMarketContextPool.Free(*ppContext);
    }
    *ppContext = NULL;
}

// ---------------------------------------------------------------------------------------------
// COpenMarketAgent

COpenMarketAgent::~COpenMarketAgent()
{
    Clear();
}

void COpenMarketAgent::Clear()
{
    for (GoodsList::iterator it = m_listGoods.begin(); it != m_listGoods.end(); ++it)
    {
        openmarket_goods* pGoods = *it;
        if (pGoods)
        {
            pGoods->Reset();
            OpenMarketGoods_Release(&pGoods);
        }
    }
    m_listGoods.clear();
}

openmarket_goods* COpenMarketAgent::AddGoods(CGObjPC* pPC, const CInstanceOpenMarket* pRecord)
{
    openmarket_goods* pGoods = OpenMarketGoods_Alloc();
    if (!pGoods)
        return NULL;
    pGoods->CopyFromRecord(pPC, pRecord);
    m_listGoods.push_back(pGoods);
    return pGoods;
}

BYTE COpenMarketAgent::CalcFreeSlots(CGObjPC* pPC)
{
    DWORD dwCount = (DWORD)m_listGoods.size();
    DWORD dwLimit = 10;
    GOBJ_SERVICE_ENTRY* pEntry = GObjServiceSet_FindByKind(GObjPC_GetServiceSet(pPC), 11);
    if (pEntry)
        dwLimit = GServiceItem_Slot29(pEntry->pItem) + 10;
    if (dwCount >= dwLimit)
        return 0;
    DWORD dwPage = 10 * (dwCount / 10);
    if (!dwPage)
        return (BYTE)(10 - dwCount);
    return (BYTE)(dwPage - dwCount + 10);
}

openmarket_goods* COpenMarketAgent::FindGoods(int nPersnalID)
{
    for (GoodsList::iterator it = m_listGoods.begin(); it != m_listGoods.end(); ++it)
    {
        if ((*it)->PersnalID == nPersnalID)
            return *it;
    }
    return NULL;
}

BOOL COpenMarketAgent::RemoveGoods(int nPersnalID)
{
    GoodsList::iterator it = m_listGoods.begin();
    for (; it != m_listGoods.end(); ++it)
    {
        if ((*it)->PersnalID == nPersnalID)
            break;
    }
    if (it == m_listGoods.end())
        return FALSE;
    openmarket_goods* pGoods = *it;
    OpenMarketGoods_Release(&pGoods);
    m_listGoods.erase(it);
    return TRUE;
}

BOOL COpenMarketAgent::RegisterGoods(CGObjPC* pPC, openmarket_goods* pGoods)
{
    LONG lExtra = 0;
    int nUseCash = 0;
    GOBJ_SERVICE_ENTRY* pEntry = GObjServiceSet_FindByKind(GObjPC_GetServiceSet(pPC), 11);
    if (pEntry)
    {
        lExtra = GServiceItem_Slot30(pEntry->pItem);
        nUseCash = GServiceItem_Slot27(pEntry->pItem);
    }
    pGoods->UseCash = nUseCash;
    if (!g_pOpenMarketMgr)
        BSAssertFail();
    pGoods->SellFee = g_pOpenMarketMgr->CalcSellFee(pPC, pGoods->Price);
    CTimeSpan span(0, 0, 0, lExtra + OPEN_MARKET_SALE_SECONDS);
    CDateTime now = CDateTime::GetCurrent();
    // Both stamps are the inlined sub_47EC50.
    OpenMarket_ToTimestamp(&pGoods->RegDate, &now);
    now += span;
    OpenMarket_ToTimestamp(&pGoods->EndDate, &now);
    pGoods->SetStatus(0);
    m_listGoods.push_back(pGoods);
    return TRUE;
}

BOOL COpenMarketAgent::PutonGoods(GoodsList* pGoods, CGObjPC* pPC)
{
    CGStorage* pInventory = (CGStorage*)GObjPC_GetInventory(pPC);
    for (GoodsList::iterator it = pGoods->begin(); it != pGoods->end(); ++it)
    {
        CGItem* pItem = GStorage_GetItem(pInventory, (*it)->m_bySlot);
        if (!pItem)
            return FALSE;
        (*it)->JID = GObjPC_GetJID(pPC);
        (*it)->m_dwSellerCharID = GObjPC_GetCharID(pPC);
        if (!RegisterGoods(pPC, *it))
            return FALSE;
        BOOL bEquipment = GItem_Slot33(pItem) == 1;
        (*it)->ItemID = GItem_Slot224(pItem);
        (*it)->Serial64 = GItem_Slot319(pItem);
        (*it)->ItemClass = (BYTE)GItem_GetDegree(pItem);
        if (bEquipment)
            GItem_GetText(pItem, 8, &(*it)->m_strC4);
        GStorage_PopItem(pInventory, (*it)->m_bySlot);
        Game_RemoveObject((CGObj*)pItem);
    }
    return TRUE;
}

WORD COpenMarketAgent::PutoutItemWithDBIDX(CGObjPC* pPC, DWORD dwPersnalID, GoodsList* pOut)
{
    BYTE bySlot = Inventory_FindFreeSlot(GObjPC_GetInventory(pPC), 13);
    if (bySlot == 0xFF)
        return 0x700E;
    GoodsList::iterator it = std::find_if(m_listGoods.begin(), m_listGoods.end(),
                                          GoodsHasPersnalID(dwPersnalID));
    if (it == m_listGoods.end())
        return 3;
    if (!*it)
    {
        // BUG(GS-331): the log reads JID and PersnalID through the NULL entry.
        LogPrintf(0x2000001, "##%s %d## Put out requested item is null. [JID:%d] [PersnalID:%d]",
                  "COpenMarketAgent::PutoutItemWithDBIDX", 416, (*it)->JID, (*it)->PersnalID);
        return 2;
    }
    if ((*it)->Status && (*it)->Status != 2)
        return 0x7020;
    if (!IsValidDBValue((*it)->ItemID))
    {
        LogPrintf(0x2000001, "##%s %d## Put out requested item db id is invalid value(%I64d)",
                  "COpenMarketAgent::PutoutItemWithDBIDX", 429, (*it)->ItemID);
        return 3;
    }
    if (!IsValidDBValue((*it)->Serial64))
    {
        LogPrintf(0x2000001, "##%s %d## Put out requested item serial is invalid value(%I64d)",
                  "COpenMarketAgent::PutoutItemWithDBIDX", 435, (*it)->Serial64);
        return 3;
    }
    (*it)->m_bySlot = bySlot;
    pOut->push_back(*it);
    m_listGoods.erase(it);
    return 1;
}

WORD COpenMarketAgent::PutoutItemOverTime(CGObjPC* pPC, GoodsList* pOut)
{
    // Read and not used.
    TIMESTAMP_STRUCT now;
    GM_GetLocalTimestamp(&now);
    BYTE byFrom = 13;
    GoodsList::iterator it = m_listGoods.begin();
    while (it != m_listGoods.end())
    {
        openmarket_goods* pGoods = *it;
        if (!pGoods)
        {
            // BUG(GS-331): the log reads JID and PersnalID through the NULL entry.
            LogPrintf(0x2000001,
                      "##%s %d## Put out requested item is null. [JID:%d] [PersnalID:%d]",
                      "COpenMarketAgent::PutoutItemOverTime", 468, pGoods->JID,
                      pGoods->PersnalID);
            return 2;
        }
        if (pGoods->Status != 2)
        {
            ++it;
            continue;
        }
        if (!IsValidDBValue(pGoods->ItemID))
        {
            DWORD dwJID = GObjPC_GetJID(pPC);
            LogPrintf(0x2000001,
                      "##%s %d## Put out requested item db id is invalid value(%I64d) / "
                      "PersnalID(%d) / status(%d) / JID(%d)",
                      "COpenMarketAgent::PutoutItemOverTime", 486, pGoods->ItemID,
                      pGoods->PersnalID, pGoods->Status, dwJID);
            return 2;
        }
        if (!IsValidDBValue(pGoods->Serial64))
        {
            DWORD dwJID = GObjPC_GetJID(pPC);
            LogPrintf(0x2000001,
                      "##%s %d## Put out requested item serial is invalid value(%I64d) / "
                      "PersnalID(%d) / status(%d) / JID(%d)",
                      "COpenMarketAgent::PutoutItemOverTime", 493, pGoods->Serial64,
                      pGoods->PersnalID, pGoods->Status, dwJID);
            return 2;
        }
        BYTE bySlot = Inventory_FindFreeSlot(GObjPC_GetInventory(pPC), byFrom);
        if (bySlot == 0xFF)
            return 1;
        pGoods->m_bySlot = bySlot;
        byFrom = (BYTE)(bySlot + 1);
        pOut->push_back(pGoods);
        it = m_listGoods.erase(it);
    }
    return 1;
}

BOOL COpenMarketAgent::OnServiceEnded(GoodsList* pOut, DWORD dwServiceRefID)
{
    const BYTE* pRef = GameReferenceData_FindObj(GetSingleton_CGameReferenceData(),
                                                 dwServiceRefID);
    if (!pRef)
        return FALSE;
    CTimeSpan spanService(0, 0, 0, reinterpret_cast<const RefObjItem*>(pRef)->Params[1].Param);
    CTimeSpan spanKeep(0, 0, 0, OPEN_MARKET_KEEP_SECONDS);
    TIMESTAMP_STRUCT now;
    GM_GetLocalTimestamp(&now);
    for (GoodsList::iterator it = m_listGoods.begin(); it != m_listGoods.end(); ++it)
    {
        openmarket_goods* pGoods = *it;
        if (!pGoods)
            return FALSE;
        // Every goods on sale loses the period, with or without the service.
        if (pGoods->Status && dwServiceRefID != (DWORD)pGoods->UseCash)
            continue;
        CDateTime dtEnd(pGoods->EndDate.year, pGoods->EndDate.month, pGoods->EndDate.day,
                        pGoods->EndDate.hour, pGoods->EndDate.minute, pGoods->EndDate.second);
        dtEnd -= spanService;
        // Inlined sub_47EC50.
        OpenMarket_ToTimestamp(&pGoods->EndDate, &dtEnd);
        if (pGoods->IsExpiredAt(&now) == TRUE)
        {
            dtEnd += spanKeep;
            OpenMarket_ToTimestamp(&pGoods->EndDate, &dtEnd);
            pGoods->SetStatus(2);
        }
        pOut->push_back(pGoods);
    }
    return TRUE;
}

BOOL COpenMarketAgent::CheckExpired(GoodsList* pOut)
{
    CTimeSpan spanKeep(0, 0, 0, OPEN_MARKET_KEEP_SECONDS);
    TIMESTAMP_STRUCT now;
    GM_GetLocalTimestamp(&now);
    GoodsList::iterator it = m_listGoods.begin();
    while (it != m_listGoods.end())
    {
        openmarket_goods* pGoods = *it;
        if (!pGoods)
            return FALSE;
        BYTE byStatus = pGoods->Status;
        if (!byStatus)
        {
            if (pGoods->IsExpiredAt(&now) == TRUE)
            {
                CDateTime dtEnd(pGoods->EndDate.year, pGoods->EndDate.month,
                                pGoods->EndDate.day, pGoods->EndDate.hour,
                                pGoods->EndDate.minute, pGoods->EndDate.second);
                dtEnd += spanKeep;
                // Inlined sub_47EC50.
                OpenMarket_ToTimestamp(&pGoods->EndDate, &dtEnd);
                pGoods->SetStatus(2);
                pOut->push_back(pGoods);
            }
        }
        else if ((byStatus == 2 || byStatus == 1) && pGoods->IsExpiredAt(&now) == TRUE)
        {
            pGoods->SetStatus(0xFF);
            pOut->push_back(pGoods);
            it = m_listGoods.erase(it);
            continue;
        }
        ++it;
    }
    return TRUE;
}

WORD COpenMarketAgent::ReceiptGoods(DWORD dwPersnalID, __int64* pnGold, GoodsList* pOut)
{
    GoodsList::iterator it = m_listGoods.begin();
    for (; it != m_listGoods.end(); ++it)
    {
        if ((DWORD)(*it)->PersnalID == dwPersnalID)
            break;
    }
    if (it == m_listGoods.end())
        return 0x701E;
    openmarket_goods* pGoods = *it;
    if (!pGoods)
        return 2;
    switch (pGoods->Status)
    {
    case 1:
        pGoods->SetStatus(0xFF);
        *pnGold += pGoods->Deposit - pGoods->SellFee + pGoods->Price;
        pOut->push_back(pGoods);
        return 1;
    case 0xFF:
        return 0x701E;
    default:
        return 2;
    }
}

// ---------------------------------------------------------------------------------------------
// COpenMarketMgr

COpenMarketMgr::COpenMarketMgr()
{
    m_adw14[0] = 1;
    m_adw14[1] = 1;
    m_adw14[2] = 1;
    m_dw10 = 0;
    m_dw20 = 0;
    m_adw24[0] = 3;
    m_adw24[1] = 3;
    m_adw24[2] = 3;
}

namespace
{
// The log of a request from a player outside the open market mode ("access of a session whose
// interaction mode has changed"); OnSearchReq logs the CharID as %d.
const char* const OPEN_MARKET_MODE_LOG =
    "## %s %d ## \xC0\xCE\xC5\xCD\xBE\xD7\xBC\xC7 \xB8\xF0\xB5\xE5\xB0\xA1 \xBA\xAF\xC1\xFA\xB5\xC8 "
    "\xBC\xBC\xBC\xC7\xC0\xC7 \xC1\xA2\xB1\xD9 : CharName[%s], CharID[%i64d]";
const char* const OPEN_MARKET_MODE_LOG_DWORD =
    "## %s %d ## \xC0\xCE\xC5\xCD\xBE\xD7\xBC\xC7 \xB8\xF0\xB5\xE5\xB0\xA1 \xBA\xAF\xC1\xFA\xB5\xC8 "
    "\xBC\xBC\xBC\xC7\xC0\xC7 \xC1\xA2\xB1\xD9 : CharName[%s], CharID[%d]";

// The mode check of the requests: TRUE in interaction mode 9, otherwise the access is logged.
BOOL OpenMarket_IsInMode(CGObjPC* pPC, const char* pszFunc, int nLine)
{
    if (GObjPC_StateBlock(pPC)[6] == 9)
        return TRUE;
    __int64 nCharID = GObjPC_GetCharID64(pPC);
    const char* pszName = GObjPC_GetName(pPC);
    LogPrintf(0x2000001, OPEN_MARKET_MODE_LOG, pszFunc, nLine, pszName, nCharID);
    return FALSE;
}
}

void COpenMarketMgr::OnPutonGoodsReq(DWORD dwObjectID, CMsg* pMsg)
{
    WORD wResult = 2;
    GoodsList list;
    CGObjPC* pPC = (CGObjPC*)Game_FindObjectByID(dwObjectID);
    if (pPC)
    {
        if (!OpenMarket_IsInMode(pPC, "COpenMarketMgr::OnPutonGoodsReq", 837))
        {
            wResult = 0x7009;
        }
        else
        {
            BYTE byCount = pMsg->ReadForwardOnly<BYTE>();
            if (byCount)
            {
                for (int n = byCount; n; --n)
                {
                    openmarket_goods* pGoods = OpenMarketGoods_Alloc();
                    pGoods->Reset();
                    pGoods->ReadPutonRequest(pMsg);
                    list.push_back(pGoods);
                }
                wResult = CheckPutonItemList(&list, pPC);
                if (wResult == 1)
                {
                    COpenMarketAgent* pAgent = GObjPC_GetOpenMarketAgent(pPC);
                    if (!pAgent->CalcFreeSlots(pPC))
                    {
                        wResult = 0x7017;
                    }
                    else
                    {
                        __int64 nFee = 0;
                        wResult = CheckSetFeePayable(&list, pPC, &nFee);
                        if (wResult == 1)
                        {
                            GObjPC_Slot157(pPC, 0xC0, 0);
                            GObjPC_Slot426(pPC);
                            if (!pAgent->PutonGoods(&list, pPC))
                            {
                                LogPrintf(0x2000000,
                                          "##%s %d##Pop item from inventory is failed. Requester "
                                          "will be logout! [CharDBID : %I64d",
                                          "COpenMarketMgr::OnPutonGoodsReq", 916,
                                          GObjPC_GetCharID64(pPC));
                                wResult = 2;
                            }
                            else
                            {
                                GObjPC_ChangeGold(pPC, -nFee, 0x2B, 1, 0);
                                GObj_ClearRecordDirty(pPC, 3);
                                wResult = PostAsyncQeury(pPC, &list, OPEN_MARKET_OP_INSERT, 0);
                                if (wResult == 1)
                                    return;
                            }
                        }
                    }
                }
            }
        }
    }
    // BUG(GS-332): goods PutonGoods already registered in the agent are released here as well.
    // BUG(GS-330): without the requester pPC is NULL and error 2 disconnects it.
    OnRequestFailed(pMsg, &list, wResult, 0xB508, pPC);
}

void COpenMarketMgr::OnPutoutGoodsReq(DWORD dwObjectID, CMsg* pMsg)
{
    BYTE byMode = 0;
    DWORD dwPersnalID = 0;
    WORD wResult = 2;
    GoodsList list;
    CGObjPC* pPC = (CGObjPC*)Game_FindObjectByID(dwObjectID);
    if (pPC)
    {
        if (!OpenMarket_IsInMode(pPC, "COpenMarketMgr::OnPutoutGoodsReq", 993))
        {
            wResult = 0x7009;
        }
        else
        {
            int nOperation;
            pMsg->Read(byMode);
            COpenMarketAgent* pAgent = GObjPC_GetOpenMarketAgent(pPC);
            if (byMode == 1)
            {
                pMsg->Read(dwPersnalID);
                wResult = pAgent->PutoutItemWithDBIDX(pPC, dwPersnalID, &list);
                nOperation = OPEN_MARKET_OP_CANCLE_3;
            }
            else
            {
                wResult = pAgent->PutoutItemOverTime(pPC, &list);
                nOperation = OPEN_MARKET_OP_CANCLE_2;
            }
            if (wResult == 1)
            {
                if (!byMode && list.empty())
                {
                    wResult = 0x701F;
                }
                else
                {
                    GObjPC_Slot157(pPC, 0x80, 0);
                    GObjPC_Slot426(pPC);
                    wResult = PostAsyncQeury(pPC, &list, nOperation, 0);
                    if (wResult == 1)
                        return;
                }
            }
        }
    }
    // BUG(GS-330): without the requester pPC is NULL and error 2 disconnects it.
    OnRequestFailed(pMsg, &list, wResult, 0xB509, pPC);
}

void COpenMarketMgr::OnPurchaseGoodsReq(DWORD dwObjectID, CMsg* pMsg)
{
    CTimeSpan spanKeep(0, 0, 0, OPEN_MARKET_KEEP_SECONDS);
    CDateTime dtEnd = CDateTime::GetCurrent();
    dtEnd += spanKeep;
    std::string strCharName;
    GoodsList list;
    WORD wResult = 2;
    CGObjPC* pPC = (CGObjPC*)Game_FindObjectByID(dwObjectID);
    if (pPC)
    {
        DWORD dwCharID = GObjPC_GetCharID(pPC);
        if (!OpenMarket_IsInMode(pPC, "COpenMarketMgr::OnPurchaseGoodsReq", 1088))
        {
            wResult = 0x7009;
        }
        else
        {
            DWORD dwPersnalID = 0;
            DWORD dwUnused = 0;
            *pMsg >> strCharName >> dwPersnalID >> dwUnused;
            openmarket_goods* pGoods = FindContextGoods(dwCharID, strCharName, (int)dwPersnalID);
            if (!pGoods)
            {
                wResult = 3;
            }
            else if (pGoods->Status)
            {
                wResult = 0x701A;
            }
            else if (!pGoods->IsBeforeEnd())
            {
                wResult = 0x7019;
            }
            else if (GObjPC_GetRecord(pPC)->RemainGold < pGoods->Price)
            {
                wResult = 0x700D;
            }
            else
            {
                BYTE bySlot = Inventory_FindFreeSlot(GObjPC_GetInventory(pPC), 13);
                if (bySlot == 0xFF)
                {
                    wResult = 0x700E;
                }
                else
                {
                    pGoods->m_bySlot = bySlot;
                    pGoods->SetStatus(1);
                    OpenMarket_ToTimestamp(&pGoods->EndDate, &dtEnd);
                    GObjPC_Slot157(pPC, 0x80, 0);
                    GObjPC_Slot426(pPC);
                    list.push_back(pGoods);
                    wResult = PostAsyncQeury(pPC, &list, OPEN_MARKET_OP_PURCHASE, 0);
                    if (wResult == 1)
                        return;
                }
            }
        }
    }
    // BUG(GS-330): without the requester pPC is NULL and error 2 disconnects it.
    OnRequestFailed(pMsg, NULL, wResult, 0xB50A, pPC);
}

void COpenMarketMgr::OnSearchReq(DWORD dwObjectID, CMsg* pMsg)
{
    std::string strText;
    GoodsList list;
    WORD wResult = 2;
    CGObjPC* pPC = (CGObjPC*)Game_FindObjectByID(dwObjectID);
    if (pPC)
    {
        DWORD dwCharID = GObjPC_GetCharID(pPC);
        if (GObjPC_StateBlock(pPC)[6] != 9)
        {
            LogPrintf(0x2000001, OPEN_MARKET_MODE_LOG_DWORD, "COpenMarketMgr::OnSearchReq", 1221,
                      GObjPC_GetName(pPC), dwCharID);
            wResult = 0x7009;
        }
        else
        {
            BYTE byOperation = pMsg->ReadForwardOnly<BYTE>();
            BYTE byPage = pMsg->ReadForwardOnly<BYTE>();
            BOOL bSearch = FALSE;
            if (byOperation == 2)
            {
                if (RemoveContext(dwCharID))
                    bSearch = TRUE;
                else
                    BSAssertFail();
            }
            else if (byOperation == 3)
            {
                pMsg->SkipRemaining();
                SendSearchPage(pPC, byPage);
                return;
            }
            else if (byOperation == 1)
            {
                bSearch = TRUE;
            }
            if (bSearch)
            {
                if (byPage)
                {
                    wResult = 0x701B;
                }
                else
                {
                    PrepareContext(dwCharID, 0);
                    openmarket_goods* pGoods = OpenMarketGoods_Alloc();
                    pGoods->Reset();
                    // The text after the item class is read and not used.
                    *pMsg >> pGoods->TidGroupID >> pGoods->ItemClass >> strText;
                    if (!pGoods->TidGroupID)
                    {
                        wResult = 0x701B;
                        OpenMarketGoods_Release(&pGoods);
                    }
                    else
                    {
                        list.push_back(pGoods);
                        wResult = PostAsyncQeury(pPC, &list, OPEN_MARKET_OP_SEARCH, 0);
                        if (wResult == 1)
                            return;
                    }
                }
            }
        }
    }
    // BUG(GS-330): without the requester pPC is NULL and error 2 disconnects it.
    OnRequestFailed(pMsg, &list, wResult, 0xB50C, pPC);
}

void COpenMarketMgr::OnSelectGoodsReq(DWORD dwObjectID, CMsg* pMsg)
{
    WORD wResult = 2;
    CGObjPC* pPC = (CGObjPC*)Game_FindObjectByID(dwObjectID);
    if (pPC)
    {
        wResult = PostAsyncQeury(pPC, GObjPC_GetOpenMarketAgent(pPC)->GetGoodsList(),
                                 OPEN_MARKET_OP_SELECT, 0);
        if (wResult == 1)
            return;
        BSAssertFail();
    }
    // BUG(GS-330): without the requester pPC is NULL and error 2 disconnects it.
    OnRequestFailed(pMsg, NULL, wResult, 0xB50E, pPC);
}

void COpenMarketMgr::OnGoodsDetailDataReq(DWORD dwObjectID, CMsg* pMsg)
{
    WORD wResult = 2;
    GoodsList list;
    std::string strCharName;
    CGObjPC* pPC = (CGObjPC*)Game_FindObjectByID(dwObjectID);
    if (pPC)
    {
        DWORD dwCharID = GObjPC_GetCharID(pPC);
        if (!OpenMarket_IsInMode(pPC, "COpenMarketMgr::OnGoodsDetailDataReq", 1358))
        {
            wResult = 0x7009;
        }
        else
        {
            BYTE byKind = pMsg->ReadForwardOnly<BYTE>();
            DWORD dwPersnalID = 0;
            DWORD dwRefItemID = 0;
            *pMsg >> strCharName >> dwPersnalID >> dwRefItemID;
            BOOL bPost = TRUE;
            openmarket_goods* pGoods;
            switch (byKind)
            {
            case 0:
                pGoods = FindContextGoods(dwCharID, strCharName, (int)dwPersnalID);
                if (!pGoods)
                {
                    wResult = 3;
                    bPost = FALSE;
                }
                else if (dwRefItemID == (DWORD)pGoods->RefItemID)
                {
                    list.push_back(pGoods);
                }
                break;
            case 1:
                pGoods = GObjPC_GetOpenMarketAgent(pPC)->FindGoods((int)dwPersnalID);
                if (pGoods && dwRefItemID == (DWORD)pGoods->RefItemID)
                {
                    list.push_back(pGoods);
                    break;
                }
                BSAssertFail();
                wResult = 3;
                bPost = FALSE;
                break;
            default:
                BSAssertFail();
                break;
            }
            if (bPost)
            {
                wResult = PostAsyncQeury(pPC, &list, OPEN_MARKET_OP_SELECT_ITEMS, byKind);
                if (wResult == 1)
                    return;
                BSAssertFail();
            }
        }
    }
    // BUG(GS-330): without the requester pPC is NULL and error 2 disconnects it.
    OnRequestFailed(pMsg, NULL, wResult, 0xB506, pPC);
}

void COpenMarketMgr::OnReceiptReq(DWORD dwObjectID, CMsg* pMsg)
{
    WORD wResult = 2;
    GoodsList list;
    CGObjPC* pPC = (CGObjPC*)Game_FindObjectByID(dwObjectID);
    if (pPC)
    {
        if (!OpenMarket_IsInMode(pPC, "COpenMarketMgr::OnReceiptReq", 1451))
        {
            wResult = 0x7009;
        }
        else
        {
            GObjPC_Slot157(pPC, 0x80, 0);
            GObjPC_Slot426(pPC);
            BYTE byCount = pMsg->ReadForwardOnly<BYTE>();
            COpenMarketAgent* pAgent = GObjPC_GetOpenMarketAgent(pPC);
            DWORD dwPersnalID = 0;
            __int64 nGold = 0;
            if (byCount)
            {
                BYTE byIndex = 0;
                do
                {
                    pMsg->Read(dwPersnalID);
                    // BUG(GS-333): goods received before a failing one keep status 0xFF unpaid.
                    wResult = pAgent->ReceiptGoods(dwPersnalID, &nGold, &list);
                    if (wResult != 1)
                        break;
                    ++byIndex;
                } while (byIndex < byCount);
                if (wResult == 1)
                {
                    GObjPC_ChangeGold(pPC, nGold, 0x2D, 1, 0);
                    GObj_ClearRecordDirty(pPC, 3);
                    wResult = PostAsyncQeury(pPC, &list, OPEN_MARKET_OP_RECEIPT, 0);
                    if (wResult == 1)
                        return;
                }
            }
        }
    }
    // BUG(GS-330): without the requester pPC is NULL and error 2 disconnects it.
    OnRequestFailed(pMsg, NULL, wResult, 0xB50B, pPC);
}

// ---------------------------------------------------------------------------------------------
// The services of the player

GOBJ_SERVICE_ENTRY* GObjServiceSet_FindByKind(GOBJ_SERVICE_SET* pSet, BYTE byKind)
{
    std::set<GOBJ_SERVICE_ENTRY*>& set = pSet->setEntry;
    for (std::set<GOBJ_SERVICE_ENTRY*>::iterator it = set.begin(); it != set.end(); ++it)
    {
        GOBJ_SERVICE_ENTRY* pEntry = *it;
        if (GServiceItem_GetKind(pEntry->pItem) == byKind)
            return pEntry;
    }
    return NULL;
}
