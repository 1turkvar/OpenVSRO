#include "SR_GameServer/AsyncQuery_Storage.h"

#include "BSLib/DB/DBQuery.h"
#include "BSLib/DB/Database.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerFramework/Trigger.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataShop.h"
#include "ServerCommon/ShardDB.h"
#include "SR_GameServer/AsyncQuery_CharDataLoader.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GObjExtern.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GameWorldExtern.h"

#include <strsafe.h>

using ServerFramework::CClassTrigger;

AQ_JOB_POOL(AQ_SlotUpdater);
AQ_JOB_POOL(AQ_StorageExpander);
AQ_JOB_POOL(AQ_StorageUpdaterForPacakageItem);
AQ_JOB_POOL(AQ_StorageUpdaterForCashPacakageItem);

namespace
{

enum { STORAGE_SQL_SIZE = 0xC00 };

const char* const SLOT_INIT_FAILED = "AQ_SlotUpdater::Init() Failed! - Line: %d";
const char* const PACKAGE_INIT_FAILED =
    "AQ_StorageUpdaterForPacakageItem::Init() Failed!! - Line: %d";
const char* const PACKAGE_DOWORK_FAILED =
    "AQ_StorageUpdaterForPacakageItem::DoWork() Failed!! - Line: %d";

inline DWORD GObj_GetObjectID(void* pObj)
{
    return *(DWORD*)((BYTE*)pObj + 0x08);
}

// The CDBQuery of the August 2011 framework is 0x2828 bytes: +0x2824 is a "no row yet" flag
// the row trigger clears on the first row.
struct PackageItemQuery : public CDBQuery
{
    DWORD   m_bNoRow;       // +2824
};

C_ASSERT(sizeof(PackageItemQuery) == 0x2828);

} // namespace

// ---------------------------------------------------------------------------------------------
// AQ_SlotUpdater

AQ_SlotUpdater::AQ_SlotUpdater()
{
    m_nType = 8;
    m_dwJID = 0;
    m_dwOwnerID = 0;
}

void AQ_SlotUpdater::ReleaseId()
{
    COverlapJob::ReleaseId();
    m_Update.Reset();
    m_dwJID = 0;
    m_dwOwnerID = 0;
    m_listQuery.clear();
}

BOOL AQ_SlotUpdater::Init(STORAGE_UPDATE* pUpdate)
{
    int nLine;

    InitOwner();
    m_listQuery.clear();
    m_Update = *pUpdate;
    if (!m_Update.m_adwParam[0])
    {
        nLine = 2314;
        goto LogFailure;
    }
    {
        CGObjPC* pPC = m_Update.m_pPC;
        CGObjPC* pOwner = m_Update.m_pPC2;
        if (!pPC || !pOwner)
        {
            nLine = 2323;
            goto LogFailure;
        }
        BYTE byOperation = m_Update.m_byOperation;
        if ((byOperation == 16 || byOperation == 17 || byOperation == 18 || byOperation == 19 ||
             byOperation == 20) && !GObjChar_IsCOS((CGObjChar*)pOwner))
        {
            nLine = 2330;
            goto LogFailure;
        }
        if (!GObjPC_GetCharID(pOwner))
        {
            nLine = 2338;
            goto LogFailure;
        }
        m_dwJID = GObjPC_GetJID(pPC);
        m_dwOwnerID = GObj_GetObjectID(pOwner);
        CGItem* pItem = NULL;
        switch (m_Update.m_byOperation)
        {
        case 0:
        case 1:
        case 16:
            if (m_Update.m_byMoveType != 1)
            {
                BSAssertFail();
                return FALSE;
            }
            break;
        case 9:
        case 20:
            pItem = GObjChar_GetEquippedItem((CGObjChar*)pOwner, m_Update.m_bySrcSlot);
            break;
        case 6:
        case 17:
        case 28:
            // A stack that is not full yet keeps no statement.
            pItem = GObjChar_GetEquippedItem((CGObjChar*)pOwner, m_Update.m_bySlot);
            if (pItem && !GItem_IsCashItem(pItem) && !GItem_IsQuest_n_EventItem(pItem) && !GItem_IsGoldType1(pItem) &&
                GItem_GetStockCount(pItem) < GItem_GetMaxStack(pItem))
            {
                pItem = NULL;
            }
            break;
        default:
            BSAssertFail();
            return FALSE;
        }
        m_dwJID = GObjPC_GetJID(pPC);
        m_dwOwnerID = GObj_GetObjectID(pOwner);
        if (pItem)
        {
            if (!GItem_HasID64(pItem))
            {
                BSAssertFail();
                return TRUE;
            }
            std::string strQuery;
            GItem_GetRecord(pItem)->BuildUpdate(strQuery, 2);
            m_listQuery.push_back(strQuery);
        }
        return TRUE;
    }

LogFailure:
    LogPrintf(0x2000000, SLOT_INIT_FAILED, nLine);
    BSAssertFail();
    return FALSE;
}

