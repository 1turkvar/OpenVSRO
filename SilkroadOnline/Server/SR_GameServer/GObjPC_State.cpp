#include "SR_GameServer/GObjPC.h"

#include <stdlib.h>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "SR_GameServer/AgentMsg.h"
#include "SR_GameServer/AsyncJobMgr.h"
#include "SR_GameServer/CmdSrcNet.h"
#include "SR_GameServer/FleaMarket.h"
#include "SR_GameServer/GameNet.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GObjPCProvidedA.h"
#include "SR_GameServer/GItemExpendable.h"
#include "SR_GameServer/GObjPCState.h"

extern IBSNet* g_pBSNet;

// GObjPC_State.cpp: the bytes of the state block of a player (CGObj +0x30, PC_STATE_BLOCK) and
// their setters, the client connection of the player (the command source +0x188) and the
// asynchronous query counter (slot 342).

namespace
{

inline CGObjPC* AsPC(CGObjChar* pChar)
{
    return static_cast<CGObjPC*>(pChar);
}

// The client context of the network command source (CCmdSrcNet::m_Info, +0x28), read as the
// part CAgentMsg knows.
inline const AGENT_CLIENT_CONTEXT* CmdSourceContext(CCmdSource* pSource)
{
    return (const AGENT_CLIENT_CONTEXT*)&static_cast<CCmdSrcNet*>(pSource)->m_Info;
}

} // namespace

// ---------------------------------------------------------------------------------------------
// The state bytes

// sub_4E0B20 (value in bl, player in esi; AJStateChanger::vf02, CGObjPC::vf171, sub_4E1120,
// sub_4E9C40): the job state (byte 0x0F); the COS follow (kind 1) when it changes.
void GObjChar_4E0B20(CGObjChar* pChar, BYTE byValue)
{
    CGObjPC* pPC = AsPC(pChar);
    if (byValue == pPC->GetJobState())
        return;
    pPC->m_pLifeState[PC_STATE_JOB] = byValue;
    pPC->m_COSManager.SendOwnerState(1);
}

// sub_4E0B50 (player in eax, target data in edi; the teleport state, the delay, the target kind
// pushed): the teleport state (byte 0x10) changes and the state message (kind 11) goes out;
// with a state below 4 a teleport job runs after the delay (at least 0.1 s). With the state
// already set, target data of kind 5 (AJ_TARGET_POINT) is freed.
void GObjChar_4E0B50(CGObjChar* pChar, DWORD dwData, BYTE b2, BYTE b3, float f, DWORD dw)
{
    CGObjPC* pPC = AsPC(pChar);
    void* pTarget = (void*)dwData;
    if (b2 == pPC->GetTeleportState())
    {
        if (dw == AJ_TARGET_POINT && pTarget)
            free(pTarget);
        return;
    }

    pPC->SendStateChange(11, b2);
    pPC->m_pLifeState[PC_STATE_TELEPORT] = b2;
    if (!(f > 0.000001f))
        f = 0.1f;
    if (b3 >= 4)
        return;
    if (!(f > 0.0f))
        BSAssertFail();
    AJStateChanger* pJob = AJStateChanger_New(pPC);
    pJob->m_fTimer = f;
    pJob->m_byType = AJ_STATE_TELEPORT;
    pJob->m_byValue = b3;
    pJob->m_nTarget = (int)dw;
    pJob->m_pTarget = pTarget;
    pPC->m_AsyncJobMgr.AddJob(pJob);
}

// sub_4E0C10 (player in eax, value in cl; AJStateChanger::vf02, CGObjPC::vf391, sub_4E0050,
// sub_50EF70): byte 0x11.
void GObjChar_4E0C10(CGObjChar* pChar, BYTE byValue)
{
    BYTE* pState = pChar->m_pLifeState;
    if (pState[PC_STATE_11] != byValue)
        pState[PC_STATE_11] = byValue;
}

// sub_4E0C20 (player in eax, value in bl; CGObjPC::vf171): byte 0x12; a change stops the move
// first.
void GObjPC_SetStateByte12(CGObjPC* pPC, BYTE byValue)
{
    if (pPC->m_pLifeState[PC_STATE_12] == byValue)
    {
        pPC->m_pLifeState[PC_STATE_12] = byValue;
        return;
    }
    pPC->StopMove(pPC->GetMoveAngle(), 1);
    pPC->m_pLifeState[PC_STATE_12] = byValue;
}

