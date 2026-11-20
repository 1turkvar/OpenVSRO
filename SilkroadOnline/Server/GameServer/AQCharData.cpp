#include "GameServer/AQCharData.h"

#include "BSLib/Util/DateTimeUtil.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/ShardDB.h"
#include "ServerCommon/TableKeeper.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/Lobby.h"
#include "GameServer/WhisperManager.h"

#include <strsafe.h>

AQ_JOB_POOL(AQ_CharDataLoader);
AQ_JOB_POOL(AQ_CharDataSaver);

// The whisper manager of a player (CGObjPC + 0x1FC0).
static inline WMGR::CWhisperManager* GObjPC_GetWhisperManager(CGObjPC* pPC)
{
    return (WMGR::CWhisperManager*)((BYTE*)pPC + 0x1FC0);
}

// ---------------------------------------------------------------------------------------------
// AQ_CharDataLoader

AQ_CharDataLoader::AQ_CharDataLoader()
{
    m_dwJID = 0;
    m_dwCharID = 0;
    m_dw34 = 0;
    m_nType = AQ_TYPE_CHAR_DATA_LOADER;
}

AQ_CharDataLoader::~AQ_CharDataLoader()
{
    AQ_CharDataLoader::ReleaseId();
}

void AQ_CharDataLoader::ReleaseId()
{
    COverlapJob::ReleaseId();
    m_dwJID = 0;
    m_dwCharID = 0;
    m_dw34 = 0;
    m_dwShardID = 0;
    m_nTarget = CHAR_DATA_LOAD_NONE;
    m_Data.Release();
    MemoList_Release(&m_listMemo);
    BlockedWhispererList_Release(&m_listBlocked);
}

void AQ_CharDataLoader::Init(DWORD dwJID, DWORD dwCharID, int nTarget, DWORD dw34)
{
    if (!dwJID || !dwCharID)
        BSAssertFail();
    if (!m_Data.IsEmpty())
    {
        BSAssertFail();
        m_Data.Release();
    }
    InitOwner();
    m_dwJID = dwJID;
    m_dwCharID = dwCharID;
    m_nTarget = nTarget;
    m_dw34 = dw34;
    m_dwShardID = 0;
    MemoList_Release(&m_listMemo);
    BlockedWhispererList_Release(&m_listBlocked);
}

bool AQ_CharDataLoader::OnComplete()
{
    if (m_nTarget == CHAR_DATA_LOAD_CHAR)
    {
        if (!g_pLobby)
            BSAssertFail();
        g_pLobby->OnCharDataLoadingCompleted(this, TRUE);
        if (!m_listBlocked.size())
            return true;
        if (!g_pLobby)
            BSAssertFail();
        LobbyEntry* pEntry = g_pLobby->Find(m_dwJID);
        const char* pszError;
        int nLine;
        if (!pEntry)
        {
            pszError = "Blocked Whisperer Commit Failed! LobbyEntry is not exists!! (%d)";
            nLine = 1372;
        }
        else if (!pEntry->m_pPC)
        {
            pszError = "Blocked Whisperer Commit Failed! PC is not exists!! (%d)";
            nLine = 1380;
        }
        else
        {
            // Never NULL: the manager is a member of the player.
            WMGR::CWhisperManager* pMgr = GObjPC_GetWhisperManager(pEntry->m_pPC);
            if (pMgr)
            {
                for (CDBRecordList::iterator it = m_listBlocked.begin();
                     it != m_listBlocked.end(); ++it)
                {
                    CInstanceBlockedWhispererEntity* pRecord =
                        (CInstanceBlockedWhispererEntity*)*it;
                    if (pRecord)
                        pMgr->AddLoadedName(pRecord->TargetName);
                    else
                        BSAssertFail();
                }
                return true;
            }
            pszError = "Blocked Whisperer Commit Failed! Whipser manager not found!! (%d)";
            nLine = 1388;
        }
        LogPrintf(0x2000000, pszError, nLine);
        BSAssertFail();
        return true;
    }

    if (m_nTarget == CHAR_DATA_LOAD_MEMO)
    {
        if (!m_listMemo.size())
            return true;
        CMessenger_GS* pMessenger =
            Manager_D6A998_FindMessenger(GetSingleton_CMessengerMgr(), m_dwJID, 0);
        if (pMessenger && Messenger_TakeMemos(&m_listMemo, pMessenger))
        {
            Messenger_OnMemosLoaded(pMessenger);
            return true;
        }
        if (!g_pShardDB)
            BSAssertFail();
        CDBTable* pTable = g_pShardDB->GetTable(0x15);
        if (pTable)
            CDBObjectList_DetachAndClear(&m_listMemo, pTable);
        return true;
    }

    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjPC_OnCharDataLoaded(pPC, this, TRUE);
    return true;
}

bool AQ_CharDataLoader::OnFail()
{
    switch (m_nTarget)
    {
    case CHAR_DATA_LOAD_CHAR:
        LogPrintf(0x1000000, "Character Data Loading Failed[JID: %d, CharID: %d]", m_dwJID,
                  m_dwCharID);
        break;
    case CHAR_DATA_LOAD_CHEST:
        LogPrintf(0x1000000, "Chest Data Loading Failed[JID: %d, CharID: %d]", m_dwJID,
                  m_dwCharID);
        break;
    case CHAR_DATA_LOAD_COS:
        LogPrintf(0x1000000, "COS Data Loading Failed[JID: %d, CharID: %d]", m_dwJID,
                  m_dwCharID);
        break;
    case CHAR_DATA_LOAD_MEMO:
        LogPrintf(0x1000000, "Load Messenger Memo Loading Failed!! JID[%d] CHARID[%d]", m_dwJID,
                  m_dwCharID);
        break;
    case CHAR_DATA_LOAD_GUILD_CHEST:
        LogPrintf(0x1000000, "Guild Chest Data Loading Failed[JID: %d, CharID: %d, ShardID: %d]",
                  m_dwJID, m_dwCharID, m_dwShardID);
        break;
    default:
        BSAssertFail();
        break;
    }

    if (m_nTarget == CHAR_DATA_LOAD_CHAR)
    {
        if (!g_pLobby)
            BSAssertFail();
        g_pLobby->OnCharDataLoadingCompleted(this, FALSE);
    }
    else if (m_nTarget != CHAR_DATA_LOAD_MEMO)
    {
        CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
        if (pPC)
            GObjPC_OnCharDataLoaded(pPC, this, FALSE);
    }
    return true;
}