bool AQ_SlotUpdater::Execute()
{
    for (StringList::iterator it = m_listQuery.begin(); it != m_listQuery.end(); ++it)
    {
        InterlockedIncrement(&g_lQueryCount);
        if (!g_pShardDB)
            BSAssertFail();
        int nResult = CDatabase::ExecDirectWithReturnValue(g_pShardDB->GetSession(), 0,
                                                           it->c_str(), 0, NULL);
        if (nResult & ~1)
        {
            LogPrintf(0x2000000, "AQ_SlotUpdater::DB Query Error(%d): %s", nResult, it->c_str());
            return false;
        }
    }
    return true;
}

bool AQ_SlotUpdater::OnComplete()
{
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    CGObjChar* pOwner = Game_FindObjectByID(m_dwOwnerID);
    m_Update.m_pPC = pPC;
    m_Update.m_pPC2 = (CGObjPC*)pOwner;
    if (pPC)
        GObjPC_OnCharDataLoaded(pPC, this, TRUE);
    return true;
}

bool AQ_SlotUpdater::OnFail()
{
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC && GObjChar_IsPC((CGObjChar*)pPC) && GObjPC_GetJID(pPC) == m_dwJID)
        GObjPC_OnCharDataLoaded(pPC, this, FALSE);
    return true;
}

// ---------------------------------------------------------------------------------------------
// AQ_StorageExpander

AQ_StorageExpander::AQ_StorageExpander()
{
    m_nType = 17;
    m_dwJID = 0;
    m_dwOwnerID = 0;
}

void AQ_StorageExpander::ReleaseId()
{
    COverlapJob::ReleaseId();
    m_dwJID = 0;
    m_dwOwnerID = 0;
    m_strQuery.clear();
}

BOOL AQ_StorageExpander::Init(CGObjPC* pPC, int nAmount, int nKind)
{
    InitOwner();
    if (!pPC)
        return FALSE;
    m_dwJID = GObjPC_GetJID(pPC);
    m_dwOwnerID = GObj_GetObjectID(pPC);
    m_nKind = nKind;
    if (nKind == 0)
    {
        CInstancePC* pRecord = GObjPC_GetRecord(pPC);
        pRecord->SetColumn(&InstancePCData::InventorySize, pRecord->InventorySize + nAmount);
        if (!pRecord->BuildUpdate(m_strQuery, 8))
            return FALSE;
    }
    else if (nKind == 3)
    {
        CDBRecord* pRecord = pPC->m_pRecord21D8;
        DBRecord21D8_Slot9(pRecord, nAmount);
        if (!pRecord->BuildUpdate(m_strQuery, 2))
            return FALSE;
    }
    else
    {
        return FALSE;
    }
    return m_strQuery.size() != 0;
}

bool AQ_StorageExpander::Execute()
{
    InterlockedIncrement(&g_lQueryCount);
    if (!g_pShardDB)
        BSAssertFail();
    int nResult = CDatabase::ExecDirectWithReturnValue(g_pShardDB->GetSession(), 0,
                                                       m_strQuery.c_str(), 0, NULL);
    if (nResult & ~1)
    {
        LogPrintf(0x2000000, "AQ_StorageExpander::DB Query Error(%d): %s", nResult,
                  m_strQuery.c_str());
        return false;
    }
    return true;
}

bool AQ_StorageExpander::OnComplete()
{
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjPC_OnCharDataLoaded(pPC, this, TRUE);
    return true;
}

bool AQ_StorageExpander::OnFail()
{
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjPC_OnCharDataLoaded(pPC, this, FALSE);
    return true;
}

void AQ_StorageExpander::OnPost()
{
    if (!m_dwJID)
        BSAssertFail();
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjChar_SetAsyncQueryPending((CGObjChar*)pPC, 1);
}

void AQ_StorageExpander::OnUnpost()
{
    if (!m_dwJID)
        BSAssertFail();
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjChar_SetAsyncQueryPending((CGObjChar*)pPC, 0);
}

