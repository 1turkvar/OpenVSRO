// The answers of the asynchronous queries of a player: CGObjPC::vf373 hands a finished job to
// sub_4E73D0 (CGObjPC::_AsyncQuerySucceeded) or sub_4E9110 (failed), by the type of the job.
// Also the storage update answer 0xB034 (sub_4E9480), the currencies of its price block
// (sub_4E9AE0) and the equipment moves of an update (sub_4E9C40).

#include "SR_GameServer/GObjPC_Query.h"

#include <new>
#include <stdio.h>
#include <string.h>
#include <strsafe.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "BSNet/NetEngineLog.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/RefDataShop.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/ShardDB.h"
#include "ServerCommon/TableKeeper.h"
#include "ServerCommon/TrainingCampCommon.h"
#include "ServerFramework/ServerDataExtern.h"
#include "SR_GameServer/AQAvatarSpecial.h"
#include "SR_GameServer/AsyncQuery_CharDataLoader.h"
#include "SR_GameServer/AsyncQuery_CollectionBook.h"
#include "SR_GameServer/AsyncQuery_GDBSelector.h"
#include "SR_GameServer/AsyncQuery.h"
#include "SR_GameServer/AsyncQuery_ItemQuotation.h"
#include "SR_GameServer/AQItemXChanger.h"
#include "SR_GameServer/AsyncQuery_MutatedItem.h"
#include "SR_GameServer/AsyncQuery_QuestDataManager.h"
#include "SR_GameServer/AsyncQuery_Storage.h"
#include "SR_GameServer/AQStorageUpdater.h"
#include "SR_GameServer/AsyncQuery_TimedJob.h"
#include "SR_GameServer/AsyncQuery_Trijob.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/PCClientConfig.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameItem.h"
#include "SR_GameServer/GameNet.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/FleaMarket.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GItemExpendable.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/TJ_CompositeItemKeeperForPet.h"
#include "SR_GameServer/GObjNPCNPC.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPC_Basic.h"
#include "SR_GameServer/GObjPC_Death.h"
#include "SR_GameServer/GObjPC_Calls.h"
#include "SR_GameServer/GObjPC_Exp.h"
#include "SR_GameServer/GObjPC_StorageMsg.h"    // Msg_WriteStorageUpdate
#include "SR_GameServer/GObjPC_Token.h"         // GObjPC_ReleaseTokens
#include "SR_GameServer/GObjPCTokenMap.h"         // InstanceItem_CopyColumns
#include "SR_GameServer/GStorage.h"
#include "SR_GameServer/GStorageOP.h"
#include "SR_GameServer/LogBuilder.h"
#include "SR_GameServer/MsgStream.h"
#include "SR_GameServer/OpenMarketAgent.h"
#include "SR_GameServer/StorageUpdate.h"
#include "SR_GameServer/WhisperManager.h"

namespace
{

const char s_szGObjPCFile[] =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\GObjPC.cpp";
const char s_szAsyncQuerySucceeded[] = "CGObjPC::_AsyncQuerySucceeded";

// What a handler of sub_4E73D0 leaves to its end: the job's slot 10 (OnUnpost), the error log
// and the disconnection, or nothing (a few paths return at once).
enum QUERY_RESULT
{
    QUERY_DONE,
    QUERY_FAILED,
    QUERY_RETURN,
};

// The inventory slots below 13 are the equipment, from 0x70 on the other storages.
const BYTE INVENTORY_EQUIP_SLOTS = 13;
const BYTE INVENTORY_SLOT_LIMIT = 0x70;

// The bag slot of a storage update that means the gold (0xFE).
const BYTE STORAGE_SLOT_GOLD = 0xFE;

// The result codes of _STRG_ADD_PACKAGEITEM the package item job keeps (+0x68).
const __int64 PACKAGE_RESULT_OUT_OF_STOCK = 6351;
const __int64 PACKAGE_RESULT_6352 = 6352;
const DWORD PACKAGE_RESULT_80010002 = 0x80010002;
const DWORD PACKAGE_RESULT_80010003 = 0x80010003;

// The parameters of the kill experience (CParamKeeper IDs).
const WORD PARAM_EXP_BONUS = 0x100;
const WORD PARAM_SP_BONUS = 0x102;
const WORD PARAM_EXP_BONUS2 = 0xBA;
const WORD PARAM_SP_BONUS2 = 0xCA;
const WORD PARAM_PREMIUM_SP = 0xC2;

// The shared stream 0xCD3A80 attached to a packet (sub_42C8F0 on it).
CMsgStream& AttachPCDataStream(CMsg* pMsg)
{
    CMsgStream& stream = static_cast<CMsgStream&>(g_PCDataStream);
    new (&stream) CMsgStream(pMsg);
    return stream;
}

// The error line of a failed check of _AsyncQuerySucceeded ("%s, %s, %d").
void LogQueryLine(int nLine)
{
    LogPrintf(0x2000001, "%s, %s, %d", s_szGObjPCFile, s_szAsyncQuerySucceeded, nLine);
}

// The 0xB0C5 notice (1, 8, the pet's ID, the DWORD +0C of the update) to the owner of a COS.
void NotifyPetOwner(CGObjChar* pPet, const STORAGE_UPDATE* pUpdate)
{
    CGObjChar* pOwner = static_cast<CGObjCOS*>(pPet)->m_pOwner;
    if (!pOwner)
        return;
    CMsg* pMsg = pOwner->AllocMsgForPeer(0xB0C5);
    BYTE byResult = 1;
    BYTE byKind = 8;
    pMsg->WriteBytes(&byResult, 1);
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&pUpdate->m_dwOwnerID, 4);
    pMsg->WriteBytes(&pUpdate->m_dw0C, 4);
    pOwner->SendMsgToPeer(pMsg);
}

// The _LogItem of an update and of its sub-updates, unless the storage type of the operation
// is one of GStorage_CheckType's. The original first tests the address of the chest (+0x1D74),
// which is never NULL.
void LogStorageUpdates(STORAGE_UPDATE* pUpdate)
{
    if (GStorage_CheckType(pUpdate->m_byOperation, pUpdate->m_byMoveType))
        return;
    GetSingleton_CLogBuilder()->LogStorageUpdate(pUpdate);
    for (unsigned int i = 0; i < pUpdate->m_vecSub.size(); ++i)
    {
        STORAGE_UPDATE* pSub = &pUpdate->m_vecSub.at(i);
        GetSingleton_CLogBuilder()->LogStorageUpdate(pSub);
    }
}

// An inventory move (operation 0, move type 0 or 3) of an item into or out of an equipment
// slot.
BOOL IsEquipSlotMove(const STORAGE_UPDATE* pUpdate)
{
    if (pUpdate->m_byOperation != 0)
        return FALSE;
    if (pUpdate->m_byMoveType != 0 && pUpdate->m_byMoveType != 3)
        return FALSE;
    BYTE bySrc = pUpdate->m_bySrcSlot;
    BYTE byDst = pUpdate->m_bySlot;
    if (bySrc >= INVENTORY_EQUIP_SLOTS)
        return bySrc < INVENTORY_SLOT_LIMIT && byDst < INVENTORY_EQUIP_SLOTS;
    return byDst >= INVENTORY_EQUIP_SLOTS && byDst < INVENTORY_SLOT_LIMIT;
}

// The error code of the trijob nick name checks: -2 0x4826, -1 0x4825, else 2.
WORD TrijobNameError(int nResult)
{
    if (nResult == -2)
        return 0x4826;
    return nResult != -1 ? 2 : 0x4825;
}

// ---------------------------------------------------------------------------------------------
// The handlers of sub_4E73D0 by job type

// Type 0 (AQ_CharDataLoader): the loaded storage of an NPC request.
QUERY_RESULT OnCharDataLoaded(CGObjPC* pPC, AQ_Base* pBase)
{
    AQ_CharDataLoader* pJob = static_cast<AQ_CharDataLoader*>(pBase);
    if (!pJob->m_dw34)
        BSAssertFail();
    if (CGObjNPCNPC::OnStorageLoaded(pJob, pPC))
        return QUERY_DONE;
    return QUERY_FAILED;
}

