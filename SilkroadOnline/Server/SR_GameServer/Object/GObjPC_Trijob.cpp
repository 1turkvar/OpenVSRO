// GObjPC_Trijob.cpp: the job (trader / hunter / thief) requests of a player at the job NPCs
// (part 42, 0xB0E1 .. 0xB0E6). The database work goes through AQ_Trijob (AQTrijob.h), its
// answers through GObjPC_Query.cpp.

#include <string>
#include <string.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/AsyncQuery_Trijob.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GItemExpendable.h"
#include "SR_GameServer/GObj.h"              // TrijobBlock_GetType
#include "SR_GameServer/GObjNPCNPC.h"         // GObjPC_SendTrijobState, TrijobBlock_SetTraderValue20
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameInstance.h"       // GameReferenceData_FindWorldRef
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/GObjCOS.h"             // GObjPC_GetTrijobValue
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjExtern.h"          // GObjChar_Sub5237A0
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPC_Jobs.h"
#include "SR_GameServer/GObjPC_Query.h"
#include "SR_GameServer/Object/GObjPC_Requests.h"
#include "SR_GameServer/LogBuilder.h"

// Provided by GS1: sub_404B60 (string in eax, message in ecx): a string of the message (WORD
// length, characters).
void Msg_ReadString(std::string* pstrOut, CMsg* pMsg);
// sub_572340 (quest manager in ebx; GObjPC_QuestManager.cpp): 1 refuses leaving the job (0x482E).
int QuestManager_Sub572340(CGObjPC_QuestManager* pMgr);
// sub_60E1E0 / sub_60E200: PC_TRIJOB_BLOCK::GetReward / ClearReward (GObjPC.h).
// Provided by GS80: sub_60E3D0 / sub_60E4D0 (block in eax): BYTE values of the trader's trijob
// record for the state 0x34D5 (sub_60E4D0 0: no safe trade running).
BYTE TrijobBlock_Sub60E3D0(void* pBlock);
BYTE TrijobBlock_Sub60E4D0(void* pBlock);
// sub_5B9750 (GuildWarManager.cpp; block in eax, index in dl, manager in ecx): the association
// reputation values of the index (0, 1); FALSE on failure.
BOOL GuildWarManager_GetReputation(ASSOCIATION_REPUTATION* pOut, BYTE byIndex,
                                   CGuildWarManager* pMgr);

namespace
{

const WORD MSG_TRIJOB_JOIN_ACK      = 0xB0E1;
const WORD MSG_TRIJOB_LEAVE_ACK     = 0xB0E2;
const WORD MSG_TRIJOB_NICKNAME_ACK  = 0xB0E3;
const WORD MSG_TRIJOB_RANKING_ACK   = 0xB0E4;
const WORD MSG_TRIJOB_REWARD_ACK    = 0xB0E5;
const WORD MSG_TRIJOB_OLD_DATA_ACK  = 0xB0E6;

// The interaction kinds of the job NPCs (GObjChar_HasInteraction): job types 1 .. 3.
const BYTE INTERACTION_TRIJOB_FIRST = 20;

const WORD TRIJOB_ERR_GOLD          = 0x4807;
const WORD TRIJOB_ERR_INTERACTION   = 0x480F;
const WORD TRIJOB_ERR_LEVEL         = 0x4819;
const WORD TRIJOB_ERR_HAS_JOB       = 0x4820;
const WORD TRIJOB_ERR_NO_JOB_STATE  = 0x4822;
const WORD TRIJOB_ERR_NAME          = 0x4823;
const WORD TRIJOB_ERR_SERVICE       = 0x4824;
const WORD TRIJOB_ERR_TYPE          = 0x4828;
const WORD TRIJOB_ERR_NO_REWARD     = 0x482A;
const WORD TRIJOB_ERR_QUEST         = 0x482E;

// The lowest level that may join a job; the fee is 5000 per level above it.
const BYTE TRIJOB_MIN_LEVEL         = 20;
const int  TRIJOB_JOIN_FEE          = 5000;
// A new nick name costs 50000 per level when the player has one.
const int  TRIJOB_RENAME_FEE        = 50000;
// The length of a nick name (2 .. 12).
const size_t TRIJOB_NAME_MIN        = 2;
const size_t TRIJOB_NAME_MAX        = 12;
// The job state slot 71 answers for a player in a job.
const BYTE TRIJOB_JOB_STATE         = 4;
// A player who leaves a hunter / thief job may not join for a week (timed job 2 / 2).
const DWORD TRIJOB_REJOIN_DELAY     = 604800;

// The ranking data of the reference data (CGameReferenceData +0x990 by job type for kind 0,
// +0x9A0 for kind 1): the packet bytes of one ranking.
struct TRIJOB_RANKING_DATA
{
    void*   pVtbl;          // +00
    BYTE*   pData;          // +04
    int     nPos;           // +08
    int     nSize;          // +0C
    int     nCapacity;      // +10
};

inline std::vector<TRIJOB_RANKING_DATA*>* RefData_TrijobRankings(CGameReferenceData* pRef,
                                                                 int nOffset)
{
    return (std::vector<TRIJOB_RANKING_DATA*>*)((BYTE*)pRef + nOffset);
}

// The answer of the job request with the job data, posted with the flag; 2 when the job cannot be
// built or posted.
BOOL PostTrijobJob(CGObjPC* pPC, int nKind, const TRIJOB_JOB_DATA& data, int nPostFlag)
{
    AQ_Trijob* pJob = AQ_Trijob::Alloc();
    if (!pJob->Init(pPC, nKind, data))
    {
        pJob->ReturnToPool();
        return FALSE;
    }
    return GameDBJob_Post(pJob, nPostFlag);
}

void SendNickNameError(CGObjPC* pPC, WORD wError, BYTE byKind, const std::string& strName)
{
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_TRIJOB_NICKNAME_ACK);
    BYTE byFlag = 2;
    pAck->WriteBytes(&byFlag, 1);
    pAck->WriteBytes(&wError, 2);
    pAck->WriteBytes(&byKind, 1);
    *pAck << strName.c_str();
    pPC->SendMsgToPeer(pAck);
}

