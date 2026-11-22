#include "SR_GameServer/GObjPC.h"

#include <string>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GObjPC_Calls.h"

// GObjPC_Shard.cpp: the requests a player sends through the shard manager (0xBC00 relays
// sub_4EE090 / sub_4EE1D0, the temple reputation slots 201 / 202) and the silk of the player
// (the three amounts m_adw2188, 0xAA00 from the shard manager).

namespace
{

// The messages of the network engine (vf18 / vf19 of 0xC8258C).
inline CMsg* PC_AllocNetMsg()
{
    return g_pBSNet->AllocMsg(FALSE);
}

// The relayed request: the first DWORD of the request, the JID of the player, the rest of the
// request; the opcode stays.
CMsg* PC_BuildRelay(CGObjPC* pPC, CMsg* pMsg, DWORD dwFirst)
{
    CMsg* pRelay = PC_AllocNetMsg();
    *pRelay->m_pOpcode = *pMsg->m_pOpcode;
    DWORD dwJID = pPC->GetJID();
    pRelay->WriteBytes(&dwFirst, 4);
    pRelay->WriteBytes(&dwJID, 4);
    pRelay->CopyPayloadFrom(pMsg, 1);
    return pRelay;
}

} // namespace

// sub_4EE090 (__thiscall player, request pushed; a handler of the request table): the request
// (its second DWORD is replaced by the JID) to the shard manager as 0xBC00 / 0xB02E; the request
// is released.
void GObjPC_RelayRequestB02E(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwFirst;
    DWORD dwSecond;
    *pMsg >> dwFirst;
    *pMsg >> dwSecond;
    CMsg* pRelay = PC_BuildRelay(pPC, pMsg, dwFirst);
    GetSingleton_CGame();
    GameMsg_SendBC00(pRelay, 0xB02E);
    pMsg->SkipRemaining();
    g_pBSNet->ReleaseMsg(pMsg);
}

// sub_51BF10 (__thiscall player, request pushed; part 43): the same relay as 0xBC00 / 0xB51A
// (the party call answers of the shard manager, GObjPC_CallUser.cpp).
void GObjPC_RelayRequestB51A(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwFirst;
    DWORD dwSecond;
    *pMsg >> dwFirst;
    *pMsg >> dwSecond;
    CMsg* pRelay = PC_BuildRelay(pPC, pMsg, dwFirst);
    GetSingleton_CGame();
    GameMsg_SendBC00(pRelay, 0xB51A);
    pMsg->SkipRemaining();
    g_pBSNet->ReleaseMsg(pMsg);
}

// sub_4EE1D0 (__thiscall player, request pushed; a handler of the request table): 0xB031 2 /
// 0x18C1 while the player is blocked (0x20000), dead, teleporting, in state +0x0C 2, with a cart
// or trading (+6 above 1); otherwise the request goes to the shard manager as 0xBC00 / 0xB030
// (released) and 0xB031 1.
void GObjPC_RelayRequestB030(CGObjPC* pPC, CMsg* pMsg)
{
    CMsg* pAnswer = pPC->AllocMsgForPeer(0xB031);
    if (pPC->QB_IsBlocked(0x20000) || pPC->GetLifeState() == 2 || pPC->GetTeleportState() ||
        pPC->m_pLifeState[0x0C] == 2 || pPC->IHaveCart() ||
        (pPC->m_pLifeState[6] != 0 && pPC->m_pLifeState[6] != 1))
    {
        pMsg->SkipRemaining();
        BYTE byResult = 2;
        WORD wError = 0x18C1;
        pAnswer->WriteBytes(&byResult, 1);
        pAnswer->WriteBytes(&wError, 2);
    }
    else
    {
        DWORD dwFirst;
        DWORD dwSecond;
        *pMsg >> dwFirst;
        *pMsg >> dwSecond;
        CMsg* pRelay = PC_BuildRelay(pPC, pMsg, dwFirst);
        GetSingleton_CGame();
        GameMsg_SendBC00(pRelay, 0xB030);
        pMsg->SkipRemaining();
        g_pBSNet->ReleaseMsg(pMsg);
        BYTE byResult = 1;
        pAnswer->WriteBytes(&byResult, 1);
    }
    pPC->SendMsgToPeer(pAnswer);
}

