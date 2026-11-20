#include "GameServer/AQStorageUpdater.h"

#include "BSLib/DB/Database.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/ShardDB.h"
#include "GameServer/AQAvatarSpecial.h"
#include "GameServer/AQCharData.h"
#include "GameServer/AQOpenMarket.h"
#include "GameServer/BuyBackList.h"
#include "GameServer/GItem.h"
#include "GameServer/GObjExtern.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"

#include <strsafe.h>

AQ_JOB_POOL(AQ_StorageUpdater);

namespace
{

// The statement buffers of the build functions (0xC00 characters).
enum { STORAGE_SQL_SIZE = 0xC00 };

// The source file the stored procedure errors name.
const char* const STORAGE_SOURCE_FILE =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\AsyncQuery_Storage.cpp";

// The three spellings of the Init failure log.
const char* const INIT_FAILED       = "AQ_StorageUpdater::Init() Failed - Line: %d";
const char* const INIT_FAILED_1     = "AQ_StorageUpdater::Init() Failed! - Line: %d";
const char* const INIT_FAILED_2     = "AQ_StorageUpdater::Init() Failed!! - Line: %d";
const char* const DOWORK_FAILED     = "AQ_StorageUpdater::DoWork() Failed!! - Line: %d";

// The gold of the chests of a player.
inline __int64 GObjPC_GetChestGold(CGObjPC* pPC)
{
    return *(__int64*)((BYTE*)pPC + 0x1CA8);
}

inline __int64 GObjPC_GetGuildChestGold(CGObjPC* pPC)
{
    return *(__int64*)((BYTE*)pPC + 0x2000);
}

inline DWORD GObj_GetObjectID(void* pObj)
{
    return *(DWORD*)((BYTE*)pObj + 0x08);
}

inline CGStorage* GObjPC_GetStorage(CGObjPC* pPC, DWORD dwOffset)
{
    return GObjChar_GetStorage((CGObjChar*)pPC, dwOffset);
}

// CGObj slot 225 on an item: its dirty group 2 is cleared.
inline void GItem_ClearRecordDirty(CGItem* pItem, unsigned int nGroup)
{
    GObj_ClearRecordDirty((CGObjPC*)pItem, nGroup);
}

// The item test of operations 39 .. 41 (sub_44A930, item 3-2-3-1).
BOOL GItem_IsLinkedStorageItem(CGItem* pItem)
{
    WORD wTypeID;
    return InstanceItem_IsTypeID(*GObj_GetTID(pItem, &wTypeID), 2, 3, 1);
}

// The alchemy stone tests of the add statements (RefTypeID_Is_3_3_11_2 / _1, == 1 each).
BOOL GItem_IsAlchemyStone(CGItem* pItem)
{
    WORD wTypeID;
    if (InstanceItem_IsTypeID(*GObj_GetTID(pItem, &wTypeID), 3, 11, 2) == 1)
        return TRUE;
    return InstanceItem_IsTypeID(*GObj_GetTID(pItem, &wTypeID), 3, 11, 1) == 1;
}

// The OptLevel check of sub_45A9A0 / sub_45BB60: an OptLevel above 250 is logged, asserted
// and set to 250 through the column setter.
void CheckOptLevel(CGItem* pItem, CGObjPC* pPC)
{
    CInstanceItem* pRecord = GItem_GetRecord(pItem);
    if (pRecord->OptLevel <= 0xFA)
        return;
    BYTE byOptLevel = pRecord->OptLevel;
    DWORD dwRefID = GItem_GetRefObjID(pItem);
    LogPrintf(0x2000000, "Invalid Item!!! - Owner: %s, RefID: %d, OptLevel: %d",
              GObjPC_GetName(pPC), dwRefID, byOptLevel);
    BSAssertFail();
    GItem_GetRecord(pItem)->SetColumn(&InstanceItemData::OptLevel, (BYTE)0xFA);
}

// The log of an item that already has a database ID (the order of the calls is the original's).
void LogAddItemFailure(CGItem* pItem, BYTE bySlot)
{
    const char* pszCreater = GItem_GetRecord(pItem)->CreaterName.c_str();
    WORD wCount = GItem_GetStockCount(pItem);
    const char* pszName = GObj_GetCodeName((CGObj*)pItem);
    LogPrintf(0x2000000,
              "BuildQuery_AddItem():: TargetSlot: %d, ItemName: %s, stock_count: %d, "
              "CreaterName: %s",
              bySlot, pszName, wCount, pszCreater);
}

// The twelve magic parameters of a statement: "%s,<value>" for the used ones, "%s,0" for the
// rest, written into szParams (which is also the %s argument), then the closing format.
BOOL AppendMagParams(char* pszSql, BYTE byCount, const __int64* pnParams,
                     const char* pszClose, const __int64* pnLast)
{
    char szParams[STORAGE_SQL_SIZE];
    szParams[0] = 0;
    for (int i = 0; i < 12; ++i)
    {
        HRESULT hr;
        if (i < byCount)
            hr = StringCchPrintfA(szParams, STORAGE_SQL_SIZE, "%s,%I64d", szParams, pnParams[i]);
        else
            hr = StringCchPrintfA(szParams, STORAGE_SQL_SIZE, "%s,0", szParams);
        if (hr)
        {
            BSAssertFail();
            return FALSE;
        }
    }
    HRESULT hr;
    if (pnLast)
        hr = StringCchPrintfA(szParams, STORAGE_SQL_SIZE, pszClose, szParams, *pnLast);
    else
        hr = StringCchPrintfA(szParams, STORAGE_SQL_SIZE, pszClose, szParams);
    if (hr || StringCchCatA(pszSql, STORAGE_SQL_SIZE, szParams))
    {
        BSAssertFail();
        return FALSE;
    }
    return TRUE;
}

// The two parameters of a _Bind_Option_Manager call of the storage jobs: the return value (int
// output) and the slot of the option (TINYINT input / output, the value sign-extended).
void PushBindOptionParams(DBParamList* pParams, CInstanceBindingOptionWithItem* pOption)
{
    DB_PARAM param;
    memset(&param, 0, sizeof(param));
    param.nType = DBPARAM_INTEGER;
    param.nIOType = SQL_PARAM_OUTPUT;
    pParams->push_back(param);
    param.llValue = (int)pOption->nSlot;
    param.nType = DBPARAM_TINYINT;
    param.nIOType = SQL_PARAM_INPUT_OUTPUT;
    pParams->push_back(param);
}

} // namespace

// ---------------------------------------------------------------------------------------------
// Shared with AQ_StorageUpdaterForPacakageItem

HRESULT AQ_FormatRentInfo(char* pszSql, CGItem* pItem)
{
    CInstanceItem* pRecord = GItem_GetRecord(pItem);
    TIMESTAMP_STRUCT tFirst;
    TIMESTAMP_STRUCT tSecond;
    TIMESTAMP_STRUCT tMeterRate;
    InstanceItem_GetRentPeriod(pRecord, &tFirst, &tSecond);
    __int64 nItemDBID = InstanceItem_GetRentItemDBID(pRecord);
    int nRentType = InstanceItem_GetRentType(pRecord);
    InstanceItem_GetRentMeterRateTime(pRecord, &tMeterRate);
    WORD wCanDelete = InstanceItem_GetRentCanDelete(pRecord);
    WORD wCanRecharge = InstanceItem_GetRentCanRecharge(pRecord);
    WORD wPackingState;
    int nPackingTime;
    InstanceItem_GetRentPacking(pRecord, &wPackingState, &nPackingTime);
    memset(pszSql, 0, STORAGE_SQL_SIZE);
    return StringCchPrintfA(pszSql, STORAGE_SQL_SIZE,
                            "{?=CALL _Rent_Info_Manager (%d, %I64d, %d, %d, %d, "
                            "'%d-%d-%d %d:%d:%d', '%d-%d-%d %d:%d:%d', '%d-%d-%d %d:%d:%d', "
                            "%d, %d )}",
                            0, nItemDBID, nRentType, wCanDelete, wCanRecharge,
                            tFirst.year, tFirst.month, tFirst.day, tFirst.hour, tFirst.minute,
                            tFirst.second,
                            tSecond.year, tSecond.month, tSecond.day, tSecond.hour,
                            tSecond.minute, tSecond.second,
                            tMeterRate.year, tMeterRate.month, tMeterRate.day, tMeterRate.hour,
                            tMeterRate.minute, tMeterRate.second,
                            wPackingState, nPackingTime);
}