// Type 1 (AQ_StorageUpdater): the logs, the integrity of the equipment sets, then the answer;
// a job suit put on or taken off moves the player to the nearest structure of the region
// instead (no answer and no OnUnpost).
QUERY_RESULT OnStorageUpdated(CGObjPC* pPC, AQ_Base* pBase)
{
    AQ_StorageUpdater* pJob = static_cast<AQ_StorageUpdater*>(pBase);
    STORAGE_UPDATE* pUpdate = &pJob->m_Update;
    LogStorageUpdates(pUpdate);
    if (!GStorage_CheckEquipsetIntegrity(&pPC->m_Inventory))
    {
        LogPrintf(0x2000000, "equipset data has been corrupted!! while StorageUpdater Commit!");
        return QUERY_FAILED;
    }
    if (!GStorage_CheckAvatarsetIntegrity(&pPC->m_AvatarInventory))
    {
        LogPrintf(0x2000000, "Avatarset data has been corrupted!! while StorageUpdater Commit!");
        return QUERY_FAILED;
    }
    if (IsEquipSlotMove(pUpdate))
    {
        CGItem* pItem = pPC->m_Inventory.GetItem(pUpdate->m_bySlot);
        if (!pItem)
            return QUERY_FAILED;
        if (pItem->IsJobSuit())
        {
            WORD wRegionID;
            const BYTE* pStruct =
                GameReferenceData_FindNearestStruct(pPC->GetRegionID(&wRegionID));
            WORD wStructRegion = **(const WORD* const*)(pStruct + 0x20);
            float x = (float)*(const short*)(pStruct + 0x26);
            float y = (float)*(const short*)(pStruct + 0x28);
            float z = (float)*(const short*)(pStruct + 0x2A);
            GOBJ_POSITION pos;
            DWORD* pdwWorld = (DWORD*)pPC->GetWorldID(&pos);
            pPC->MoveTo(pdwWorld, wStructRegion, x, y, z, 2);
            return QUERY_RETURN;
        }
    }
    GObjPC_SendStorageUpdate(pJob->m_dwOwnerID, pPC, pUpdate);
    return QUERY_DONE;
}

// Type 2 (AQ_ItemXChanger): the answer of a trade of the kinds 3 / 4 to the other side.
QUERY_RESULT OnItemExchanged(CGObjPC* pPC, AQ_Base* pBase)
{
    AQ_ItemXChanger* pJob = static_cast<AQ_ItemXChanger*>(pBase);
    if ((unsigned int)(pJob->m_Trade.nContext - 3) > 1)
    {
        BSAssertFail();
        return QUERY_DONE;
    }
    CGObjChar* pOther = Game_FindObjectByID(pJob->m_Trade.dwContextID);
    if (!pOther)
    {
        BSAssertFail();
        return QUERY_DONE;
    }
    GObjPC_SendStorageUpdate(pOther->m_dwGameID, pPC, &pJob->m_Update);
    return QUERY_DONE;
}

// Type 5 (AQ_COSManipulator): the COS manager of the player; another result than 1 logs out.
QUERY_RESULT OnCOSJob(CGObjPC* pPC, AQ_Base* pBase)
{
    AQ_COSManipulator* pJob = static_cast<AQ_COSManipulator*>(pBase);
    WORD wResult = pPC->m_COSManager.OnCOSJob(pJob);
    if (wResult == 1)
        return QUERY_DONE;
    LogPrintf(0x1000000,
              "COS AQ succeeded but OnAQCompleted() error occurred [operation[%d] error[%d]]",
              pJob->m_nKind, (int)wResult);
    GObjPC_Disconnect(pPC, 4);
    return QUERY_RETURN;
}

// Type 7 (AQ_QuestDataManager): the quest manager, for the operations 0 .. 2.
QUERY_RESULT OnQuestDataJob(CGObjPC* pPC, AQ_Base* pBase)
{
    AQ_QuestDataManager* pJob = static_cast<AQ_QuestDataManager*>(pBase);
    int nKind = pJob->m_byOp;
    if (nKind > 2)
    {
        BSAssertFail();
        return QUERY_DONE;
    }
    QuestManager_OnQuestDataJob(GetSingleton_CQuestManager(), pJob->m_dwQuestID, pPC, nKind, pPC,
                                5, 0);
    return QUERY_DONE;
}

// Type 8 (AQ_SlotUpdater): the answer first, then the logs and the integrity checks.
QUERY_RESULT OnSlotUpdated(CGObjPC* pPC, AQ_Base* pBase)
{
    AQ_SlotUpdater* pJob = static_cast<AQ_SlotUpdater*>(pBase);
    STORAGE_UPDATE* pUpdate = &pJob->m_Update;
    GObjPC_SendStorageUpdate(pJob->m_dwOwnerID, pPC, pUpdate);
    LogStorageUpdates(pUpdate);
    if (!GStorage_CheckEquipsetIntegrity(&pPC->m_Inventory))
    {
        LogPrintf(0x2000000, "CheckEquipsetIntegrity() failed!! while SlotUpdater Commit!");
        return QUERY_FAILED;
    }
    if (!GStorage_CheckAvatarsetIntegrity(&pPC->m_AvatarInventory))
    {
        LogPrintf(0x2000000, "CheckAvatarsetIntegrity() failed!! while SlotUpdater Commit!");
        return QUERY_FAILED;
    }
    return QUERY_DONE;
}

// Type 9 (AQ_GDBSelector): the silk amounts of the billing answer.
QUERY_RESULT OnSilkSelected(CGObjPC* pPC, AQ_Base* pBase)
{
    AQ_GDBSelector* pJob = static_cast<AQ_GDBSelector*>(pBase);
    GObjPC_SetSilk(pJob->m_nSilk, pJob->m_nSilkGift, pJob->m_nSilkPoint, pPC, 1);
    return QUERY_DONE;
}

// Type 10 (AQ_TimedJob): a timed job to release goes back to its pool (no OnUnpost), else the
// inserted timed job gets its record ID.
QUERY_RESULT OnTimedJobSaved(CGObjPC* pPC, AQ_Base* pBase)
{
    AQ_TimedJob* pJob = static_cast<AQ_TimedJob*>(pBase);
    if (pJob->m_dwReleaseIfNoPC == 1 && pJob->m_pTimedJob)
    {
        TimedJob_ReturnToPool(pJob->m_pTimedJob);
        return QUERY_RETURN;
    }
    pPC->m_TimedJobMgr.OnJobInserted((DWORD)pJob->m_nResult, pJob->m_pTimedJob);
    return QUERY_DONE;
}

// AQ_Trijob kind 0 (_QueryOldTrijobInfo): the job joined for the enroll fee 5000 x (level -
// 20); a trader gets the safe trade record of the character too. Then 0xB0E1, the save, the
// log and the job that deletes the old data.
QUERY_RESULT OnTrijobJoined(CGObjPC* pPC, AQ_Trijob* pJob)
{
    if ((int)pJob->m_nResult <= 0)
    {
        GObjPC_SendError(pPC, 0xB0E1, 0x4828);
        return QUERY_DONE;
    }
    BYTE byLevel = pPC->GetLevel();
    DWORD dwFee = 5000 * ((int)byLevel - 20);
    pPC->OffsetGold(-(__int64)dwFee, 13, 1, 0);
    BYTE* pbyType = &pJob->m_Data.byValue;
    TRIJOB_OLD_JOB* pOld = &pJob->m_aOldJob[0];
    if (*pbyType == 1)
    {
        InterlockedIncrement(&g_lQueryCount);
        CDBRecordList listSafeTrade;
        char szClause[0xC00];
        if (StringCchPrintfA(szClause, 0xC00, "WHERE CharID = %d", pPC->GetID64()) != S_OK ||
            !GetSingleton_CShardDB()->GetTable(0x31)->SelectWhere(szClause, 1, &listSafeTrade,
                                                                   1))
        {
            BSAssertFail();
            GObjPC_SendError(pPC, 0xB0E1, 2);
            return QUERY_DONE;
        }
        if (listSafeTrade.size() != 1)
        {
            BSAssertFail();
            CDBObjectList_DetachAndClear(&listSafeTrade, GetSingleton_CShardDB()->GetTable(0x31));
            GObjPC_SendError(pPC, 0xB0E1, 2);
            return QUERY_DONE;
        }
        TrijobBlock_SetTraderJob(&pPC->m_Trijob, *pbyType, pOld->byValue, (DWORD)pOld->nValue,
                                 listSafeTrade.front());
    }
    else
    {
        TrijobBlock_SetJob(&pPC->m_Trijob, *pbyType, pOld->byValue, (DWORD)pOld->nValue);
    }

    CMsg* pMsg = pPC->AllocMsgForPeer(0xB0E1);
    BYTE byResult = 1;
    pMsg->WriteBytes(&byResult, 1);
    pMsg->WriteBytes(pbyType, 1);
    pMsg->WriteBytes(&pOld->byValue, 1);
    pMsg->WriteBytes(&pOld->nValue, 4);
    pPC->SendMsgToPeer(pMsg);
    pPC->BackupData(0x480, 0);

    std::string strJob;
    TrijobBlock_GetJobName(&pPC->m_Trijob, &strJob);
    char szLog[0x104];
    sprintf_s(szLog, 0x104, "JobType: %s, Enroll Fee: %u", strJob.c_str(), dwFee);
    GetSingleton_CLogBuilder()->LogChar(szLog, pPC, 0x5D, 0, 0);

    TRIJOB_JOB_DATA data;
    memset(&data, 0, sizeof(data));
    AQ_Trijob* pDelete = AQ_Trijob::Alloc();
    if (!pDelete->Init(pPC, TRIJOB_DELETE_OLD_DATA, data))
    {
        LogPrintf(0x1000000, "Failed to initialize Trijob AQ for Deleting Old Data");
        pDelete->ReturnToPool();
    }
    else if (!GameDBJob_Post(pDelete, 1))
    {
        LogPrintf(0x1000000, "Failed to post Trijob AQ for Deleting Old Data");
    }
    return QUERY_DONE;
}