void SendRankingError(CGObjPC* pPC, WORD wError, BYTE byType, BYTE byKind)
{
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_TRIJOB_RANKING_ACK);
    BYTE byFlag = 2;
    pAck->WriteBytes(&byFlag, 1);
    pAck->WriteBytes(&wError, 2);
    pAck->WriteBytes(&byType, 1);
    pAck->WriteBytes(&byKind, 1);
    pPC->SendMsgToPeer(pAck);
}

void SendRewardError(CGObjPC* pPC, WORD wError, BYTE byOp)
{
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_TRIJOB_REWARD_ACK);
    BYTE byFlag = 2;
    pAck->WriteBytes(&byFlag, 1);
    pAck->WriteBytes(&wError, 2);
    pAck->WriteBytes(&byOp, 1);
    pPC->SendMsgToPeer(pAck);
}

} // namespace

// The NPC ID and the job type (1 .. 3) are read. A player from level 20 without a job, with the
// fee of 5000 x (level - 20) and without the rejoin delay joins: a trader through
// _InsertCharTrijobSafeTradeData (kind 6, posted with 1), the others through
// _QueryOldTrijobInfo (kind 0, posted with 0). Only byte 0 of the job data is set.
void GObjPC_OnTrijobJoinReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    BYTE byType = pMsg->ReadForwardOnly<BYTE>();
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwTargetID) != 1)
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_JOIN_ACK, 3);
        return;
    }
    BYTE byInteraction;
    switch (byType)
    {
    case 1:
    case 2:
    case 3:
        byInteraction = (BYTE)(INTERACTION_TRIJOB_FIRST + byType - 1);
        break;
    default:
        GObjPC_SendError(pPC, MSG_TRIJOB_JOIN_ACK, TRIJOB_ERR_TYPE);
        return;
    }
    if (!GObjChar_HasInteraction(pNPC, byInteraction))
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_JOIN_ACK, TRIJOB_ERR_INTERACTION);
        return;
    }
    if (pPC->GetLevel() < TRIJOB_MIN_LEVEL)
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_JOIN_ACK, TRIJOB_ERR_LEVEL);
        return;
    }
    if (TrijobBlock_GetType(&pPC->m_Trijob))
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_JOIN_ACK, TRIJOB_ERR_HAS_JOB);
        return;
    }
    CInstancePC* pRecord = (CInstancePC*)pPC->m_pRecord;
    if (pRecord->RemainGold < (__int64)(TRIJOB_JOIN_FEE * (pPC->GetLevel() - TRIJOB_MIN_LEVEL)))
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_JOIN_ACK, TRIJOB_ERR_GOLD);
        return;
    }
    if (GObjServiceSet_HasEntry((GOBJ_SERVICE_SET*)&pPC->m_TimedJobMgr, 2, 2) == 1)
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_JOIN_ACK, TRIJOB_ERR_SERVICE);
        return;
    }
    TRIJOB_JOB_DATA data;
    data.byValue = byType;
    BOOL bPosted;
    if (byType == 1)
        bPosted = PostTrijobJob(pPC, TRIJOB_INSERT_SAFE_TRADE, data, 1);
    else
        bPosted = PostTrijobJob(pPC, TRIJOB_QUERY_OLD_INFO, data, 0);
    if (!bPosted)
        GObjPC_SendError(pPC, MSG_TRIJOB_JOIN_ACK, 2);
}