// 201 (0x4F1640): 0x74DB (the name, the job state, the value) to the shard manager; then
// sub_4E3FB0 (16) with the value. 1.
int CGObjPC::PostTempleReputationSetReq(std::string strArg1, DWORD dwArg2)
{
    CMsg* pMsg = PC_AllocNetMsg();
    *pMsg->m_pOpcode = 0x74DB;
    BYTE byJobState = GetJobState();
    *pMsg << strArg1.c_str();
    pMsg->WriteBytes(&byJobState, 1);
    pMsg->WriteBytes(&dwArg2, 4);
    MainProcess_SendToShardManager(pMsg);
    GObjPC_SendStatUpdate(this, 16, dwArg2);
    return 1;
}

// 202 (0x4F1740): 0x7CDC (the JID, the name) to the shard manager. 1.
int CGObjPC::PostTempleReputationCheckReq(std::string strArg1)
{
    CMsg* pMsg = PC_AllocNetMsg();
    *pMsg->m_pOpcode = 0x7CDC;
    DWORD dwJID = GetJID();
    pMsg->WriteBytes(&dwJID, 4);
    *pMsg << strArg1;
    MainProcess_SendToShardManager(pMsg);
    return 1;
}

// sub_4F0750 (request in eax, player in ecx; the 0xAA00 handler): the remaining silk of one of
// the three cash types (0 .. 2) after an update for one of six reasons (0 .. 5): 0x3154 (the
// reason, the type, the offset) to the player, then the three amounts (0x3153). An unknown type
// or reason is asserted and logged.
void GObjPC_OnShardMsgAA00(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwRemain;
    DWORD dwOffset;
    BYTE byType;
    BYTE byReason;
    *pMsg >> dwRemain;
    *pMsg >> dwOffset;
    *pMsg >> byType;
    *pMsg >> byReason;
    if (byType > 2)
    {
        BSAssertFail();
        LogPrintf(0x2000001,
                  "Silk is updated by unknown cashtype!! [type: %d, offset: %d, remain: %d]",
                  byType, dwOffset, dwRemain);
        return;
    }
    if (byReason > 5)
    {
        BSAssertFail();
        LogPrintf(0x2000001,
                  "Silk is updated by unknown reason!! [reason: %d, type: %d, offset: %d, "
                  "remain: %d]",
                  byReason, byType, dwOffset, dwRemain);
        return;
    }
    CMsg* pNotice = pPC->AllocMsgForPeer(0x3154);
    pNotice->WriteBytes(&byReason, 1);
    pNotice->WriteBytes(&byType, 1);
    pNotice->WriteBytes(&dwOffset, 4);
    pPC->SendMsgToPeer(pNotice);
    pPC->m_adw2188[byType] = dwRemain;
    GObjPC_SetSilk((int)pPC->m_adw2188[0], (int)pPC->m_adw2188[1], (int)pPC->m_adw2188[2], pPC,
                   1);
}

// sub_4F0940 (the amounts in eax / edx / ecx, player in esi, flag pushed; sub_4E73D0, sub_4E9AE0,
// sub_4F0750, sub_618930): the three silk amounts (negative ones as 0); with the flag 1 0x3153
// to the player.
void GObjPC_SetSilk(int nSilk0, int nSilk1, int nSilk2, CGObjPC* pPC, int nSend)
{
    if (nSilk0 < 0)
        nSilk0 = 0;
    if (nSilk1 < 0)
        nSilk1 = 0;
    if (nSilk2 < 0)
        nSilk2 = 0;
    pPC->m_adw2188[0] = (DWORD)nSilk0;
    pPC->m_adw2188[1] = (DWORD)nSilk1;
    pPC->m_adw2188[2] = (DWORD)nSilk2;
    if (nSend != 1)
        return;
    CMsg* pMsg = pPC->AllocMsgForPeer(0x3153);
    pMsg->WriteBytes(&pPC->m_adw2188[0], 4);
    pMsg->WriteBytes(&pPC->m_adw2188[1], 4);
    pMsg->WriteBytes(&pPC->m_adw2188[2], 4);
    pPC->SendMsgToPeer(pMsg);
}

// sub_513F20 (text in eax, player in ebx; sub_4154D0, sub_51DE90): a GM command of the player
// goes to the log of the shard manager (0x7808: WORD 0x302C, the JID, the text); nothing for an
// empty text.
void GObjPC_LogGMCommand(const std::string* pText, CGObjPC* pPC)
{
    if (pText->empty())
        return;
    CMsg* pMsg = PC_AllocNetMsg();
    pMsg->SetOpcode(0x7808);
    DWORD dwJID = pPC->GetJID();
    WORD wKind = 0x302C;
    pMsg->WriteBytes(&wKind, 2);
    pMsg->WriteBytes(&dwJID, 4);
    *pMsg << *pText;
    MainProcess_SendToShardManager(pMsg);
}
