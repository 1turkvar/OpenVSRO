// GObjPC_TrainingCampReq.cpp: the training camp (academy) requests of a player (part 43,
// 0xB470 .. 0xB47E and the 0x7C84 notice).

#include "GameServer/GObjPC_TrainingCampReq.h"

#include <set>
#include <string>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/ShardDB.h"
#include "ServerCommon/TrainingCampCommon.h"
#include "GameServer/AQGameJobs.h"          // TrainingCampMember_GetSaveUpBuff
#include "GameServer/FleaMarket.h"          // GObjPC_4F0A00
#include "GameServer/GameExtern.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"     // ShardDB_IsNameTaken, GObjPC_SendError
#include "GameServer/GObjChar.h"
#include "GameServer/GObjPC.h"
#include "GameServer/GObjPCRecord.h"        // Timestamp_GetSpanToNow
#include "GameServer/GObjPCState.h"         // GObjPC_CheckCreateCamp ..
#include "GameServer/GObjPC_Jobs.h"         // GObjPC_FindInteractionNPC
#include "GameServer/TrainingCamp.h"

namespace
{

const WORD MSG_CAMP_CREATE_ACK      = 0xB470;
const WORD MSG_CAMP_B471_ACK        = 0xB471;
const WORD MSG_CAMP_INVITE_ACK      = 0xB472;
const WORD MSG_CAMP_KICK_ACK        = 0xB473;
const WORD MSG_CAMP_LEAVE_ACK       = 0xB474;
const WORD MSG_CAMP_GRADUATE_ACK    = 0xB475;
const WORD MSG_CAMP_GRADUATE2_ACK   = 0xB476;
const WORD MSG_CAMP_B477_ACK        = 0xB477;
const WORD MSG_CAMP_B478_ACK        = 0xB478;
const WORD MSG_CAMP_B47D_ACK        = 0xB47D;
const WORD MSG_CAMP_B47E_ACK        = 0xB47E;

const WORD CAMP_ERROR_INVALID       = 3;
const WORD CAMP_ERROR_STATE         = 5;
const WORD CAMP_ERROR_NO_CAMP       = 0x680B;
const WORD CAMP_ERROR_MENTOR_FULL   = 0x6810;
const WORD CAMP_ERROR_NO_MEMBER     = 0x6815;
const WORD CAMP_ERROR_NOT_LEADER    = 0x6816;
const WORD CAMP_ERROR_LEVEL         = 0x681A;
const WORD CAMP_ERROR_CREATE_WAIT   = 0x681C;
const WORD CAMP_ERROR_B471_WAIT     = 0x681D;
const WORD CAMP_ERROR_KICK          = 0x6820;
const WORD CAMP_ERROR_LEAVE         = 0x6821;
const WORD CAMP_ERROR_GRADUATE      = 0x6822;
const WORD CAMP_ERROR_TRAINEE_FULL  = 0x6828;

// The interaction of the camp NPC, the target filter of the invitation.
const BYTE NPC_INTERACTION_CAMP     = 3;
const DWORD TARGET_FILTER_PLAYER    = 38;

// The levels: a trainee up to 39 (graduates at 40), a mentor up to 59 (graduates at 60).
const BYTE CAMP_TRAINEE_MAX_LEVEL   = 0x27;
const BYTE CAMP_MENTOR_MAX_LEVEL    = 0x3B;

// dword_ADE9A4: the value of the rating a graduating trainee gives (index 0 .. 4).
const int s_anTraineeRating[5] = { -3, -1, 1, 3, 5 };

inline DWORD PC_CharID(CGObjPC* pPC)
{
    return (DWORD)pPC->GetID64();
}

void SendRefused(CGObjPC* pPC, CMsg* pMsg, WORD wOpcode, WORD wError)
{
    pMsg->SkipRemaining();
    GObjPC_SendError(pPC, wOpcode, wError);
}

// The answer {2, error, DWORD} of the refusals that carry the DWORD of the check.
void SendRefusedWithValue(CGObjPC* pPC, WORD wOpcode, WORD wError, DWORD dwValue)
{
    CMsg* pAck = pPC->AllocMsgForPeer(wOpcode);
    BYTE byResult = 2;
    pAck->WriteBytes(&byResult, 1);
    pAck->WriteBytes(&wError, 2);
    pAck->WriteBytes(&dwValue, 4);
    pPC->SendMsgToPeer(pAck);
}

// The NPC of the request's first DWORD for an interaction of the player and its interaction 3
// (the find of the set +0x1C78 is inlined in the handlers).
BOOL PC_FindCampNPC(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwNPCID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwNPCID) != 1)
        return FALSE;
    const std::set<BYTE>& setInteraction = pNPC->m_setInteractionPerGObj;
    return setInteraction.find(NPC_INTERACTION_CAMP) != setInteraction.end();
}