// The NPC ID is read; the player leaves his job at its NPC. A trader leaves through
// _DeleteCharTrijobSafeTradeData (kind 7); a hunter / thief at once with the rejoin delay, the
// save and {1}.
void GObjPC_OnTrijobLeaveReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwTargetID) != 1)
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_LEAVE_ACK, 3);
        return;
    }
    BYTE byType = TrijobBlock_GetType(&pPC->m_Trijob);
    if (byType < 1 || byType > 3)
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_LEAVE_ACK, TRIJOB_ERR_TYPE);
        return;
    }
    if (!GObjChar_HasInteraction(pNPC, (BYTE)(INTERACTION_TRIJOB_FIRST + byType - 1)))
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_LEAVE_ACK, TRIJOB_ERR_INTERACTION);
        return;
    }
    if (pPC->GetJobState() != TRIJOB_JOB_STATE)
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_LEAVE_ACK, TRIJOB_ERR_NO_JOB_STATE);
        return;
    }
    if (QuestManager_Sub572340(&pPC->m_QuestManager) == 1)
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_LEAVE_ACK, TRIJOB_ERR_QUEST);
        return;
    }
    if (TrijobBlock_GetType(&pPC->m_Trijob) == 1)
    {
        TRIJOB_JOB_DATA data;
        data.byValue = TrijobBlock_GetType(&pPC->m_Trijob);
        if (!PostTrijobJob(pPC, TRIJOB_DELETE_SAFE_TRADE, data, 0))
            GObjPC_SendError(pPC, MSG_TRIJOB_LEAVE_ACK, 2);
        return;
    }
    GObjPC_RegisterTimedJob(pPC, 2, 2, TRIJOB_REJOIN_DELAY, 0, 0, 0, 0, 0, 0, 0);
    TrijobBlock_Sub60DB70(&pPC->m_Trijob);
    // byte_AE07FC: the empty text.
    GObj_PassTextToRecord("", pPC);
    pPC->BackupData(0x480, 0);
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_TRIJOB_LEAVE_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pPC->SendMsgToPeer(pAck);
}