bool AQ_ExecRentInfo(const std::string& strQuery, const char* pszFunction, int nLine)
{
    DBParamList params;
    DB_PARAM param;
    memset(&param, 0, sizeof(param));
    param.nType = DBPARAM_INTEGER;
    param.nIOType = SQL_PARAM_OUTPUT;
    params.push_back(param);
    if (!g_pShardDB)
        BSAssertFail();
    int nResult = CDatabase::ExecDirectWithParams(g_pShardDB->GetSession(), 0, strQuery.c_str(),
                                                  &params);
    if (nResult & ~1)
    {
        LogPrintf(0x2000000, "DB Query Error(%d): %s", nResult, strQuery.c_str());
        return false;
    }
    if (params.front().nValue < 0)
    {
        LogPrintf(0x1000000, "## Stored procedure Error(%d): %s ## %s %s %d",
                  params.front().nValue, strQuery.c_str(), STORAGE_SOURCE_FILE, pszFunction,
                  nLine);
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------------------------
// AQ_StorageUpdater

AQ_StorageUpdater::AQ_StorageUpdater()
{
    m_dwJID = 0;
    m_dwOwnerID = 0;
    m_nResult = 0;
    m_dw1D4 = 0;
    m_nType = 1;
}

AQ_StorageUpdater::~AQ_StorageUpdater()
{
    AQ_StorageUpdater::ReleaseId();
}

void AQ_StorageUpdater::ReleaseId()
{
    COverlapJob::ReleaseId();
    m_Update.Reset();
    m_listQuery.clear();
    m_str1B4.clear();
    m_listBindQuery.clear();
    m_listOption.clear();
    m_listRentQuery.clear();
    m_dwJID = 0;
    m_dwOwnerID = 0;
    m_pItem = NULL;
    m_dw1D4 = 0;
    m_n1A0 = 0;
    m_nResult = 0;
}

void AQ_StorageUpdater::OnPost()
{
    if (!m_dwJID)
        BSAssertFail();
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjChar_SetAsyncQueryPending((CGObjChar*)pPC, 1);
}

void AQ_StorageUpdater::OnUnpost()
{
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC && GObjChar_IsPC((CGObjChar*)pPC) && GObjPC_GetJID(pPC) == m_dwJID)
        GObjChar_SetAsyncQueryPending((CGObjChar*)pPC, 0);
}

void AQ_StorageUpdater::SetPlayer(CGObjPC* pPC)
{
    bool bSame = m_Update.m_pPC2 == pPC;
    m_Update.m_pPC = pPC;
    CGObjPC* pOwner = pPC;
    if (!bSame)
        pOwner = (CGObjPC*)GObjPC_FindPetByID((BYTE*)pPC + 0x1CE8, m_dwOwnerID);
    m_Update.m_pPC2 = pOwner;
}

BOOL AQ_StorageUpdater::HasItemResult() const
{
    switch (m_Update.m_byOperation)
    {
    case 0:
    case 1:
    case 16:
        return m_Update.m_byMoveType == 2;
    case 6:
    case 8:
    case 14:
    case 17:
    case 19:
    case 21:
    case 24:
    case 28:
    case 34:
        return TRUE;
    default:
        return FALSE;
    }
}

BOOL AQ_StorageUpdater::NeedsBindingOptions() const
{
    switch (m_Update.m_byOperation)
    {
    case 6:
    case 17:
    case 28:
    case 34:
        return TRUE;
    default:
        return FALSE;
    }
}

BOOL AQ_StorageUpdater::NeedsRentInfo() const
{
    switch (m_Update.m_byOperation)
    {
    case 0:
        return m_Update.m_byMoveType == 2;
    case 6:
    case 14:
    case 17:
    case 21:
    case 28:
        return TRUE;
    default:
        return FALSE;
    }
}

BOOL AQ_StorageUpdater::Init(STORAGE_UPDATE* pUpdate)
{
    char szSql[STORAGE_SQL_SIZE];

    InitOwner();
    if (m_nResult)
        BSAssertFail();
    m_listQuery.clear();
    m_str1B4.clear();
    m_pItem = NULL;
    m_nResult = 0;
    m_dw1D4 = 0;
    m_Update = *pUpdate;
    CGObjPC* pPC = m_Update.m_pPC;
    CGObjPC* pOwner = m_Update.m_pPC2;
    if (!pPC || !pOwner)
    {
        LogPrintf(0x2000000, INIT_FAILED_2, 85);
        BSAssertFail();
        return FALSE;
    }
    BYTE byOperation = m_Update.m_byOperation;
    if ((byOperation == 16 || byOperation == 17 || byOperation == 18 || byOperation == 19 ||
         byOperation == 20) && !GObjChar_IsCOS((CGObjChar*)pOwner))
    {
        LogPrintf(0x2000000, INIT_FAILED_2, 92);
        BSAssertFail();
        return FALSE;
    }
    // Only the low DWORD of slot 224 is tested.
    DWORD dwCharID = GObjPC_GetCharID(pOwner);
    if (!dwCharID)
    {
        LogPrintf(0x2000000, INIT_FAILED_2, 100);
        BSAssertFail();
        return FALSE;
    }
    m_dwCharID = dwCharID;
    m_dwJID = GObjPC_GetJID(pPC);
    m_dwOwnerID = GObj_GetObjectID(pOwner);
    Game_FindPCByJID(m_dwJID);
    Game_FindObjectByID(m_dwOwnerID);
    DWORD dwJID = GObjPC_GetJID(pPC);

    BOOL bResult;
    switch (m_Update.m_byOperation)
    {
    case 0:
    case 16:
        {
            CGStorage* pStorage = GObjPC_GetStorage(pOwner, GOBJ_STORAGE_INVENTORY);
            bResult = BuildMoveInStorage(&m_Update, pStorage, dwJID, dwCharID);
            if (!bResult)
                return FALSE;
            for (UINT i = 0; i < m_Update.m_vecSub.size(); ++i)
            {
                bResult = BuildMoveInStorage(&m_Update.m_vecSub.at(i), pStorage, dwJID, dwCharID);
                if (!bResult)
                    return FALSE;
            }
        }
        break;
    case 1:
        if (GObjChar_IsPC((CGObjChar*)pPC) != 1)
            BSAssertFail();
        bResult = BuildMoveInStorage(&m_Update, GObjPC_GetStorage(pPC, GOBJ_STORAGE_CHEST), dwJID,
                                     dwCharID);
        break;
    case 29:
        if (GObjChar_IsPC((CGObjChar*)pPC) != 1)
            BSAssertFail();
        bResult = BuildMoveInStorage(&m_Update, GObjPC_GetStorage(pPC, GOBJ_STORAGE_GUILD_CHEST),
                                     dwJID, dwCharID);
        break;
    case 6:
    case 14:
    case 17:
    case 21:
    case 28:
        bResult = BuildAddItem(dwCharID, pPC, GObjPC_GetStorage(pOwner, GOBJ_STORAGE_INVENTORY));
        break;
    case 7:
    case 15:
    case 18:
    case 22:
        bResult = BuildDeleteItem(pPC, GObjPC_GetStorage(pOwner, GOBJ_STORAGE_INVENTORY),
                                  (__int64)dwCharID);
        break;
    case 8:
    case 19:
        bResult = BuildAddItem(dwCharID, pPC, GObjPC_GetStorage(pOwner, GOBJ_STORAGE_INVENTORY));
        if (bResult == 1)
            GObj_ClearRecordDirty(pPC, 3);
        break;
    case 9:
    case 20:
        bResult = BuildDeleteItem(pPC, GObjPC_GetStorage(pOwner, GOBJ_STORAGE_INVENTORY),
                                  (__int64)dwCharID);
        if (bResult == 1)
            GObj_ClearRecordDirty(pPC, 3);
        break;
    case 24:
        bResult = BuildBuyCashItem(pPC);
        break;
    case 34:
        bResult = BuildRestoreSoldItem(pPC, GObjPC_GetStorage(pOwner, GOBJ_STORAGE_INVENTORY),
                                       dwCharID);
        if (bResult == 1)
            GObj_ClearRecordDirty(pPC, 3);
        break;
    case 35:
    case 36:
        if (GObjChar_IsPC((CGObjChar*)pPC) != 1)
            BSAssertFail();
        // fall through
    case 2:
    case 3:
    case 10:
    case 11:
    case 12:
    case 30:
    case 31:
    case 32:
    case 33:
        bResult = BuildChestMove(pPC);
        break;
    case 39:
    case 40:
        {
            // The update of the caller gives the slot and the moves (the copy is the same).
            CGStorage* pInventory = GObjPC_GetStorage(pOwner, GOBJ_STORAGE_INVENTORY);
            BYTE bySlot = m_Update.m_byOperation == 39 ? pUpdate->m_bySlot : pUpdate->m_bySrcSlot;
            CGItem* pItem = GStorage_GetItem(pInventory, bySlot);
            if (!pItem || !GItem_IsLinkedStorageItem(pItem))
                return FALSE;
            CGStorage* pLinked = GItem_GetLinkedStorage(pItem);
            if (!pLinked)
                return FALSE;
            STORAGE_UPDATE::SubVector& vecSub = pUpdate->m_vecSub;
            if (vecSub.size() == 0)
                return FALSE;
            for (UINT i = 0; i < vecSub.size(); ++i)
            {
                __int64 nItemID = GItem_GetID64(pItem);
                if (m_Update.m_byOperation == 39)
                    bResult = BuildMoveBetweenStorages(&vecSub.at(i), pInventory, pLinked, nItemID);
                else
                    bResult = BuildMoveBetweenStorages(&vecSub.at(i), pLinked, pInventory, nItemID);
                if (!bResult)
                    return FALSE;
            }
        }
        break;
    case 41:
        {
            CGItem* pItem = GStorage_GetItem(GObjPC_GetStorage(pOwner, GOBJ_STORAGE_INVENTORY),
                                             (int)m_Update.m_adwParam[2]);
            if (!pItem || !GItem_IsLinkedStorageItem(pItem))
                return FALSE;
            __int64 nItemID = GItem_GetID64(pItem);
            bResult = BuildDeleteItem(pPC, GItem_GetLinkedStorage(pItem), nItemID);
        }
        break;
    case 42:
        {
            m_pItem = GStorage_GetItem(GObjPC_GetStorage(pPC, GOBJ_STORAGE_INVENTORY),
                                       m_Update.m_bySlot);
            if (!m_pItem)
                return FALSE;
            WORD wTypeID;
            if (!InstanceItem_IsTypeID(*GObj_GetTID(m_pItem, &wTypeID), 2, 3))
                return FALSE;
            if (GItem_GetRecord(m_pItem)->Data != 0)
                return FALSE;
            memset(szSql, 0, sizeof(szSql));
            if (StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                                 "{CALL _STRG_ADD_LINKED_STORAGE (?, %d, %d )}",
                                 GObjPC_GetCharID(pPC), m_Update.m_bySlot))
            {
                BSAssertFail();
                return FALSE;
            }
            m_listQuery.push_back(std::string(szSql));
            bResult = TRUE;
        }
        break;
    default:
        BSAssertFail();
        LogPrintf(0x2000000, INIT_FAILED_2, 317);
        return FALSE;
    }
    if (!bResult)
        return FALSE;
    if (m_listQuery.size() == 0)
        BSAssertFail();
    return TRUE;
}