// AQ_Trijob kind 1 (_CanAssignThisNickName): 0xB0E3 (1, 0, the name) or (2, the error, 0, the
// name).
QUERY_RESULT OnTrijobNickNameChecked(CGObjPC* pPC, AQ_Trijob* pJob)
{
    int nResult = (int)pJob->m_nResult;
    BYTE byKind = 0;
    CMsg* pMsg = pPC->AllocMsgForPeer(0xB0E3);
    if (nResult > 0)
    {
        BYTE byResult = 1;
        pMsg->WriteBytes(&byResult, 1);
        pMsg->WriteBytes(&byKind, 1);
    }
    else
    {
        WORD wError = TrijobNameError(nResult);
        BYTE byResult = 2;
        pMsg->WriteBytes(&byResult, 1);
        pMsg->WriteBytes(&wError, 2);
        pMsg->WriteBytes(&byKind, 1);
    }
    *pMsg << pJob->m_Data.szName;
    pPC->SendMsgToPeer(pMsg);
    return QUERY_DONE;
}

// AQ_Trijob kind 2 (_AssignNickName): a new nick name costs 50000 x level when the player had
// one; the log, the name map of the game, the record, 0xB0E3 (1, 1, the name) and the save;
// (2, the error, 1, the name) when it failed.
QUERY_RESULT OnTrijobNickNameAssigned(CGObjPC* pPC, AQ_Trijob* pJob)
{
    int nResult = (int)pJob->m_nResult;
    BYTE byKind = 1;
    if (nResult <= 0)
    {
        WORD wError = TrijobNameError(nResult);
        BYTE byResult = 2;
        CMsg* pMsg = pPC->AllocMsgForPeer(0xB0E3);
        pMsg->WriteBytes(&byResult, 1);
        pMsg->WriteBytes(&wError, 2);
        pMsg->WriteBytes(&byKind, 1);
        *pMsg << pJob->m_Data.szName;
        pPC->SendMsgToPeer(pMsg);
        return QUERY_DONE;
    }

    DWORD dwFee = 0;
    if (lstrlenA(pPC->GetNickName()) > 0)
    {
        dwFee = 50000 * pPC->GetLevel();
        pPC->OffsetGold(-(__int64)dwFee, 14, 1, 0);
    }
    const char* pszNewName = pJob->m_Data.szName;
    char szLog[0x400];
    sprintf_s(szLog, 0x400, "NickName Update: %s -> %s, Fee: %u", pPC->GetNickName(), pszNewName,
              dwFee);
    GetSingleton_CLogBuilder()->LogChar(szLog, pPC, 0x5F, 0, 0);
    if (lstrlenA(pPC->GetNickName()) > 0)
    {
        // BUG(GS-695): a player who had a nick name loses it from the name map, the new one is
        // never added.
        const char* pszOldName = pPC->GetNickName();
        Game_RemovePCName2(pszOldName, GetSingleton_CGame());
    }
    else
    {
        Game_AddPCName2(pszNewName, GetSingleton_CGame(), pPC);
    }
    GObj_PassTextToRecord(pszNewName, pPC);

    CMsg* pMsg = pPC->AllocMsgForPeer(0xB0E3);
    BYTE byResult = 1;
    pMsg->WriteBytes(&byResult, 1);
    pMsg->WriteBytes(&byKind, 1);
    *pMsg << pszNewName;
    pPC->SendMsgToPeer(pMsg);
    pPC->BackupData(0x80, 0);
    return QUERY_DONE;
}

// AQ_Trijob kind 5 (_GetOldTrijobData): 0xB0E6 with the three old jobs.
QUERY_RESULT OnTrijobOldDataLoaded(CGObjPC* pPC, AQ_Trijob* pJob)
{
    if ((int)pJob->m_nResult <= 0)
    {
        GObjPC_SendError(pPC, 0xB0E6, 0x4829);
        return QUERY_DONE;
    }
    CMsg* pMsg = pPC->AllocMsgForPeer(0xB0E6);
    BYTE byResult = 1;
    pMsg->WriteBytes(&byResult, 1);
    for (int i = 0; i < 3; ++i)
    {
        pMsg->WriteBytes(&pJob->m_aOldJob[i].byValue, 1);
        pMsg->WriteBytes(&pJob->m_aOldJob[i].nValue, 4);
    }
    pPC->SendMsgToPeer(pMsg);
    return QUERY_DONE;
}

// AQ_Trijob kind 6 (_InsertCharTrijobSafeTradeData): the job of kind 0 for the same data; on a
// failure 0xB0E1 (2, 2) and no OnUnpost.
QUERY_RESULT OnTrijobSafeTradeInserted(CGObjPC* pPC, AQ_Trijob* pJob)
{
    AQ_Trijob* pQuery = AQ_Trijob::Alloc();
    if (!pQuery->Init(pPC, TRIJOB_QUERY_OLD_INFO, pJob->m_Data))
    {
        pQuery->ReturnToPool();
        GObjPC_SendError(pPC, 0xB0E1, 2);
        return QUERY_RETURN;
    }
    if (GameDBJob_Post(pQuery, 0))
        return QUERY_DONE;
    GObjPC_SendError(pPC, 0xB0E1, 2);
    return QUERY_RETURN;
}

// AQ_Trijob kind 7 (_DeleteCharTrijobSafeTradeData): the job is left: the timed job of a week
// (kind 2 / 2), the trijob block, the nick name cleared, the save and 0xB0E2 (1).
QUERY_RESULT OnTrijobLeft(CGObjPC* pPC, AQ_Trijob* pJob)
{
    GObjPC_RegisterTimedJob(pPC, 2, 2, 604800, 0, 0, 0, 0, 0, 0, 0);
    TrijobBlock_Sub60DB70(&pPC->m_Trijob);
    GObj_PassTextToRecord("", pPC);
    pPC->BackupData(0x480, 0);
    CMsg* pMsg = pPC->AllocMsgForPeer(0xB0E2);
    BYTE byResult = 1;
    pMsg->WriteBytes(&byResult, 1);
    pPC->SendMsgToPeer(pMsg);
    return QUERY_DONE;
}