// sub_4E0C60 (__stdcall; AJStateChanger::vf02, CGObjChar::vf377 / vf383, CGObjPC::vf322 /
// vf386, sub_4E1DF0, sub_51B7B0, sub_524950): byte 0x13. Set: a job of type 14 for 10 s.
// Cleared: the storage update is reset and a running job of type 14 is removed with the
// 0x3042 notice (game ID, the job's target byte) to the region.
void GObjChar_4E0C60(CGObjChar* pChar, BYTE byValue)
{
    CGObjPC* pPC = AsPC(pChar);
    if (byValue == pPC->m_pLifeState[PC_STATE_13])
        return;
    if (byValue)
    {
        AJStateChanger* pJob = AJStateChanger_New(pPC);
        pJob->m_fTimer = 10.0f;
        pJob->m_byType = AJ_STATE_4E0C60;
        pJob->m_byValue = 0;
        pJob->m_nTarget = 0;
        pJob->m_pTarget = NULL;
        pPC->m_AsyncJobMgr.AddJob(pJob);
        pPC->m_pLifeState[PC_STATE_13] = byValue;
        return;
    }

    pPC->m_StorageUpdate.Reset();
    AJStateChanger* pJob = (AJStateChanger*)pPC->m_AsyncJobMgr.FindJob(AJ_STATE_4E0C60);
    if (pJob && pJob->m_fTimer > 0.0f)
    {
        CMsg* pMsg = GameMsg_Alloc(0x3042);
        BYTE byTarget = (BYTE)pJob->m_nTarget;
        pPC->m_AsyncJobMgr.RemoveJob(AJ_STATE_4E0C60, AJ_STATE_4E0C60, 0);
        pMsg->WriteBytes(4, &pPC->m_dwGameID);
        pMsg->WriteBytes(1, &byTarget);
        GObj_SendToRegion(pPC, pMsg);
    }
    pPC->m_pLifeState[PC_STATE_13] = byValue;
}

// sub_4E0D50 (player in edi, target pushed; sub_51B7B0): byte 0x13 becomes 2 with a job of type
// 14 for 10 s (target kind 2, the target).
void GObjPC_StartState13Job(CGObjPC* pPC, void* pTarget)
{
    if (pPC->m_pLifeState[PC_STATE_13] == 2)
        return;
    AJStateChanger* pJob = AJStateChanger_New(pPC);
    pJob->m_fTimer = 10.0f;
    pJob->m_byType = AJ_STATE_4E0C60;
    pJob->m_byValue = 0;
    pJob->m_nTarget = 2;
    pJob->m_pTarget = pTarget;
    pPC->m_AsyncJobMgr.AddJob(pJob);
    pPC->m_pLifeState[PC_STATE_13] = 2;
}

// sub_4E0DB0 (player in eax, value in dl; CGObjPC::vf171): byte 0x14.
void GObjPC_SetStateByte14(CGObjPC* pPC, BYTE byValue)
{
    pPC->m_pLifeState[PC_STATE_14] = byValue;
}

// sub_4E2910 (value in cl, player in eax; CGObjPC::vf92 / vf171 / vf306 / vf307 / vf322 /
// vf415, sub_4E1DF0): byte 0x0D (state message kind 8); value 1 also sets +0x203C to 20.
void GObjPC_SetStateByte0D(BYTE byValue, CGObjPC* pPC)
{
    if (byValue == 1)
        pPC->m_dw203C = 20;
    BYTE* pState = pPC->m_pLifeState;
    if (pState[PC_STATE_0D] == byValue)
        return;
    pState[PC_STATE_0D] = byValue;
    pPC->SendStateChange(8, byValue);
}

// sub_4E2940 (player in esi, value pushed; CGObjPC::vf171 / vf415, sub_4DF290, sub_4E1120,
// sub_4E25C0, sub_4EAE70): the PK state (byte 0x0C, state message kind 7); the COS (kind 2)
// and the timed jobs follow.
void GObjPC_SetPKState(CGObjPC* pPC, BYTE byValue)
{
    BYTE* pState = pPC->m_pLifeState;
    if (pState[PC_STATE_PK] == byValue)
        return;
    pState[PC_STATE_PK] = byValue;
    pPC->SendStateChange(7, byValue);
    pPC->m_COSManager.SendOwnerState(2);
    pPC->m_TimedJobMgr.OnPKStateChanged(byValue);
}

// ---------------------------------------------------------------------------------------------
// The client of the player