// The NPC ID, the kind and the nick name are read. Kind 0 asks whether the name may be taken
// (_CanAssignThisNickName, kind 1), kind 1 takes it (_AssignNickName, kind 2; 2 .. 12
// characters, 50000 x level gold when the player has a nick name). Both are posted with 1. An
// error answers {2, error, kind, name}.
void GObjPC_OnTrijobNickNameReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    BYTE byKind = pMsg->ReadForwardOnly<BYTE>();
    std::string strName;
    Msg_ReadString(&strName, pMsg);
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwTargetID) != 1)
    {
        SendNickNameError(pPC, 3, byKind, strName);
        return;
    }
    BYTE byType = TrijobBlock_GetType(&pPC->m_Trijob);
    if (byType < 1 || byType > 3)
    {
        SendNickNameError(pPC, TRIJOB_ERR_TYPE, byKind, strName);
        return;
    }
    if (!GObjChar_HasInteraction(pNPC, (BYTE)(INTERACTION_TRIJOB_FIRST + byType - 1)))
    {
        SendNickNameError(pPC, TRIJOB_ERR_INTERACTION, byKind, strName);
        return;
    }
    if (pPC->GetJobState() != TRIJOB_JOB_STATE)
    {
        SendNickNameError(pPC, TRIJOB_ERR_NO_JOB_STATE, byKind, strName);
        return;
    }
    if (!g_pGame)
        BSAssertFail();
    if (!g_pGame->IsValidCharName(strName))
    {
        SendNickNameError(pPC, TRIJOB_ERR_NAME, byKind, strName);
        return;
    }
    int nJobKind = TRIJOB_ASSIGN_NICKNAME;
    if (!byKind)
    {
        nJobKind = TRIJOB_CAN_ASSIGN_NICKNAME;
    }
    else if (byKind == 1)
    {
        if (strName.size() > TRIJOB_NAME_MAX || strName.size() < TRIJOB_NAME_MIN)
        {
            SendNickNameError(pPC, TRIJOB_ERR_NAME, byKind, strName);
            return;
        }
        CInstancePC* pRecord = (CInstancePC*)pPC->m_pRecord;
        if (lstrlenA(pPC->GetNickName()) > 0 &&
            pRecord->RemainGold < (__int64)(TRIJOB_RENAME_FEE * pPC->GetLevel()))
        {
            SendNickNameError(pPC, TRIJOB_ERR_GOLD, byKind, strName);
            return;
        }
    }
    else
    {
        SendNickNameError(pPC, TRIJOB_ERR_INTERACTION, byKind, strName);
        return;
    }
    char szName[0x40];
    // BUG(GS-830): kind 0 does not limit the name length; strcpy_s fails on 64 characters.
    strcpy_s(szName, sizeof(szName), strName.c_str());
    TRIJOB_JOB_DATA data;
    memcpy(&data, szName, sizeof(data));
    if (!PostTrijobJob(pPC, nJobKind, data, 1))
        SendNickNameError(pPC, 2, byKind, strName);
}

// The NPC ID, the job type (1 .. 3) and the kind (0, 1) are read; the ranking data of the
// reference data is answered {1, type, kind, the bytes}.
void GObjPC_OnTrijobRankingReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    BYTE byType = pMsg->ReadForwardOnly<BYTE>();
    BYTE byKind = pMsg->ReadForwardOnly<BYTE>();
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwTargetID) != 1)
    {
        SendRankingError(pPC, 3, byType, byKind);
        return;
    }
    if (!byType || byType > 3)
    {
        SendRankingError(pPC, TRIJOB_ERR_TYPE, byType, byKind);
        return;
    }
    TRIJOB_RANKING_DATA* pData;
    if (!byKind)
    {
        pData = RefData_TrijobRankings(GetSingleton_CGameReferenceData(), 0x990)->at(byType - 1);
    }
    else if (byKind == 1)
    {
        pData = RefData_TrijobRankings(GetSingleton_CGameReferenceData(), 0x9A0)->at(byType - 1);
    }
    else
    {
        SendRankingError(pPC, TRIJOB_ERR_INTERACTION, byType, byKind);
        return;
    }
    pData->nPos = 0;
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_TRIJOB_RANKING_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pAck->WriteBytes(&byType, 1);
    pAck->WriteBytes(&byKind, 1);
    int nPos = pData->nPos;
    int nSize = pData->nSize;
    if (nPos < 0 || nPos >= pData->nCapacity)
        BSAssertFail();
    pAck->WriteBytes(pData->pData + nPos, (WORD)nSize);
    pPC->SendMsgToPeer(pAck);
}

// The NPC ID and the operation are read. A hunter / thief sees the reward of his job (op 0,
// {1, 0, reward}) or takes it as gold (op 1, {1, 1, reward}, the save and the log 96).
void GObjPC_OnTrijobRewardReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    BYTE byOp = pMsg->ReadForwardOnly<BYTE>();
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwTargetID) != 1)
    {
        SendRewardError(pPC, 3, byOp);
        return;
    }
    BYTE byInteraction;
    switch (TrijobBlock_GetType(&pPC->m_Trijob))
    {
    case 2:
        byInteraction = 21;
        break;
    case 3:
        byInteraction = 22;
        break;
    default:
        SendRewardError(pPC, TRIJOB_ERR_TYPE, byOp);
        return;
    }
    if (!GObjChar_HasInteraction(pNPC, byInteraction))
    {
        SendRewardError(pPC, TRIJOB_ERR_INTERACTION, byOp);
        return;
    }
    if (!byOp)
    {
        DWORD dwReward = pPC->m_Trijob.GetReward();
        CMsg* pAck = pPC->AllocMsgForPeer(MSG_TRIJOB_REWARD_ACK);
        BYTE byOk = 1;
        pAck->WriteBytes(&byOk, 1);
        pAck->WriteBytes(&byOp, 1);
        pAck->WriteBytes(&dwReward, 4);
        pPC->SendMsgToPeer(pAck);
        return;
    }
    if (byOp != 1)
    {
        SendRewardError(pPC, TRIJOB_ERR_INTERACTION, byOp);
        return;
    }
    DWORD dwReward = pPC->m_Trijob.GetReward();
    if (!dwReward)
    {
        SendRewardError(pPC, TRIJOB_ERR_NO_REWARD, byOp);
        return;
    }
    pPC->OffsetGold((__int64)dwReward, 12, 1, 0);
    pPC->m_Trijob.ClearReward();
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_TRIJOB_REWARD_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pAck->WriteBytes(&byOp, 1);
    pAck->WriteBytes(&dwReward, 4);
    pPC->SendMsgToPeer(pAck);
    pPC->BackupData(0x480, 0);
    GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 0x60, dwReward, 0);
}