inline void AssertCampManager()
{
    if (!g_pTrainingCampManager)
        BSAssertFail();
}

} // namespace

void GObjPC_OnCampCreateReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwValue = 0;
    WORD wResult = GObjPC_CheckCreateCamp(pPC, &dwValue);
    if (wResult != 1)
    {
        pMsg->SkipRemaining();
        if (wResult == CAMP_ERROR_CREATE_WAIT)
            SendRefusedWithValue(pPC, MSG_CAMP_CREATE_ACK, wResult, dwValue);
        else
            GObjPC_SendError(pPC, MSG_CAMP_CREATE_ACK, wResult);
        return;
    }
    if (!PC_FindCampNPC(pPC, pMsg))
    {
        GObjPC_SendError(pPC, MSG_CAMP_CREATE_ACK, CAMP_ERROR_INVALID);
        return;
    }
    AssertCampManager();
    wResult = TrainingCampManager_Sub5DEDC0(pPC);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_CAMP_CREATE_ACK, wResult);
}

void GObjPC_OnCampReqB471(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwValue = 0;
    WORD wResult = GObjPC_CheckCampLeaderRequest(pPC, &dwValue);
    if (wResult == CAMP_ERROR_B471_WAIT)
    {
        pMsg->SkipRemaining();
        SendRefusedWithValue(pPC, MSG_CAMP_B471_ACK, wResult, dwValue);
        return;
    }
    if (wResult != 1)
    {
        // BUG(GS-850): the refusal of the check is answered with the create opcode 0xB470.
        SendRefused(pPC, pMsg, MSG_CAMP_CREATE_ACK, wResult);
        return;
    }
    AssertCampManager();
    wResult = TrainingCampManager_Sub5DF140(pPC);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_CAMP_B471_ACK, wResult);
}

void GObjPC_OnCampInviteReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwGameID;
    *pMsg >> dwGameID;
    WORD wResult = GObjPC_CheckCampInvite(pPC, dwGameID);
    if (wResult != 1)
    {
        GObjPC_SendError(pPC, MSG_CAMP_INVITE_ACK, wResult);
        return;
    }
    CGObjChar* pTarget = NULL;
    wResult = GObjChar_FindTarget(dwGameID, pPC, &pTarget, TARGET_FILTER_PLAYER);
    if (wResult != 1)
    {
        GObjPC_SendError(pPC, MSG_CAMP_INVITE_ACK, wResult);
        return;
    }
    if (!pTarget->IsPC())
    {
        GObjPC_SendError(pPC, MSG_CAMP_INVITE_ACK, CAMP_ERROR_INVALID);
        return;
    }
    if (pTarget->GetLevel() > CAMP_TRAINEE_MAX_LEVEL)
    {
        if (pTarget->GetLevel() > CAMP_MENTOR_MAX_LEVEL)
        {
            GObjPC_SendError(pPC, MSG_CAMP_INVITE_ACK, CAMP_ERROR_INVALID);
            return;
        }
        if (pPC->m_pTrainingCamp->IsMentorFull())
        {
            GObjPC_SendError(pPC, MSG_CAMP_INVITE_ACK, CAMP_ERROR_MENTOR_FULL);
            return;
        }
    }
    else if (pPC->m_pTrainingCamp->IsTraineeFull())
    {
        GObjPC_SendError(pPC, MSG_CAMP_INVITE_ACK, CAMP_ERROR_TRAINEE_FULL);
        return;
    }
    CGObjPC* pTargetPC = (CGObjPC*)pTarget;
    wResult = GObjPC_CheckCampJoin(pTargetPC, pPC);
    if (wResult != 1)
    {
        GObjPC_SendError(pPC, MSG_CAMP_INVITE_ACK, wResult);
        return;
    }
    GetSingleton_CTrainingCampManager();
    wResult = TrainingCampManager_Sub5DF8B0(pTargetPC, pPC, pPC->m_pTrainingCamp);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_CAMP_INVITE_ACK, wResult);
}