// ---------------------------------------------------------------------------------------------
// The package order of an update

WORD PackageOrder_GetStockQuantity(const BYTE* pOrder)
{
    if (!*(const BYTE* const*)(pOrder + 0x18))
        BSAssertFail();
    const std::string& strCodeName =
        *(const std::string*)(*(const BYTE* const*)(pOrder + 0x18) + 0x20);
    const BYTE* pPackage = *(const BYTE* const*)(pOrder + 0x04);
    // sub_462880 is the game server's copy of RefData_FindShopGroup (the reference data of the
    // game server starts with the CReferenceData members: the map +0x1F0).
    RefShopGroup* pShopGroup = RefData_FindShopGroup(
        reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData()), strCodeName,
        *(const int*)(pPackage + 0x04));
    if (!pShopGroup)
        BSAssertFail();
    return pShopGroup->ID;
}

DWORD PackageOrder_GetValue(const BYTE* pOrder)
{
    if (!*(const BYTE* const*)(pOrder + 0x04))
        BSAssertFail();
    return *(const DWORD*)(*(const BYTE* const*)(pOrder + 0x04) + 0x08);
}

// ---------------------------------------------------------------------------------------------
// AQ_StorageUpdaterForPacakageItem

AQ_StorageUpdaterForPacakageItem::AQ_StorageUpdaterForPacakageItem()
{
    m_dwJID = 0;
    m_dwCharID = 0;
    m_nType = 18;
    m_dwOwnerID = 0;
    m_n68 = 0;
    m_vecRows.clear();
}

AQ_StorageUpdaterForPacakageItem::~AQ_StorageUpdaterForPacakageItem()
{
    AQ_StorageUpdaterForPacakageItem::ReleaseId();
}

void AQ_StorageUpdaterForPacakageItem::ReleaseId()
{
    COverlapJob::ReleaseId();
    m_vecItems.clear();
    m_vecPriced.clear();
    m_vec48.clear();
    // m_dwJID stays.
    m_n68 = 0;
    m_dwOwnerID = 0;
    m_dwCharID = 0;
    m_strQuery.clear();
    m_strRentQuery.clear();
    for (RowVector::iterator it = m_vecRows.begin(); it != m_vecRows.end(); ++it)
        operator delete(*it);
    m_vecRows.clear();
}

BOOL AQ_StorageUpdaterForPacakageItem::Init(STORAGE_UPDATE* pUpdate)
{
    char szSql[STORAGE_SQL_SIZE];
    int nLine;

    InitOwner();
    m_Update = *pUpdate;
    CGObjPC* pPC = m_Update.m_pPC;
    CGObjPC* pOwner = m_Update.m_pPC2;
    if (!pPC || !pOwner)
    {
        nLine = 2646;
        goto LogFailure;
    }
    {
        BYTE byOperation = m_Update.m_byOperation;
        if ((byOperation == 16 || byOperation == 17 || byOperation == 18 || byOperation == 19 ||
             byOperation == 20) && !GObjChar_IsCOS((CGObjChar*)pOwner))
        {
            nLine = 2653;
            goto LogFailure;
        }
        DWORD dwOwnerCharID = GObjPC_GetCharID(pOwner);
        if (!dwOwnerCharID)
        {
            nLine = 2661;
            goto LogFailure;
        }
        m_dwJID = GObjPC_GetJID(pPC);
        m_dwCharID = GObjPC_GetCharID(pPC);
        m_dwOwnerID = GObj_GetObjectID(pOwner);
        const BYTE* pOrder = (const BYTE*)(DWORD_PTR)m_Update.m_dwPackageOrder;
        if (!pOrder)
            BSAssertFail();
        const RefPrice& price = StorageUpdate_GetPrice(m_Update);
        __int64 nSilk = RefPrice_GetSilkCost(price);
        __int64 nGold = GObjPC_GetRecord(pPC)->RemainGold;
        if (nGold < 0 || price.aCost[1] < 0 || price.aCost[2] < 0 || nSilk < 0 ||
            price.aCost[4] < 0)
        {
            BSAssertFail();
        }
        DWORD dwMask = price.dwMask;
        const char* pszName = GObjPC_GetName2(pPC);
        HRESULT hr;
        if (*(const DWORD*)(pOrder + 0x18))
        {
            DWORD dwValue = PackageOrder_GetValue(pOrder);
            WORD wStock = PackageOrder_GetStockQuantity(pOrder);
            hr = StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                                  "{CALL _STRG_ADD_PACKAGEITEM_WITH_STOCKQUANTITY "
                                  "(%d,%d,%d,%d,%d,%d,%I64d,%d,%d,%d,%d,'%s')}",
                                  m_Update.m_byOperation, dwOwnerCharID, dwMask, wStock, dwValue,
                                  (short)m_Update.m_wCount, nGold, (int)price.aCost[1],
                                  (int)price.aCost[2], (int)nSilk, (int)price.aCost[4], pszName);
        }
        else
        {
            DWORD dwValue = PackageOrder_GetValue(pOrder);
            hr = StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                                  "{CALL _STRG_ADD_PACKAGEITEM "
                                  "(%d,%d,%d,%d,%d,%I64d,%d,%d,%d,%d,'%s')}",
                                  m_Update.m_byOperation, dwOwnerCharID, dwMask, dwValue,
                                  (short)m_Update.m_wCount, nGold, (int)price.aCost[1],
                                  (int)price.aCost[2], (int)nSilk, (int)price.aCost[4], pszName);
        }
        if (hr)
        {
            BSAssertFail();
            return FALSE;
        }
        m_strQuery = szSql;
        return TRUE;
    }