// The NPC ID is read; the old jobs of the player are queried (_GetOldTrijobData, kind 5).
void GObjPC_OnTrijobOldDataReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwTargetID) != 1)
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_OLD_DATA_ACK, 3);
        return;
    }
    TRIJOB_JOB_DATA data;
    memset(&data, 0, sizeof(data));
    if (!PostTrijobJob(pPC, TRIJOB_GET_OLD_DATA, data, 0))
        GObjPC_SendError(pPC, MSG_TRIJOB_OLD_DATA_ACK, 2);
}

// ---------------------------------------------------------------------------------------------
// Part 43: the trijob state, the AP icon and the association reputation

namespace
{

const WORD MSG_TRIJOB_STATE         = 0x34D5;
const WORD MSG_AP_ICON_STATUS       = 0x34E1;
const WORD MSG_ASSOCIATION_INFO_ACK = 0xB4DF;
const WORD MSG_ASSOCIATION_REP_ACK  = 0xB4E0;

// The level from which the AP icon and the association data are shown.
const BYTE ASSOCIATION_MIN_LEVEL    = 0x69;

// The temples whose game world shows the AP icon (INS_TEMPLE_SELK is compared first, with
// CompareStringA inline).
const char* const s_apszTempleWorld[] =
{
    "INS_TEMPLE_NEIT", "INS_TEMPLE_ANUB", "INS_TEMPLE_ISIS", "INS_TEMPLE_HARO",
    "INS_TEMPLE_SETH", "INS_TEMPLE_DEFAULT",
};

void WriteReputation(CMsg* pMsg, const ASSOCIATION_REPUTATION& rep)
{
    for (int i = 0; i < 9; ++i)
        pMsg->WriteBytes(&rep.ab[i], 1);
    pMsg->WriteBytes(&rep.dw0C, 4);
    pMsg->WriteBytes(&rep.dw10, 4);
}

void SendAssociationFailure(CGObjPC* pPC, CMsg* pAck, BYTE byError)
{
    BYTE byFailed = 1;
    pAck->WriteBytes(&byFailed, 1);
    pAck->WriteBytes(&byError, 1);
    pPC->SendMsgToPeer(pAck);
}

} // namespace