void GObjPC_OnCampKickReq(CGObjPC* pPC, CMsg* pMsg)
{
    CTrainingCampCommon* pCamp = pPC->m_pTrainingCamp;
    if (!pCamp)
    {
        SendRefused(pPC, pMsg, MSG_CAMP_KICK_ACK, CAMP_ERROR_NO_CAMP);
        return;
    }
    if (!pCamp->IsMemberLeader(PC_CharID(pPC)))
    {
        SendRefused(pPC, pMsg, MSG_CAMP_KICK_ACK, CAMP_ERROR_NOT_LEADER);
        return;
    }
    std::string strName;
    *pMsg >> strName;
    TrainingCampMember* pMember =
        TrainingCamp_FindMemberByName(pPC->m_pTrainingCamp, strName.c_str());
    if (!pMember)
    {
        GObjPC_SendError(pPC, MSG_CAMP_KICK_ACK, CAMP_ERROR_NO_MEMBER);
        return;
    }
    DWORD dwCharID = PC_CharID(pPC);
    if (pMember->GetCharID() == dwCharID)
    {
        GObjPC_SendError(pPC, MSG_CAMP_KICK_ACK, CAMP_ERROR_NOT_LEADER);
        return;
    }
    if (!TrainingCampMember_Sub5DD3F0(pMember))
    {
        GObjPC_SendError(pPC, MSG_CAMP_KICK_ACK, CAMP_ERROR_KICK);
        return;
    }
    GetSingleton_CTrainingCampManager();
    WORD wResult = TrainingCampManager_Sub5DEEB0(pPC, pMember, 2);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_CAMP_KICK_ACK, wResult);
}

void GObjPC_OnCampLeaveReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (!pPC->m_pTrainingCamp)
    {
        SendRefused(pPC, pMsg, MSG_CAMP_LEAVE_ACK, CAMP_ERROR_NO_CAMP);
        return;
    }
    DWORD dwCharID = PC_CharID(pPC);
    if (pPC->m_pTrainingCamp->IsMemberLeader(dwCharID) == 1)
    {
        GObjPC_SendError(pPC, MSG_CAMP_LEAVE_ACK, CAMP_ERROR_NOT_LEADER);
        return;
    }
    TrainingCampMember* pMember = pPC->m_pTrainingCamp->FindMember(dwCharID);
    if (!pMember)
    {
        SendRefused(pPC, pMsg, MSG_CAMP_LEAVE_ACK, CAMP_ERROR_NO_MEMBER);
        return;
    }
    if (!TrainingCampMember_Sub5DD490(pMember))
    {
        // BUG(GS-851): this refusal is answered with the kick opcode 0xB473.
        GObjPC_SendError(pPC, MSG_CAMP_KICK_ACK, CAMP_ERROR_LEAVE);
        return;
    }
    GetSingleton_CTrainingCampManager();
    WORD wResult = TrainingCampManager_Sub5DEEB0(pPC, pMember, 1);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_CAMP_LEAVE_ACK, wResult);
}