BOOL AQ_StorageUpdater::BuildMoveInStorage(STORAGE_UPDATE* pSub, CGStorage* pStorage,
                                           DWORD dwJID, DWORD dwCharID)
{
    char szSql[STORAGE_SQL_SIZE];
    int nLine;

    if (!dwJID || !dwCharID)
    {
        nLine = 896;
        goto LogFailure;
    }
    {
        CGItem* pFrom = GStorage_GetItem(pStorage, pSub->m_bySrcSlot);
        CGItem* pTo = GStorage_GetItem(pStorage, pSub->m_bySlot);
        int nFromData = pFrom ? GItem_GetRecord(pFrom)->Data : 0;
        int nToData = pTo ? GItem_GetRecord(pTo)->Data : 0;
        if (pFrom)
            GItem_ClearRecordDirty(pFrom, 2);
        if (pTo)
            GItem_ClearRecordDirty(pTo, 2);
        CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
        if (!pPC)
            BSAssertFail();
        HRESULT hr;
        switch (pSub->m_byMoveType)
        {
        case 0:
        case 4:
            {
                if (!pTo)
                    return FALSE;
                int bFlag = pSub->m_byMoveType == 4;
                if (bFlag == 1 && GStorage_GetTypeDword(pStorage))
                    BSAssertFail();
                hr = StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                                      "{?=CALL _STRG_MOVE_ITEM (%d,%d,%d,%d,%d,%d,%d,%d)}",
                                      pSub->m_byOperation, dwJID, dwCharID, GObjPC_GetGuildID(pPC),
                                      pSub->m_bySrcSlot, pSub->m_bySlot, nToData, bFlag);
            }
            break;
        case 1:
            if (!pTo || !nToData)
            {
                nLine = 953;
                goto LogFailure;
            }
            if (!GItem_IsExpendables(pTo))
            {
                nLine = 960;
                goto LogFailure;
            }
            hr = StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                                  "{?=CALL _STRG_MERGE_ITEM (%d, %d,%d,%d, %d,%d, %d,%d)}",
                                  pSub->m_byOperation, dwJID, dwCharID, GObjPC_GetGuildID(pPC),
                                  pSub->m_bySrcSlot, pSub->m_bySlot, nFromData, nToData);
            break;
        case 2:
            if (!pFrom || !pTo)
            {
                nLine = 980;
                goto LogFailure;
            }
            if (!GItem_IsExpendables(pFrom) || !GItem_IsExpendables(pTo))
            {
                nLine = 987;
                goto LogFailure;
            }
            if (GItem_IsSpecialty(pFrom) || GItem_IsSpecialty(pTo))
            {
                LogPrintf(0x2000000,
                          "AQ_StorageUpdater::Init() Failed! - Line: %d, Special Item can't "
                          "split!!",
                          995);
                BSAssertFail();
                return FALSE;
            }
            if (!nFromData || !nToData)
            {
                nLine = 1002;
                goto LogFailure;
            }
            if (StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                                 "{CALL _STRG_SPLIT_ITEM (?, ?, %d, %d,%d, %d,%d, %d,%d)}",
                                 pSub->m_byOperation, dwJID, dwCharID, pSub->m_bySrcSlot,
                                 pSub->m_bySlot, nFromData, nToData))
            {
                BSAssertFail();
                return FALSE;
            }
            m_pItem = pTo;
            m_nSerial = 0;
            hr = S_OK;
            break;
        case 3:
            if (!pFrom || !pTo)
            {
                nLine = 1025;
                goto LogFailure;
            }
            // The target slot comes before the source slot here.
            hr = StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                                  "{?=CALL _STRG_SWAP_ITEM (%d, %d,%d,%d, %d,%d, %d,%d)}",
                                  pSub->m_byOperation, dwJID, dwCharID, GObjPC_GetGuildID(pPC),
                                  pSub->m_bySlot, pSub->m_bySrcSlot, nFromData, nToData);
            break;
        default:
            nLine = 1041;
            goto LogFailure;
        }
        if (hr)
        {
            BSAssertFail();
            return FALSE;
        }
        m_listQuery.push_back(std::string(szSql));
        return m_listQuery.size() != 0;
    }