void AQ_CharDataLoader::OnPost()
{
    if (m_nTarget != CHAR_DATA_LOAD_CHEST)
        return;
    if (!m_dwJID)
        BSAssertFail();
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjChar_SetAsyncQueryPending((CGObjChar*)pPC, 1);
    else
        BSAssertFail();
}

void AQ_CharDataLoader::OnUnpost()
{
    if (m_nTarget != CHAR_DATA_LOAD_CHEST)
        return;
    if (!m_dwJID)
        BSAssertFail();
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (!pPC)
    {
        BSAssertFail();
        return;
    }
    if (GObjChar_IsPC((CGObjChar*)pPC) != 1 || GObjPC_GetJID(pPC) == m_dwJID)
        GObjChar_SetAsyncQueryPending((CGObjChar*)pPC, 0);
}

// ---------------------------------------------------------------------------------------------
// The load (AQ_CharDataLoader::Execute and its helpers)

namespace
{

// The SQL statement buffers of the load (0xC00 characters, StringCchPrintfA_wrap 0x425f70, a
// plain StringCchPrintfA).
enum { LOAD_SQL_SIZE = 0xC00 };

// What CharData_LoadStorage selects per storage kind (the two switches of sub_43D2C0; kind 3
// has none).
struct STORAGE_LOAD_DEF
{
    unsigned int    nSlotTable;     // the slot table of the storage
    const char*     pszSlot;        // its slots
    const char*     pszItem;        // the items (slot 4)
    const char*     pszBinding;     // their binding options (slot 0x33)
    const char*     pszRent;        // their rent infos (slot 0x34)
};

const STORAGE_LOAD_DEF s_aStorageLoad[] =
{
    // CHAR_STORAGE_INVENTORY
    {
        2,
        "SELECT SLOT FROM _INVENTORY WHERE CharID=%d AND ItemID<>0 ORDER BY Slot ASC",
        "SELECT IT.* FROM _Inventory INV JOIN _ITEMS IT ON INV.ItemID=IT.ID64 \t\t\t\t\t\t\t"
        "\t\t\t\t\t\t\t\tWHERE INV.CharID=%d AND INV.ItemID<>0 ORDER BY INV.Slot ASC",
        "SELECT BIND.* FROM _Inventory INV JOIN _ITEMS IT ON INV.ItemID=IT.ID64 JOIN _Binding"
        "OptionWithItem BIND ON IT.ID64=BIND.nItemDBID \t\t\t\t\t\t\t\t\t\t\t\t\t\t\t  WHERE "
        "INV.CharID=%d AND INV.ItemID<>0 ORDER BY INV.Slot ASC",
        "SELECT R.* FROM _Inventory INV JOIN _ITEMS IT ON INV.ItemID=IT.ID64 JOIN _RentItemIn"
        "fo R ON IT.ID64=R.nItemDBID \t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\tWHERE INV.CharID=%d AND "
        "INV.ItemID<>0 ORDER BY INV.Slot ASC",
    },
    // CHAR_STORAGE_CHEST
    {
        3,
        "SELECT SLOT FROM _CHEST WHERE UserJID=%d AND ItemID<>0 AND ItemID IS NOT NULL ORDER BY "
        "Slot ASC",
        "SELECT IT.* FROM _Chest C JOIN _ITEMS IT ON C.ItemID=IT.ID64 \t\t\t\t\t\t\t\t\t\t\t"
        "\t\t\t\tWHERE C.UserJID=%d AND C.ItemID IS NOT NULL AND C.ItemID<>0 ORDER BY C.Slot "
        "ASC",
        "SELECT BIND.* FROM _Chest C JOIN _ITEMS IT ON C.ItemID=IT.ID64 JOIN _BindingOptionWi"
        "thItem BIND ON IT.ID64=BIND.nItemDBID \t\t\t\t\t\t\t\t\t\t\t\t\t\t\t  WHERE C.UserJI"
        "D=%d AND C.ItemID IS NOT NULL AND C.ItemID<>0 ORDER BY C.Slot ASC",
        "SELECT R.* FROM _Chest C JOIN _ITEMS IT ON C.ItemID=IT.ID64 JOIN _RentItemInfo R ON "
        "IT.ID64=R.nItemDBID \t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\tWHERE C.UserJID=%d AND C.ItemID "
        "IS NOT NULL AND C.ItemID<>0 ORDER BY C.Slot ASC",
    },
    // CHAR_STORAGE_COS
    {
        8,
        "SELECT SLOT FROM _INVCOS WHERE COSID=%d AND ItemID<>0 AND ItemID IS NOT NULL ORDER BY "
        "Slot ASC",
        "SELECT IT.* FROM _InvCOS INV JOIN _ITEMS IT ON INV.ItemID=IT.ID64 \t\t\t\t\t\t\t\t\t"
        "\t\t\t\t\t\tWHERE INV.COSID=%d AND INV.ItemID IS NOT NULL AND INV.ItemID<>0 ORDER BY"
        " INV.Slot ASC",
        "SELECT BIND.* FROM _InvCOS INV JOIN _ITEMS IT ON INV.ItemID=IT.ID64 JOIN _BindingOpt"
        "ionWithItem BIND ON IT.ID64=BIND.nItemDBID \t\t\t\t\t\t\t\t\t\t\t\t\t\t\t  WHERE INV"
        ".COSID=%d AND INV.ItemID IS NOT NULL AND INV.ItemID<>0 ORDER BY INV.Slot ASC",
        "SELECT R.* FROM _InvCOS INV JOIN _ITEMS IT ON INV.ItemID=IT.ID64 JOIN _RentItemInfo "
        "R ON IT.ID64=R.nItemDBID \t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\tWHERE INV.COSID=%d AND INV."
        "ItemID IS NOT NULL AND INV.ItemID<>0 ORDER BY INV.Slot ASC",
    },
    // 3: none (the first switch asserts and fails)
    { 0, NULL, NULL, NULL, NULL },
    // CHAR_STORAGE_GUILD_CHEST
    {
        0x20,
        "SELECT SLOT FROM _GUILDCHEST WHERE GuildID=%d AND ItemID<>0 AND ItemID IS NOT NULL "
        "ORDER BY Slot ASC",
        "SELECT IT.* FROM _GuildChest C JOIN _ITEMS IT ON C.ItemID=IT.ID64 \t\t\t\t\t\t\t\t\t"
        "\t\t\t\t\t\tWHERE C.GuildID=%d AND C.ItemID IS NOT NULL AND C.ItemID<>0 ORDER BY C.S"
        "lot ASC",
        "SELECT BIND.* FROM _GuildChest C JOIN _ITEMS IT ON C.ItemID=IT.ID64 JOIN _BindingOpt"
        "ionWithItem BIND ON IT.ID64=BIND.nItemDBID \t\t\t\t\t\t\t\t\t\t\t\t\t\t\t  WHERE C.G"
        "uildID=%d AND C.ItemID IS NOT NULL AND C.ItemID<>0 ORDER BY C.Slot ASC",
        "SELECT R.* FROM _GuildChest C JOIN _ITEMS IT ON C.ItemID=IT.ID64 JOIN _RentItemInfo "
        "R ON IT.ID64=R.nItemDBID \t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\tWHERE C.GuildID=%d AND C.It"
        "emID IS NOT NULL AND C.ItemID<>0 ORDER BY C.Slot ASC",
    },
    // CHAR_STORAGE_AVATAR
    {
        0x2E,
        "SELECT SLOT FROM _INVENTORYFORAVATAR WHERE CharID=%d AND ItemID>0 ORDER BY Slot ASC",
        "SELECT IT.* FROM _InventoryForAvatar INV_AVA JOIN _ITEMS IT ON INV_AVA.ItemID=IT.ID6"
        "4 \t\t\t\t\t\t\t\t\t\t\t\t\t\t\tWHERE INV_AVA.CharID=%d AND INV_AVA.ItemID>0 ORDER B"
        "Y INV_AVA.Slot ASC",
        // BUG(GS-180): the binding option select of the avatar inventory selects the item
        // columns (IT.*) instead of the binding option columns (BIND.*).
        "SELECT IT.* FROM _InventoryForAvatar INV_AVA JOIN _ITEMS IT ON INV_AVA.ItemID=IT.ID6"
        "4 JOIN _BindingOptionWithItem BIND ON IT.ID64=BIND.nItemDBID \t\t\t\t\t\t\t\t\t\t\t"
        "\t\t\t\t  WHERE INV_AVA.CharID=%d AND INV_AVA.ItemID>0 ORDER BY INV_AVA.Slot ASC",
        "SELECT R.* FROM _InventoryForAvatar INV_AVA JOIN _ITEMS IT ON INV_AVA.ItemID=IT.ID64"
        " JOIN _RentItemInfo R ON IT.ID64=R.nItemDBID \t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\tWHERE I"
        "NV_AVA.CharID=%d AND INV_AVA.ItemID>0 ORDER BY INV_AVA.Slot ASC",
    },
};

// A select of pszSql into pList (sub_972700, connection 1). On failure the records already in
// pList go back to pTable.
bool SelectIntoOrRelease(CDBTable* pTable, const char* pszSql, CDBRecordList* pList)
{
    std::string strQuery(pszSql);
    if (pTable->SelectCustom(strQuery, 1, pList, 0))
        return true;
    if (pList->size())
        CDBObjectList_DetachAndClear(pList, pTable);
    return false;
}

// The single record of a select (asserts when there are more); the list is emptied.
CDBRecord* TakeSingleRecord(CDBRecordList& list)
{
    if (list.size() != 1)
        BSAssertFail();
    CDBRecord* pRecord = list.front();
    list.clear();
    return pRecord;
}

} // namespace