void GObjPC_OnCampGraduateReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (!pPC->m_pTrainingCamp)
    {
        SendRefused(pPC, pMsg, MSG_CAMP_GRADUATE_ACK, CAMP_ERROR_NO_CAMP);
        return;
    }
    DWORD dwCharID = PC_CharID(pPC);
    if (pPC->m_pTrainingCamp->IsMemberLeader(dwCharID) == 1)
    {
        SendRefused(pPC, pMsg, MSG_CAMP_GRADUATE_ACK, CAMP_ERROR_STATE);
        return;
    }
    TrainingCampMember* pMember = pPC->m_pTrainingCamp->FindMember(dwCharID);
    if (!pMember)
    {
        SendRefused(pPC, pMsg, MSG_CAMP_GRADUATE_ACK, CAMP_ERROR_NO_MEMBER);
        return;
    }
    BOOL bCheckLevel = TRUE;
    BOOL bTooLow = FALSE;
    if (pMember->IsTrainee())
        bTooLow = pPC->GetMaxLevel() < CAMP_TRAINEE_MAX_LEVEL + 1;
    else if (pMember->IsMentor())
        bTooLow = pPC->GetMaxLevel() < CAMP_MENTOR_MAX_LEVEL + 1;
    else
        bCheckLevel = FALSE;
    if (bCheckLevel && bTooLow)
    {
        SendRefused(pPC, pMsg, MSG_CAMP_GRADUATE_ACK, CAMP_ERROR_LEVEL);
        return;
    }
    BYTE byRating = pMsg->ReadForwardOnly<BYTE>();
    int nValue = 0;
    if (pMember->IsTrainee())
    {
        if (byRating >= 5)
        {
            GObjPC_SendError(pPC, MSG_CAMP_GRADUATE_ACK, CAMP_ERROR_STATE);
            return;
        }
        nValue = s_anTraineeRating[byRating];
    }
    GetSingleton_CTrainingCampManager();
    WORD wResult = TrainingCampManager_Sub5DEF20(pPC, pMember, 1, nValue);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_CAMP_GRADUATE_ACK, wResult);
}

void GObjPC_OnCampGraduateMemberReq(CGObjPC* pPC, CMsg* pMsg)
{
    CTrainingCampCommon* pCamp = pPC->m_pTrainingCamp;
    if (!pCamp)
    {
        SendRefused(pPC, pMsg, MSG_CAMP_GRADUATE2_ACK, CAMP_ERROR_NO_CAMP);
        return;
    }
    if (!pCamp->IsMemberLeader(PC_CharID(pPC)))
    {
        SendRefused(pPC, pMsg, MSG_CAMP_GRADUATE2_ACK, CAMP_ERROR_NOT_LEADER);
        return;
    }
    std::string strName;
    *pMsg >> strName;
    TrainingCampMember* pMember =
        TrainingCamp_FindMemberByName(pPC->m_pTrainingCamp, strName.c_str());
    if (!pMember)
    {
        GObjPC_SendError(pPC, MSG_CAMP_GRADUATE2_ACK, CAMP_ERROR_NO_MEMBER);
        return;
    }
    DWORD dwCharID = PC_CharID(pPC);
    if (pMember->GetCharID() == dwCharID)
    {
        GObjPC_SendError(pPC, MSG_CAMP_GRADUATE2_ACK, CAMP_ERROR_STATE);
        return;
    }
    // The record is read before the class tests (which allow a member without record).
    BYTE byMaxLevel = pMember->m_pRecord->CharMaxLevel;
    if ((pMember->IsTrainee() && byMaxLevel <= CAMP_TRAINEE_MAX_LEVEL + 1) ||
        (pMember->IsMentor() && byMaxLevel <= CAMP_MENTOR_MAX_LEVEL + 1))
    {
        GObjPC_SendError(pPC, MSG_CAMP_GRADUATE2_ACK, CAMP_ERROR_GRADUATE);
        return;
    }
    GetSingleton_CTrainingCampManager();
    WORD wResult = TrainingCampManager_Sub5DEF20(pPC, pMember, 0, 1);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_CAMP_GRADUATE2_ACK, wResult);
}