// sub_4E00A0 (player in eax; sub_417B30): the agent server of the client (the WORD +0x30 of the
// command source), 0 (asserted) without a command source.
WORD GObjPC_GetAgentServerID(CGObjPC* pPC)
{
    CCmdSource* pSource = pPC->m_pCmdSource;
    if (!pSource)
    {
        BSAssertFail();
        return 0;
    }
    return static_cast<CCmdSrcNet*>(pSource)->m_Info.w08;
}

// sub_4E00C0 (player in eax): the client context (the command source +0x28), NULL without a
// command source.
const AGENT_CLIENT_CONTEXT* GObjPC_GetClientContext(CGObjPC* pPC)
{
    CCmdSource* pSource = pPC->m_pCmdSource;
    if (!pSource)
        return NULL;
    return CmdSourceContext(pSource);
}

// sub_4E00D0 (player in eax; sub_4E3BB0): the client context has byte +0x16 at 3; 0 without
// one.
BOOL GObjPC_IsClientKind3(CGObjPC* pPC)
{
    const AGENT_CLIENT_CONTEXT* pContext = GObjPC_GetClientContext(pPC);
    if (!pContext)
        return FALSE;
    return ((const BYTE*)pContext)[0x16] == 3;
}

// CGObjPC::vf158 (0x4E0830): a message to the client (0x2209 with the client ID and the
// opcode), NULL without a command source.
CMsg* CGObjPC::AllocMsgForPeer(WORD wOpcode)
{
    if (!m_pCmdSource)
        return NULL;
    return AgentMsg_AllocForClient(wOpcode, GObjPC_GetClientContext(this)->dwClientID);
}

// CGObjPC::vf159 (0x4E0860): the message to the agent session of the client, then released
// (the result of ReleaseMsg). The context is not checked.
BOOL CGObjPC::SendMsgToPeer(CMsg* pMsg)
{
    g_pBSNet->SendMsg(GObjPC_GetClientContext(this)->dwAgentSession, pMsg);
    return g_pBSNet->ReleaseMsg(pMsg);
}

// ---------------------------------------------------------------------------------------------
// The asynchronous queries

// CGObjPC::vf342 (0x4E0A60): counts the pending queries (+0x1CE4, not below 0); the base gets 1
// while one is pending.
void CGObjPC::SetAsyncQueryPending(BYTE byValue)
{
    if (byValue == 0)
        m_nLockCount += -1;
    else
        m_nLockCount += 1;
    if (m_nLockCount < 0)
        m_nLockCount = 0;
    CGObjChar::SetAsyncQueryPending(m_nLockCount > 0 ? 1 : 0);
}

// The slot 342 call of the query jobs (GameServerExtern.h).
void GObjChar_SetAsyncQueryPending(CGObjChar* pChar, BYTE byValue)
{
    pChar->SetAsyncQueryPending(byValue);
}

// ---------------------------------------------------------------------------------------------
// The item cooldowns

// sub_4E0AB0 (player in eax, cooldown mask in ebx, delay pushed; CGItemExpendable): a mask not
// set yet in the DWORD +08 of the state block is set, and a state changer of type 6 clears it
// (its low byte) after the delay. A mask byte 0xFF or a delay not above 0 is asserted.
void GObjPC_StartItemCooldown(CGObjPC* pPC, int nCoolID, float fDelay)
{
    DWORD dwMask = (DWORD)nCoolID;
    if (!dwMask)
        return;
    DWORD* pdwFlags = (DWORD*)(pPC->m_pLifeState + 8);
    if (*pdwFlags & dwMask)
        return;
    *pdwFlags |= dwMask;
    if ((BYTE)dwMask >= 0xFF)
        BSAssertFail();
    if (!(fDelay > 0.0f))
        BSAssertFail();
    AJStateChanger* pJob = AJStateChanger_New(pPC);
    pJob->m_fTimer = fDelay;
    pJob->m_byType = AJ_STATE_PC_CLEAR_FLAGS;
    pJob->m_byValue = (BYTE)dwMask;
    pJob->m_nTarget = 0;
    pJob->m_pTarget = NULL;
    pPC->m_AsyncJobMgr.AddJob(pJob);
}

// sub_937800 (__cdecl; GS194): 0x2209 {client ID, the opcode WORD}.
CMsg* AgentMsg_AllocForClient(int nOpcode, DWORD dwClientID)
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(0x2209);
    pMsg->WriteBytes(&dwClientID, 4);
    pMsg->WriteBytes(&nOpcode, 2);
    return pMsg;
}
