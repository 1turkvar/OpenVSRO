// GObjPC_Guild.cpp: the guild and union requests of a player (part 42). The requests are
// checked here and carried out by the guild manager (CGuildManager 0xD6A994); the guild of the
// player is m_pGuildMember (+0x1CBC).

#include "GameServer/GObjPC_Guild.h"

#include <hash_map>
#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/GuildCommon.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/ShardDB.h"
#include "ShardManager/Guild.h"             // GUILD_WAR_REQUEST, GuildWarRequest_ReadFromMsg
#include "GameServer/AQCharData.h"          // GObjPC_GetGuildID
#include "GameServer/FleaMarket.h"          // GObjPC_4F0A00
#include "GameServer/GameExtern.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/GItemExpendable.h"     // GObjServiceSet_HasEntry, Guild_GetLevel, ...
#include "GameServer/GObjChar.h"
#include "GameServer/GObjNPCNPC.h"
#include "GameServer/GObjPC.h"
#include "GameServer/GObjPCProvidedB.h"     // GObjServiceSet_FindEntry, GS_DATETIME
#include "GameServer/GObjPC_Jobs.h"         // GObjPC_FindInteractionNPC
#include "GameServer/GObjPC_Requests.h"     // GObjChar_HasInteraction
#include "GameServer/Vote.h"                // CVoteManager::Vote

namespace
{

const WORD MSG_GUILD_CREATE_ACK     = 0xB0F0;
const WORD MSG_GUILD_DISBAND_ACK    = 0xB0F1;
const WORD MSG_GUILD_LEAVE_ACK      = 0xB0F2;
const WORD MSG_GUILD_INVITE_ACK     = 0xB0F3;
const WORD MSG_GUILD_KICK_ACK       = 0xB0F4;
const WORD MSG_GUILD_B0F9_ACK       = 0xB0F9;
const WORD MSG_GUILD_B0FA_ACK       = 0xB0FA;
const WORD MSG_GUILD_B0FB_ACK       = 0xB0FB;
const WORD MSG_GUILD_B0FD_ACK       = 0xB0FD;
const WORD MSG_GUILD_B0FF_ACK       = 0xB0FF;
const WORD MSG_GUILD_B103_ACK       = 0xB103;
const WORD MSG_GUILD_B104_ACK       = 0xB104;
const WORD MSG_GUILD_B105_ACK       = 0xB105;
const WORD MSG_GUILD_VOTE_ACK       = 0xB107;
const WORD MSG_GUILD_WAR_ACK        = 0xB110;
const WORD MSG_GUILD_B113_ACK       = 0xB113;
const WORD MSG_GUILD_B114_ACK       = 0xB114;
const WORD MSG_GUILD_B250_ACK       = 0xB250;
const WORD MSG_GUILD_B251_ACK       = 0xB251;
const WORD MSG_GUILD_STORAGE_ACK    = 0xB252;
const WORD MSG_GUILD_B256_ACK       = 0xB256;
const WORD MSG_GUILD_B258_ACK       = 0xB258;
const WORD MSG_GUILD_B259_ACK       = 0xB259;
const WORD MSG_GUILD_INFO_ACK       = 0xB501;

const WORD GUILD_ERROR_INVALID      = 3;
const WORD GUILD_ERROR_BUSY         = 0x4C06;
const WORD GUILD_ERROR_DEAD         = 0x4C07;
const WORD GUILD_ERROR_STATE        = 0x4C09;
const WORD GUILD_ERROR_LEVEL        = 0x4C0A;
const WORD GUILD_ERROR_GOLD         = 0x4C0C;
const WORD GUILD_ERROR_NO_GUILD     = 0x4C0D;
const WORD GUILD_ERROR_SAME_GUILD   = 0x4C12;
const WORD GUILD_ERROR_FULL         = 0x4C13;
const WORD GUILD_ERROR_IN_GUILD     = 0x4C17;
const WORD GUILD_ERROR_NAME_LENGTH  = 0x4C18;
const WORD GUILD_ERROR_PERMISSION   = 0x4C1E;
const WORD GUILD_ERROR_PENALTY      = 0x4C3C;
const WORD GUILD_ERROR_JOIN_PENALTY = 0x4C3D;
const WORD GUILD_ERROR_NOT_LOCKER   = 0x4C49;
const WORD GUILD_ERROR_GUILD_LEVEL  = 0x4C4A;
const WORD GUILD_ERROR_TARGET_JOB   = 0x4C56;
const WORD GUILD_ERROR_JOB          = 0x4C57;
const WORD GUILD_ERROR_DISBAND      = 0x4C70;
const WORD GUILD_ERROR_SIEGE_INVITE = 0x4C71;
const WORD GUILD_ERROR_SIEGE_LEAVE  = 0x4C72;
const WORD GUILD_ERROR_SIEGE_KICK   = 0x4C73;
const WORD GUILD_ERROR_SIEGE_DISBAND = 0x4C74;
const WORD GUILD_ERROR_SIEGE_B0FB   = 0x4C75;
const WORD GUILD_ERROR_SIEGE_B0FD   = 0x4C77;

// The guild interaction of an NPC, the target filters, the founding costs.
const BYTE NPC_INTERACTION_GUILD    = 15;
const DWORD TARGET_FILTER_PLAYER    = 38;
const DWORD TARGET_FILTER_NPC       = 0x146;
const BYTE GUILD_MIN_LEVEL          = 20;
const __int64 GUILD_CREATE_GOLD     = 500000;
// The timed job of the guild penalty (kind 2, ID 1), the job state without a job.
const BYTE TIMED_JOB_PENALTY        = 2;
const int TIMED_JOB_GUILD_PENALTY   = 1;
const BYTE JOB_STATE_NONE           = 4;
// The member permissions of sub_5D0F80.
const DWORD GUILD_PERMISSION_INVITE = 1;
const DWORD GUILD_PERMISSION_KICK   = 2;
// The modes of GuildManager_RemoveMember.
const int GUILD_REMOVE_LEAVE        = 1;
const int GUILD_REMOVE_KICK         = 2;

inline CGuildCommon* PC_Guild(CGObjPC* pPC)
{
    return (CGuildCommon*)pPC->m_pGuildMember;
}

// The CharID of the player (slot 224).
inline DWORD PC_CharID(CGObjPC* pPC)
{
    return (DWORD)pPC->GetID64();
}

inline GOBJ_SERVICE_SET* PC_ServiceSet(CGObjPC* pPC)
{
    return (GOBJ_SERVICE_SET*)&pPC->m_TimedJobMgr;
}

// The NPC of the request's first DWORD for an interaction of the player and its interaction 15
// (the find of the set +0x1C78 is inlined in the handlers).
BOOL PC_FindGuildNPC(CGObjPC* pPC, CMsg* pMsg, CGObjChar** ppNPC)
{
    DWORD dwNPCID = pMsg->ReadForwardOnly<DWORD>();
    *ppNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, ppNPC, dwNPCID) != 1)
        return FALSE;
    const std::set<BYTE>& setInteraction = (*ppNPC)->m_setInteractionPerGObj;
    return setInteraction.find(NPC_INTERACTION_GUILD) != setInteraction.end();
}