LogFailure:
    LogPrintf(0x2000000, INIT_FAILED_1, nLine);
    BSAssertFail();
    return FALSE;
}

BOOL AQ_StorageUpdater::BuildMoveBetweenStorages(STORAGE_UPDATE* pSub, CGStorage* pFrom,
                                                 CGStorage* pTo, __int64 nItemID)
{
    char szSql[STORAGE_SQL_SIZE];

    CGObjPC* pPC = pSub->m_pPC;
    DWORD dwJID = GObjPC_GetJID(pPC);
    DWORD dwCharID = GObjPC_GetCharID(pPC);
    if (!dwJID || !dwCharID)
    {
        LogPrintf(0x2000000, INIT_FAILED, 1466);
        BSAssertFail();
        return FALSE;
    }
    CGItem* pFromItem = GStorage_GetItem(pFrom, pSub->m_bySrcSlot);
    CGItem* pToItem = GStorage_GetItem(pTo, pSub->m_bySlot);
    int nToData = pToItem ? GItem_GetRecord(pToItem)->Data : 0;
    if (pFromItem)
        GItem_ClearRecordDirty(pFromItem, 2);
    if (pToItem)
        GItem_ClearRecordDirty(pToItem, 2);
    if (pSub->m_byMoveType)
    {
        LogPrintf(0x2000000, INIT_FAILED_1, 1575);
        BSAssertFail();
        return FALSE;
    }
    if (!pToItem)
        return FALSE;
    if (StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                         "{?=CALL _STRG_MOVE_ITEM (%d,%d,%d,%I64d,%d,%d,%d,%d)}",
                         pSub->m_byOperation, dwJID, dwCharID, nItemID, pSub->m_bySrcSlot,
                         pSub->m_bySlot, nToData, 0))
    {
        BSAssertFail();
        return FALSE;
    }
    m_listQuery.push_back(std::string(szSql));
    return m_listQuery.size() != 0;
}

BOOL AQ_StorageUpdater::BuildDeleteItem(CGObjPC* pPC, CGStorage* pStorage, __int64 nOwnerID)
{
    char szSql[STORAGE_SQL_SIZE];
    int nLine;

    BYTE bySlot = m_Update.m_bySrcSlot;
    if (bySlot == 0xFF)
        nLine = 406;
    else if (!nOwnerID)
        nLine = 417;
    else if (GStorage_GetItem(pStorage, bySlot))
        nLine = 427;
    else
    {
        m_nSerial = m_Update.m_nItemSerial;
        if (StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                             "{?=CALL _STRG_DEL_ITEM (%d, %I64d,%d, %I64d)}",
                             m_Update.m_byOperation, nOwnerID, m_Update.m_bySrcSlot,
                             GObjPC_GetRecord(pPC)->RemainGold))
        {
            BSAssertFail();
            return FALSE;
        }
        m_listQuery.push_back(std::string(szSql));
        return TRUE;
    }
    LogPrintf(0x2000000, INIT_FAILED, nLine);
    BSAssertFail();
    return FALSE;
}

BOOL AQ_StorageUpdater::BuildAddItem(DWORD dwCharID, CGObjPC* pPC, CGStorage* pStorage)
{
    char szSql[STORAGE_SQL_SIZE];
    int nLine;

    CGItem* pItem = GStorage_GetItem(pStorage, m_Update.m_bySlot);
    if (!pItem)
    {
        nLine = 460;
        goto LogFailure;
    }
    if (!dwCharID)
    {
        nLine = 467;
        goto LogFailure;
    }
    CheckOptLevel(pItem, pPC);
    m_pItem = pItem;
    if (GItem_IsGold(pItem))
        BSAssertFail();
    {
        __int64 nID64 = GItem_GetID64(pItem);
        m_nSerial = GItem_GetSerial(pItem);
        if (nID64)
        {
            LogPrintf(0x2000000, INIT_FAILED, 602);
            BSAssertFail();
            LogAddItemFailure(pItem, m_Update.m_bySlot);
            return FALSE;
        }
    }
    {
        CInstanceItem* pRecord = GItem_GetRecord(pItem);
        HRESULT hr;
        if (GItem_IsExpendables(pItem) == 1 || GItem_IsContainerItem(pItem) == 1)
        {
            if (GItem_IsSpecialty(pItem))
            {
                // The creator name must have 1 .. 12 characters.
                if (pRecord->CreaterName.size() - 1 > 11)
                {
                    LogPrintf(0x2000000, INIT_FAILED, 517);
                    return FALSE;
                }
                int nData = pRecord->Data;
                const char* pszCreater = GItem_GetCreaterName(pItem);
                DWORD dwRefID = GItem_GetRefObjID(pItem);
                hr = StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                                      "{CALL _STRG_ADD_SPECIALTY (?, ?, %d,%d,%d,%d,%d, '%s')}",
                                      m_Update.m_byOperation, dwCharID, m_Update.m_bySlot,
                                      dwRefID, nData, pszCreater);
            }
            else if (GItem_IsAlchemyStone(pItem))
            {
                DWORD dwRefID = GItem_GetRefObjID(pItem);
                hr = StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                                      "{CALL _STRG_ADD_ALCHEMYSTONE (?, ?, %d,%d, %d,%d,%d,%d)}",
                                      m_Update.m_byOperation, dwCharID, m_Update.m_bySlot,
                                      dwRefID, pRecord->OptLevel, pRecord->Data);
            }
            else if (GItem_IsTypeID_3_3_14_2(pItem) == 1)
            {
                if (!BuildAddItemMagic(pItem, dwCharID, szSql))
                    return FALSE;
                hr = S_OK;
            }
            else
            {
                DWORD dwRefID = GItem_GetRefObjID(pItem);
                hr = StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                                      "{CALL _STRG_ADD_EXPENDABLE (?, ?, %d,%d, %d,%d,%d)}",
                                      m_Update.m_byOperation, dwCharID, m_Update.m_bySlot,
                                      dwRefID, pRecord->Data);
            }
        }
        else if (GItem_IsEquip(pItem) == 1)
        {
            if (GItem_HasMagParam(pItem))
            {
                if (!BuildAddItemMagic(pItem, dwCharID, szSql))
                    return FALSE;
                hr = S_OK;
            }
            else
            {
                DWORD dwRefID = GItem_GetRefObjID(pItem);
                hr = StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                                      "{CALL _STRG_ADD_EQUIP_NORMAL (?, ?, %d,%d,%d, "
                                      "%d,%d,%I64d,%d)}",
                                      m_Update.m_byOperation, dwCharID, m_Update.m_bySlot,
                                      dwRefID, pRecord->OptLevel, pRecord->Variance,
                                      pRecord->Data);
            }
        }
        else
        {
            nLine = 595;
            goto LogFailure;
        }
        if (hr)
        {
            BSAssertFail();
            return FALSE;
        }
    }
    m_listQuery.push_back(std::string(szSql));
    return TRUE;