// Type 13 (AQ_Trijob) by its kind; the kinds 3 and 4 have no answer.
QUERY_RESULT OnTrijobJob(CGObjPC* pPC, AQ_Base* pBase)
{
    AQ_Trijob* pJob = static_cast<AQ_Trijob*>(pBase);
    switch (pJob->m_byKind)
    {
    case TRIJOB_QUERY_OLD_INFO:
        return OnTrijobJoined(pPC, pJob);
    case TRIJOB_CAN_ASSIGN_NICKNAME:
        return OnTrijobNickNameChecked(pPC, pJob);
    case TRIJOB_ASSIGN_NICKNAME:
        return OnTrijobNickNameAssigned(pPC, pJob);
    case TRIJOB_GET_OLD_DATA:
        return OnTrijobOldDataLoaded(pPC, pJob);
    case TRIJOB_INSERT_SAFE_TRADE:
        return OnTrijobSafeTradeInserted(pPC, pJob);
    case TRIJOB_DELETE_SAFE_TRADE:
        return OnTrijobLeft(pPC, pJob);
    default:
        return QUERY_DONE;
    }
}

// Type 14 (AQ_MutatedItem): an item whose reference changed is created anew from a copy of its
// record in the same slot; kind 1 then sends the gacha notice of the item.
QUERY_RESULT OnItemMutated(CGObjPC* pPC, AQ_Base* pBase)
{
    AQ_MutatedItem* pJob = static_cast<AQ_MutatedItem*>(pBase);
    CInstanceItem* pRecord = pPC->m_Inventory.GetItem(pJob->m_bySlot)->GetRecord();
    if (InstanceObj_GetTypeID(pRecord) != pJob->m_w50)
    {
        CDBTable* pTable = GetSingleton_CShardDB()->GetTable(4);
        CInstanceItem* pNewRecord = (CInstanceItem*)pTable->CreateRecord();
        InstanceItem_CopyColumns(pNewRecord, pRecord);
        GOBJ_POSITION pos;
        DWORD dwPlace = *(const DWORD*)pPC->GetWorldID(&pos);
        CGObjChar* pNew = GObjFactory_CreateNPC(dwPlace, pNewRecord, NULL, NULL, 1);
        if (!pNew)
        {
            DBTable_ReleaseRecord(GetSingleton_CShardDB()->GetTable(4), pNewRecord);
            return QUERY_FAILED;
        }
        GStorage_RemoveItem(&pPC->m_Inventory, pJob->m_bySlot);
        pPC->m_Inventory.SetItem(pJob->m_bySlot, (CGItem*)(void*)pNew);
    }
    switch (pJob->m_dw28)
    {
    case 1:
        GObjPC_SendGachaNotice(pPC->m_Inventory.GetItem(pJob->m_bySlot), pPC,
                               (const BYTE*)pJob->m_dw54);
        return QUERY_DONE;
    case 2:
        return QUERY_DONE;
    default:
        BSAssertFail();
        return QUERY_DONE;
    }
}

// Type 17 (AQ_StorageExpander): the new size of the inventory (kind 0, the record's
// InventorySize) or of the chest (kind 3, the record +0x21D8), then 0x3092 (1 / 2, the size).
QUERY_RESULT OnStorageExpanded(CGObjPC* pPC, AQ_Base* pBase)
{
    AQ_StorageExpander* pJob = static_cast<AQ_StorageExpander*>(pBase);
    int nKind = pJob->m_nKind;
    BYTE bySize;
    BYTE byType;
    CGStorage* pStorage;
    if (nKind == 0)
    {
        bySize = (BYTE)((CInstancePC*)pPC->m_pRecord)->InventorySize;
        pStorage = &pPC->m_Inventory;
        byType = 1;
    }
    else if (nKind == 3)
    {
        bySize = ((const BYTE*)pPC->m_pRecord21D8)[0x1C];
        pStorage = &pPC->m_Chest;
        byType = 2;
    }
    else
    {
        // BUG(GS-698): the 64-bit ID takes two arguments, so the name is never printed.
        LogPrintf(0x2000001,
                  "Expand Unknow Storage!! Check DB table whether expanded!! "
                  "GSTORAGE_TYPE[%d]CharDBID[%d]Name[%s]",
                  nKind, pPC->GetID64(), pPC->GetCharName());
        return QUERY_FAILED;
    }
    if (pStorage && GStorage_IsValid(pStorage) && !pStorage->SetSize(bySize))
    {
        // BUG(GS-698): as above.
        LogPrintf(0x2000001,
                  "Expand Storage Failed!! GSTORAGE_TYPE[%d]CharDBID[%d] Name[%s] "
                  "ExpandSize[%d]",
                  nKind, pPC->GetID64(), pPC->GetCharName(), (int)bySize);
        return QUERY_FAILED;
    }
    CMsg* pMsg = pPC->AllocMsgForPeer(0x3092);
    BYTE byNewSize = (BYTE)pStorage->m_nSize;
    pMsg->WriteBytes(&byType, 1);
    pMsg->WriteBytes(&byNewSize, 1);
    pPC->SendMsgToPeer(pMsg);
    return QUERY_DONE;
}