BOOL CharData_LoadStorage(int nKind, CharData* pData, DWORD dwStorageID)
{
    char szProc[LOAD_SQL_SIZE];
    char szSql[LOAD_SQL_SIZE];
    char szBindingSql[LOAD_SQL_SIZE];
    char szRentSql[LOAD_SQL_SIZE];

    InterlockedIncrement(&g_lQueryCount);
    std::string strNow;
    TIMESTAMP_STRUCT tsNow;
    GM_GetLocalTimestamp(&tsNow);
    GM_FormatTimestamp(&strNow, &tsNow);
    if (StringCchPrintfA(szProc, LOAD_SQL_SIZE,
                         "{?=CALL _DelExpiredRentItemInStorage (%d, %d,'%s')}", nKind,
                         dwStorageID, strNow.c_str()))
    {
        BSAssertFail();
        return FALSE;
    }

    __int64 nReturn = 0;
    int nResult = CDatabase::ExecDirectWithReturnValue(GetSingleton_CShardDB()->GetSession(), 1,
                                                       szProc, 3, &nReturn);
    if ((nResult & ~1) != 0 && nResult != SQL_NO_DATA)
    {
        BSAssertFail();
        LogPrintf(0x2000001,
                  "CALL _DelExpiredRentItemInStorage failed!! StorageType[%d],StorageID[%d]",
                  nKind, dwStorageID);
        return FALSE;
    }

    int nProcResult = (int)nReturn;
    if (nProcResult < 0)
    {
        const char* pszError;
        if (nProcResult == -3)
            pszError = "_DelExpiredRentItemInStorage::Item delete Failed! "
                       "StorageType[%d],StorageID[%d]";
        else if (nProcResult == -2)
            pszError = "_DelExpiredRentItemInStorage::Unknown Storage Type!! "
                       "StorageType[%d],StorageID[%d]";
        else if (nProcResult == -1)
            pszError = "_DelExpiredRentItemInStorage::Storage Update Failed!! "
                       "StorageType[%d],StorageID[%d]";
        else
            pszError = "_DelExpiredRentItemInStorage failed!! StorageType[%d],StorageID[%d]";
        BSAssertFail();
        LogPrintf(0x2000001, pszError, nKind, dwStorageID);
        return FALSE;
    }

    if ((unsigned int)nKind > CHAR_STORAGE_AVATAR || !s_aStorageLoad[nKind].pszSlot)
    {
        BSAssertFail();
        return FALSE;
    }
    const STORAGE_LOAD_DEF& def = s_aStorageLoad[nKind];

    CDBRecordList listSlot;
    CDBTable* pSlotTable = GetSingleton_CShardDB()->GetTable(def.nSlotTable);
    // The results of this format and of the slot select are not checked.
    StringCchPrintfA(szSql, LOAD_SQL_SIZE, def.pszSlot, dwStorageID);
    InterlockedIncrement(&g_lQueryCount);
    {
        std::string strQuery(szSql);
        pSlotTable->SelectCustom(strQuery, 1, &listSlot, 0);
    }
    if (!listSlot.size())
        return TRUE;

    InterlockedIncrement(&g_lQueryCount);
    CharData_SetItemSlots(nKind == CHAR_STORAGE_AVATAR, pData, &listSlot);
    CDBObjectList_DetachAndClear(&listSlot, pSlotTable);
    CDBTable* pItemTable = GetSingleton_CShardDB()->GetTable(4);
    CDBTable* pBindingTable = GetSingleton_CShardDB()->GetTable(0x33);
    CDBTable* pRentTable = GetSingleton_CShardDB()->GetTable(0x34);
    if (StringCchPrintfA(szSql, LOAD_SQL_SIZE, def.pszItem, dwStorageID) ||
        StringCchPrintfA(szBindingSql, LOAD_SQL_SIZE, def.pszBinding, dwStorageID) ||
        StringCchPrintfA(szRentSql, LOAD_SQL_SIZE, def.pszRent, dwStorageID))
    {
        BSAssertFail();
        return FALSE;
    }

    CDBRecordList* pItemList =
        nKind == CHAR_STORAGE_AVATAR ? &pData->m_listAvatarItem : &pData->m_listItem;
    if (!SelectIntoOrRelease(pItemTable, szSql, pItemList))
        return FALSE;
    if (!SelectIntoOrRelease(pBindingTable, szBindingSql, &pData->m_listBindingOption))
        return FALSE;
    if (!SelectIntoOrRelease(pRentTable, szRentSql, &pData->m_listRentItemInfo))
        return FALSE;
    return TRUE;
}