LogFailure:
    LogPrintf(0x2000000, INIT_FAILED, nLine);
    BSAssertFail();
    return FALSE;
}

BOOL AQ_StorageUpdater::BuildAddItemMagic(CGItem* pItem, DWORD dwCharID, char* pszSql)
{
    __int64 anParams[12];

    BYTE byCount = GItem_GetMagParamNum(pItem);
    if (!byCount)
    {
        LogPrintf(0x2000000, INIT_FAILED, 619);
        return FALSE;
    }
    if (byCount > 12)
        BSAssertFail();
    CInstanceItem* pRecord = GItem_GetRecord(pItem);
    memcpy(anParams, pRecord->MagParam, sizeof(anParams));
    DWORD dwRefID = GItem_GetRefObjID(pItem);
    if (StringCchPrintfA(pszSql, STORAGE_SQL_SIZE,
                         "{CALL _STRG_ADD_ITEM_MAGIC (?, ?, %d, %d,%d, %d,%d,%I64d,%d, %d",
                         m_Update.m_byOperation, dwCharID, m_Update.m_bySlot, dwRefID,
                         pRecord->OptLevel, pRecord->Variance, pRecord->Data, byCount))
    {
        BSAssertFail();
        return FALSE;
    }
    return AppendMagParams(pszSql, byCount, anParams, "%s)}", NULL);
}

BOOL AQ_StorageUpdater::BuildChestMove(CGObjPC* pPC)
{
    char szSql[STORAGE_SQL_SIZE];

    DWORD dwJID = GObjPC_GetJID(pPC);
    DWORD dwCharID = GObjPC_GetCharID(pPC);
    if (!dwJID || !dwCharID)
    {
        LogPrintf(0x2000000, INIT_FAILED, 693);
        BSAssertFail();
        return FALSE;
    }
    if (m_Update.m_bySrcSlot == 0xFF && m_Update.m_bySlot == 0xFF)
    {
        // Gold only.
        BYTE byOperation = m_Update.m_byOperation;
        if (byOperation == 10 || byOperation == 11 || byOperation == 12)
        {
            GObj_ClearRecordDirty(pPC, 3);
            if (StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                                 "{?=CALL _UPDATE_USER_N_CHAR_GOLD (%d,%I64d, %d,%I64d)}", dwJID,
                                 GObjPC_GetChestGold(pPC), dwCharID,
                                 GObjPC_GetRecord(pPC)->RemainGold))
            {
                BSAssertFail();
                return FALSE;
            }
        }
        else if (byOperation == 32 || byOperation == 33)
        {
            GObj_ClearRecordDirty(pPC, 3);
            if (StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                                 "{?=CALL _UPDATE_GUILD_N_CHAR_GOLD (%d,%I64d, %d,%I64d)}",
                                 GObjPC_GetGuildID(pPC), GObjPC_GetGuildChestGold(pPC), dwCharID,
                                 GObjPC_GetRecord(pPC)->RemainGold))
            {
                BSAssertFail();
                return FALSE;
            }
        }
        else
        {
            // BUG(GS-260): after the assert the statement buffer is queued without being written.
            BSAssertFail();
        }
        m_listQuery.push_back(std::string(szSql));
        return TRUE;
    }

    BYTE byFrom = m_Update.m_bySrcSlot;
    BYTE byTo = m_Update.m_bySlot;
    CGStorage* pStorage;
    switch (m_Update.m_byOperation)
    {
    case 2:
        if (byFrom < 13)
        {
            LogPrintf(0x2000000,
                      "Ooops! Trying to store equiped item to chest! [char: %s, from: %d, to: %d]",
                      GObjPC_GetName(pPC), byFrom, byTo);
            return FALSE;
        }
        pStorage = GObjPC_GetStorage(pPC, GOBJ_STORAGE_CHEST);
        break;
    case 3:
        if (byTo < 13)
        {
            LogPrintf(0x2000000,
                      "Ooops! Trying to get item from chest to equipset! [char: %s, from: %d, "
                      "to: %d]",
                      GObjPC_GetName(pPC), byFrom, byTo);
            return FALSE;
        }
        pStorage = GObjPC_GetStorage(pPC, GOBJ_STORAGE_INVENTORY);
        break;
    case 30:
        if (byFrom < 13)
        {
            LogPrintf(0x2000000,
                      "Ooops! Trying to store equiped item to guild chest! [char: %s, from: %d, "
                      "to: %d]",
                      GObjPC_GetName(pPC), byFrom, byTo);
            return FALSE;
        }
        pStorage = GObjPC_GetStorage(pPC, GOBJ_STORAGE_GUILD_CHEST);
        break;
    case 31:
        if (byTo < 13)
        {
            LogPrintf(0x2000000,
                      "Ooops! Trying to get item from guildchest to equipset! [char: %s, from: "
                      "%d, to: %d]",
                      GObjPC_GetName(pPC), byFrom, byTo);
            return FALSE;
        }
        pStorage = GObjPC_GetStorage(pPC, GOBJ_STORAGE_INVENTORY);
        break;
    case 35:
        if (byTo < 13)
        {
            LogPrintf(0x2000000,
                      "Ooops! Trying to get item from AvatarInventory to equipset! [char: %s, "
                      "from: %d, to: %d]",
                      GObjPC_GetName(pPC), byFrom, byTo);
            return FALSE;
        }
        pStorage = GObjPC_GetStorage(pPC, GOBJ_STORAGE_INVENTORY);
        break;
    case 36:
        if (byFrom < 13)
        {
            LogPrintf(0x2000000,
                      "Ooops! Trying to move equiped item to AvatarInventory! [char: %s, from: "
                      "%d, to: %d]",
                      GObjPC_GetName(pPC), byFrom, byTo);
            return FALSE;
        }
        pStorage = GObjPC_GetStorage(pPC, GOBJ_STORAGE_AVATAR);
        break;
    default:
        LogPrintf(0x2000000, INIT_FAILED_1, 814);
        BSAssertFail();
        return FALSE;
    }
    CGItem* pItem = GStorage_GetItem(pStorage, byTo);
    if (!pItem)
        return FALSE;
    GItem_ClearRecordDirty(pItem, 2);
    if (m_Update.m_byOperation == 35)
    {
        for (UINT i = 0; i < m_Update.m_vecSub.size(); ++i)
        {
            int nData = GItem_GetRecord(pItem)->Data;
            STORAGE_UPDATE& sub = m_Update.m_vecSub.at(i);
            BYTE bySubTo = m_Update.m_vecSub.at(i).m_bySlot;
            BYTE bySubFrom = m_Update.m_vecSub.at(i).m_bySrcSlot;
            if (StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                                 "{?=CALL _STRG_MOVE_ITEM (%d,%d,%d,%d,%d,%d,%d,0)}",
                                 sub.m_byOperation, dwJID, dwCharID, GObjPC_GetGuildID(pPC),
                                 bySubFrom, bySubTo, nData))
            {
                BSAssertFail();
                return FALSE;
            }
            m_listQuery.push_back(std::string(szSql));
        }
    }
    if (StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                         "{?=CALL _STRG_MOVE_ITEM (%d,%d,%d,%d,%d,%d,%d,0)}",
                         m_Update.m_byOperation, dwJID, dwCharID, GObjPC_GetGuildID(pPC),
                         m_Update.m_bySrcSlot, m_Update.m_bySlot, GItem_GetRecord(pItem)->Data))
    {
        BSAssertFail();
        return FALSE;
    }
    m_listQuery.push_back(std::string(szSql));
    if (m_Update.m_byOperation == 2)
    {
        GObj_ClearRecordDirty(pPC, 3);
        if (StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                             "{?=CALL _UPDATE_USER_N_CHAR_GOLD (%d,%I64d, %d,%I64d)}", dwJID,
                             GObjPC_GetChestGold(pPC), dwCharID,
                             GObjPC_GetRecord(pPC)->RemainGold))
        {
            BSAssertFail();
            return FALSE;
        }
        m_listQuery.push_back(std::string(szSql));
    }
    else if (m_Update.m_byOperation == 30)
    {
        GObj_ClearRecordDirty(pPC, 3);
        if (StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                             "{?=CALL _UPDATE_CHAR_GOLD_FOR_GUILDCHEST (%d,%I64d)}", dwCharID,
                             GObjPC_GetRecord(pPC)->RemainGold))
        {
            BSAssertFail();
            return FALSE;
        }
        m_listQuery.push_back(std::string(szSql));
    }
    return TRUE;
}