// Types 18 / 22 (AQ_StorageUpdaterForPacakageItem): the new items of a package (the count by
// the scraps of the package), their IDs and serials, the price paid, the result (6351: out of
// stock, the items go again), the logs and the answer.
QUERY_RESULT OnPackageItemBought(CGObjPC* pPC, AQ_Base* pBase)
{
    typedef AQ_StorageUpdaterForPacakageItem::RowVector RowVector;
    typedef std::vector<RefScrapOfPackageItem*> ScrapVector;

    AQ_StorageUpdaterForPacakageItem* pJob =
        static_cast<AQ_StorageUpdaterForPacakageItem*>(pBase);
    STORAGE_UPDATE* pUpdate = &pJob->m_Update;
    RefPrice* pPrice = (RefPrice*)&pUpdate->m_List;
    const BYTE* pOrder = (const BYTE*)pUpdate->m_dwPackageOrder;
    pPrice->dwMask = 0;
    if (!pOrder)
        BSAssertFail();
    const RefPackageItem* pPackage = *(RefPackageItem* const*)(pOrder + 4);
    if (!pPackage)
        BSAssertFail();
    BYTE byCount = ShopGoods_ClampBuyCount((short)pUpdate->m_wCount, pOrder);
    if (ShopGoods_IsSingleScrap(pOrder))
    {
        const RefScrapOfPackageItem* pScrap = pPackage->m_vecAssignedScrapOfPackageItems.at(0);
        if (InstanceItem_IsTypeID(pScrap->m_pRefObjItem->TypeID, 3) && !pScrap->m_dwData)
        {
            if (pJob->m_vecItems.size() != 1)
            {
                LogQueryLine(7237);
                return QUERY_FAILED;
            }
        }
        else
        {
            // BUG(GS-696): the WORD of the result never equals the two 32-bit codes.
            DWORD dwResult = (WORD)pJob->m_n68;
            if (pJob->m_vecItems.size() != byCount && dwResult != PACKAGE_RESULT_80010002 &&
                dwResult != PACKAGE_RESULT_80010003)
            {
                LogQueryLine(7275);
                return QUERY_FAILED;
            }
        }
    }
    else if (pJob->m_vecItems.size() !=
             byCount * pPackage->m_vecAssignedScrapOfPackageItems.size())
    {
        LogQueryLine(7284);
        return QUERY_FAILED;
    }

    CGObjPC* pDest = pUpdate->m_pPC2;
    if (!pDest)
    {
        LogQueryLine(7295);
        return QUERY_FAILED;
    }
    for (RowVector::iterator it = pJob->m_vecItems.begin(); it != pJob->m_vecItems.end(); ++it)
    {
        const PACKAGE_ITEM_ROW* pRow = *it;
        CGItem* pItem = pDest->m_Inventory.GetItem(pRow->dwSlot);
        if (!pItem)
        {
            LogQueryLine(7312);
            return QUERY_FAILED;
        }
        if (pItem->GetRefObjID() != *(const DWORD*)pRow->ab15)
        {
            LogQueryLine(7319);
            return QUERY_FAILED;
        }
        if (pItem->GetID64())
        {
            LogQueryLine(7326);
            return QUERY_FAILED;
        }
        if (pItem->GetSerial())
        {
            LogQueryLine(7332);
            return QUERY_FAILED;
        }
        pItem->SetID64(pRow->nValue);
        pItem->SetSerial(*(const __int64*)pRow->ab05);
    }

    // The price: the first currency of each priced row.
    for (RowVector::iterator it = pJob->m_vecPriced.begin(); it != pJob->m_vecPriced.end();
         ++it)
    {
        const PACKAGE_ITEM_ROW* pRow = *it;
        if (pRow->byKind != 1)
            BSAssertFail();
        for (int i = 0; i < REF_PRICE_CURRENCY_COUNT; ++i)
        {
            DWORD dwMask = (DWORD)pRow->nValue;
            RefPrice_GetCurrencyTypeTable();
            if (dwMask & (1 << i))
            {
                if (*(const __int64*)pRow->ab05 >= 0x7FFFFFFF)
                    BSAssertFail();
                RefPrice_SetCost(*pPrice, i, (__int64)*(const int*)pRow->ab05);
                break;
            }
        }
    }

    if (pUpdate->m_byOperation == 0x2B)
    {
        if (pJob->m_n68 == (__int64)(int)PACKAGE_RESULT_80010003)
        {
            BSAssertFail();
            return QUERY_FAILED;
        }
        unsigned int nRows = (unsigned int)pJob->m_vec48.size();
        BOOL bMatch = nRows != 0 && nRows == pUpdate->m_vecSub.size();
        for (unsigned int i = 0; bMatch && i < nRows; ++i)
        {
            const PACKAGE_ITEM_ROW* pRow = pJob->m_vec48.at(i);
            if (pRow->dwSlot != pUpdate->m_vecSub.at(i).m_bySrcSlot ||
                *(const DWORD*)pRow->ab15 != pUpdate->m_vecSub.at(i).m_adwParam[1] ||
                *(const __int64*)pRow->ab05 != (__int64)(short)pUpdate->m_vecSub.at(i).m_wCount)
            {
                bMatch = FALSE;
            }
        }
        if (!bMatch)
        {
            BSAssertFail();
            GObjPC_ReleaseTokens(pPC);
            return QUERY_FAILED;
        }
    }

    if (pJob->m_n68)
    {
        if (pJob->m_n68 == PACKAGE_RESULT_OUT_OF_STOCK)
        {
            ShopStock_SetQuantity(0, (void*)pUpdate->m_dwPackageOrder);
            std::vector<BYTE>& vecSlot = pUpdate->m_vec64;
            for (std::vector<BYTE>::iterator it = vecSlot.begin(); it != vecSlot.end(); ++it)
            {
                if (!pDest->m_Inventory.GetItem(*it))
                    BSAssertFail();
                GStorage_RemoveItem(&pDest->m_Inventory, *it);
            }
            vecSlot.erase(vecSlot.begin(), vecSlot.end());
        }
        else if (pJob->m_n68 != PACKAGE_RESULT_6352)
        {
            BSAssertFail();
        }
        // BUG(GS-697): only the low byte of the result goes out as the error code.
        GObjPC_SendError(pPC, 0xB034, (BYTE)pJob->m_n68);
        return QUERY_DONE;
    }

    WORD wCount = pUpdate->m_wCount;
    if (!GStorage_CheckType(pUpdate->m_byOperation, pUpdate->m_byMoveType))
    {
        const BYTE* pLogOrder = (const BYTE*)pUpdate->m_dwPackageOrder;
        if (!pLogOrder)
            BSAssertFail();
        const RefPackageItem* pLogPackage = *(RefPackageItem* const*)(pLogOrder + 4);
        if (!pLogPackage)
        {
            BSAssertFail();
            LogQueryLine(7473);
            return QUERY_FAILED;
        }
        BYTE byLogCount = ShopGoods_ClampBuyCount((short)pUpdate->m_wCount, pLogOrder);
        if (!byLogCount)
            BSAssertFail();
        const ScrapVector& vecScrap = pLogPackage->m_vecAssignedScrapOfPackageItems;
        if (byLogCount * vecScrap.size() != pUpdate->m_vec64.size())
            BSAssertFail();
        DWORD dwIndex = 0;
        for (ScrapVector::const_iterator it = vecScrap.begin(); it != vecScrap.end();
             ++it, ++dwIndex)
        {
            const RefScrapOfPackageItem* pScrap = *it;
            WORD wTypeID = pScrap->m_pRefObjItem->TypeID;
            if ((wTypeID & 2) == 0 && (wTypeID & 0x1C) == 0xC && (wTypeID & 0x60) == 0x60 &&
                pScrap->m_dwData)
            {
                if (pScrap->m_dwData >= 0x7FFF)
                    BSAssertFail();
                pUpdate->m_wCount = (WORD)pScrap->m_dwData;
            }
            BYTE byBase = (BYTE)(byLogCount * (BYTE)dwIndex);
            for (BYTE j = 0; j < byLogCount; ++j)
            {
                pUpdate->m_bySlot = pUpdate->m_vec64.at(byBase + j);
                GetSingleton_CLogBuilder()->LogStorageUpdate(pUpdate);
            }
        }
        for (STORAGE_UPDATE::SubVector::iterator it = pUpdate->m_vecSub.begin();
             it != pUpdate->m_vecSub.end(); ++it)
        {
            GetSingleton_CLogBuilder()->LogStorageUpdate(&*it);
        }
    }
    if (!GStorage_CheckEquipsetIntegrity(&pPC->m_Inventory))
    {
        LogPrintf(0x2000000, "equipset data has been corrupted!! while StorageUpdater Commit!");
        return QUERY_FAILED;
    }
    if (!GStorage_CheckAvatarsetIntegrity(&pPC->m_AvatarInventory))
    {
        LogPrintf(0x2000000, "Avatarset data has been corrupted!! while StorageUpdater Commit!");
        return QUERY_FAILED;
    }
    pUpdate->m_wCount = wCount;
    GObjPC_SendStorageUpdate(pJob->m_dwOwnerID, pPC, pUpdate);
    return QUERY_DONE;
}

// Type 25 (AQ_WhisperBlockingJob): the blocked whisperers, then 0xB30D (kind, result, the name
// for result 0).
QUERY_RESULT OnWhisperBlocked(CGObjPC* pPC, AQ_Base* pBase)
{
    AQ_WhisperBlockingJob* pJob = static_cast<AQ_WhisperBlockingJob*>(pBase);
    BYTE byKind;
    int nResult;
    if (pJob->m_nKind == 1)
    {
        byKind = 1;
        nResult = pPC->m_WhisperMgr.OnAddBlockDone(pJob);
    }
    else if (pJob->m_nKind == 2)
    {
        byKind = 2;
        nResult = pPC->m_WhisperMgr.OnDelBlockDone(pJob);
    }
    else
    {
        BSAssertFail();
        return QUERY_FAILED;
    }
    CMsg* pMsg = pPC->AllocMsgForPeer(0xB30D);
    BYTE byResult = (BYTE)nResult;
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&byResult, 1);
    if (!nResult)
        *pMsg << pJob->m_szName;
    pPC->SendMsgToPeer(pMsg);
    return QUERY_DONE;
}

// Type 26 (AQ_AvatarSpecial): the _LogItem 0x98 (kind 1) or 0x97 (kind 2) of the job.
QUERY_RESULT OnAvatarSpecialDone(CGObjPC* pPC, AQ_Base* pBase)
{
    AQ_AvatarSpecial* pJob = static_cast<AQ_AvatarSpecial*>(pBase);
    BYTE byOperation;
    if (pJob->m_dw2C == 1)
    {
        byOperation = 0x98;
    }
    else if (pJob->m_dw2C == 2)
    {
        byOperation = 0x97;
    }
    else
    {
        BSAssertFail();
        return QUERY_DONE;
    }
    // The log takes the job as its item (FillItemLog reads the serial of the job).
    GetSingleton_CLogBuilder()->LogItem(pPC, NULL, byOperation, 0xFF, 0xFF, 0, 0,
                                        (CGItem*)(void*)pJob, NULL, 0);
    return QUERY_DONE;
}