// The siege test of the guild requests: while a siege runs the guild of the ID must pass
// sub_635470.
inline BOOL PC_PassesSiegeGuild(DWORD dwGuildID)
{
    CSiegeFortressMgr* pMgr = GetSingleton_CSiegeFortressMgr();
    if (!SiegeFortressMgr_IsSiegeRunning(pMgr))
        return TRUE;
    return SiegeFortressMgr_Sub635470(GetSingleton_CSiegeFortressMgr(), dwGuildID);
}

// The failure answer of a request whose rest is skipped first.
void SendRefused(CGObjPC* pPC, CMsg* pMsg, WORD wOpcode, WORD wError)
{
    pMsg->SkipRemaining();
    GObjPC_SendError(pPC, wOpcode, wError);
}

// The requests of one shape: the guild NPC of the request, then the job of the guild manager.
// An NPC that is not found or offers no guild interaction is answered with 3 (the rest of the
// request skipped when bSkipOnNPCError is set); a refusal of the manager with its error.
typedef WORD (*GUILD_NPC_JOB)(CGObjPC* pPC);

struct GUILD_NPC_REQUEST
{
    WORD            wAck;
    GUILD_NPC_JOB   pfnJob;
    BOOL            bSkipOnNPCError;
};

void PC_OnGuildNPCRequest(CGObjPC* pPC, CMsg* pMsg, const GUILD_NPC_REQUEST& request)
{
    CGObjChar* pNPC;
    if (!PC_FindGuildNPC(pPC, pMsg, &pNPC))
    {
        if (request.bSkipOnNPCError)
            pMsg->SkipRemaining();
        GObjPC_SendError(pPC, request.wAck, GUILD_ERROR_INVALID);
        return;
    }
    GetSingleton_CGuildManager();
    WORD wResult = request.pfnJob(pPC);
    if (wResult != 1)
        GObjPC_SendError(pPC, request.wAck, wResult);
}