bool CharData_LoadTimedJobForPet(CDBRecordList* pList, DWORD dwCOSID, int nConn)
{
    char szClause[LOAD_SQL_SIZE];

    InterlockedIncrement(&g_lQueryCount);
    CDBTable* pTable = GetSingleton_CShardDB()->GetTable(0x12);
    if (StringCchPrintfA(szClause, LOAD_SQL_SIZE, "WHERE CharID = %d", dwCOSID))
    {
        LogPrintf(0x2000000,
                  "LOADTARGET_CHARDATA_N_INVENTORY_OF_LOADTIMEDJOB_FORPET  Failed (%d)", 1554);
        BSAssertFail();
        return false;
    }
    if (pTable->SelectWhere(szClause, nConn, pList, 0))
        return true;
    CDBObjectList_DetachAndClear(pList, pTable);
    LogPrintf(0x2000000, "LOADTARGET_CHARDATA_N_INVENTORY_OF_LOADTIMEDJOB_FORPET Failed (%d)",
              1562);
    return false;
}

BOOL DB_Select_INVENTORYFORLINKEDSTORAGE(__int64 nLinkedItemID, PCDATA_ITEM_ENTRY* pEntry)
{
    char szSql[LOAD_SQL_SIZE] = { 0 };
    CDBRecordList listSlot;

    CDBTable* pSlotTable = GetSingleton_CShardDB()->GetTable(0x30);
    // The results of this format and of the slot select are not checked.
    StringCchPrintfA(szSql, LOAD_SQL_SIZE,
                     "SELECT SLOT FROM _INVENTORYFORLINKEDSTORAGE WHERE LinkedItemID = %I64d AND "
                     "ItemID <> 0 AND ItemID IS NOT NULL ORDER BY SLOT ASC",
                     nLinkedItemID);
    InterlockedIncrement(&g_lQueryCount);
    std::string strQuery(szSql);
    pSlotTable->SelectCustom(strQuery, 1, &listSlot, 0);
    if (!listSlot.size())
        return TRUE;

    InterlockedIncrement(&g_lQueryCount);
    ItemEntry_SetSlots(pEntry, &listSlot);
    CDBObjectList_DetachAndClear(&listSlot, pSlotTable);
    CDBTable* pItemTable = GetSingleton_CShardDB()->GetTable(4);
    if (StringCchPrintfA(szSql, LOAD_SQL_SIZE,
                         "SELECT IT.* FROM _INVENTORYFORLINKEDSTORAGE INV JOIN _ITEMS IT ON INV.It"
                         "emID=IT.ID64 \t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t   WHERE INV.LinkedItemID=%I6"
                         "4d AND INV.ItemID<>0 AND INV.ItemID IS NOT NULL ORDER BY INV.Slot ASC",
                         nLinkedItemID))
    {
        BSAssertFail();
        return FALSE;
    }
    return SelectIntoOrRelease(pItemTable, szSql, &pEntry->listItem) ? TRUE : FALSE;
}

