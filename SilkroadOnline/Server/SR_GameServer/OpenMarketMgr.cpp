#include "SR_GameServer/OpenMarketAgent.h"

#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <strsafe.h>

#include <algorithm>

#include "BSLib/Util/DateTimeUtil.h"
#include "BSLib/Util/TimeSpan.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerConfig.h"     // Cfg_ReadNextToken (0x951E50)
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/ShardDB.h"
#include "ServerCommon/TableKeeper.h"
#include "SR_GameServer/AQAvatarSpecial.h"
#include "SR_GameServer/AsyncQuery_OpenMarket.h"
#include "SR_GameServer/AQStorageUpdater.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/InstanceCOS.h"
#include "SR_GameServer/FleaMarket.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GObjExtern.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/LogBuilder.h"
#include "SR_GameServer/MsgStream.h"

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
    m_strItemText.clear();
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

void openmarket_goods::ReadPutonRequest(CMsg* pMsg)
{
    pMsg->Read(m_bySlot);
    pMsg->Read(SellCnt);
    pMsg->Read(RefItemID);
    pMsg->Read(TidGroupID);
    pMsg->Read(Price);
}

void openmarket_goods::WriteTo(WORD wOpcode, CMsg* pMsg)
{
    // The end time: EndDate as a local time value (CDateTime from its components).
    #define OPEN_MARKET_END_TIME()                                                              \
        CDateTime dtEnd(EndDate.year, EndDate.month, EndDate.day, EndDate.hour,               \
                        EndDate.minute, EndDate.second);                                      \
        __time32_t tEnd

    switch (wOpcode)
    {
    case 0x350D:
    case 0x3510:
        {
            OPEN_MARKET_END_TIME();
            pMsg->Write(PersnalID);
            pMsg->Write(RefItemID);
            pMsg->Write(Status);
            tEnd = dtEnd.GetTime();
            pMsg->Write(tEnd);
        }
        break;
    case 0xB506:
    case 0xB50B:
        pMsg->Write(PersnalID);
        break;
    case 0xB508:
        {
            OPEN_MARKET_END_TIME();
            pMsg->Write(m_bySlot);
            pMsg->Write(Status);
            pMsg->Write(PersnalID);
            pMsg->Write(RefItemID);
            pMsg->Write(Deposit);
            pMsg->Write(SellFee);
            tEnd = dtEnd.GetTime();
            pMsg->Write(tEnd);
        }
        break;
    case 0xB509:
    case 0xB50A:
        pMsg->Write(PersnalID);
        pMsg->Write(m_bySlot);
        break;
    case 0xB50C:
        {
            OPEN_MARKET_END_TIME();
            pMsg->Write(PersnalID);
            *pMsg << CharName16;
            pMsg->Write(Status);
            pMsg->Write(RefItemID);
            pMsg->Write(SellCnt);
            pMsg->Write(Price);
            tEnd = dtEnd.GetTime();
            pMsg->Write(tEnd);
        }
        break;
    case 0xB50E:
        {
            OPEN_MARKET_END_TIME();
            pMsg->Write(PersnalID);
            pMsg->Write(Status);
            pMsg->Write(RefItemID);
            pMsg->Write(SellCnt);
            pMsg->Write(Price);
            pMsg->Write(Deposit);
            pMsg->Write(SellFee);
            tEnd = dtEnd.GetTime();
            pMsg->Write(tEnd);
        }
        break;
    default:
        BSAssertFail();
        break;
    }

    #undef OPEN_MARKET_END_TIME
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
    m_byPage = 0;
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
        BOOL bEquipment = GItem_IsEquip(pItem) == 1;
        (*it)->ItemID = GItem_GetID64(pItem);
        (*it)->Serial64 = GItem_GetSerial(pItem);
        (*it)->ItemClass = (BYTE)GItem_GetDegree(pItem);
        if (bEquipment)
            GItem_GetText(pItem, 8, &(*it)->m_strItemText);
        GStorage_PopItem(pInventory, (*it)->m_bySlot);
        Game_RemoveObject((CGObj*)pItem);
    }
    return TRUE;
}