BOOL AQ_StorageUpdater::BuildRestoreSoldItem(CGObjPC* pPC, CGStorage* pStorage, DWORD dwCharID)
{
    char szSql[STORAGE_SQL_SIZE];
    int nLine;

    CGItem* pItem = GStorage_GetItem(pStorage, m_Update.m_bySlot);
    if (!pItem)
    {
        nLine = 1138;
        goto LogFailure;
    }
    if (!dwCharID)
    {
        nLine = 1145;
        goto LogFailure;
    }
    CheckOptLevel(pItem, pPC);
    m_pItem = pItem;
    if (GItem_IsGold(pItem))
        BSAssertFail();
    {
        __int64 nGold = GObjPC_GetRecord(pPC)->RemainGold;
        __int64 nID64 = GItem_GetID64(pItem);
        m_nSerial = GItem_GetSerial(pItem);
        if (nID64)
        {
            LogPrintf(0x2000000, INIT_FAILED, 1289);
            BSAssertFail();
            LogAddItemFailure(pItem, m_Update.m_bySlot);
            return FALSE;
        }
        CInstanceItem* pRecord = GItem_GetRecord(pItem);
        HRESULT hr;
        if (GItem_IsExpendables(pItem) == 1 || GItem_IsContainerItem(pItem) == 1)
        {
            if (GItem_IsSpecialty(pItem))
            {
                if (pRecord->CreaterName.size() - 1 > 11)
                {
                    LogPrintf(0x2000000, INIT_FAILED, 1190);
                    return FALSE;
                }
                int nData = pRecord->Data;
                const char* pszCreater = GItem_GetCreaterName(pItem);
                DWORD dwRefID = GItem_GetRefObjID(pItem);
                hr = StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                                      "{CALL _STRG_RESTORE_SOLDITEM_SPECIALTY (?, ?, "
                                      "%d,%d,%d,%d,%d,%I64d, '%s')}",
                                      m_Update.m_byOperation, dwCharID, m_Update.m_bySlot,
                                      dwRefID, nData, nGold, pszCreater);
            }
            else if (GItem_IsAlchemyStone(pItem))
            {
                DWORD dwRefID = GItem_GetRefObjID(pItem);
                hr = StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                                      "{CALL _STRG_RESTORE_SOLDITEM_ALCHEMYSTONE (?, ?, %d,%d, "
                                      "%d,%d,%d,%d, %I64d)}",
                                      m_Update.m_byOperation, dwCharID, m_Update.m_bySlot,
                                      dwRefID, pRecord->OptLevel, pRecord->Data, nGold);
            }
            else if (GItem_IsTypeID_3_3_14_2(pItem) == 1)
            {
                if (!BuildRestoreSoldItemMagic(pItem, dwCharID, nGold, szSql))
                    return FALSE;
                hr = S_OK;
            }
            else
            {
                DWORD dwRefID = GItem_GetRefObjID(pItem);
                hr = StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                                      "{CALL _STRG_RESTORE_SOLDITEM_EXPENDABLE (?, ?, %d,%d, "
                                      "%d,%d,%d, %I64d)}",
                                      m_Update.m_byOperation, dwCharID, m_Update.m_bySlot,
                                      dwRefID, pRecord->Data, nGold);
            }
        }
        else if (GItem_IsEquip(pItem) == 1)
        {
            if (GItem_HasMagParam(pItem))
            {
                if (!BuildRestoreSoldItemMagic(pItem, dwCharID, nGold, szSql))
                    return FALSE;
                hr = S_OK;
            }
            else
            {
                DWORD dwRefID = GItem_GetRefObjID(pItem);
                hr = StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                                      "{CALL _STRG_RESTORE_SOLDITEM_EQUIP_NORMAL (%I64d, ?, ?, "
                                      "%d,%d,%d, %d,%d,%I64d,%d, %I64d)}",
                                      m_Update.m_nValue, m_Update.m_byOperation, dwCharID,
                                      m_Update.m_bySlot, dwRefID, pRecord->OptLevel,
                                      pRecord->Variance, pRecord->Data, nGold);
            }
        }
        else
        {
            nLine = 1282;
            goto LogFailure;
        }
        if (hr)
        {
            BSAssertFail();
            return FALSE;
        }
    }
    m_listQuery.push_back(std::string(szSql));
    return TRUE;

LogFailure:
    LogPrintf(0x2000000, INIT_FAILED, nLine);
    BSAssertFail();
    return FALSE;
}

BOOL AQ_StorageUpdater::BuildRestoreSoldItemMagic(CGItem* pItem, DWORD dwCharID, __int64 nGold,
                                                  char* pszSql)
{
    __int64 anParams[12];

    BYTE byCount = GItem_GetMagParamNum(pItem);
    if (!byCount)
    {
        LogPrintf(0x2000000, INIT_FAILED, 1057);
        return FALSE;
    }
    if (byCount > 12)
        BSAssertFail();
    CInstanceItem* pRecord = GItem_GetRecord(pItem);
    memcpy(anParams, pRecord->MagParam, sizeof(anParams));
    DWORD dwRefID = GItem_GetRefObjID(pItem);
    if (StringCchPrintfA(pszSql, STORAGE_SQL_SIZE,
                         "{CALL _STRG_RESTORE_SOLDITEM_ITEM_MAGIC (%I64d, ?, ?, %d, %d,%d, "
                         "%d,%d,%I64d,%d, %d",
                         m_Update.m_nValue, m_Update.m_byOperation, dwCharID, m_Update.m_bySlot,
                         dwRefID, pRecord->OptLevel, pRecord->Variance, pRecord->Data, byCount))
    {
        BSAssertFail();
        return FALSE;
    }
    return AppendMagParams(pszSql, byCount, anParams, "%s,%I64d)}", &nGold);
}