BOOL DB_Select_CharCollectionBook(PCData* pData, DWORD dwCharID)
{
    char szSql[LOAD_SQL_SIZE];

    CDBTable* pTable = GetSingleton_CShardDB()->GetTable(0x37);
    if (!pTable)
    {
        LogPrintf(0x2000000, "LOADTARGET INSTANCE_COLLECTION_BOOK fail (%d)", 2077);
        return FALSE;
    }
    // The result of this format is not checked.
    StringCchPrintfA(szSql, LOAD_SQL_SIZE, "SELECT * FROM _CharCollectionBook WHERE CharID = %d ",
                     dwCharID);
    std::string strQuery(szSql);
    if (pTable->SelectCustom(strQuery, 1, &pData->m_listCollectionBook, 0))
        return TRUE;
    LogPrintf(0x2000000, "LOADTARGET INSTANCE_COLLECTION_BOOK fail (%d)", 2086);
    return FALSE;
}

bool AQ_CharDataLoader::LoadCOS(CDBRecordList* pCOSList, BOOL bLoadInventory)
{
    char szClause[LOAD_SQL_SIZE];

    CDBTable* pCOSTable = GetSingleton_CShardDB()->GetTable(7);
    if (!pCOSTable)
    {
        BSAssertFail();
        return false;
    }

    CDBRecordList listCOS;
    if (pCOSList)
        listCOS = *pCOSList;

    // The COS of the summon items and the linked storage of the magic cubes.
    for (CDBRecordList::iterator it = m_Data.m_listItem.begin(); it != m_Data.m_listItem.end();
         ++it)
    {
        CInstanceItem* pItem = (CInstanceItem*)*it;
        pItem->ResolveRefObj();
        RefObjCommonRow* pRefObj = pItem->m_pRefObj;
        if (!pRefObj)
            BSAssertFail();

        if (RefTypeID_Is(pRefObj->TypeID, 0, 3, 2, 1) && pItem->Data)
        {
            if (StringCchPrintfA(szClause, LOAD_SQL_SIZE, "WHERE ID = %d", pItem->Data))
            {
                BSAssertFail();
                return false;
            }
            CDBRecordList listRow;
            InterlockedIncrement(&g_lQueryCount);
            if (!pCOSTable->SelectWhere(szClause, 1, &listRow, 0))
            {
                BSAssertFail();
                CDBObjectList_DetachAndClear(&listCOS, pCOSTable);
                CDBObjectList_DetachAndClear(&listRow, pCOSTable);
                return false;
            }
            if (listRow.size() != 1)
                BSAssertFail();
            if (!listRow.size())
            {
                CDBObjectList_DetachAndClear(&listCOS, pCOSTable);
                return false;
            }
            listCOS.push_back(listRow.front());
        }

        if (RefTypeID_Is(pRefObj->TypeID, 0, 3, 2, 3, 1))
        {
            PCDATA_ITEM_ENTRY entry;
            __int64 nID64 = pItem->ID64;
            if (pItem->Data == 0xFF)
            {
                if (!DB_Select_INVENTORYFORLINKEDSTORAGE(nID64, &entry))
                {
                    // BUG(GS-181): the COS records collected so far do not go back to their
                    // table.
                    LogPrintf(0x2000000,
                              "LOADTARGET_CHARDATA_N_INVENTORY(MagicCubeStorage) Failed (%d)",
                              1656);
                    return false;
                }
                m_Data.m_mapItemEntry.insert(PCData::ItemEntryMap::value_type(nID64, entry));
            }
        }
    }

    // One CharData per COS.
    WORD wCount = (WORD)listCOS.size();
    if (wCount)
    {
        m_Data.m_vecCharData.resize(wCount);
        CDBRecordList::iterator it = listCOS.begin();
        for (WORD i = 0; i < wCount; ++i, ++it)
        {
            CInstanceCOS* pCOS = (CInstanceCOS*)*it;
            pCOS->ResolveRefObj();
            CharData& data = m_Data.m_vecCharData.at(i);
            data.m_pRecord = pCOS;
            if (bLoadInventory)
            {
                RefObjChar* pRefChar = (RefObjChar*)pCOS->m_pRefObj;
                if (!pRefChar)
                    BSAssertFail();
                if (pRefChar->InventorySize > 0 && (pCOS->State & 2) && (pCOS->State & 1) &&
                    !CharData_LoadStorage(CHAR_STORAGE_COS, &data, pCOS->ID))
                {
                    // BUG(GS-182): the COS records go back to their table although the
                    // entries of m_vecCharData still hold them.
                    BSAssertFail();
                    CDBObjectList_DetachAndClear(&listCOS, pCOSTable);
                    LogPrintf(0x2000000, "LOADTARGET_CHARDATA_N_INVENTORY Failed (%d)", 1708);
                    return false;
                }
            }
            if (!CharData_LoadTimedJobForPet(&m_Data.m_vecCharData.at(i).m_listTimedJob, pCOS->ID, 1))
            {
                // BUG(GS-182): as above.
                CDBObjectList_DetachAndClear(&listCOS, pCOSTable);
                LogPrintf(0x2000000, "LOADTARGET_CHARDATA_N_INVENTORY Failed (%d)", 1717);
                return false;
            }
        }
    }
    return true;
}