const GUILD_NPC_REQUEST s_ReqB0FA = { MSG_GUILD_B0FA_ACK, GuildManager_Sub5C63D0, FALSE };
const GUILD_NPC_REQUEST s_ReqB105 = { MSG_GUILD_B105_ACK, GuildManager_Sub5C6AC0, TRUE };
const GUILD_NPC_REQUEST s_ReqB250 = { MSG_GUILD_B250_ACK, GuildManager_Sub5C7440, TRUE };
const GUILD_NPC_REQUEST s_ReqB251 = { MSG_GUILD_B251_ACK, GuildManager_Sub5C74D0, TRUE };
const GUILD_NPC_REQUEST s_ReqB114 = { MSG_GUILD_B114_ACK, GuildManager_Sub5C72A0, TRUE };
const GUILD_NPC_REQUEST s_ReqB113 = { MSG_GUILD_B113_ACK, GuildManager_Sub5C7330, TRUE };

} // namespace

WORD GObjPC_CheckGuildCreate(CGObjPC* pPC, DWORD* pdwPenalty)
{
    if (pPC->m_pLifeState[4] == 1)
        return GUILD_ERROR_STATE;
    if (pPC->GetLifeState() != 1)
        return GUILD_ERROR_DEAD;
    if (pPC->GetLevel() < GUILD_MIN_LEVEL)
        return GUILD_ERROR_LEVEL;
    if (((CInstancePC*)pPC->m_pRecord)->RemainGold < GUILD_CREATE_GOLD)
        return GUILD_ERROR_GOLD;
    if (pPC->GetJobState() != JOB_STATE_NONE)
        return GUILD_ERROR_JOB;
    CGObjCharEntry* pEntry =
        GObjServiceSet_FindEntry(PC_ServiceSet(pPC), TIMED_JOB_PENALTY, TIMED_JOB_GUILD_PENALTY);
    if (!pEntry)
        return pPC->m_pGuildMember ? GUILD_ERROR_IN_GUILD : 1;
    GS_DATETIME now;
    DateTime_GetCurrent(&now);
    GS_DATETIME end;
    DateTime_FromTime(&end, GObjCharEntry_GetTime(pEntry));
    int nSpan;
    DateTime_Diff(&nSpan, &end, &now);
    *pdwPenalty = nSpan < 0 ? 0 : nSpan;
    return GUILD_ERROR_PENALTY;
}

WORD GObjPC_CheckGuildInvitee(CGObjPC* pTarget, CGObjPC* pInviter)
{
    BYTE* pState = pTarget->m_pLifeState;
    if (pState[4] == 1 || pState[6])
        return GUILD_ERROR_BUSY;
    if (pTarget->GetLifeState() != 1)
        return GUILD_ERROR_INVALID;
    if (GObjServiceSet_HasEntry(PC_ServiceSet(pTarget), TIMED_JOB_PENALTY,
                                TIMED_JOB_GUILD_PENALTY) == 1)
        return GUILD_ERROR_JOIN_PENALTY;
    if (pTarget->m_pGuildMember)
    {
        DWORD dwInviterGuild = GObjPC_GetGuildID(pInviter);
        return GObjPC_GetGuildID(pTarget) != dwInviterGuild ? GUILD_ERROR_IN_GUILD
                                                            : GUILD_ERROR_SAME_GUILD;
    }
    return pTarget->GetJobState() != JOB_STATE_NONE ? GUILD_ERROR_TARGET_JOB : 1;
}