LogFailure:
    LogPrintf(0x2000000, PACKAGE_INIT_FAILED, nLine);
    BSAssertFail();
    return FALSE;
}

PACKAGE_ITEM_ROW* AQ_StorageUpdaterForPacakageItem::AllocRow()
{
    PACKAGE_ITEM_ROW* pRow = (PACKAGE_ITEM_ROW*)operator new(sizeof(PACKAGE_ITEM_ROW));
    m_vecRows.push_back(pRow);
    return pRow;
}

int AQ_StorageUpdaterForPacakageItem::OnQueryRow(DWORD dwQuery, DWORD /*dwUnused*/)
{
    PackageItemQuery* pQuery = (PackageItemQuery*)(DWORD_PTR)dwQuery;
    if (!pQuery->m_bRowFetched)
    {
        // Before each row: a new row buffer.
        if (pQuery->m_bNoRow)
            pQuery->m_bNoRow = 0;
        PACKAGE_ITEM_ROW* pRow = AllocRow();
        pQuery->m_pBuffer = (BYTE*)pRow;
        pQuery->m_nRowSize = sizeof(PACKAGE_ITEM_ROW);
        pQuery->m_nBufferSize = sizeof(PACKAGE_ITEM_ROW);
        memset(pRow, 0, sizeof(PACKAGE_ITEM_ROW));
        return 1;
    }
    PACKAGE_ITEM_ROW* pRow = (PACKAGE_ITEM_ROW*)pQuery->m_pBuffer;
    switch (pRow->byOperation)
    {
    case 8:
    case 19:
    case 24:
    case 43:
        switch (pRow->byKind)
        {
        case 0:
            if (pRow->bySubKind == 1)
                m_vecItems.push_back(pRow);
            else if (pRow->bySubKind == 2)
                m_vec48.push_back(pRow);
            return 1;
        case 1:
            {
                // Currencies 1, 2, 4, 3 and 5 (the type table is fetched before each test).
                static const DWORD s_adwBits[5] = { 0x02, 0x04, 0x10, 0x08, 0x20 };
                for (int i = 0; i < 5; ++i)
                {
                    DWORD dwMask = (DWORD)pRow->nValue;
                    RefPrice_GetCurrencyTypeTable();
                    if (dwMask & s_adwBits[i])
                    {
                        m_vecPriced.push_back(pRow);
                        return 1;
                    }
                }
                BSAssertFail();
            }
            return 1;
        case 2:
            m_n68 = (__int64)pRow->dwSlot;
            return 1;
        default:
            return 1;
        }
    default:
        BSAssertFail();
        return 1;
    }
}

BOOL AQ_StorageUpdaterForPacakageItem::IsCashItemOperation() const
{
    return m_Update.m_byOperation == 24;
}