WORD COpenMarketAgent::PutoutItemWithDBIDX(CGObjPC* pPC, DWORD dwPersnalID, GoodsList* pOut)
{
    BYTE bySlot = GStorage_FindFirstEmptySlot((CGStorage*)GObjPC_GetInventory(pPC), 13);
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
        BYTE bySlot = GStorage_FindFirstEmptySlot((CGStorage*)GObjPC_GetInventory(pPC), byFrom);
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
    m_anSetFeeRate[1] = 1;
    m_anSetFeeRate[2] = 1;
    m_anSetFeeRate[3] = 1;
    m_anSetFeeRate[0] = 0;
    m_anSellFeeRate[0] = 0;
    m_anSellFeeRate[1] = 3;
    m_anSellFeeRate[2] = 3;
    m_anSellFeeRate[3] = 3;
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
                            GObjPC_BackupData(pPC, 0xC0, 0);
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
                    GObjPC_BackupData(pPC, 0x80, 0);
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
                BYTE bySlot = GStorage_FindFirstEmptySlot((CGStorage*)GObjPC_GetInventory(pPC), 13);
                if (bySlot == 0xFF)
                {
                    wResult = 0x700E;
                }
                else
                {
                    pGoods->m_bySlot = bySlot;
                    pGoods->SetStatus(1);
                    OpenMarket_ToTimestamp(&pGoods->EndDate, &dtEnd);
                    GObjPC_BackupData(pPC, 0x80, 0);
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
            GObjPC_BackupData(pPC, 0x80, 0);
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

namespace
{
// The item object of a goods: sub_485E70 at the place of the player with the first item
// record and the binding options of the goods (the list stands in the character data
// argument). The record list must not be empty (a checked iterator throws).
CGItem* CreateGoodsItem(CGObjPC* pPC, openmarket_goods* pGoods)
{
    CDBRecord* pRecord = pGoods->m_listItem.front();
    GOBJ_POSITION pos;
    DWORD dwPlace = *(const DWORD*)GObjPC_GetPosition(pPC, &pos);
    return (CGItem*)GObjFactory_CreateNPC(dwPlace, pRecord, NULL,
                                          (CharData*)&pGoods->m_listBindingOption, 1);
}

// The slot count of a storage (+0x20).
inline int GStorage_GetSlotCount(CGStorage* pStorage)
{
    return *(int*)((BYTE*)pStorage + 0x20);
}
}

void COpenMarketMgr::OnSoldItemNotice(CMsg* pMsg, CGObjPC* pPC)
{
    GoodsList list;
    DWORD dwPersnalID = 0;
    BYTE byStatus = 0xFF;
    BYTE byCount = pMsg->ReadForwardOnly<BYTE>();
    for (BYTE byIndex = 0; byIndex < byCount; ++byIndex)
    {
        DWORD dwUnused;
        DWORD dwEndTime;
        pMsg->Read(dwPersnalID);
        pMsg->Read(dwUnused);
        pMsg->Read(byStatus);
        pMsg->Read(dwEndTime);
        openmarket_goods* pGoods = GObjPC_GetOpenMarketAgent(pPC)->FindGoods((int)dwPersnalID);
        if (!pGoods || pGoods->Status)
        {
            pMsg->SkipRemaining();
            LogPrintf(0x2000001,
                      "##%s %d## Invalid sold item status! [JID:%d],[PersnalID:%d],[Status:%d]",
                      "COpenMarketMgr::OnRELAY_OPEN_MARKET_SOLD_ITEM_NOTICE", 1568,
                      GObjPC_GetJID(pPC), dwPersnalID, byStatus);
            GObjPC_Disconnect(pPC, 4);
            return;
        }
        pGoods->SetStatus(byStatus);
        CDateTime dtEnd((__time32_t)dwEndTime);
        OpenMarket_ToTimestamp(&pGoods->EndDate, &dtEnd);
        list.push_back(pGoods);
    }
    CMsg* pOut = GObjPC_AllocClientMsg(pPC, 0x350D);
    WriteGoodsList(pOut, 0x350D, &list, NULL);
    GObjPC_SendClientMsg(pPC, pOut);
}

void COpenMarketMgr::UpdateOpenMarketGoods(DWORD dwServiceRefID, DWORD dwJID)
{
    CGObjPC* pPC = Game_FindPCByJID(dwJID);
    if (!pPC)
    {
        LogPrintf(0x2000000, "##%s %d## Requester is offline. [JID: %d]",
                  "COpenMarketMgr::UpdateOpenMarketGoods", 1580, dwJID);
        return;
    }
    COpenMarketAgent* pAgent = GObjPC_GetOpenMarketAgent(pPC);
    GoodsList list;
    if (dwServiceRefID)
        pAgent->OnServiceEnded(&list, dwServiceRefID);
    else
        pAgent->CheckExpired(&list);
    if (!list.empty() && PostAsyncQeury(pPC, &list, OPEN_MARKET_OP_UPDATE, 0) != 1)
        GObjPC_Disconnect(pPC, 4);
}

int COpenMarketMgr::GetPriceTier(__int64 nPrice)
{
    if (nPrice < 1)
        return -1;
    if (nPrice < 1000000)
        return 0;
    if (nPrice < 10000000)
        return 1;
    if (nPrice < 100000000)
        return 2;
    return 3;
}

__int64 COpenMarketMgr::CalcSetFee(__int64 nPrice)
{
    int nTier = GetPriceTier(nPrice);
    if (nTier == -1)
        return -1;
    return (__int64)m_anSetFeeRate[nTier] * (nPrice / 100);
}

__int64 COpenMarketMgr::CalcSellFee(CGObjPC* pPC, __int64 nPrice)
{
    int nTier = GetPriceTier(nPrice);
    if (nTier == -1)
        return -1;
    if (!nTier)
        return 0;
    int nRate;
    GOBJ_SERVICE_ENTRY* pEntry = GObjServiceSet_FindByKind(GObjPC_GetServiceSet(pPC), 11);
    if (pEntry)
        nRate = GServiceItem_Slot31(pEntry->pItem);
    else
        nRate = m_anSellFeeRate[nTier];
    return nPrice / 100 * nRate;
}

WORD COpenMarketMgr::CheckSetFeePayable(GoodsList* pGoods, CGObjPC* pPC, __int64* pnFee)
{
    for (GoodsList::iterator it = pGoods->begin(); it != pGoods->end(); ++it)
    {
        openmarket_goods* pEntry = *it;
        pEntry->Deposit = CalcSetFee(pEntry->Price);
        if (pEntry->Deposit == -1)
        {
            LogPrintf(0x2000001, "##%s %d## Fail to get Open market goods set fee! [Price : %I64d]",
                      "COpenMarketMgr::CheckSetFeePayable", 1690, pEntry->Price);
            return 2;
        }
        *pnFee += pEntry->Deposit;
    }
    if (GObjPC_GetRecord(pPC)->RemainGold < *pnFee)
    {
        *pnFee = 0;
        return 0x7008;
    }
    return 1;
}

WORD COpenMarketMgr::CheckPutonItemList(GoodsList* pGoods, CGObjPC* pPC)
{
    CGStorage* pInventory = (CGStorage*)GObjPC_GetInventory(pPC);
    for (GoodsList::iterator it = pGoods->begin(); it != pGoods->end(); ++it)
    {
        openmarket_goods* pEntry = *it;
        if (!pEntry)
            return 3;
        BYTE bySlot = pEntry->m_bySlot;
        if ((int)bySlot >= GStorage_GetSlotCount(pInventory))
            return 0x700F;
        CGItem* pItem = GStorage_GetItem(pInventory, bySlot);
        if (!pItem)
        {
            LogPrintf(0x2000000,
                      "##%s %d## Client slot data is not async server data. [CharID: %I64d]",
                      "COpenMarketMgr::CheckPutonItemList", 1880, GObjPC_GetCharID64(pPC));
            return 3;
        }
        if (pEntry->RefItemID != (int)GObjChar_GetRefID((CGObjChar*)pItem))
            return 3;
        if (!GItem_GetRecord(pItem)->ID64)
            return 3;
        WORD wTypeID;
        GObj_GetTID(pItem, &wTypeID);
        if (!(wTypeID & 2) && (wTypeID & 0x1C) == 0xC && (wTypeID & 1))
            return 0x700A;
        if (GItem_IsContainerSummonerItem(pItem) == 1)
        {
            BYTE* pSlot303 = (BYTE*)GItem_GetCharData(pItem);
            if (pSlot303)
            {
                const BYTE* pBlock = *(const BYTE**)(pSlot303 + 4);
                if (pBlock && (pBlock[0x38] & 2))
                    return 0x7022;
            }
        }
        // R (0x42FE50): item 3-3-8.
        if (!GItem_CanTrade(pItem) || InstanceItem_IsTypeID(wTypeID, 3, 8) == 1)
            return 0x7010;
        if (GItem_IsRentItem(pItem) == 1)
            return 0x700B;
        if (bySlot < 13)
            return 0x700C;
        if (pEntry->Price < 1 || pEntry->Price > 9999999999i64)
            return 0x701C;
        if (GItem_IsEquip(pItem))
        {
            if (pEntry->SellCnt != 1)
                return 0x7018;
        }
        else if (GItem_IsExpendables(pItem) && pEntry->SellCnt != (int)GItem_GetStockCount(pItem))
        {
            // BUG(GS-352): the arguments do not follow the format (the CharID is read as %s).
            LogPrintf(0x2000001,
                      "##%s %d## Invalid stock count used! : CharID[%I64d] Slot[%d] RefItemID[%d] "
                      "Recv Count[%d] Stock Count[%d]",
                      GObjPC_GetCharID64(pPC), pEntry->RefItemID, pEntry->SellCnt,
                      (int)GItem_GetStockCount(pItem), "COpenMarketMgr::CheckPutonItemList", 1981);
            return 0x7018;
        }
    }
    return 1;
}

void COpenMarketMgr::WriteGoodsList(CMsg* pMsg, WORD wOpcode, GoodsList* pGoods, CGObjPC* pPC)
{
    switch (wOpcode)
    {
    case 0x350D:
    case 0x3510:
    case 0xB508:
    case 0xB50B:
    case 0xB50E:
        {
            BYTE byCount = (BYTE)pGoods->size();
            pMsg->Write(byCount);
            for (GoodsList::iterator it = pGoods->begin(); it != pGoods->end(); ++it)
                (*it)->WriteTo(wOpcode, pMsg);
        }
        break;
    case 0xB509:
    case 0xB50A:
        {
            if (wOpcode == 0xB509)
            {
                BYTE byCount = (BYTE)pGoods->size();
                pMsg->Write(byCount);
            }
            for (GoodsList::iterator it = pGoods->begin(); it != pGoods->end(); ++it)
            {
                openmarket_goods* pEntry = *it;
                pEntry->WriteTo(wOpcode, pMsg);
                CGItem* pItem = GObjChar_GetEquippedItem((CGObjChar*)pPC, pEntry->m_bySlot);
                if (!pItem)
                {
                    GObjPC_Disconnect(pPC, 4);
                    return;
                }
                CMsgStream stream(pMsg);
                GItem_WriteToStream(pItem, &stream, 1);
                stream.Detach(pMsg);
            }
        }
        break;
    case 0xB506:
        {
            if (pGoods->empty())
            {
                GObjPC_Disconnect(pPC, 4);
                return;
            }
            openmarket_goods* pEntry = pGoods->front();
            CGItem* pItem = CreateGoodsItem(pPC, pEntry);
            if (!pItem)
            {
                GObjPC_Disconnect(pPC, 4);
                return;
            }
            if (GItem_IsContainerSummonerItem(pItem) == 1 && pEntry->m_listCOS.size())
            {
                CDBRecord* pCOS = pEntry->m_listCOS.front();
                ((CInstanceCOS*)pCOS)->ResolveRefObj();
                GItem_Slot327(pItem, pCOS);
                pEntry->m_listCOS.clear();
            }
            pGoods->front()->m_listItem.clear();
            pGoods->front()->m_listBindingOption.clear();
            *pMsg << pEntry->CharName16;
            pMsg->Write(pEntry->PersnalID);
            CMsgStream stream(pMsg);
            GItem_WriteToStream(pItem, &stream, 4);
            stream.Detach(pMsg);
            Game_RemoveObject((CGObj*)pItem);
        }
        break;
    default:
        BSAssertFail();
        break;
    }
}

void COpenMarketMgr::PrepareContext(DWORD dwCharID, BYTE byValue)
{
    ContextMap::iterator it = m_mapContext.find(dwCharID);
    if (it != m_mapContext.end())
    {
        it->second->m_byPage = byValue;
        return;
    }
    OpenMarketContext* pContext = OpenMarketContext_Alloc();
    pContext->m_byPage = byValue;
    m_mapContext.insert(ContextMap::value_type(dwCharID, pContext));
}

BOOL COpenMarketMgr::AddSearchResult(DWORD dwCharID, const CInstanceOpenMarket* pRecord)
{
    ContextMap::iterator it = m_mapContext.find(dwCharID);
    if (it == m_mapContext.end())
    {
        BSAssertFail();
        return FALSE;
    }
    OpenMarketContext* pContext = it->second;
    OpenMarketContext::GoodsVector& vecGoods = pContext->m_vecGoods;
    for (OpenMarketContext::GoodsVector::iterator itGoods = vecGoods.begin();
         itGoods != vecGoods.end(); ++itGoods)
    {
        if ((*itGoods)->JID == pRecord->JID && (*itGoods)->PersnalID == pRecord->PersnalID)
        {
            BSAssertFail();
            return FALSE;
        }
    }
    openmarket_goods* pGoods = OpenMarketGoods_Alloc();
    pGoods->CopyFromSearchRecord(pRecord);
    // The context is in the map already: the insert changes nothing.
    m_mapContext.insert(ContextMap::value_type(dwCharID, pContext));
    vecGoods.push_back(pGoods);
    return TRUE;
}

void COpenMarketMgr::SendSearchPage(CGObjPC* pPC, BYTE byPage)
{
    CMsg* pMsg = GObjPC_AllocClientMsg(pPC, 0xB50C);
    BYTE byResult = 1;
    pMsg->Write(byResult);
    if (!WriteSearchPage(pMsg, GObjPC_GetCharID(pPC), byPage))
    {
        g_pBSNet->ReleaseMsg(pMsg);
        GObjPC_SendError(pPC, 0xB50C, 0x701B);
        return;
    }
    GObjPC_SendClientMsg(pPC, pMsg);
}

BOOL COpenMarketMgr::RemoveContext(DWORD dwCharID)
{
    ContextMap::iterator it = m_mapContext.find(dwCharID);
    if (it == m_mapContext.end())
        return FALSE;
    OpenMarketContext* pContext = it->second;
    pContext->Clear();
    OpenMarketContext_Release(&pContext);
    m_mapContext.erase(it);
    return TRUE;
}

BOOL COpenMarketMgr::WriteSearchPage(CMsg* pMsg, DWORD dwCharID, BYTE byPage)
{
    ContextMap::iterator it = m_mapContext.find(dwCharID);
    if (it == m_mapContext.end())
        return FALSE;
    WORD wCountPos = pMsg->m_wWritePos;
    BYTE byCount = 0;
    OpenMarketContext* pContext = it->second;
    pContext->m_byPage = byPage;
    OpenMarketContext::GoodsVector& vecGoods = pContext->m_vecGoods;
    if (vecGoods.empty())
    {
        BYTE byPages = 0;
        pMsg->Write(byPages);
        pMsg->Write(byCount);
        return TRUE;
    }
    BYTE byPages;
    pMsg->Write(byCount);
    if (vecGoods.size() <= 10)
    {
        byPages = 1;
    }
    else
    {
        byPages = (BYTE)(vecGoods.size() / 10);
        if (vecGoods.size() % 10)
            ++byPages;
    }
    pMsg->Write(byPages);
    unsigned int nIndex = pContext->m_byPage * 10;
    unsigned int nEnd = nIndex + 10;
    for (; nIndex < nEnd && nIndex < vecGoods.size(); ++nIndex)
    {
        if (vecGoods[nIndex] && !vecGoods[nIndex]->Status)
        {
            vecGoods[nIndex]->WriteTo(0xB50C, pMsg);
            ++byCount;
        }
    }
    // The count goes back to its place in the inline buffer of the packet.
    if (wCountPos + 1 > pMsg->m_wWritePos)
    {
        BSAssertFail();
        throw CMsgException();
    }
    pMsg->m_InlineBuf[wCountPos] = byCount;
    return TRUE;
}

WORD COpenMarketMgr::PostAsyncQeury(CGObjPC* pPC, GoodsList* pGoods, int nOperation, DWORD dwArg)
{
    DWORD dwCharID = GObjPC_GetCharID(pPC);
    AQ_OpenMarket* pJob = AQ_OpenMarket::Alloc();
    if (!pJob->Init(pGoods, nOperation, dwCharID, dwArg))
    {
        pJob->ReturnToPool();
        LogPrintf(0x2000000,
                  "##%s %d##AQ Initializing is failed. Requester will be logout! [OPERATION : %d] "
                  "[CharDBID : %d]",
                  "COpenMarketMgr::PostAsyncQeury", 2187, nOperation, dwCharID);
        return 2;
    }
    if (GameDBJob_Post(pJob, 1) != 1)
    {
        LogPrintf(0x2000000,
                  "##%s %d##Open market AQ posting is failed. Requester will be logout! "
                  "[OPERATION : %d] [CharDBID : %d]",
                  "COpenMarketMgr::PostAsyncQeury", 2202, nOperation, dwCharID);
        return 2;
    }
    return 1;
}

void COpenMarketMgr::OnQueryDone(AQ_OpenMarket* pJob, BOOL bSucceeded)
{
    if (!pJob)
        BSAssertFail();
    if (bSucceeded == 1)
        AsyncQuerySucceeded(pJob);
    else
        AsyncQueryFailed(pJob);
}

void COpenMarketMgr::AsyncQuerySucceeded(AQ_OpenMarket* pJob)
{
    CGObjPC* pPC = Game_FindPCByCharID(pJob->m_dwCharID);
    if (!pPC)
    {
        LogPrintf(0x2000000, "##%s %d## Requester is offline. [CharID: %d]",
                  "COpenMarketMgr::AsyncQuerySucceeded", 2237, pJob->m_dwCharID);
        return;
    }
    GoodsList* pGoods = &pJob->m_listGoods;
    CGStorage* pInventory = (CGStorage*)GObjPC_GetInventory(pPC);
    BYTE byResult = 1;
    switch (pJob->m_nKind)
    {
    case OPEN_MARKET_OP_INSERT:
        {
            CMsg* pMsg = GObjPC_AllocClientMsg(pPC, 0xB508);
            pMsg->Write(byResult);
            WriteGoodsList(pMsg, 0xB508, pGoods, NULL);
            GObjPC_SendClientMsg(pPC, pMsg);
        }
        break;
    case OPEN_MARKET_OP_RECEIPT:
        {
            CMsg* pMsg = GObjPC_AllocClientMsg(pPC, 0xB50B);
            pMsg->Write(byResult);
            WriteGoodsList(pMsg, 0xB50B, pGoods, NULL);
            GObjPC_SendClientMsg(pPC, pMsg);
            for (GoodsList::iterator it = pGoods->begin(); it != pGoods->end(); ++it)
            {
                if (!GObjPC_GetOpenMarketAgent(pPC)->RemoveGoods((*it)->PersnalID))
                    BSAssertFail();
            }
        }
        break;
    case OPEN_MARKET_OP_CANCLE_2:
    case OPEN_MARKET_OP_CANCLE_3:
        {
            GStorage_CountEmptySlot(pInventory, 13, -1);
            CMsg* pMsg = GObjPC_AllocClientMsg(pPC, 0xB509);
            pMsg->Write(byResult);
            for (GoodsList::iterator it = pGoods->begin(); it != pGoods->end(); ++it)
            {
                openmarket_goods* pEntry = *it;
                CGItem* pItem = CreateGoodsItem(pPC, pEntry);
                if (!pItem)
                {
                    g_pBSNet->ReleaseMsg(pMsg);
                    GObjPC_Disconnect(pPC, 4);
                    return;
                }
                pEntry->m_listItem.clear();
                GItem_SetOwner(pItem, pPC);
                // The item made here stays alive when it cannot be placed.
                if (GStorage_GetItem(pInventory, pEntry->m_bySlot) ||
                    !GStorage_PutItem(pInventory, pEntry->m_bySlot, pItem))
                {
                    g_pBSNet->ReleaseMsg(pMsg);
                    GObjPC_Disconnect(pPC, 4);
                    return;
                }
            }
            WriteGoodsList(pMsg, 0xB509, pGoods, pPC);
            GObjPC_SendClientMsg(pPC, pMsg);
        }
        break;
    case OPEN_MARKET_OP_SEARCH:
        {
            CDBTable* pTable = GetSingleton_CShardDB()->GetTable(0x38);
            if (!pTable)
            {
                LogPrintf(0x2000001, "LOADTARGET__OPEN_MARKET_SELECT Get table failed (%d)",
                          2505);
                return;
            }
            if (pJob->m_listRecord.size())
            {
                for (CDBRecordList::iterator it = pJob->m_listRecord.begin();
                     it != pJob->m_listRecord.end(); ++it)
                {
                    if (!AddSearchResult(pJob->m_dwCharID, (const CInstanceOpenMarket*)*it))
                    {
                        CDBObjectList_DetachAndClear(&pJob->m_listRecord, pTable);
                        LogPrintf(0x2000001,
                                  "LOADTARGET_OPENMARKET_SELECT Create openmarket search info "
                                  "failed",
                                  2519);
                        return;
                    }
                }
                CDBObjectList_DetachAndClear(&pJob->m_listRecord, pTable);
            }
            SendSearchPage(pPC, (BYTE)pJob->m_dwSearchArg);
        }
        break;
    case OPEN_MARKET_OP_PURCHASE:
        {
            GStorage_CountEmptySlot(pInventory, 13, -1);
            CMsg* pMsg = GObjPC_AllocClientMsg(pPC, 0xB50A);
            pMsg->Write(byResult);
            if (pGoods->empty() || !pGoods->front()->m_listItem.size())
            {
                g_pBSNet->ReleaseMsg(pMsg);
                GObjPC_Disconnect(pPC, 4);
                return;
            }
            openmarket_goods* pEntry = pGoods->front();
            CGItem* pItem = CreateGoodsItem(pPC, pEntry);
            if (!pItem)
            {
                g_pBSNet->ReleaseMsg(pMsg);
                GObjPC_Disconnect(pPC, 4);
                return;
            }
            pEntry->m_listItem.clear();
            GItem_SetOwner(pItem, pPC);
            if (GStorage_GetItem(pInventory, pEntry->m_bySlot) ||
                !GStorage_PutItem(pInventory, pEntry->m_bySlot, pItem))
            {
                g_pBSNet->ReleaseMsg(pMsg);
                GObjPC_Disconnect(pPC, 4);
                return;
            }
            if (GItem_IsContainerSummonerItem(pItem) == 1 && pEntry->m_listCOS.size())
            {
                CDBRecord* pCOS = pEntry->m_listCOS.front();
                ((CInstanceCOS*)pCOS)->ResolveRefObj();
                GItem_Slot326(pItem, pCOS);
                pEntry->m_listCOS.clear();
            }
            WriteGoodsList(pMsg, 0xB50A, pGoods, pPC);
            GObjPC_SendClientMsg(pPC, pMsg);
            GetSingleton_CLogBuilder()->LogOpenMarketGoods(0xA6, pPC, pGoods->front());
            // The sold notice of the seller goes through the shard manager.
            CMsg* pNotice = g_pBSNet->AllocMsg(FALSE);
            pNotice->SetOpcode(0x3510);
            pNotice->Write(pEntry->JID);
            WriteGoodsList(pNotice, 0x3510, pGoods, NULL);
            MainProcess_SendToShardManager(pNotice);
            GetSingleton_CLogBuilder()->LogOpenMarketGoods(0xA5, pPC, pGoods->front());
            EraseContextGoods(GObjPC_GetCharID(pPC), pEntry->CharName16, pEntry->PersnalID);
        }
        break;
    case OPEN_MARKET_OP_SELECT:
        {
            CDBTable* pTable = GetSingleton_CShardDB()->GetTable(0x38);
            if (!pTable)
            {
                LogPrintf(0x2000001, "LOADTARGET__OPEN_MARKET_SELECT Get table failed (%d)",
                          2536);
                return;
            }
            CMsg* pMsg = GObjPC_AllocClientMsg(pPC, 0xB50E);
            pMsg->Write(byResult);
            if (!pJob->m_listRecord.size())
            {
                byResult = 0;
                pMsg->Write(byResult);
                GObjPC_SendClientMsg(pPC, pMsg);
                return;
            }
            COpenMarketAgent* pAgent = GObjPC_GetOpenMarketAgent(pPC);
            for (CDBRecordList::iterator it = pJob->m_listRecord.begin();
                 it != pJob->m_listRecord.end(); ++it)
            {
                if (!pAgent->AddGoods(pPC, (const CInstanceOpenMarket*)*it))
                {
                    g_pBSNet->ReleaseMsg(pMsg);
                    CDBObjectList_DetachAndClear(&pJob->m_listRecord, pTable);
                    LogPrintf(0x2000000,
                              "LOADTARGET__OPEN_MARKET_SELECT Create OpenMarket info failed (%d)",
                              2570);
                    GObjPC_Disconnect(pPC, 4);
                    return;
                }
            }
            CDBObjectList_DetachAndClear(&pJob->m_listRecord, pTable);
            time(NULL);
            UpdateOpenMarketGoods(0, GObjPC_GetJID(pPC));
            WriteGoodsList(pMsg, 0xB50E, pAgent->GetGoodsList(), NULL);
            GObjPC_SendClientMsg(pPC, pMsg);
        }
        break;
    case OPEN_MARKET_OP_SELECT_ITEMS:
        {
            CMsg* pMsg = GObjPC_AllocClientMsg(pPC, 0xB506);
            pMsg->Write(byResult);
            pMsg->Write(pJob->m_bySelectArg);
            WriteGoodsList(pMsg, 0xB506, pGoods, pPC);
            GObjPC_SendClientMsg(pPC, pMsg);
        }
        break;
    case OPEN_MARKET_OP_UPDATE:
        {
            CMsg* pMsg = GObjPC_AllocClientMsg(pPC, 0x350D);
            WriteGoodsList(pMsg, 0x350D, pGoods, NULL);
            GObjPC_SendClientMsg(pPC, pMsg);
            for (GoodsList::iterator it = pGoods->begin(); it != pGoods->end(); ++it)
            {
                openmarket_goods* pEntry = *it;
                if (!pEntry)
                {
                    GObjPC_Disconnect(pPC, 4);
                    return;
                }
                if (pEntry->Status == 0xFF)
                {
                    GetSingleton_CLogBuilder()->LogOpenMarketGoods(0xA8, pPC, pEntry);
                    GObjPC_GetOpenMarketAgent(pPC)->RemoveGoods(pEntry->PersnalID);
                }
                else if (!pEntry->UseCash && pEntry->Status != 2)
                {
                    LogPrintf(0x1000000,
                              "##%s %d## QUERY_OPENMARKET_UPDATE is not logging in logDB. "
                              "[Status: %d]",
                              "COpenMarketMgr::AsyncQuerySucceeded", 2655, pEntry->Status);
                }
            }
        }
        break;
    default:
        BSAssertFail();
        break;
    }
}

void COpenMarketMgr::AsyncQueryFailed(AQ_OpenMarket* pJob)
{
    CGObjPC* pPC = Game_FindPCByCharID(pJob->m_dwCharID);
    if (!pPC)
    {
        LogPrintf(0x2000000, "##%s %d## Requester is offline. [CharID: %d]",
                  "COpenMarketMgr::AsyncQueryFailed", 2676, pJob->m_dwCharID);
        return;
    }
    switch (pJob->m_nKind)
    {
    case OPEN_MARKET_OP_INSERT:
    case OPEN_MARKET_OP_RECEIPT:
    case OPEN_MARKET_OP_CANCLE_2:
    case OPEN_MARKET_OP_CANCLE_3:
    case OPEN_MARKET_OP_UPDATE:
        GObjPC_Disconnect(pPC, 4);
        break;
    case OPEN_MARKET_OP_SEARCH:
        GObjPC_SendError(pPC, 0xB50C, 2);
        break;
    case OPEN_MARKET_OP_SELECT:
        GObjPC_SendError(pPC, 0xB50E, 2);
        break;
    case OPEN_MARKET_OP_SELECT_ITEMS:
        GObjPC_SendError(pPC, 0xB506, 2);
        break;
    case OPEN_MARKET_OP_PURCHASE:
        {
            // -1 sold out, -2 expired, -3 gone: the goods of the search results take the
            // status; any other result of the procedure is logged ("unknown SP result").
            int nResult = (int)pJob->m_nResult;
            if (nResult != -1 && nResult != -2 && nResult != -3)
            {
                LogPrintf(0x2000001,
                          "##%s %d## \xB9\xAB\xBD\xBC\xC0\xCF\xC0\xCE\xB5\xA5 "
                          "\xBF\xA9\xB1\xE2\xBC\xAD \xBB\xB8\xB3\xC4?? AQ OP (%d) : SP RESULT(%d)",
                          "COpenMarketMgr::AsyncQueryFailed", 2768, OPEN_MARKET_OP_PURCHASE,
                          nResult);
                GObjPC_Disconnect(pPC, 4);
                break;
            }
            GoodsList* pGoods = &pJob->m_listGoods;
            for (GoodsList::iterator it = pGoods->begin(); it != pGoods->end(); ++it)
            {
                DWORD dwCharID = GObjPC_GetCharID(pPC);
                openmarket_goods* pEntry =
                    FindContextGoods(dwCharID, (*it)->CharName16, (*it)->PersnalID);
                if (!pEntry)
                    BSAssertFail();
                else if ((int)pJob->m_nResult == -3)
                    pEntry->Status = 0xFF;
                else if ((int)pJob->m_nResult == -2)
                    pEntry->Status = 2;
                else if ((int)pJob->m_nResult == -1)
                    pEntry->Status = 1;
                else
                    BSAssertFail();
                GObjPC_SendError(pPC, 0xB50A, 0x701A);
            }
        }
        break;
    default:
        BSAssertFail();
        break;
    }
}

void COpenMarketMgr::OnRequestFailed(CMsg* pMsg, GoodsList* pGoods, WORD wError, WORD wOpcode,
                                     CGObjPC* pPC)
{
    pMsg->SkipRemaining();
    if (pGoods)
    {
        for (GoodsList::iterator it = pGoods->begin(); it != pGoods->end(); ++it)
        {
            openmarket_goods* pEntry = *it;
            if (pEntry)
                OpenMarketGoods_Release(&pEntry);
        }
    }
    if (wError == 2 || wError == 0x7018 || wError == 0x701D)
        GObjPC_Disconnect(pPC, 4);
    else
        GObjPC_SendError(pPC, wOpcode, wError);
}

openmarket_goods* COpenMarketMgr::FindContextGoods(DWORD dwCharID, const std::string& strCharName,
                                                   int nPersnalID)
{
    ContextMap::iterator it = m_mapContext.find(dwCharID);
    if (it == m_mapContext.end() || !it->second)
        return NULL;
    return it->second->FindItem(strCharName, nPersnalID);
}

BOOL COpenMarketMgr::EraseContextGoods(DWORD dwCharID, const std::string& strCharName,
                                       int nPersnalID)
{
    ContextMap::iterator it = m_mapContext.find(dwCharID);
    if (it == m_mapContext.end() || !it->second)
        return FALSE;
    return it->second->EraseItem(nPersnalID, strCharName);
}

void COpenMarketMgr::ParseFeeRates(const char* pszValue, int* pnRate)
{
    char szToken[0x80];
    szToken[0] = 0;
    memset(szToken + 1, 0, sizeof(szToken) - 1);
    char* pszText = new char[0x100];
    // The value is the format of the copy.
    if (StringCchPrintfA(pszText, 0x100, pszValue) != S_OK)
    {
        BSAssertFail();
        delete[] pszText;
        return;
    }
    // BUG(GS-350): the copy of the value is never freed.
    const char* pszCursor = Cfg_ReadNextToken(pszText, szToken);
    while (pszCursor)
    {
        int nTokenLen = lstrlenA(szToken);
        if (CompareStringA(0x400, 0, ",", lstrlenA(","), szToken, nTokenLen) != CSTR_EQUAL)
        {
            // BUG(GS-351): no bound on the count of rates (4 per array).
            *pnRate = atol(szToken);
            ++pnRate;
        }
        pszCursor = Cfg_ReadNextToken(pszCursor, szToken);
    }
}

void COpenMarketMgr::SetSetFeeRates(const char* pszValue)
{
    ParseFeeRates(pszValue, m_anSetFeeRate);
}

void COpenMarketMgr::SetSellFeeRates(const char* pszValue)
{
    ParseFeeRates(pszValue, m_anSellFeeRate);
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