void GObjPC_OnGuildCreateReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwPenalty = 0;
    WORD wResult = GObjPC_CheckGuildCreate(pPC, &dwPenalty);
    if (wResult == GUILD_ERROR_PENALTY)
    {
        pMsg->SkipRemaining();
        CMsg* pAck = pPC->AllocMsgForPeer(MSG_GUILD_CREATE_ACK);
        BYTE byResult = 2;
        pAck->WriteBytes(&byResult, 1);
        pAck->WriteBytes(&wResult, 2);
        pAck->WriteBytes(&dwPenalty, 4);
        pPC->SendMsgToPeer(pAck);
        return;
    }
    if (wResult != 1)
    {
        SendRefused(pPC, pMsg, MSG_GUILD_CREATE_ACK, wResult);
        return;
    }
    DWORD dwNPCID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwNPCID) != 1 ||
        !GObjChar_HasInteraction(pNPC, NPC_INTERACTION_GUILD))
    {
        GObjPC_SendError(pPC, MSG_GUILD_CREATE_ACK, GUILD_ERROR_INVALID);
        return;
    }
    std::string strName;
    *pMsg >> strName;
    if (strName.size() - 2 > 10)
    {
        SendRefused(pPC, pMsg, MSG_GUILD_CREATE_ACK, GUILD_ERROR_NAME_LENGTH);
        return;
    }
    std::string strResult;
    if (ShardDB_IsNameTaken(&strName, GetSingleton_CShardDB(), &strResult) == 1)
    {
        GObjPC_SendError(pPC, MSG_GUILD_CREATE_ACK, GUILD_ERROR_INVALID);
        return;
    }
    GetSingleton_CGuildManager();
    wResult = GuildManager_CreateGuild(pPC, &strName);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_GUILD_CREATE_ACK, wResult);
}

void GObjPC_OnGuildInviteReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID;
    *pMsg >> dwTargetID;
    CGuildCommon* pGuild = PC_Guild(pPC);
    if (!pGuild)
        return;
    if (!Guild_HasPermission(PC_CharID(pPC), pGuild, GUILD_PERMISSION_INVITE))
    {
        GObjPC_SendError(pPC, MSG_GUILD_INVITE_ACK, GUILD_ERROR_PERMISSION);
        return;
    }
    if (dwTargetID == pPC->m_dwGameID)
        return;
    if (pGuild->IsMemberCountFull())
    {
        GObjPC_SendError(pPC, MSG_GUILD_INVITE_ACK, GUILD_ERROR_FULL);
        return;
    }
    if (SiegeFortressMgr_IsSiegeRunning(GetSingleton_CSiegeFortressMgr()))
    {
        DWORD dwGuildID = GObjPC_GetGuildID(pPC);
        if (!SiegeFortressMgr_Sub635470(GetSingleton_CSiegeFortressMgr(), dwGuildID))
        {
            GObjPC_SendError(pPC, MSG_GUILD_INVITE_ACK, GUILD_ERROR_SIEGE_INVITE);
            return;
        }
    }
    CGObjChar* pTarget = NULL;
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, &pTarget, TARGET_FILTER_PLAYER);
    if (wResult == 1)
    {
        if (!pTarget->IsPC())
        {
            wResult = GUILD_ERROR_INVALID;
        }
        else
        {
            wResult = GObjPC_CheckGuildInvitee((CGObjPC*)pTarget, pPC);
            if (wResult == 1)
            {
                GetSingleton_CGuildManager();
                wResult = GuildManager_Invite(pPC, (CGObjPC*)pTarget, PC_Guild(pPC));
                if (wResult == 1)
                    return;
                pMsg->SkipRemaining();
            }
        }
    }
    GObjPC_SendError(pPC, MSG_GUILD_INVITE_ACK, wResult);
}

void GObjPC_OnGuildLeaveReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (!pPC->m_pGuildMember)
        return;
    if (!PC_PassesSiegeGuild(GObjPC_GetGuildID(pPC)))
    {
        SendRefused(pPC, pMsg, MSG_GUILD_LEAVE_ACK, GUILD_ERROR_SIEGE_LEAVE);
        return;
    }
    DWORD dwNPCID;
    *pMsg >> dwNPCID;
    CGObjChar* pNPC = NULL;
    if (GObjChar_FindTarget(dwNPCID, pPC, &pNPC, TARGET_FILTER_NPC) != 1)
    {
        GObjPC_SendError(pPC, MSG_GUILD_LEAVE_ACK, GUILD_ERROR_INVALID);
        return;
    }
    // The master cannot leave (no answer).
    if (PC_Guild(pPC)->IsMemberMaster(PC_CharID(pPC)) == 1)
        return;
    CGuildMember* pMember = PC_Guild(pPC)->FindMember(PC_CharID(pPC));
    if (!pMember)
        return;
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_RemoveMember(pPC, pMember, GUILD_REMOVE_LEAVE);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_GUILD_LEAVE_ACK, wResult);
}