bool AQ_StorageUpdaterForPacakageItem::Execute()
{
    CClassTrigger<AQ_StorageUpdaterForPacakageItem> trigger(this);
    trigger.m_pfnTrigger2 = &AQ_StorageUpdaterForPacakageItem::OnQueryRow;
    PackageItemQuery query;
    memset(&query, 0, sizeof(query));
    if (!g_pShardDB)
        BSAssertFail();
    query.m_pSession = g_pShardDB->GetSession();
    query.m_pTrigger = &trigger;
    query.m_nSession = 0;
    query.m_bNoRow = 1;
    // The statement is used as the format of the query.
    if (query.ExecuteFormat(m_strQuery.c_str()) < 0)
    {
        LogPrintf(0x2000000, "_STRG_ADD_PACKAGEITEM Failed (%d)", 2940);
        return false;
    }
    if (IsCashItemOperation() != 1)
        return true;

    CGObjPC* pOwner = m_Update.m_pPC2;
    int nLine;
    if (!pOwner)
    {
        nLine = 2950;
        goto LogFailure;
    }
    if (m_vecItems.size() == 0)
    {
        nLine = 2958;
        goto LogFailure;
    }
    for (RowVector::iterator it = m_vecItems.begin(); it != m_vecItems.end(); ++it)
    {
        PACKAGE_ITEM_ROW* pRow = *it;
        CGItem* pItem = GStorage_GetItem(GObjChar_GetStorage((CGObjChar*)pOwner,
                                                             GOBJ_STORAGE_INVENTORY),
                                         (int)pRow->dwSlot);
        if (!pItem)
        {
            nLine = 2977;
            goto LogFailure;
        }
        if (GItem_IsRentItem(pItem) != 1)
            continue;
        if (!InstanceItem_SetRentItemDBID(GItem_GetRecord(pItem), pRow->nValue))
        {
            LogPrintf(0x2000000, "AQ_StorageUpdater::DoWork() Failed!! - Line: %d", 2987);
            BSAssertFail();
            return false;
        }
        if (BuildRentInfo(pItem) == 1)
        {
            if (!DoWorkAddRentInfo())
                return false;
        }
        else
        {
            LogPrintf(0x2000000, "AQ_StorageUpdater::DoWork() Failed!! - Line: %d", 3003);
            BSAssertFail();
        }
    }
    return true;

LogFailure:
    LogPrintf(0x2000000, PACKAGE_DOWORK_FAILED, nLine);
    BSAssertFail();
    return false;
}

BOOL AQ_StorageUpdaterForPacakageItem::BuildRentInfo(CGItem* pItem)
{
    char szSql[STORAGE_SQL_SIZE];

    if (AQ_FormatRentInfo(szSql, pItem))
    {
        BSAssertFail();
        return FALSE;
    }
    m_strRentQuery.assign(szSql, strlen(szSql));
    return m_strRentQuery.size() != 0;
}

bool AQ_StorageUpdaterForPacakageItem::DoWorkAddRentInfo()
{
    if (!m_strRentQuery.size())
        BSAssertFail();
    return AQ_ExecRentInfo(m_strRentQuery, "AQ_StorageUpdaterForPacakageItem::DoWork_AddRentInfo",
                           3165);
}

bool AQ_StorageUpdaterForPacakageItem::OnComplete()
{
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    CGObjChar* pOwner = Game_FindObjectByID(m_dwOwnerID);
    m_Update.m_pPC = pPC;
    m_Update.m_pPC2 = (CGObjPC*)pOwner;
    if (pPC)
    {
        GObjPC_OnCharDataLoaded(pPC, this, TRUE);
        return true;
    }
    const RefPrice& price = StorageUpdate_GetPrice(m_Update);
    DWORD dwMask = price.dwMask;
    RefPrice_GetCurrencyTypeTable();
    if (dwMask & 8)
    {
        if (price.aCost[3] >= 0x7FFFFFFF)
            BSAssertFail();
        if (!g_pGuildManager)
            BSAssertFail();
        GuildManager_ChangeValue(g_pGuildManager, 6, m_Update.m_dwGuildID, m_dwJID,
                                 -(int)price.aCost[3]);
    }
    return true;
}

bool AQ_StorageUpdaterForPacakageItem::OnFail()
{
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjPC_OnCharDataLoaded(pPC, this, FALSE);
    return true;
}

void AQ_StorageUpdaterForPacakageItem::OnPost()
{
    if (!m_dwJID)
        BSAssertFail();
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjChar_SetAsyncQueryPending((CGObjChar*)pPC, 1);
}

void AQ_StorageUpdaterForPacakageItem::OnUnpost()
{
    if (!m_dwJID)
        BSAssertFail();
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjChar_SetAsyncQueryPending((CGObjChar*)pPC, 0);
}