bool AQ_CharDataLoader::Execute()
{
    char szSql[LOAD_SQL_SIZE];

    if (!m_dwCharID)
        return false;
    if (m_nTarget == CHAR_DATA_LOAD_NONE)
        BSAssertFail();

    switch (m_nTarget)
    {
    case CHAR_DATA_LOAD_CHAR:
        {
            InterlockedIncrement(&g_lQueryCount);
            CDBRecordList listRow;
            const char* pszError = "LOADTARGET_CHARDATA_N_INVENTORY Failed (%d)";
            int nLine;
            CDBTable* pTable;

            // The character (slot 1).
            if (!GetSingleton_CShardDB()->GetTable(1)->SelectByKey(1, &listRow, 0, 1,
                                                                    m_dwCharID) ||
                !listRow.size())
            {
                LogPrintf(0x2000000, pszError, 679);
                return false;
            }
            m_Data.m_pRecord = TakeSingleRecord(listRow);

            // The inventory and the avatar inventory.
            if (!CharData_LoadStorage(CHAR_STORAGE_INVENTORY, &m_Data, m_dwCharID))
            {
                LogPrintf(0x2000000, "LOADTARGET_CHARDATA_N_INVENTORY(PC Inventory) Failed (%d)",
                          693);
                return false;
            }
            if (!CharData_LoadStorage(CHAR_STORAGE_AVATAR, &m_Data, m_dwCharID))
            {
                LogPrintf(0x2000000,
                          "LOADTARGET_CHARDATA_N_INVENTORY(Avatar Inventory) Failed (%d)", 702);
                return false;
            }

            // The COS of the character, then the COS of the summon items.
            InterlockedIncrement(&g_lQueryCount);
            pTable = GetSingleton_CShardDB()->GetTable(7);
            if (!pTable)
            {
                BSAssertFail();
                LogPrintf(0x2000000, pszError, 736);
                return false;
            }
            // The result of this format is not checked.
            StringCchPrintfA(szSql, LOAD_SQL_SIZE,
                             "SELECT * FROM _CHARCOS WHERE OWNERCHARID = %d ORDER BY ID DESC",
                             m_dwCharID);
            {
                std::string strQuery(szSql);
                CDBRecordList listCOS;
                if (!pTable->SelectCustom(strQuery, 1, &listCOS, 0))
                {
                    CDBObjectList_DetachAndClear(&listCOS, pTable);
                    LogPrintf(0x2000000, pszError, 752);
                    return false;
                }
                if (!LoadCOS(&listCOS, TRUE))
                    return false;
            }

            // The skills (5), the masteries (6), the quests (0x0A) and the timed jobs (0x11):
            // the results of the selects are not checked.
            InterlockedIncrement(&g_lQueryCount);
            pTable = GetSingleton_CShardDB()->GetTable(5);
            if (StringCchPrintfA(szSql, LOAD_SQL_SIZE, "WHERE CharID = %d", m_dwCharID))
            {
                nLine = 772;
                goto LFailAssert;
            }
            pTable->SelectWhere(szSql, 1, &m_Data.m_listSkill, 0);

            InterlockedIncrement(&g_lQueryCount);
            pTable = GetSingleton_CShardDB()->GetTable(6);
            if (StringCchPrintfA(szSql, LOAD_SQL_SIZE, "WHERE CharID = %d", m_dwCharID))
            {
                nLine = 782;
                goto LFailAssert;
            }
            pTable->SelectWhere(szSql, 1, &m_Data.m_listSkillMastery, 0);

            InterlockedIncrement(&g_lQueryCount);
            pTable = GetSingleton_CShardDB()->GetTable(0x0A);
            if (StringCchPrintfA(szSql, LOAD_SQL_SIZE, "WHERE CharID = %d", m_dwCharID))
            {
                nLine = 795;
                goto LFailAssert;
            }
            pTable->SelectWhere(szSql, 1, &m_Data.m_listQuest, 0);

            InterlockedIncrement(&g_lQueryCount);
            pTable = GetSingleton_CShardDB()->GetTable(0x11);
            if (StringCchPrintfA(szSql, LOAD_SQL_SIZE, "WHERE CharID = %d OR JID = %d",
                                 m_dwCharID, m_dwJID))
            {
                nLine = 834;
                goto LFailAssert;
            }
            pTable->SelectWhere(szSql, 1, &m_Data.m_listTimedJob, 0);

            // The static avatar (0x13) must not be empty.
            InterlockedIncrement(&g_lQueryCount);
            pTable = GetSingleton_CShardDB()->GetTable(0x13);
            if (StringCchPrintfA(szSql, LOAD_SQL_SIZE, "WHERE CharID = %d", m_dwCharID))
            {
                nLine = 848;
                goto LFailAssert;
            }
            if (!pTable->SelectWhere(szSql, 1, &m_Data.m_listStaticAvatar, 0) ||
                !m_Data.m_listStaticAvatar.size())
            {
                LogPrintf(0x2000000, "LOADTARGET_STATICAVARTARS Failed (CharID:%d)", m_dwCharID);
                return false;
            }

            // The game world data (0x1A).
            InterlockedIncrement(&g_lQueryCount);
            pTable = GetSingleton_CShardDB()->GetTable(0x1A);
            if (!pTable ||
                StringCchPrintfA(szSql, LOAD_SQL_SIZE, "WHERE CharID = %d", m_dwCharID))
            {
                nLine = 866;
                goto LFailAssert;
            }
            pTable->SelectWhere(szSql, 1, &m_Data.m_listGameWorldData, 0);

            // The trijob record (0x1F).
            InterlockedIncrement(&g_lQueryCount);
            pTable = GetSingleton_CShardDB()->GetTable(0x1F);
            if (!pTable ||
                StringCchPrintfA(szSql, LOAD_SQL_SIZE, "WHERE CharID = %d", m_dwCharID))
            {
                nLine = 881;
                goto LFailAssert;
            }
            if (!pTable->SelectWhere(szSql, 1, &listRow, 0) || !listRow.size())
            {
                LogPrintf(0x2000000, pszError, 889);
                return false;
            }
            m_Data.m_pTrijob = TakeSingleRecord(listRow);

            // The client configuration (0x21) and the blocked whisperers (0x24).
            InterlockedIncrement(&g_lQueryCount);
            pTable = GetSingleton_CShardDB()->GetTable(0x21);
            if (!pTable || StringCchPrintfA(szSql, LOAD_SQL_SIZE,
                                            "WHERE CharID = %d ORDER BY ConfigType, SlotSeq",
                                            m_dwCharID))
            {
                nLine = 906;
                goto LFailAssert;
            }
            pTable->SelectWhere(szSql, 1, &m_Data.m_listClientConfig, 0);

            InterlockedIncrement(&g_lQueryCount);
            pTable = GetSingleton_CShardDB()->GetTable(0x24);
            if (!pTable ||
                StringCchPrintfA(szSql, LOAD_SQL_SIZE, "WHERE OwnerID = %d", m_dwCharID))
            {
                nLine = 945;
                goto LFailAssert;
            }
            pTable->SelectWhere(szSql, 1, &m_listBlocked, 0);

            // The safe trade record (0x31) of a trijob record whose BYTE +0x1C is 1.
            if (m_Data.m_pTrijob && *((BYTE*)m_Data.m_pTrijob + 0x1C) == 1)
            {
                pszError = "LOADTARGET_CHARDATA_N_INVENTORY Failed SafeTrade (%d)";
                InterlockedIncrement(&g_lQueryCount);
                pTable = GetSingleton_CShardDB()->GetTable(0x31);
                if (!pTable ||
                    StringCchPrintfA(szSql, LOAD_SQL_SIZE, "WHERE CharID = %d", m_dwCharID))
                {
                    nLine = 978;
                    goto LFailAssert;
                }
                if (!pTable->SelectWhere(szSql, 1, &listRow, 0) || !listRow.size())
                {
                    nLine = 986;
                    goto LFailAssert;
                }
                m_Data.m_pSafeTrade = TakeSingleRecord(listRow);
            }
            else
            {
                m_Data.m_pSafeTrade = NULL;
            }

            // The chest information of the account (0x2F by JID).
            InterlockedIncrement(&g_lQueryCount);
            if (!GetSingleton_CShardDB()->GetTable(0x2F)->SelectByKey(1, &listRow, 0, 1,
                                                                       m_dwJID) ||
                !listRow.size())
            {
                LogPrintf(0x2000000, "LOADTARGET_CHEST Failed (%d)", 1012);
                LogPrintf(0x2000000, "failed to load user's chest size [UserJID: %d]", m_dwJID);
                return false;
            }
            m_Data.m_pChestInfo = TakeSingleRecord(listRow);

            // The result of the collection book load is not checked.
            DB_Select_CharCollectionBook(&m_Data, m_dwCharID);
            return true;

        LFailAssert:
            LogPrintf(0x2000000, pszError, nLine);
            BSAssertFail();
            return false;
        }

    case CHAR_DATA_LOAD_CHEST:
        {
            InterlockedIncrement(&g_lQueryCount);
            __int64 nGold = 0;
            if (StringCchPrintfA(szSql, LOAD_SQL_SIZE, "{CALL _GET_USER_GOLD (%d, ?)}", m_dwJID))
                break;
            int nResult = CDatabase::ExecDirectWithReturnValue(
                GetSingleton_CShardDB()->GetSession(), 1, szSql, 5, &nGold);
            if ((nResult & ~1) != 0)
            {
                LogPrintf(0x2000000, "DB Query Error(%d): %s", nResult, szSql);
                return false;
            }
            m_Data.m_dwGoldLow = (DWORD)nGold;
            m_Data.m_dwGoldHigh = (DWORD)(nGold >> 32);
            if (!CharData_LoadStorage(CHAR_STORAGE_CHEST, &m_Data, m_dwJID))
                return false;
            return LoadCOS(NULL, FALSE);
        }

    case CHAR_DATA_LOAD_COS:
        BSAssertFail();
        return true;

    case CHAR_DATA_LOAD_MEMO:
        {
            if (StringCchPrintfA(szSql, LOAD_SQL_SIZE, "WHERE CharID = %d", m_dwCharID))
                break;
            CDBTable* pTable = GetSingleton_CShardDB()->GetTable(0x15);
            if (!pTable)
                break;
            MemoList_Release(&m_listMemo);
            InterlockedIncrement(&g_lQueryCount);
            if (pTable->SelectWhere(szSql, 1, &m_listMemo, 0))
                return true;
            CDBObjectList_DetachAndClear(&m_listMemo, pTable);
            break;
        }

    case CHAR_DATA_LOAD_GUILD_CHEST:
        {
            InterlockedIncrement(&g_lQueryCount);
            CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
            if (!pPC)
                return false;
            DWORD dwGuildID = GObjPC_GetGuildID(pPC);
            __int64 nGold = 0;
            if (StringCchPrintfA(szSql, LOAD_SQL_SIZE, "{CALL _GET_GUILD_GOLD (%d, ?)}",
                                 dwGuildID))
                break;
            int nResult = CDatabase::ExecDirectWithReturnValue(
                GetSingleton_CShardDB()->GetSession(), 1, szSql, 5, &nGold);
            if ((nResult & ~1) != 0)
            {
                LogPrintf(0x2000000, "DB Query Error(%d): %s", nResult, szSql);
                return false;
            }
            m_Data.m_dwGoldLow = (DWORD)nGold;
            m_Data.m_dwGoldHigh = (DWORD)(nGold >> 32);
            if (!CharData_LoadStorage(CHAR_STORAGE_GUILD_CHEST, &m_Data, dwGuildID))
                return false;
            return LoadCOS(NULL, FALSE);
        }

    default:
        BSAssertFail();
        LogPrintf(0x2000001, "Unknow CharData Load target!! TARGET[%d]", m_nTarget);
        return false;
    }

    // The format, table and select failures of the chest, memo and guild chest loads.
    BSAssertFail();
    return false;
}