void GObjPC_OnGuildKickReq(CGObjPC* pPC, CMsg* pMsg)
{
    CGuildCommon* pGuild = PC_Guild(pPC);
    if (!pGuild)
        return;
    if (!Guild_HasPermission(PC_CharID(pPC), pGuild, GUILD_PERMISSION_KICK))
    {
        GObjPC_SendError(pPC, MSG_GUILD_KICK_ACK, GUILD_ERROR_PERMISSION);
        return;
    }
    std::string strName;
    *pMsg >> strName;
    CGuildMember* pMember = Guild_FindMemberByName(strName.c_str(), PC_Guild(pPC));
    if (!pMember)
        return;
    if (!PC_PassesSiegeGuild(GObjPC_GetGuildID(pPC)))
    {
        SendRefused(pPC, pMsg, MSG_GUILD_KICK_ACK, GUILD_ERROR_SIEGE_KICK);
        return;
    }
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_RemoveMember(pPC, pMember, GUILD_REMOVE_KICK);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_GUILD_KICK_ACK, wResult);
}

void GObjPC_OnGuildDisbandReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (!pPC->m_pGuildMember)
        return;
    // BUG(GS-834): the refusals before the NPC check go out with the opcode of the kick answer.
    if (!PC_Guild(pPC)->IsMemberMaster(PC_CharID(pPC)))
    {
        GObjPC_SendError(pPC, MSG_GUILD_KICK_ACK, GUILD_ERROR_PERMISSION);
        return;
    }
    if (Guild_Sub5C5730(PC_Guild(pPC)))
    {
        SendRefused(pPC, pMsg, MSG_GUILD_KICK_ACK, GUILD_ERROR_DISBAND);
        return;
    }
    // Without the siege test of the other requests: sub_635470 decides alone.
    CSiegeFortressMgr* pSiegeMgr = GetSingleton_CSiegeFortressMgr();
    if (!SiegeFortressMgr_Sub635470(pSiegeMgr, GObjPC_GetGuildID(pPC)))
    {
        SendRefused(pPC, pMsg, MSG_GUILD_KICK_ACK, GUILD_ERROR_SIEGE_DISBAND);
        return;
    }
    DWORD dwNPCID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwNPCID) != 1 ||
        !GObjChar_HasInteraction(pNPC, NPC_INTERACTION_GUILD))
    {
        GObjPC_SendError(pPC, MSG_GUILD_DISBAND_ACK, GUILD_ERROR_INVALID);
        return;
    }
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_Disband(pPC);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_GUILD_DISBAND_ACK, wResult);
}

void GObjPC_OnGuildReqB0FA(CGObjPC* pPC, CMsg* pMsg)
{
    PC_OnGuildNPCRequest(pPC, pMsg, s_ReqB0FA);
}

void GObjPC_OnGuildReqB0F9(CGObjPC* pPC, CMsg* pMsg)
{
    if (GObjPC_4F0A00(pPC, 0) == 1)
    {
        pMsg->SkipRemaining();
        return;
    }
    std::string strName1;
    std::string strName2;
    *pMsg >> strName1 >> strName2;
    std::string strResult;
    if (ShardDB_IsNameTaken(&strName1, GetSingleton_CShardDB(), &strResult) == 1)
        return;
    if (ShardDB_IsNameTaken(&strName2, GetSingleton_CShardDB(), &strResult) == 1)
        return;
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_Sub5C6480(pPC, &strName1, &strName2);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_GUILD_B0F9_ACK, wResult);
}

void GObjPC_OnGuildReqB0FB(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID;
    *pMsg >> dwTargetID;
    CGObjChar* pTarget = NULL;
    if (GObjChar_FindTarget(dwTargetID, pPC, &pTarget, TARGET_FILTER_PLAYER) != 1)
    {
        GObjPC_SendError(pPC, MSG_GUILD_B0FB_ACK, GUILD_ERROR_INVALID);
        return;
    }
    if (SiegeFortressMgr_IsSiegeRunning(GetSingleton_CSiegeFortressMgr()))
    {
        DWORD dwGuildID = GObjPC_GetGuildID(pPC);
        if (!SiegeFortressMgr_Sub635470(GetSingleton_CSiegeFortressMgr(), dwGuildID))
        {
            GObjPC_SendError(pPC, MSG_GUILD_B0FB_ACK, GUILD_ERROR_SIEGE_B0FB);
            return;
        }
        // The target is used as a player whatever object the ID found.
        dwGuildID = GObjPC_GetGuildID((CGObjPC*)pTarget);
        if (!SiegeFortressMgr_Sub635470(GetSingleton_CSiegeFortressMgr(), dwGuildID))
        {
            GObjPC_SendError(pPC, MSG_GUILD_B0FB_ACK, GUILD_ERROR_SIEGE_B0FB);
            return;
        }
    }
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_Sub5C6550(pPC, dwTargetID);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_GUILD_B0FB_ACK, wResult);
}