// sub_51A960 (__stdcall player, mask; sub_4C8D10, sub_4F0C90, sub_5237B0, sub_526090,
// sub_60E800, CGObjPC::vf391): only for a trader (type 1). The mask 0x40 / 0x41 ends the safe
// trade, 0x50 starts it (with the values and TRADE_SAFETY_NUM of the reference data), 0x51
// tells it; another mask ends it and asserts.
void GObjPC_SendTrijobState(CGObjChar* pChar, DWORD dwMask)
{
    CGObjPC* pPC = (CGObjPC*)pChar;
    BYTE byMask = (BYTE)dwMask;
    PC_TRIJOB_BLOCK* pBlock = &pPC->m_Trijob;
    if (!pBlock || TrijobBlock_GetType(pBlock) != 1)
        return;
    BYTE bySafetyNum = 0;
    int nSafetyNum = 0;
    if (!g_pGameReferenceData)
        BSAssertFail();
    if (GameReferenceData_GetConfigInt("TRADE_SAFETY_NUM", &nSafetyNum))
        bySafetyNum = (BYTE)nSafetyNum;
    else
        BSAssertFail();
    CMsg* pMsg = pPC->AllocMsgForPeer(MSG_TRIJOB_STATE);
    BYTE byState;
    BYTE byValue;
    BYTE byEnd = 0x40;
    switch (byMask)
    {
    case 0x40:
    case 0x41:
        TrijobBlock_SetTraderValue20(pBlock, 0);
        byState = TrijobBlock_Sub60E4D0(pBlock);
        pMsg->WriteBytes(&byState, 1);
        pMsg->WriteBytes(&byMask, 1);
        break;
    case 0x50:
        TrijobBlock_SetTraderValue20(pBlock, 1);
        byValue = TrijobBlock_Sub60E3D0(pBlock);
        byState = TrijobBlock_Sub60E4D0(pBlock);
        pMsg->WriteBytes(&byState, 1);
        pMsg->WriteBytes(&byMask, 1);
        pMsg->WriteBytes(&byValue, 1);
        pMsg->WriteBytes(&bySafetyNum, 1);
        break;
    case 0x51:
        if (TrijobBlock_Sub60E4D0(pBlock))
        {
            byValue = TrijobBlock_Sub60E3D0(pBlock);
            byState = TrijobBlock_Sub60E4D0(pBlock);
            pMsg->WriteBytes(&byState, 1);
            pMsg->WriteBytes(&byMask, 1);
            pMsg->WriteBytes(&byValue, 1);
            pMsg->WriteBytes(&bySafetyNum, 1);
        }
        else
        {
            byState = TrijobBlock_Sub60E4D0(pBlock);
            pMsg->WriteBytes(&byState, 1);
            pMsg->WriteBytes(&byEnd, 1);
        }
        break;
    default:
        TrijobBlock_SetTraderValue20(pBlock, 0);
        byState = TrijobBlock_Sub60E4D0(pBlock);
        pMsg->WriteBytes(&byState, 1);
        pMsg->WriteBytes(&byEnd, 1);
        BSAssertFail();
        break;
    }
    pPC->SendMsgToPeer(pMsg);
}

// 203 (0x51ABB0): not on a teenage shard; from MaxLevel 105 the player gets 0x34E1 with 1 in a
// temple world (INS_TEMPLE_*) or when sub_572340 of his quests says so, else 0. A world without
// reference asserts and sends nothing.
void CGObjPC::NotifyClientAPIconStatus()
{
    if (!g_pMainProcess)
        BSAssertFail();
    if (g_pMainProcess->m_ShardInfo.bTeenage == 1)
        return;
    BYTE byStatus = 0;
    if (GetMaxLevel() < ASSOCIATION_MIN_LEVEL)
        return;
    if (!g_pGameReferenceData)
        BSAssertFail();
    CGameReferenceData* pRef = g_pGameReferenceData;
    GOBJ_POSITION pos;
    const BYTE* pWorld = GameReferenceData_FindWorldRef(pRef, GetWorldID(&pos)->wGameWorldID);
    if (!pWorld)
    {
        BSAssertFail();
        return;
    }
    const std::string& strName = *(const std::string*)(pWorld + 8);
    int nTempleLen = lstrlenA("INS_TEMPLE_SELK");
    int nNameLen = lstrlenA(strName.c_str());
    BOOL bTemple = CompareStringA(0x400, NORM_IGNORECASE | NORM_IGNOREKANATYPE, strName.c_str(),
                                  nNameLen, "INS_TEMPLE_SELK", nTempleLen) == CSTR_EQUAL;
    const int nTemples = sizeof(s_apszTempleWorld) / sizeof(s_apszTempleWorld[0]);
    for (int i = 0; !bTemple && i < nTemples; ++i)
        bTemple = Util_StrCmpNoCase(strName.c_str(), s_apszTempleWorld[i]) == 0;
    if (bTemple)
        byStatus = 1;
    if (QuestManager_Sub572340(&m_QuestManager) == 1)
        byStatus = 1;
    CMsg* pMsg = AllocMsgForPeer(MSG_AP_ICON_STATUS);
    pMsg->WriteBytes(&byStatus, 1);
    SendMsgToPeer(pMsg);
}