// Type 27 (AQ_ItemQuotation): 0xB4D4 with the RefItemID and the quotation percent of each
// record: BaseQuot less the stock change, clamped to Quot_LB .. Quot_UB, cut to two decimals
// and expressed through the Price of the item.
QUERY_RESULT OnItemQuotationLoaded(CGObjPC* pPC, AQ_Base* pBase)
{
    AQ_ItemQuotation* pJob = static_cast<AQ_ItemQuotation*>(pBase);
    CDBRecordList* pList = pJob->GetRecords();
    if (!pList->size())
        BSAssertFail();
    CMsg* pMsg = pPC->AllocMsgForPeer(0xB4D4);
    WORD wCount = (WORD)pList->size();
    pMsg->WriteBytes(&wCount, 2);
    for (CDBRecordList::iterator it = pList->begin(); it != pList->end(); ++it)
    {
        CInstanceQuot* pQuot = (CInstanceQuot*)*it;
        WORD wPercent = 0;
        if (!g_pGameReferenceData)
            BSAssertFail();
        const RefObjCommon* pRefItem = (const RefObjCommon*)GameReferenceData_FindObj(
            g_pGameReferenceData, pQuot->RefItemID);
        if (!pRefItem)
        {
            BSAssertFail();
        }
        else
        {
            float fDelta = (float)((double)(pQuot->CurStockAmount - pQuot->BaseStockAmount) /
                                   (double)pQuot->FluctuateAmount * 0.01);
            float fQuot = pQuot->BaseQuot - fDelta;
            if (pQuot->Quot_UB < pQuot->Quot_LB)
            {
                NetEngineLog(0x2000001,
                             "CLAMP() ==> min(%.3f) exceeded max(%.3f) value), File: %s, Line: %d",
                             (double)pQuot->Quot_LB, (double)pQuot->Quot_UB, s_szGObjPCFile,
                             7946);
                fQuot = pQuot->Quot_LB;
            }
            if (pQuot->Quot_LB > fQuot)
                fQuot = pQuot->Quot_LB;
            else if (!(pQuot->Quot_UB > fQuot))
                fQuot = pQuot->Quot_UB;
            DWORD dwPrice = (DWORD)pRefItem->Price;
            DWORD dwCents = (DWORD)(__int64)(fQuot * 100.0);
            float fCut = (float)((double)dwCents / 100.0);
            DWORD dwValue = (DWORD)(__int64)(fCut * (double)dwPrice);
            wPercent = (WORD)(dwValue * 100 / dwPrice);
        }
        DWORD dwRefItemID = pQuot->RefItemID;
        pMsg->WriteBytes(&dwRefItemID, 4);
        pMsg->WriteBytes(&wPercent, 2);
    }
    pPC->SendMsgToPeer(pMsg);
    return QUERY_DONE;
}

// Type 31 (AQ_CollectionBook): event 61 with the item name of the job.
QUERY_RESULT OnCollectionBookSaved(CGObjPC* pPC, AQ_Base* pBase)
{
    AQ_CollectionBook* pJob = static_cast<AQ_CollectionBook*>(pBase);
    pPC->RaiseEvent2(61, 0, pJob->m_szItemName);
    return QUERY_DONE;
}

} // namespace

// ---------------------------------------------------------------------------------------------
// sub_4E73D0 / sub_4E9110

void GObjPC_OnQuerySucceeded(CGObjPC* pPC, AQ_Base* pJob)
{
    int nType = pJob->m_nType;
    QUERY_RESULT eResult;
    switch (nType)
    {
    case 0:
        eResult = OnCharDataLoaded(pPC, pJob);
        break;
    case 1:
        eResult = OnStorageUpdated(pPC, pJob);
        break;
    case 2:
        eResult = OnItemExchanged(pPC, pJob);
        break;
    case 3:
    case 24:
    case 29:
        eResult = QUERY_DONE;
        break;
    case 5:
        eResult = OnCOSJob(pPC, pJob);
        break;
    case 7:
        eResult = OnQuestDataJob(pPC, pJob);
        break;
    case 8:
        eResult = OnSlotUpdated(pPC, pJob);
        break;
    case 9:
        eResult = OnSilkSelected(pPC, pJob);
        break;
    case 10:
        eResult = OnTimedJobSaved(pPC, pJob);
        break;
    case 13:
        eResult = OnTrijobJob(pPC, pJob);
        break;
    case 14:
        eResult = OnItemMutated(pPC, pJob);
        break;
    case 17:
        eResult = OnStorageExpanded(pPC, pJob);
        break;
    case 18:
    case 22:
        eResult = OnPackageItemBought(pPC, pJob);
        break;
    case 25:
        eResult = OnWhisperBlocked(pPC, pJob);
        break;
    case 26:
        eResult = OnAvatarSpecialDone(pPC, pJob);
        break;
    case 27:
        eResult = OnItemQuotationLoaded(pPC, pJob);
        break;
    case 31:
        eResult = OnCollectionBookSaved(pPC, pJob);
        break;
    default:
        BSAssertFail();
        eResult = QUERY_DONE;
        break;
    }

    if (eResult == QUERY_DONE)
    {
        pJob->OnUnpost();
    }
    else if (eResult == QUERY_FAILED)
    {
        LogPrintf(0x1000000, "AQ succeeded but AsyncQueryCompleted() error occurred [AQType: %d]",
                  nType);
        GObjPC_Disconnect(pPC, 4);
    }
}

void GObjPC_OnQueryFailed(AQ_Base* pBase, CGObjPC* pPC)
{
    int nType = pBase->m_nType;
    switch (nType)
    {
    case 1:
    {
        // A dropped item (operations 7, 0x0A, 0x12) that nobody owns leaves the world.
        AQ_StorageUpdater* pJob = static_cast<AQ_StorageUpdater*>(pBase);
        BYTE byOperation = pJob->m_Update.m_byOperation;
        if (byOperation != 7 && byOperation != 0x0A && byOperation != 0x12)
            break;
        CGItem* pItem = (CGItem*)(void*)Game_FindObjectByID(pJob->m_Update.m_adwParam[2]);
        if (!pItem)
            break;
        if ((DWORD_PTR)pItem != pJob->m_Update.m_adwParam[1])
            BSAssertFail();
        if (pItem->m_dwPickOwnerJID != 0xFFFFFFFF)
            BSAssertFail();
        if (!pItem->m_pOwner)
            Game_RemoveObject(pItem);
        else
            BSAssertFail();
        break;
    }
    case 10:
    {
        AQ_TimedJob* pJob = static_cast<AQ_TimedJob*>(pBase);
        if (pJob->m_dwReleaseIfNoPC == 1 && pJob->m_pTimedJob)
        {
            TimedJob_ReturnToPool(pJob->m_pTimedJob);
            return;
        }
        break;
    }
    case 18:
    {
        // BUG(GS-694): the package item job is read as if its update were at +0x28 (the
        // update of AQ_StorageUpdater); the bytes there are those of its item vectors.
        const STORAGE_UPDATE* pUpdate = (const STORAGE_UPDATE*)((const BYTE*)pBase + 0x28);
        if (pUpdate->m_byOperation == 0x2B && pUpdate->m_pPC)
            GObjPC_ReleaseTokens(pUpdate->m_pPC);
        break;
    }
    case 13:
    {
        AQ_Trijob* pJob = static_cast<AQ_Trijob*>(pBase);
        BYTE byResult = 2;
        DWORD dwError = 2;
        BYTE byKind = 0;
        switch (pJob->m_byKind)
        {
        case TRIJOB_QUERY_OLD_INFO:
        case TRIJOB_INSERT_SAFE_TRADE:
            GObjPC_SendError(pPC, 0xB0E1, 2);
            break;
        case TRIJOB_ASSIGN_NICKNAME:
            byKind = 1;
            // fall through
        case TRIJOB_CAN_ASSIGN_NICKNAME:
        {
            CMsg* pMsg = pPC->AllocMsgForPeer(0xB0E3);
            pMsg->WriteBytes(&byResult, 1);
            pMsg->WriteBytes(&dwError, 2);
            pMsg->WriteBytes(&byKind, 1);
            *pMsg << pJob->m_Data.szName;
            pPC->SendMsgToPeer(pMsg);
            break;
        }
        case TRIJOB_ADD_REWARD:
            LogPrintf(0x1000000, "AQ_Trijob for Update Reward Failed!!");
            break;
        case TRIJOB_DELETE_OLD_DATA:
            LogPrintf(0x1000000, "AQ_Trijob for Deleting Old Trijob Data Failed!!");
            break;
        case TRIJOB_GET_OLD_DATA:
        {
            CMsg* pMsg = pPC->AllocMsgForPeer(0xB0E6);
            pMsg->WriteBytes(&byResult, 1);
            pMsg->WriteBytes(&dwError, 2);
            pPC->SendMsgToPeer(pMsg);
            LogPrintf(0x1000000, "AQ_Trijob for Getting Old Trijob Data Failed!!");
            break;
        }
        case TRIJOB_DELETE_SAFE_TRADE:
            LogPrintf(0x1000000, "AQ_Trijob for Deleting Safe Trade Data Failed!!");
            break;
        }
        break;
    }
    case 27:
    {
        CMsg* pMsg = pPC->AllocMsgForPeer(0xB4D4);
        DWORD dwCount = 0;
        pMsg->WriteBytes(&dwCount, 2);
        pPC->SendMsgToPeer(pMsg);
        break;
    }
    case 31:
        LogPrintf(0x2000001, "AQ_CollectionBook Failed!!");
        break;
    }
    LogPrintf(0x1000000, "AQ Failed! Log out!! [AQType: %d]", nType);
    GObjPC_Disconnect(pPC, 4);
}