// ---------------------------------------------------------------------------------------------
// AQ_CharDataSaver

AQ_CharDataSaver::AQ_CharDataSaver()
{
    m_nType = AQ_TYPE_CHAR_DATA_SAVER;
}

AQ_CharDataSaver::~AQ_CharDataSaver()
{
    AQ_CharDataSaver::ReleaseId();
}

void AQ_CharDataSaver::ReleaseId()
{
    COverlapJob::ReleaseId();
    m_dwJID = 0;
    m_nNotifyPC = -1;
}

BOOL AQ_CharDataSaver::Init(CGObjPC* pPC, int nArg1, int nArg2)
{
    InitOwner();
    m_nSaved = 0;
    m_listQuery.clear();
    m_nNotifyPC = GObjPC_IsSaveReportedToPC(pPC) ? 1 : 0;
    m_dwJID = GObjPC_GetJID(pPC);
    GObjPC_BuildSaveQueries(pPC, &m_listQuery, nArg1, nArg2);
    return (BOOL)m_listQuery.size();
}

bool AQ_CharDataSaver::Execute()
{
    m_nSaved = 0;
    for (StringList::iterator it = m_listQuery.begin(); it != m_listQuery.end(); ++it)
    {
        if (!it->size())
        {
            BSAssertFail();
            continue;
        }
        InterlockedIncrement(&g_lQueryCount);
        if (!g_pShardDB)
            BSAssertFail();
        int nResult = CDatabase::ExecDirectWithReturnValue(g_pShardDB->GetSession(), 0,
                                                           it->c_str(), 0, NULL);
        if ((nResult & ~1) != 0)
            LogPrintf(0x2000000, "AQ_CharDataSaver::DB Query Error(%d): %s", nResult,
                      it->c_str());
        else
            ++m_nSaved;
    }
    return true;
}