// sub_51AD80 (__thiscall player, request pushed): {kind; kind 0: the NPC ID}: the reputation of
// the two associations (0xB4DF {0, the two blocks}); kind 0 needs an association NPC of another
// side than the player's job (a hunter at the merchant / hunter NPC, a trader or thief at the
// thief NPC: {1, 1}). {1, error}: 3 no job, 4 below MaxLevel 105, 2 no such NPC, 0 a failure.
void GObjPC_OnAssociationInfoReq(CGObjPC* pPC, CMsg* pMsg)
{
    ASSOCIATION_REPUTATION repFirst;
    ASSOCIATION_REPUTATION repSecond;
    memset(&repFirst, 0, sizeof(repFirst));
    memset(&repSecond, 0, sizeof(repSecond));
    BYTE byKind = 0xFF;
    CGObjChar* pNPC = NULL;
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_ASSOCIATION_INFO_ACK);
    PC_TRIJOB_BLOCK* pBlock = &pPC->m_Trijob;
    if (!pBlock)
    {
        SendAssociationFailure(pPC, pAck, 0);
        return;
    }
    if (!TrijobBlock_GetType(pBlock))
    {
        SendAssociationFailure(pPC, pAck, 3);
        return;
    }
    if (pPC->GetMaxLevel() < ASSOCIATION_MIN_LEVEL)
    {
        SendAssociationFailure(pPC, pAck, 4);
        return;
    }
    *pMsg >> byKind;
    if (byKind == 0)
    {
        DWORD dwNPCID;
        *pMsg >> dwNPCID;
        if (GObjChar_FindTarget(dwNPCID, pPC, &pNPC, 0) != 1)
        {
            SendAssociationFailure(pPC, pAck, 2);
            return;
        }
        if (Util_StrCmpNoCase(pNPC->GetCodeName(), "NPC_SD_M_AREA_MERCHANT") &&
            Util_StrCmpNoCase(pNPC->GetCodeName(), "NPC_SD_M_AREA_HUNTER"))
        {
            if (Util_StrCmpNoCase(pNPC->GetCodeName(), "NPC_SD_T_AREA_THIEF"))
            {
                SendAssociationFailure(pPC, pAck, 2);
                return;
            }
            if (TrijobBlock_GetType(&pPC->m_Trijob) == 3 ||
                TrijobBlock_GetType(&pPC->m_Trijob) == 1)
            {
                SendAssociationFailure(pPC, pAck, 1);
                return;
            }
        }
        else if (TrijobBlock_GetType(&pPC->m_Trijob) == 2)
        {
            SendAssociationFailure(pPC, pAck, 1);
            return;
        }
    }
    else if (byKind != 1)
    {
        BSAssertFail();
        SendAssociationFailure(pPC, pAck, 0);
        return;
    }
    if (!GuildWarManager_GetReputation(&repFirst, 0, GetSingleton_CGuildWarManager()))
    {
        BSAssertFail();
        SendAssociationFailure(pPC, pAck, 0);
        return;
    }
    if (!GuildWarManager_GetReputation(&repSecond, 1, GetSingleton_CGuildWarManager()))
    {
        BSAssertFail();
        SendAssociationFailure(pPC, pAck, 0);
        return;
    }
    BYTE byOk = 0;
    pAck->WriteBytes(&byOk, 1);
    WriteReputation(pAck, repFirst);
    WriteReputation(pAck, repSecond);
    pPC->SendMsgToPeer(pAck);
}

// sub_51B240 (__thiscall player): the two DWORDs of both association reputations (0xB4E0); a
// failure of the manager asserts and sends nothing.
void GObjPC_OnAssociationReputationReq(CGObjPC* pPC, CMsg* /*pMsg*/)
{
    ASSOCIATION_REPUTATION repFirst;
    ASSOCIATION_REPUTATION repSecond;
    memset(&repFirst, 0, sizeof(repFirst));
    memset(&repSecond, 0, sizeof(repSecond));
    if (!g_pGuildWarManager)
        BSAssertFail();
    if (!GuildWarManager_GetReputation(&repFirst, 0, g_pGuildWarManager))
    {
        BSAssertFail();
        return;
    }
    if (!g_pGuildWarManager)
        BSAssertFail();
    if (!GuildWarManager_GetReputation(&repSecond, 1, g_pGuildWarManager))
    {
        BSAssertFail();
        return;
    }
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_ASSOCIATION_REP_ACK);
    pAck->WriteBytes(&repFirst.dw0C, 4);
    pAck->WriteBytes(&repFirst.dw10, 4);
    pAck->WriteBytes(&repSecond.dw0C, 4);
    pAck->WriteBytes(&repSecond.dw10, 4);
    pPC->SendMsgToPeer(pAck);
}