// ---------------------------------------------------------------------------------------------
// sub_4E9480 / sub_4E9AE0 / sub_4E9C40

void GObjPC_SendStorageUpdate(DWORD dwOwnerID, CGObjPC* pPC, STORAGE_UPDATE* pUpdate)
{
    BYTE byOperation = pUpdate->m_byOperation;
    if (byOperation == 4 || byOperation == 5)
        BSAssertFail();

    CGObjChar* pOwner;
    CGStorage* pStorage;
    if (dwOwnerID == pPC->m_dwGameID)
    {
        pOwner = pPC;
        pStorage = pUpdate->m_byOperation == 2 ? &pPC->m_Chest : &pPC->m_Inventory;
    }
    else
    {
        pOwner = Game_FindObjectByID(dwOwnerID);
        if (!pOwner || !pOwner->IsChar())
            return;
        pStorage = &pOwner->m_Inventory;
    }
    if (!pStorage)
        return;

    // The gold a pet picked up for a party that shares the items: only its owner is told.
    if (pUpdate->m_bySlot == STORAGE_SLOT_GOLD && pPC->m_pParty &&
        (((const BYTE*)pPC->m_pParty)[0x10] & 2))
    {
        CGObjChar* pPet = Game_FindObjectByID(pUpdate->m_dwOwnerID);
        if (pPet && pPet->IsCOS() == 1)
            NotifyPetOwner(pPet, pUpdate);
        return;
    }

    CMsg* pMsg = pPC->AllocMsgForPeer(0xB034);
    BYTE byResult = 1;
    pMsg->WriteBytes(&byResult, 1);
    Msg_WriteStorageUpdate(pMsg, pUpdate, 1);

    switch (pUpdate->m_byOperation)
    {
    case 0x06:
    case 0x0E:
    case 0x11:
    case 0x15:
    case 0x1C:
    {
        if (pUpdate->m_bySlot == STORAGE_SLOT_GOLD)
        {
            DWORD dwGold = (DWORD)pUpdate->m_List.anValue[0];
            pMsg->WriteBytes(&dwGold, 4);
            break;
        }
        CGItem* pItem = pStorage->GetItem(pUpdate->m_bySlot);
        if (!pItem)
        {
            DWORD dwZero = 0;
            if (pUpdate->m_byOperation == 0x11 && pOwner->IsCart() &&
                pOwner->GetLifeState() == 2)
            {
                pMsg->WriteBytes(&dwZero, 4);
            }
            else if (pUpdate->m_adwParam[0] &&
                     (pUpdate->m_byOperation == 0x06 || pUpdate->m_byOperation == 0x11))
            {
                pMsg->WriteBytes(&dwZero, 4);
            }
            break;
        }
        BYTE byOp = pUpdate->m_byOperation;
        BOOL bPetNotice = FALSE;
        if (byOp == 0x06 || byOp == 0x1C)
        {
            if (pItem->IsQuest_n_EventItem())
                pPC->RaiseEvent2(9, 0, pItem);
            bPetNotice = TRUE;
        }
        else if (byOp == 0x11)
        {
            if (pPC->IHaveCart())
            {
                GetSingleton_CGame();
                Game_OnTraderCart(pPC->m_dwGameID);
            }
            bPetNotice = TRUE;
        }
        else if (byOp == 0x0E && pItem->IsQuest_n_EventItem())
        {
            pPC->RaiseEvent2(9, 0, pItem);
        }
        // A pick-up by another pet than the player's pick-up pet: its owner is told too.
        DWORD dwPetID = pUpdate->m_dwOwnerID;
        if (bPetNotice && dwPetID && dwPetID != pPC->m_dwGameID)
        {
            CGObjCOS* pPickupPet = GObjPC_FindPickupPet((BYTE*)&pPC->m_COSManager);
            if (!pPickupPet || dwPetID != pPickupPet->m_dwGameID)
            {
                CGObjChar* pPet = Game_FindObjectByID(dwPetID);
                if (pPet)
                {
                    if (pPet->IsCOS() != 1)
                        BSAssertFail();
                    if (pPet->IsCOS() == 1)
                        NotifyPetOwner(pPet, pUpdate);
                }
            }
        }
        CMsgStream& stream = AttachPCDataStream(pMsg);
        pItem->WriteToStream(&stream, 1);
        stream.Detach(pMsg);
        break;
    }
    case 0x07:
    case 0x0A:
    case 0x12:
    {
        CGItem* pItem = (CGItem*)(void*)Game_FindObjectByID(pUpdate->m_adwParam[2]);
        if (!pItem)
            break;
        if ((DWORD_PTR)pItem != pUpdate->m_adwParam[1])
            BSAssertFail();
        if (pItem->m_dwPickOwnerJID != 0xFFFFFFFF)
            BSAssertFail();
        if (pItem->m_pOwner)
            GObjPC_Disconnect(pPC, 4);
        else if (pUpdate->m_dw118)
            GItem_SetPickOwner(pItem, pUpdate->m_dw118);
        else
            pItem->ReleasePickOwner();
        break;
    }
    case 0x09:
    {
        DWORD dwRefObjID = pUpdate->m_adwParam[1];
        const RefObjCommon* pRefObj = (const RefObjCommon*)GameReferenceData_FindObj(
            GetSingleton_CGameReferenceData(), dwRefObjID);
        if (pRefObj && InstanceItem_IsTypeID(pRefObj->TypeID, 3, 9))
            pPC->RaiseEvent2(0x15, 0, (void*)pRefObj->CodeName128.c_str());
        break;
    }
    case 0x08:
    case 0x2B:
    {
        CGItem* pItem = pStorage->GetItem(pUpdate->m_bySlot);
        WORD wTypeID;
        if (pItem && RefObj_TypeIdIsClass0C(*pItem->GetTID(&wTypeID)))
            pPC->RaiseEvent2(0x27, 0, pItem);
        GObjPC_ApplyUpdatePrice(pPC, pUpdate);
        break;
    }
    case 0x13:
    case 0x18:
        GObjPC_ApplyUpdatePrice(pPC, pUpdate);
        break;
    case 0x03:
    {
        CGItem* pItem = pStorage->GetItem(pUpdate->m_bySlot);
        if (pItem && pItem->IsQuest_n_EventItem())
            pPC->RaiseEvent2(0x20, 0, pItem);
        break;
    }
    case 0x02:
    {
        CGItem* pItem = pStorage->GetItem(pUpdate->m_bySlot);
        if (pItem && pItem->IsQuest_n_EventItem())
            pPC->RaiseEvent2(0x3B, 0, pItem);
        break;
    }
    case 0x2A:
    {
        DWORD dwZero = 0;
        pMsg->WriteBytes(&dwZero, 4);
        break;
    }
    default:
        break;
    }

    byOperation = pUpdate->m_byOperation;
    if (byOperation == 0x2B && pUpdate->m_pPC)
        GObjPC_ReleaseTokens(pUpdate->m_pPC);
    byOperation = pUpdate->m_byOperation;
    if (byOperation == 0x18 || byOperation == 0x2B || byOperation == 0x13 || byOperation == 0x08)
    {
        // The rent infos of the new items.
        CMsgStream& stream = AttachPCDataStream(pMsg);
        int nSlots = (BYTE)pUpdate->m_vec64.size();
        for (int i = 0; i < nSlots; ++i)
        {
            CGItem* pItem = pStorage->GetItem(pUpdate->m_vec64.at(i));
            if (pItem)
                pItem->GetRecord()->WriteRentItemInfo(&stream, 1);
        }
        stream.Detach(pMsg);
    }
    pPC->SendMsgToPeer(pMsg);
}

