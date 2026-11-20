#include "GameServer/OpenMarket.h"

#include <string.h>

#include "BSLib/Util/DateTimeUtil.h"
#include "BSLib/Util/TimeSpan.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/ShardDB.h"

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