BOOL AQ_StorageUpdater::BuildBuyCashItem(CGObjPC* pPC)
{
    char szSql[STORAGE_SQL_SIZE];

    CGItem* pItem = GStorage_GetItem(GObjPC_GetStorage(pPC, GOBJ_STORAGE_INVENTORY),
                                     m_Update.m_bySlot);
    if (!pItem)
    {
        LogPrintf(0x2000000, INIT_FAILED_2, 335);
        BSAssertFail();
        return FALSE;
    }
    if (!GItem_IsCashItem(pItem))
    {
        BSAssertFail();
        return FALSE;
    }
    m_pItem = pItem;
    if (GItem_GetID64(pItem))
    {
        LogPrintf(0x2000000, "CashItem DBID is not null!! Line: %d", 351);
        BSAssertFail();
        return FALSE;
    }
    CInstanceItem* pRecord = GItem_GetRecord(pItem);
    if (GItem_IsExpendables(pItem) == 1 || GItem_IsContainerSummonerItem(pItem) == 1)
    {
        m_nSerial = 0;
        int nData = GItem_GetRecord(pItem)->Data;
        DWORD dwRefID = GItem_GetRefObjID(pItem);
        DWORD dwCharID = GObjPC_GetCharID(pPC);
        DWORD dwJID = GObjPC_GetJID(pPC);
        if (StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                             "{CALL _STRG_BUY_CASHITEM_EXP (?, ?, %d,%d,%d, %d,%d, ?,?,?)}", dwJID,
                             dwCharID, m_Update.m_bySlot, dwRefID, nData))
        {
            BSAssertFail();
            return FALSE;
        }
    }
    else
    {
        if (GItem_IsEquip(pItem) != 1)
        {
            BSAssertFail();
            LogPrintf(0x2000000, "Trying to add CashItem, is not in service!");
            return FALSE;
        }
        m_nSerial = 0;
        DWORD dwRefID = GItem_GetRefObjID(pItem);
        DWORD dwCharID = GObjPC_GetCharID(pPC);
        DWORD dwJID = GObjPC_GetJID(pPC);
        if (StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                             "{CALL _STRG_BUY_CASHITEM_EQUIP_NORMAL (?, ?, %d,%d,%d, "
                             "%d,%d,%I64d, %d, ?,?,?)}",
                             dwJID, dwCharID, m_Update.m_bySlot, dwRefID, pRecord->OptLevel,
                             pRecord->Variance, pRecord->Data))
        {
            BSAssertFail();
            return FALSE;
        }
    }
    if (!lstrlenA(szSql))
        return FALSE;
    m_listQuery.push_back(std::string(szSql));
    return TRUE;
}

bool AQ_StorageUpdater::DoWorkBuyCashItem()
{
    DBParamList params;
    DB_PARAM param;
    memset(&param, 0, sizeof(param));
    param.nType = DBPARAM_BIGINT;
    param.nIOType = SQL_PARAM_INPUT_OUTPUT;
    params.push_back(param);
    param.llValue = m_nSerial;
    params.push_back(param);
    // The INTEGER parameters keep the high DWORD of the previous value (not bound).
    param.nValue = (int)m_Update.m_adwParam[1];
    param.nType = DBPARAM_INTEGER;
    params.push_back(param);
    param.nValue = (int)m_Update.m_adwParam[2];
    params.push_back(param);
    param.nValue = (int)m_Update.m_adwParam[3];
    params.push_back(param);
    if (m_listQuery.size() != 1)
        BSAssertFail();
    const std::string& strQuery = m_listQuery.front();
    if (!g_pShardDB)
        BSAssertFail();
    int nResult = CDatabase::ExecDirectWithParams(g_pShardDB->GetSession(), 0, strQuery.c_str(),
                                                  &params);
    if (nResult & ~1)
    {
        LogPrintf(0x2000000, "DB Query Error(%d): %s", nResult, strQuery.c_str());
        return false;
    }
    DBParamList::iterator it = params.begin();
    m_nResult = it->llValue;
    if (m_nResult <= 0)
        return false;
    ++it;
    m_nSerial = it->llValue;
    ++it;
    m_Update.m_adwParam[1] = (DWORD)it->nValue;
    ++it;
    m_Update.m_adwParam[2] = (DWORD)it->nValue;
    ++it;
    m_Update.m_adwParam[3] = (DWORD)it->nValue;
    m_Update.m_nItemSerial = m_nSerial;
    return true;
}

bool AQ_StorageUpdater::Execute()
{
    if (m_listQuery.size() == 0)
    {
        LogPrintf(0x2000000, "AQ_StorageUpdater::DoWork() Failed! - %d", 1731);
        return false;
    }
    if (m_nResult)
        BSAssertFail();
    m_nResult = 0;
    if (m_Update.m_byOperation == 24)
        return DoWorkBuyCashItem();

    if (!HasItemResult())
    {
        // Every statement returns an int (bound into the low DWORD of m_nResult).
        UINT nDone = 0;
        for (StringList::iterator it = m_listQuery.begin(); it != m_listQuery.end(); ++it)
        {
            InterlockedIncrement(&g_lQueryCount);
            m_nResult = 0;
            if (!g_pShardDB)
                BSAssertFail();
            int nResult = CDatabase::ExecDirectWithReturnValue(g_pShardDB->GetSession(), 0,
                                                               it->c_str(), 3, &m_nResult);
            if (nResult & ~1)
            {
                LogPrintf(0x2000000, "DB Query Error(%d): %s", nResult, it->c_str());
                break;
            }
            if ((int)m_nResult <= 0)
            {
                LogPrintf(0x2000000, "Stroage Query is failed!!: [rvalue: %d][%s]",
                          (int)m_nResult, it->c_str());
                return false;
            }
            ++nDone;
        }
        if (m_listQuery.size() <= 1)
            return (int)m_nResult > 0;
        return nDone == m_listQuery.size();
    }

    // The only statement returns the new item ID and its serial.
    DBParamList params;
    DB_PARAM param;
    memset(&param, 0, sizeof(param));
    param.nType = DBPARAM_BIGINT;
    param.nIOType = SQL_PARAM_INPUT_OUTPUT;
    params.push_back(param);
    param.llValue = m_nSerial;
    params.push_back(param);
    if (m_listQuery.size() != 1)
        BSAssertFail();
    const std::string& strQuery = m_listQuery.front();
    if (!g_pShardDB)
        BSAssertFail();
    int nResult = CDatabase::ExecDirectWithParams(g_pShardDB->GetSession(), 0, strQuery.c_str(),
                                                  &params);
    if (nResult & ~1)
    {
        LogPrintf(0x2000000, "DB Query Error(%d): %s", nResult, strQuery.c_str());
        return false;
    }
    DBParamList::iterator itParam = params.begin();
    m_nResult = itParam->llValue;
    if (m_nResult <= 0)
        return false;
    ++itParam;
    m_nSerial = itParam->llValue;
    m_Update.m_nItemSerial = m_nSerial;

    if (NeedsBindingOptions())
    {
        CGObjPC* pOwner = m_Update.m_pPC2;
        if (!pOwner)
        {
            LogPrintf(0x2000000, DOWORK_FAILED, 1787);
            BSAssertFail();
            return false;
        }
        CGItem* pItem = GStorage_GetItem(GObjPC_GetStorage(pOwner, GOBJ_STORAGE_INVENTORY),
                                         m_Update.m_bySlot);
        if (!pItem)
        {
            LogPrintf(0x2000000, DOWORK_FAILED, 1794);
            BSAssertFail();
            return false;
        }
        if (GItem_IsEquip(pItem))
        {
            InstanceItem_SetBindingOptionsDBID(GItem_GetRecord(pItem), m_nResult);
            if (BuildBindingOptions(pItem) == 1 && !DoWorkAddBindingOption())
                return false;
        }
    }
    if (NeedsRentInfo() == 1)
    {
        CGObjPC* pOwner = m_Update.m_pPC2;
        if (!pOwner)
        {
            LogPrintf(0x2000000, DOWORK_FAILED, 1839);
            BSAssertFail();
            return false;
        }
        CGItem* pItem = GStorage_GetItem(GObjPC_GetStorage(pOwner, GOBJ_STORAGE_INVENTORY),
                                         m_Update.m_bySlot);
        if (!pItem)
        {
            LogPrintf(0x2000000, DOWORK_FAILED, 1846);
            BSAssertFail();
            return false;
        }
        if (GItem_IsRentItem(pItem) == 1)
        {
            if (!InstanceItem_SetRentItemDBID(GItem_GetRecord(pItem), m_nResult))
            {
                LogPrintf(0x2000000, DOWORK_FAILED, 1856);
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
                LogPrintf(0x2000000, DOWORK_FAILED, 1872);
                BSAssertFail();
            }
        }
    }
    return true;
}