void AQ_CharDataSaver::Report(BOOL bSucceeded)
{
    if (m_nNotifyPC == -1 || !m_dwJID)
        BSAssertFail();
    if (!m_nNotifyPC)
    {
        if (!g_pLobby)
            BSAssertFail();
        g_pLobby->OnCharDataSaved(m_dwJID, bSucceeded);
        return;
    }
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjPC_OnCharDataLoaded(pPC, this, bSucceeded);
}

bool AQ_CharDataSaver::OnComplete()
{
    Report(TRUE);
    return true;
}

bool AQ_CharDataSaver::OnFail()
{
    Report(FALSE);
    return true;
}

// ---------------------------------------------------------------------------------------------
// The slot lists

namespace
{

// The body of sub_44A9D0 and sub_44A830.
void CopySlots(CDBRecordList* pSlots, std::vector<DWORD>* pVector)
{
    pVector->resize(pSlots->size(), 0);
    size_t i = 0;
    for (CDBRecordList::iterator it = pSlots->begin(); it != pSlots->end(); ++it, ++i)
        pVector->at(i) = static_cast<CInstanceSlot*>(*it)->GetSlot();
}

} // namespace

void SlotList_ToVector(CDBRecordList* pSlots, CharData::ValueVector* pVector)
{
    CopySlots(pSlots, pVector);
}

void CharData_SetItemSlots(int bAvatar, CharData* pData, CDBRecordList* pSlots)
{
    if (bAvatar == 0)
        SlotList_ToVector(pSlots, &pData->m_vecInventorySlot);
    else if (bAvatar == 1)
        SlotList_ToVector(pSlots, &pData->m_vecAvatarSlot);
    else
        BSAssertFail();
}

void ItemEntry_SetSlots(PCDATA_ITEM_ENTRY* pEntry, CDBRecordList* pSlots)
{
    CopySlots(pSlots, &pEntry->vecValue);
}

// ---------------------------------------------------------------------------------------------
// AQ_CharDataSaver slots 9 and 10

void AQ_CharDataSaver::OnPost()
{
    if (!m_dwJID)
        BSAssertFail();
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjChar_SetAsyncQueryPending((CGObjChar*)pPC, 1);
}

void AQ_CharDataSaver::OnUnpost()
{
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC && GObjChar_IsPC((CGObjChar*)pPC) && GObjPC_GetJID(pPC) == m_dwJID)
        GObjChar_SetAsyncQueryPending((CGObjChar*)pPC, 0);
}