void GObjPC_OnCampReqB477(CGObjPC* pPC, CMsg* pMsg)
{
    if (GObjPC_4F0A00(pPC, 0) == 1)
    {
        pMsg->SkipRemaining();
        return;
    }
    // BUG(GS-852): the camp is not tested; a player without one crashes the server here.
    if (!pPC->m_pTrainingCamp->IsMemberLeader(PC_CharID(pPC)))
    {
        SendRefused(pPC, pMsg, MSG_CAMP_B477_ACK, CAMP_ERROR_NOT_LEADER);
        return;
    }
    std::string strFirst;
    std::string strSecond;
    *pMsg >> strFirst;
    *pMsg >> strSecond;
    std::string strResult;
    if (ShardDB_IsNameTaken(&strFirst, GetSingleton_CShardDB(), &strResult) == 1)
        return;
    if (ShardDB_IsNameTaken(&strSecond, GetSingleton_CShardDB(), &strResult) == 1)
        return;
    GetSingleton_CTrainingCampManager();
    WORD wResult = TrainingCampManager_Sub5DF070(pPC, &strSecond, &strFirst);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_CAMP_B477_ACK, wResult);
}

void GObjPC_OnCampReqB478(CGObjPC* pPC, CMsg* pMsg)
{
    if (!PC_FindCampNPC(pPC, pMsg))
    {
        GObjPC_SendError(pPC, MSG_CAMP_B478_ACK, CAMP_ERROR_INVALID);
        return;
    }
    AssertCampManager();
    WORD wResult = g_pTrainingCampManager->SendRecruitBoard(pPC);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_CAMP_B478_ACK, wResult);
}

void GObjPC_OnCampReqB47D(CGObjPC* pPC, CMsg* pMsg)
{
    AssertCampManager();
    WORD wResult = TrainingCampManager_Sub5DF240(pPC, pMsg);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_CAMP_B47D_ACK, wResult);
}

void GObjPC_OnCampReqB47E(CGObjPC* pPC, CMsg* pMsg)
{
    AssertCampManager();
    WORD wResult = TrainingCampManager_Sub5DF260(pPC, pMsg);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_CAMP_B47E_ACK, wResult);
}

void GObjPC_OnCampBuffNoticeReq(CGObjPC* pPC, CMsg* /*pMsg*/)
{
    CTrainingCampCommon* pCamp = pPC->m_pTrainingCamp;
    if (!pCamp)
        return;
    TrainingCampMember* pMember = pCamp->FindMember(PC_CharID(pPC));
    if (!pMember || pMember->IsLeader() == 1)
        return;
    TrainingCampMemberBuffData* pBuff = TrainingCampMember_GetSaveUpBuff(pMember);
    if (!pBuff || !pBuff->m_pRecord)
        return;
    TIMESTAMP_STRUCT start = pBuff->m_pRecord->StartingTime;
    if ((DWORD)Timestamp_GetSpanToNow(2, &start) < 60)
        return;
    CInstanceTrainingCampMember* pLeader = pPC->m_pTrainingCamp->m_pLeader;
    if (!pLeader)
        return;
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(0x7C84);
    const int* pnPoints = &pBuff->m_pRecord->RemainBuffPoint;
    const char* pszLeader = pLeader->CharName.c_str();
    *pMsg << pPC->GetCharName();
    *pMsg << pszLeader;
    pMsg->WriteBytes(pnPoints, 4);
    MainProcess_SendToShardManager(pMsg);
}