BOOL AQ_StorageUpdater::BuildBindingOptions(CGItem* pItem)
{
    char szSql[STORAGE_SQL_SIZE];

    memset(szSql, 0, sizeof(szSql));
    for (BYTE byType = 1; byType < 3; ++byType)
    {
        CInstanceItem::BindingOptionList* pList = GItem_FindBindingOptions(pItem, byType);
        if (!pList)
            continue;
        for (CInstanceItem::BindingOptionList::iterator it = pList->begin(); it != pList->end();
             ++it)
        {
            CInstanceBindingOptionWithItem* pOption = *it;
            if (StringCchPrintfA(szSql, STORAGE_SQL_SIZE,
                                 "{?=CALL _Bind_Option_Manager (%d, %I64d, %d, %d, %d, %d, %d, "
                                 "%d, %d)}",
                                 3, pOption->nItemDBID, pOption->bOptType, pOption->nSlot,
                                 pOption->nOptID, pOption->nOptLvl, pOption->nOptValue,
                                 pOption->nParam1, pOption->nParam2))
            {
                BSAssertFail();
                return FALSE;
            }
            m_listBindQuery.push_back(std::string(szSql, strlen(szSql)));
            m_listOption.push_back(*it);
        }
    }
    return m_listBindQuery.size() != 0;
}

bool AQ_StorageUpdater::DoWorkAddBindingOption()
{
    OptionList::iterator itOption = m_listOption.begin();
    for (StringList::iterator it = m_listBindQuery.begin(); it != m_listBindQuery.end();
         ++it, ++itOption)
    {
        DBParamList params;
        PushBindOptionParams(&params, *itOption);
        if (!g_pShardDB)
            BSAssertFail();
        int nResult = CDatabase::ExecDirectWithParams(g_pShardDB->GetSession(), 0, it->c_str(),
                                                      &params);
        if (nResult & ~1)
        {
            LogPrintf(0x2000000, "DB Query Error(%d): %s", nResult, it->c_str());
            return false;
        }
        if (params.front().nValue < 0)
        {
            LogPrintf(0x1000000, "## Stored procedure Error(%d): %s ## %s %s %d",
                      params.front().nValue, it->c_str(), STORAGE_SOURCE_FILE,
                      "AQ_StorageUpdater::DoWork_AddBindingOption", 1366);
            return false;
        }
    }
    return true;
}

BOOL AQ_StorageUpdater::BuildRentInfo(CGItem* pItem)
{
    char szSql[STORAGE_SQL_SIZE];

    if (AQ_FormatRentInfo(szSql, pItem))
    {
        BSAssertFail();
        return FALSE;
    }
    m_listRentQuery.push_back(std::string(szSql, strlen(szSql)));
    return m_listRentQuery.size() != 0;
}

bool AQ_StorageUpdater::DoWorkAddRentInfo()
{
    if (m_listRentQuery.size() != 1)
        BSAssertFail();
    return AQ_ExecRentInfo(m_listRentQuery.front(), "AQ_StorageUpdater::DoWork_AddRentInfo",
                           1449);
}

BOOL AQ_StorageUpdater::SetItemDBID(CGStorage* pStorage)
{
    if (m_listQuery.size() != 1)
        BSAssertFail();
    CGItem* pItem = GStorage_GetItem(pStorage, m_Update.m_bySlot);
    if (!pItem)
    {
        LogPrintf(0x2000000, "There are no Item to set DBID! SP operation[%d] sub operation[%d]",
                  m_Update.m_byOperation, m_Update.m_byMoveType);
        if (m_Update.m_pPC2)
        {
            CGObjPC* pOwner = m_Update.m_pPC2;
            const char* pszName = GObjPC_GetName(pOwner);
            DWORD dwRefID = GObjChar_GetRefID((CGObjChar*)pOwner);
            LogPrintf(0x2000001, "StorageOwner : RefID(%d), CharName(%s)", dwRefID, pszName);
        }
        if (m_Update.m_pPC)
        {
            // The 64-bit CharID is passed to a %d.
            LogPrintf(0x2000001, "QueryOwner CharID(%d)", GObjPC_GetCharID64(m_Update.m_pPC));
        }
        return FALSE;
    }
    if (!m_pItem)
    {
        LogPrintf(0x2000000, "Itemp Pointer is NULL for Integrity Check!!");
        return FALSE;
    }
    if (pItem != m_pItem)
    {
        LogPrintf(0x2000000, "There are different item to set Item DBID");
        return FALSE;
    }
    if (!m_nResult)
    {
        LogPrintf(0x2000000, "Setting Item DBID is 0!: %I64d", (__int64)0);
        return FALSE;
    }
    if (m_Update.m_byOperation == 42)
        return GItem_SetRentItemID(pItem, m_nResult) ? TRUE : FALSE;
    GItem_SetID64(pItem, m_nResult);
    GItem_SetSerial(pItem, m_nSerial);
    if (m_Update.m_byOperation == 34 && m_Update.m_nValue > 0 && m_nResult != m_Update.m_nValue)
        InstanceItem_SetBindingOptionsDBID(GItem_GetRecord(pItem), m_nResult);
    return TRUE;
}

bool AQ_StorageUpdater::OnComplete()
{
    if (m_nResult > 0)
    {
        CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
        CGObjChar* pOwner = Game_FindObjectByID(m_dwOwnerID);
        m_Update.m_pPC = pPC;
        m_Update.m_pPC2 = (CGObjPC*)pOwner;
        if (pOwner)
        {
            CGStorage* pStorage = NULL;
            switch (m_Update.m_byOperation)
            {
            case 0:
            case 16:
                if (m_Update.m_byMoveType == 2)
                    pStorage = GObjChar_GetStorage(pOwner, GOBJ_STORAGE_INVENTORY);
                break;
            case 6:
            case 14:
            case 17:
            case 21:
            case 28:
            case 34:
            case 42:
                pStorage = GObjChar_GetStorage(pOwner, GOBJ_STORAGE_INVENTORY);
                break;
            case 1:
            case 29:
                // Operation 29 (guild chest) also looks into the chest.
                if (m_Update.m_byMoveType == 2)
                {
                    if (!GObjChar_IsPC(pOwner))
                        BSAssertFail();
                    pStorage = GObjChar_GetStorage(pOwner, GOBJ_STORAGE_CHEST);
                }
                break;
            }
            if (pStorage && !SetItemDBID(pStorage))
            {
                // BUG(GS-261): the query owner is disconnected without a check that it exists.
                GObjPC_Disconnect(pPC, 4);
                if (GObjChar_IsPC(pOwner))
                    GObjPC_Disconnect((CGObjPC*)pOwner, 4);
            }
        }
        if (pPC && GObjPC_GetJID(pPC) == m_dwJID)
            GObjPC_OnCharDataLoaded(pPC, this, TRUE);
    }
    return true;
}

bool AQ_StorageUpdater::OnFail()
{
    if (HasItemResult())
        LogPrintf(0x2000000, "Storage Operation Failed!!! [OperationType: %d, ErrorCode: %I64d]",
                  m_Update.m_byOperation, m_nResult);
    else
        LogPrintf(0x2000000, "Storage Operation Failed!!! [OperationType: %d, ErrorCode: %d]",
                  m_Update.m_byOperation, (int)m_nResult);
    std::string strQuery;
    for (StringList::iterator it = m_listQuery.begin(); it != m_listQuery.end(); ++it)
    {
        strQuery.assign(*it, 0, std::string::npos);
        LogPrintf(0x1000000, "Query: %s", strQuery.c_str());
    }
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC && GObjChar_IsPC((CGObjChar*)pPC) && GObjPC_GetJID(pPC) == m_dwJID)
        GObjPC_OnCharDataLoaded(pPC, this, FALSE);
    return true;
}
