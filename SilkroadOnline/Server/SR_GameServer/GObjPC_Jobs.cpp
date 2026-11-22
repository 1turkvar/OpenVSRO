// The database jobs of CGObjPC: the save of the character data (slot 157), the statements of
// slot 320, the post of a game DB job, the error answer, the NPC of an interaction request and
// the payment of a repair.

#include <string>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/AQBase.h"
#include "SR_GameServer/AsyncQuery_CharDataLoader.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/PCClientConfig.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GItemExpendable.h"
#include "SR_GameServer/TJ_CompositeItemKeeperForPet.h"
#include "SR_GameServer/GObjNPCNPC.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPC_Jobs.h"
#include "SR_GameServer/GStorage.h"
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/GObjRelationMgr.h"

namespace
{

inline CInstancePC* PCRecord(CGObjPC* pPC)
{
    return (CInstancePC*)pPC->m_pRecord;
}

// The type filter of the NPC of an interaction request (only its low word is set; the high
// word is what the stack held).
const WORD INTERACTION_NPC_TYPE_FILTER = 0x146;

const WORD ERROR_NO_INTERACTION = 0x1C0D;

} // namespace

// CGObjPC::vf157 (0x4E64D0): a negative ExpOffset is logged and set to 0; then the character
// data saver for (nArg1, nArg2), which goes back to its pool when it has nothing to save.
BOOL CGObjPC::BackupData(int nArg1, int nArg2)
{
    CInstancePC* pRecord = PCRecord(this);
    if (pRecord->ExpOffset < 0)
    {
        LogPrintf(0x1000000,
                  "%s: ExpOffset is minus while saving char data!: ExpOffset: %I64d "
                  "[CurLvl: %d, MaxLvl: %d]",
                  GetCharName(), pRecord->ExpOffset, (int)pRecord->CurLevel,
                  (int)pRecord->MaxLevel);
        PCRecord(this)->SetColumn(&InstancePCData::ExpOffset, (__int64)0);
    }
    AQ_CharDataSaver* pJob = AQ_CharDataSaver::Alloc();                // sub_441200
    if (!pJob->Init(this, nArg1, nArg2))
    {
        // Returns what slot 3 of the job leaves in eax.
        pJob->ReturnToPool();
        return FALSE;
    }
    return GameDBJob_Post(pJob, 1);
}

// CGObjPC::vf320 (0x4E63F0): the statements of the parts of the mask into the list (nArg1):
// 0x80 the base, 0x40 the inventory, always the COS, 0x10 the quests, 0x01 the chest, 0x100 the
// timed jobs, 0x200 the position, 0x400 the trijob block, 0x800 the client configuration. The
// CharID of the record is asserted.
void CGObjPC::BackupDB(int nArg1, int nArg2, DWORD dwGameID)
{
    if (!PCRecord(this)->CharID)
        BSAssertFail();
    StringList* pList = (StringList*)nArg1;
    if (nArg2 & 0x80)
        CGObjChar::BackupDB(nArg1, nArg2, 0);
    if (nArg2 & 0x40)
        m_Inventory.CollectUpdateQueries(pList);
    m_COSManager.BackupDB((int)pList, (BYTE)nArg2, dwGameID);
    if (nArg2 & 0x10)
        QuestManager_CollectUpdateQueries(pList, &m_QuestManager);
    if (nArg2 & 0x01)
        m_Chest.CollectUpdateQueries(pList);
    if (nArg2 & 0x100)
        m_TimedJobMgr.CollectUpdateQueries(pList);
    if (nArg2 & 0x200)
        m_WorldContext.CollectSaveQuery(pList);
    if (nArg2 & 0x400)
        TrijobBlock_CollectUpdateQueries(&m_Trijob, pList);
    if (nArg2 & 0x800)
        m_ClientConfig.CollectUpdates(pList);
}

// sub_4E7350: the overlap task of the main process (index 1 for nTask 1, else 0); without one
// (asserted) the job goes back to its pool and the result is FALSE.
BOOL GameDBJob_Post(AQ_Base* pJob, int nTask)
{
    CMainProcess* pMain = g_pMainProcess;
    if (!pMain)
    {
        BSAssertFail();
        pMain = g_pMainProcess;
    }
    int nIndex = (nTask == 1) ? 1 : 0;
    CTask* pTask = NULL;
    if (nIndex > 6)
        BSAssertFail();
    else
        pTask = pMain->m_apOverlapTask[nIndex];
    if (!pTask)
    {
        BSAssertFail();
        pJob->ReturnToPool();
        return FALSE;
    }
    if (!pMain)
        BSAssertFail();
    return (BYTE)pMain->PostJobToTask(pJob, pTask);
}

// sub_4E7250: the answer 2 with the error.
void GObjPC_SendError(CGObjPC* pPC, WORD wOpcode, WORD wError)
{
    CMsg* pMsg = pPC->AllocMsgForPeer(wOpcode);
    BYTE byResult = 2;
    *pMsg << byResult;
    *pMsg << wError;
    pPC->SendMsgToPeer(pMsg);
}

// sub_4E72A0: the NPC of the ID for an interaction of the player (the type filter 0x146); in
// range (1) it must be a NPC NPC (asserted) related to the player (the first relation of the
// player in the relation map of the NPC): 1, else 0x1C0D; otherwise the result of the find.
WORD GObjPC_FindInteractionNPC(CGObjPC* pPC, CGObjChar** ppNPC, DWORD dwTargetID)
{
    // BUG(GS-692): the original sets only the low word of the pushed filter.
    DWORD dwFilter = INTERACTION_NPC_TYPE_FILTER;
    *ppNPC = NULL;
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, ppNPC, dwFilter);
    if (wResult != 1)
        return wResult;
    if (!(*ppNPC)->IsNPCNPC())
        BSAssertFail();
    CGObjRelation* pRelation = pPC->m_RelationMgr.GetRelation(0);
    if (Map20_HasLowerBound(&(*ppNPC)->m_RelationMgr, (DWORD)pRelation))
        return 1;
    return ERROR_NO_INTERACTION;
}

// sub_4E7210: slot 312 with the repair points; on 1 the gold is paid (reason 0x18).
void GObjPC_ApplyRepair(CGObjChar* pPC, BYTE bySlot, int nRepair, __int64 nGold)
{
    CGObjPC* pPlayer = static_cast<CGObjPC*>(pPC);
    int nResult = GObjPC_OffsetItemDurability(pPlayer, bySlot, nRepair);
    if (nResult == 1)
        pPlayer->OffsetGold(-nGold, 0x18, nResult, 0);
}