void GObjPC_OnGuildReqB0FD(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwGuildID = pMsg->ReadForwardOnly<DWORD>();
    if (SiegeFortressMgr_IsSiegeRunning(GetSingleton_CSiegeFortressMgr()))
    {
        DWORD dwOwnGuildID = GObjPC_GetGuildID(pPC);
        if (!SiegeFortressMgr_Sub635470(GetSingleton_CSiegeFortressMgr(), dwOwnGuildID) ||
            !SiegeFortressMgr_Sub635470(GetSingleton_CSiegeFortressMgr(), dwGuildID))
        {
            GObjPC_SendError(pPC, MSG_GUILD_B0FD_ACK, GUILD_ERROR_SIEGE_B0FD);
            return;
        }
    }
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_Sub5C67A0(pPC, dwGuildID);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_GUILD_B0FD_ACK, wResult);
}

void GObjPC_OnGuildReqB103(CGObjPC* pPC, CMsg* pMsg)
{
    CGObjChar* pNPC;
    if (!PC_FindGuildNPC(pPC, pMsg, &pNPC))
    {
        GObjPC_SendError(pPC, MSG_GUILD_B103_ACK, GUILD_ERROR_INVALID);
        return;
    }
    DWORD dwValue;
    *pMsg >> dwValue;
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_Sub5C6900(pPC, dwValue);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_GUILD_B103_ACK, wResult);
}

void GObjPC_OnGuildReqB104(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byCount;
    *pMsg >> byCount;
    GuildValuePairVector vecPair(byCount);
    for (DWORD i = 0; i < byCount; ++i)
    {
        *pMsg >> vecPair[i].first;
        *pMsg >> vecPair[i].second;
    }
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_Sub5C69F0(&vecPair, pPC);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_GUILD_B104_ACK, wResult);
}

void GObjPC_OnGuildReqB105(CGObjPC* pPC, CMsg* pMsg)
{
    PC_OnGuildNPCRequest(pPC, pMsg, s_ReqB105);
}

void GObjPC_OnGuildVoteReq(CGObjPC* pPC, CMsg* pMsg)
{
    CGObjChar* pNPC;
    if (!PC_FindGuildNPC(pPC, pMsg, &pNPC))
    {
        SendRefused(pPC, pMsg, MSG_GUILD_VOTE_ACK, GUILD_ERROR_INVALID);
        return;
    }
    DWORD dwValue;
    BYTE byValue;
    *pMsg >> dwValue;
    *pMsg >> byValue;
    CVoteManager* pVoteMgr = GetSingleton_CVoteManager();
    WORD wResult = pVoteMgr->Vote(dwValue, PC_CharID(pPC), byValue);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_GUILD_VOTE_ACK, wResult);
}

void GObjPC_OnGuildReqB250(CGObjPC* pPC, CMsg* pMsg)
{
    PC_OnGuildNPCRequest(pPC, pMsg, s_ReqB250);
}

void GObjPC_OnGuildReqB251(CGObjPC* pPC, CMsg* pMsg)
{
    PC_OnGuildNPCRequest(pPC, pMsg, s_ReqB251);
}

void GObjPC_OnGuildStorageReq(CGObjPC* pPC, CMsg* pMsg)
{
    CGObjChar* pNPC;
    WORD wResult;
    if (!PC_FindGuildNPC(pPC, pMsg, &pNPC))
    {
        wResult = GUILD_ERROR_INVALID;
    }
    else if (!pPC->m_pGuildMember)
    {
        wResult = GUILD_ERROR_NO_GUILD;
    }
    else if (Guild_GetLevel(PC_Guild(pPC)) < 2)
    {
        wResult = GUILD_ERROR_GUILD_LEVEL;
    }
    else
    {
        // Only the member that holds the guild lock opens the storage.
        CGuildMember* pLock = PC_Guild(pPC)->m_pLockMember;
        if (!pLock || (__int64)pLock->GetCharID() != pPC->GetID64())
        {
            wResult = GUILD_ERROR_NOT_LOCKER;
        }
        else
        {
            wResult = ((CGObjNPCNPC*)pNPC)->OnAvatarStorageRequest(pPC);
            if (wResult == 1)
                return;
        }
    }
    SendRefused(pPC, pMsg, MSG_GUILD_STORAGE_ACK, wResult);
}