// ---------------------------------------------------------------------------------------------
// The trader state (part 44)

namespace
{

const WORD MSG_TRADER_STATE         = 0x30E8;

// sub_523810 (player in esi, value pushed): 0x30E8 {value} to the player; slot 402 of its COS.
void SendTraderState(CGObjPC* pPC, BYTE byValue)
{
    CMsg* pMsg = pPC->AllocMsgForPeer(MSG_TRADER_STATE);
    pMsg->WriteBytes(&byValue, 1);
    pPC->SendMsgToPeer(pMsg);
    pPC->m_COSManager.SendOwnerState(4);
}

} // namespace

BYTE GObjChar_Sub5237A0(CGObjChar* pChar, int nValue)
{
    if (nValue)
        return GObjPC_GetTrijobValue(pChar);
    return 0;
}

void GObjPC_UpdateTraderState(CGObjPC* pPC, int nMode, BYTE byFlag)
{
    if (!nMode)
        return;
    BYTE byValue = GObjChar_Sub5237A0(pPC, nMode);
    if (byFlag == byValue)
        return;
    SendTraderState(pPC, byValue);
    if (byValue != 1 && pPC)
    {
        TrijobBlock_SetTraderValue20(&pPC->m_Trijob, 0);
        GObjPC_SendTrijobState(pPC, 0x40);
    }
}

// ---------------------------------------------------------------------------------------------
// PC_TRIJOB_BLOCK

namespace
{

// The record back to the table that made it; logged when it has none.
void FreeTrijobRecord(CDBRecord* pRecord, const char* pszText)
{
    CDBTable* pTable = pRecord->GetOwner();
    if (pTable)
        pTable->FreeRecord(pRecord);
    else
        LogPrintf(0x2000000, pszText);
}

} // namespace

// sub_60D950
PC_TRIJOB_BLOCK::~PC_TRIJOB_BLOCK()
{
    Release();
}

// sub_60D960
void PC_TRIJOB_BLOCK::Release()
{
    if (m_pTrijob)
        FreeTrijobRecord(m_pTrijob, "Cant't find OwnerTable to delete(Trijob is not NULL)!");
    m_pTrijob = NULL;
    if (m_pSafeTrade)
        FreeTrijobRecord(m_pSafeTrade, "Cant't find OwnerTable to delete(SafeTrade is not NULL)!");
    m_pSafeTrade = NULL;
    m_pOwner = NULL;
}

// sub_60D9D0
BOOL PC_TRIJOB_BLOCK::Init(CGObjPC* pOwner, CDBRecord* pTrijob, CDBRecord* pSafeTrade)
{
    if (m_pOwner)
        BSAssertFail();
    if (m_pTrijob)
        BSAssertFail();
    if (m_pSafeTrade)
        BSAssertFail();
    m_pOwner = pOwner;
    m_pTrijob = (CInstanceCharTrijob*)pTrijob;
    m_pSafeTrade = (CInstanceCharTrijobSafeTrade*)pSafeTrade;
    return TRUE;
}

// sub_60E1E0
int PC_TRIJOB_BLOCK::GetReward()
{
    if (!m_pTrijob)
        BSAssertFail();
    return m_pTrijob->Reward;
}

// sub_60E200
void PC_TRIJOB_BLOCK::ClearReward()
{
    if (!m_pTrijob)
        BSAssertFail();
    m_pTrijob->SetColumn(&InstanceCharTrijobData::Reward, 0);
}

// sub_60E370
void PC_TRIJOB_BLOCK::WriteToStream(CByteStream* pStream, int nMode)
{
    if (!m_pTrijob)
        BSAssertFail();
    BYTE byLevel = m_pTrijob->Level;
    pStream->Write<BYTE>(m_pTrijob->JobType);
    pStream->Write<BYTE>(byLevel);
    if (nMode == 1)
    {
        int nReward = m_pTrijob->Reward;
        int nContribution = m_pTrijob->Contribution;
        pStream->Write<int>(m_pTrijob->Exp);
        pStream->Write<int>(nContribution);
        pStream->Write<int>(nReward);
    }
}