void GObjPC_ApplyUpdatePrice(CGObjPC* pPC, STORAGE_UPDATE* pUpdate)
{
    const RefPrice& price = *(const RefPrice*)&pUpdate->m_List;

    // The silk currencies 1, 2 and 4 (the masks 2, 4 and 0x10).
    RefPrice_GetCurrencyTypeTable();
    BOOL bSilk = (price.dwMask & 2) != 0;
    if (!bSilk)
    {
        RefPrice_GetCurrencyTypeTable();
        bSilk = (price.dwMask & 4) != 0;
    }
    if (!bSilk)
    {
        RefPrice_GetCurrencyTypeTable();
        bSilk = (price.dwMask & 0x10) != 0;
    }
    if (bSilk)
    {
        if (price.aCost[1] >= 0x7FFFFFFF || price.aCost[2] >= 0x7FFFFFFF ||
            price.aCost[4] >= 0x7FFFFFFF)
        {
            BSAssertFail();
        }
        GObjPC_SetSilk((int)price.aCost[1], (int)price.aCost[2], (int)price.aCost[4], pPC, 1);
    }

    RefPrice_GetCurrencyTypeTable();
    if (price.dwMask & 8)
    {
        if (price.aCost[3] >= 0x7FFFFFFF)
            BSAssertFail();
        if (!g_pGuildManager)
            BSAssertFail();
        GuildManager_ChangeValue(g_pGuildManager, 6, pUpdate->m_dwGuildID, pPC->GetJID(),
                                 -(int)price.aCost[3]);
        return;
    }

    RefPrice_GetCurrencyTypeTable();
    if (!(price.dwMask & 0x20))
        return;
    if (price.aCost[5] >= 0x7FFFFFFF)
        BSAssertFail();
    DWORD dwCharID = (DWORD)pPC->GetID64();
    CTrainingCampCommon* pCamp = pPC->m_pTrainingCamp;
    if (!pCamp)
        return;
    TrainingCampMember* pMember = pCamp->FindMember(dwCharID);
    if (!pMember)
        return;
    int nHonor = TrainingCampMember_OffsetHonorPoint(pMember, -(int)price.aCost[5]);
    TrainingCamp_OnMemberChanged(pCamp, dwCharID, 3, nHonor);
}

void __stdcall GObjPC_OnEquipMoved(CGObjPC* pPC, STORAGE_UPDATE* pUpdate,
                                   std::vector<CGItem*>* pvecEquipped,
                                   std::vector<CGItem*>* pvecUnequipped)
{
    // The kind of the move: 1 an inventory move, 2 an avatar move (0x23 / 0x24), 4 the drop of
    // an equipped item (operation 7); 0x4000 an item put on, 0x8000 an item taken off.
    CGStorage* pStorage = NULL;
    DWORD dwKind = 0;
    BYTE byOperation = pUpdate->m_byOperation;
    if (byOperation == 0 && (pUpdate->m_byMoveType == 0 || pUpdate->m_byMoveType == 3))
    {
        pStorage = &pPC->m_Inventory;
        BYTE bySrc = pUpdate->m_bySrcSlot;
        dwKind = 1;
        if (bySrc >= INVENTORY_EQUIP_SLOTS)
        {
            if (bySrc < INVENTORY_SLOT_LIMIT && pUpdate->m_bySlot < INVENTORY_EQUIP_SLOTS)
                dwKind = 0x4001;
        }
        else if (pUpdate->m_bySlot >= INVENTORY_EQUIP_SLOTS &&
                 pUpdate->m_bySlot < INVENTORY_SLOT_LIMIT)
        {
            dwKind |= 0x8000;
        }
    }
    else if (byOperation == 0x23 || byOperation == 0x24)
    {
        dwKind = 2;
        if (byOperation == 0x24)
        {
            pStorage = &pPC->m_AvatarInventory;
            dwKind = 0x4002;
        }
        if (byOperation == 0x23)
        {
            pStorage = &pPC->m_Inventory;
            dwKind |= 0x8000;
        }
    }
    else if (byOperation == 7 && pUpdate->m_bySrcSlot < INVENTORY_EQUIP_SLOTS)
    {
        dwKind = 4;
    }

    if (!(dwKind & 3))
    {
        if (!(dwKind & 4))
            return;
        CGItem* pItem = (CGItem*)pUpdate->m_adwParam[1];
        if (!pItem)
            return;
        CMsg* pMsg = GameMsg_Alloc(0x3039);
        DWORD dwRefObjID = pItem->GetRefObjID();
        pMsg->WriteBytes(&pPC->m_dwGameID, 4);
        pMsg->WriteBytes(&pUpdate->m_bySrcSlot, 1);
        pMsg->WriteBytes(&dwRefObjID, 4);
        GObj_SendToRegion(pPC, pMsg);
        if (pItem->IsJobEquip())
            return;
        pvecUnequipped->push_back(pItem);
        if (pItem->IsJobSuit())
            GObjChar_4E0B20(pPC, 4);
        return;
    }

    if (dwKind & 0x4000)
    {
        CGItem* pItem = pStorage->GetItem(pUpdate->m_bySlot);
        if (!pItem)
            return;
        if (GItem_IsVisibleEquip(pItem) == 1)
        {
            CMsg* pMsg = GameMsg_Alloc(0x3038);
            pMsg->WriteBytes(&pPC->m_dwGameID, 4);
            pMsg->WriteBytes(&pUpdate->m_bySlot, 1);
            CMsgStream& stream = AttachPCDataStream(pMsg);
            pItem->WriteToStream(&stream, 2);
            stream.Detach(pMsg);
            GObj_SendToRegion(pPC, pMsg);
        }
        if (pItem->IsEquip() == 1)
        {
            pvecEquipped->push_back(pItem);
            BindingOptionOP_OnEquip(pPC->m_apBindingOptionOP[2], pPC, pItem);
            pPC->RaiseEvent2(0x0C, 0, pItem);
            if (pItem->IsJobSuit())
            {
                pPC->m_dw2178 = 0x0A;
                BYTE byJob;
                if (pItem->IsTraderSuit())
                    byJob = 1;
                else if (pItem->IsJobSuitType2())
                    byJob = 2;
                else
                    byJob = 3;
                GObjChar_4E0B20(pPC, byJob);
            }
        }
        // A swap: the item that was in the equipment slot is taken off.
        if (pUpdate->m_byMoveType != 3)
            return;
        CGItem* pFrom = pStorage->GetItem(pUpdate->m_bySrcSlot);
        if (!pFrom)
        {
            LogPrintf(0x2000000, "Equip swapping, from slot is null while [Name: %s]",
                      pPC->GetCharName());
            return;
        }
        if (!pFrom->IsEquip())
            return;
        pvecUnequipped->push_back(pFrom);
        BindingOptionOP_OnUnequip(pPC->m_apBindingOptionOP[2], pPC, pFrom);
        return;
    }

    if (!(dwKind & 0x8000))
        return;
    CGItem* pItem = pStorage->GetItem(pUpdate->m_bySlot);
    if (!pItem)
        return;
    if (GItem_IsVisibleEquip(pItem) == 1)
    {
        CMsg* pMsg = GameMsg_Alloc(0x3039);
        DWORD dwRefObjID = pItem->GetRefObjID();
        pMsg->WriteBytes(&pPC->m_dwGameID, 4);
        pMsg->WriteBytes(&pUpdate->m_bySrcSlot, 1);
        pMsg->WriteBytes(&dwRefObjID, 4);
        GObj_SendToRegion(pPC, pMsg);
    }
    if (pItem->IsEquip() != 1)
        return;
    pvecUnequipped->push_back(pItem);
    BindingOptionOP_OnUnequip(pPC->m_apBindingOptionOP[2], pPC, pItem);
    if (pItem->IsJobSuit())
        GObjChar_4E0B20(pPC, 4);
}