void GObjPC_OnGuildReqB256(CGObjPC* pPC, CMsg* pMsg)
{
    if (!pPC->m_pGuildMember)
    {
        SendRefused(pPC, pMsg, MSG_GUILD_B256_ACK, GUILD_ERROR_NO_GUILD);
        return;
    }
    DWORD dwValue;
    std::string strText;
    *pMsg >> dwValue;
    *pMsg >> strText;
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_Sub5C7560(&strText, pPC, dwValue);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_GUILD_B256_ACK, wResult);
}

void GObjPC_OnGuildReqB258(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwValue = pMsg->ReadForwardOnly<DWORD>();
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_Sub5C7880(dwValue, pPC);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_GUILD_B258_ACK, wResult);
}

void GObjPC_OnGuildReqB259(CGObjPC* pPC, CMsg* pMsg)
{
    CGObjChar* pNPC;
    if (!PC_FindGuildNPC(pPC, pMsg, &pNPC))
    {
        SendRefused(pPC, pMsg, MSG_GUILD_B259_ACK, GUILD_ERROR_INVALID);
        return;
    }
    BYTE byValue = pMsg->ReadForwardOnly<BYTE>();
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_Sub5C7900(byValue, pPC);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_GUILD_B259_ACK, wResult);
}

void GObjPC_OnGuildReqB0FF(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwValue = pMsg->ReadForwardOnly<DWORD>();
    BYTE byValue = pMsg->ReadForwardOnly<BYTE>();
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_Sub5C7BB0(byValue, pPC, dwValue);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_GUILD_B0FF_ACK, wResult);
}

void GObjPC_OnGuildInfoReq(CGObjPC* pPC, CMsg* pMsg)
{
    CGObjChar* pNPC;
    if (!PC_FindGuildNPC(pPC, pMsg, &pNPC))
    {
        GObjPC_SendError(pPC, MSG_GUILD_INFO_ACK, GUILD_ERROR_INVALID);
        return;
    }
    CGuildCommon* pGuild = PC_Guild(pPC);
    if (!pGuild)
    {
        GObjPC_SendError(pPC, MSG_GUILD_INFO_ACK, GUILD_ERROR_NO_GUILD);
        return;
    }
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_GUILD_INFO_ACK);
    if (!pAck)
    {
        BSAssertFail();
        return;
    }
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    Guild_WriteInfo(pGuild, pAck);
    pPC->SendMsgToPeer(pAck);
}

void GObjPC_OnGuildWarReq(CGObjPC* pPC, CMsg* pMsg)
{
    std::string strGuildName;
    *pMsg >> strGuildName;
    GUILD_WAR_REQUEST request;
    request.b00 = 0;
    request.bVictoryPointIndex = 0;
    request.dwDuration = 0;
    request.dwLodgedGold = 0;
    GuildWarRequest_ReadFromMsg(request, pMsg);
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_RequestWar(&strGuildName, pPC, &request);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_GUILD_WAR_ACK, wResult);
}

void GObjPC_OnGuildReqB114(CGObjPC* pPC, CMsg* pMsg)
{
    PC_OnGuildNPCRequest(pPC, pMsg, s_ReqB114);
}

void GObjPC_OnGuildReqB113(CGObjPC* pPC, CMsg* pMsg)
{
    PC_OnGuildNPCRequest(pPC, pMsg, s_ReqB113);
}

// ---------------------------------------------------------------------------------------------
// Part 43

void* GuildManager_FindGuildByName(const std::string& strName, CGuildManager* pMgr)
{
    typedef stdext::hash_map<std::string, void*> GuildNameMap;
    GuildNameMap& map = *(GuildNameMap*)((BYTE*)pMgr + 0x2C);
    GuildNameMap::iterator it = map.find(strName);
    if (it == map.end())
        return NULL;
    return it->second;
}
