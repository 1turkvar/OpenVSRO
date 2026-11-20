#include "GameServer/Game.h"

#include <string>
#include <string.h>

#include "BSLib/BSDebug.h"
#include "BSLib/Util/TimeSpan.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/ShardInfo.h"
#include "GameServer/CmdSource.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/MainProcess.h"

// The packets of the shard manager CGame::OnUnhandledMsg passes to free handlers: the relay to
// the players' clients, the time and the notices of the shard, the GM answers and the events.

namespace
{

// The unread part of the packet (no room check).
inline void WriteUnread(CMsg* pOut, CMsg* pMsg)
{
    pOut->WriteBytes(pMsg->m_pData + pMsg->m_wReadPos,
                     (WORD)(pMsg->m_wWritePos - pMsg->m_wReadPos));
}

// The relayed error of the instance entry: 0x3D02 {JID, 0xB51A, 2, error} to the shard manager.
void SendInstanceEnterError(DWORD dwJID, WORD wError)
{
    CMsg* pOut = g_pBSNet->AllocMsg(FALSE);
    pOut->SetOpcode(0x3D02);
    WORD wOpcode = 0xB51A;
    BYTE byResult = 2;
    pOut->WriteBytes(&dwJID, 4);
    pOut->WriteBytes(&wOpcode, 2);
    pOut->WriteBytes(&byResult, 1);
    pOut->WriteBytes(&wError, 2);
    MainProcess_SendToShardManager(pOut);
}

} // namespace

// sub_4168F0 (message in edi): 0xBC00 {the first two DWORDs of the message, the opcode, the rest}
// to the shard manager.
void GameMsg_SendBC00(CMsg* pMsg, WORD wOpcode)
{
    DWORD dw1;
    DWORD dw2;
    pMsg->Read(dw1);
    pMsg->Read(dw2);
    CMsg* pOut = g_pBSNet->AllocMsg(FALSE);
    pOut->SetOpcode(0xBC00);
    pOut->WriteBytes(&dw1, 4);
    pOut->WriteBytes(&dw2, 4);
    pOut->WriteBytes(&wOpcode, 2);
    WriteUnread(pOut, pMsg);
    MainProcess_SendToShardManager(pOut);
    pMsg->m_wReadPos = pMsg->m_wWritePos;
}

// sub_415EB0 (0x7C00): {WORD opcode, DWORD JID, payload} for the client of the player. The
// instance entry request (0x751A) and its check (0x7D1B) are answered here.
void GameMsg_7C00_AuthorizeReq(CMsg* pMsg)
{
    WORD wOpcode;
    DWORD dwJID;
    pMsg->Read(wOpcode);
    pMsg->Read(dwJID);
    CGObjPC* pPC = Game_FindPCByJID(dwJID);
    if (!pPC)
    {
        pMsg->m_wReadPos = pMsg->m_wWritePos;
        return;
    }
    if (wOpcode == 0x7030 && (GObjPC_QB_IsBlocked(pPC, 0x20000) || GObjPC_GetTeleportState(pPC)))
        return;

    if (wOpcode == 0x751A)
    {
        // {DWORD, DWORD JID, DWORD world (WORD world, WORD instance), DWORD, string, BYTE level};
        // the values go back to the end of the packet, which is relayed when the entry is
        // allowed.
        DWORD dwValue1;
        DWORD dwJID2;
        DWORD dwWorld = MAKELONG(1, 1);
        DWORD dwValue4;
        std::string strText;
        BYTE byLevel = 0;
        pMsg->Read(dwValue1);
        pMsg->Read(dwJID2);
        pMsg->Read(dwWorld);
        pMsg->Read(dwValue4);
        *pMsg >> strText;
        pMsg->Read(byLevel);
        pMsg->WriteBytes(&dwValue1, 4);
        pMsg->WriteBytes(&dwJID2, 4);
        pMsg->WriteBytes(&dwValue4, 4);
        *pMsg << strText;

        WORD wWorldID = LOWORD(dwWorld);
        WORD wInstanceID = HIWORD(dwWorld);
        CGameWorld* pWorld = GameWorldMgr_FindWorld(GetSingleton_CGameWorldMgr(), wWorldID);
        if (!pWorld)
        {
            SendInstanceEnterError(dwJID2, 2);
            return;
        }
        void* pInstance = GameWorld_GetInstance(pWorld, wInstanceID);
        if (!pInstance)
        {
            SendInstanceEnterError(dwJID2, 2);
            return;
        }
        DWORD dwRefID = GameReferenceData_GetWorldRefID(wWorldID,
                                                        GetSingleton_CGameReferenceData());
        if (dwRefID && GObjChar_HasEntry(pPC, 12, dwRefID) == 1)
        {
            CGObjCharEntry* pTicket = GObjChar_FindEntry12(pPC, dwRefID);
            if (pTicket &&
                GObjCharEntry_GetInstanceID(pTicket) != *(DWORD*)((BYTE*)pInstance + 0x70))
            {
                SendInstanceEnterError(dwJID2, 0x1C32);
                return;
            }
        }
        GOBJ_POSITION pos;
        if (dwWorld == *(const DWORD*)GObjPC_GetPosition(pPC, &pos))
        {
            SendInstanceEnterError(dwJID2, 0x1C35);
            return;
        }
        if (GObjPC_IsInSpecialState128(pPC))
        {
            SendInstanceEnterError(dwJID2, 0x1C37);
            return;
        }
        WORD wLimit = *(const WORD*)(GameWorld_GetRef(pWorld) + 0x24);
        if (wLimit && wLimit <= byLevel)
        {
            SendInstanceEnterError(dwJID2, 0x1C25);
            return;
        }
        DWORD dwResult = GameWorld_CheckEnter(pWorld, pPC, wInstanceID);
        if (dwResult != 1)
        {
            GetSingleton_CGameWorldMgr();
            WORD wError;
            GameWorldMgr_ToErrorCode(&wError, &dwResult);
            SendInstanceEnterError(dwJID2, wError);
            return;
        }
        if (GObjPC_StateBlock(pPC)[0x0D])
        {
            SendInstanceEnterError(dwJID2, 0x1C38);
            return;
        }
        if (GObjPC_IsBusy1CBC(pPC))
        {
            SendInstanceEnterError(dwJID2, 0x1C39);
            return;
        }
        GOBJ_POSITION pos2;
        WORD wCurWorld = GObjPC_GetPosition(pPC, &pos2)->wGameWorldID;
        if (!GameWorldMgr_CanReturnTo(GetSingleton_CGameWorldMgr(), wCurWorld))
        {
            SendInstanceEnterError(dwJID2, 0x1C37);
            return;
        }
        if (GObj_GetState((CGObj*)pPC) == 2)
        {
            SendInstanceEnterError(dwJID2, 0x1C36);
            return;
        }
        if (GObjPC_StateBlock(pPC)[6])
        {
            SendInstanceEnterError(dwJID2, 0x1C0B);
            return;
        }
        // allowed: relayed below
    }
    else if (wOpcode == 0x7D1B)
    {
        // {DWORD, DWORD, DWORD world, BYTE level}: 1 already there, 2 can enter, 3 cannot,
        // with the minutes left of the player's entry; the answer goes back as 0xBD1B (0xBC00).
        DWORD dwValue1;
        DWORD dwValue2;
        DWORD dwWorld = MAKELONG(1, 1);
        BYTE byLevel = 0;
        pMsg->Read(dwValue1);
        pMsg->Read(dwValue2);
        pMsg->Read(dwWorld);
        pMsg->Read(byLevel);

        const BYTE* pWorldRef = GameReferenceData_FindWorld(GetSingleton_CGameReferenceData(),
                                                            LOWORD(dwWorld));
        DWORD dwRefID = pWorldRef ? *(const DWORD*)(pWorldRef + 8) : 0;
        DWORD dwMinutes = 0;
        if (dwRefID && GObjChar_HasEntry(pPC, 12, dwRefID) == 1)
        {
            CGObjCharEntry* pTicket = GObjChar_FindEntry12(pPC, dwRefID);
            if (!pTicket)
                return;
            CDateTime dtNow = CDateTime::GetCurrent();
            CDateTime dtTicket;
            dtTicket.m_time = GObjCharEntry_GetTime(pTicket);
            CTimeSpan span = dtTicket - dtNow;
            dwMinutes = (WORD)span.GetTotalMinutes();
        }

        BYTE byResult = 2;
        GOBJ_POSITION pos;
        if (dwWorld == *(const DWORD*)GObjPC_GetPosition(pPC, &pos))
        {
            byResult = 1;
        }
        else
        {
            CGameWorld* pWorld = GameWorldMgr_FindWorld(GetSingleton_CGameWorldMgr(),
                                                        LOWORD(dwWorld));
            if (!pWorld)
                return;
            WORD wLimit = *(const WORD*)(GameWorld_GetRef(pWorld) + 0x24);
            if (wLimit && wLimit <= byLevel)
                byResult = 3;
            if (GameWorld_CheckEnter(pWorld, pPC, HIWORD(dwWorld)) != 1)
                byResult = 3;
            BYTE* pState = GObjPC_StateBlock(pPC);
            if (pState[6])
                byResult = 3;
            if (GObjPC_IsInSpecialState128(pPC))
                byResult = 3;
            if (pState[0x0D])
                byResult = 3;
            if (GObjPC_IsBusy1CBC(pPC))
                byResult = 3;
            GOBJ_POSITION pos2;
            WORD wCurWorld = GObjPC_GetPosition(pPC, &pos2)->wGameWorldID;
            if (!GameWorldMgr_CanReturnTo(GetSingleton_CGameWorldMgr(), wCurWorld))
                byResult = 3;
            if (GObj_GetState((CGObj*)pPC) == 2)
                byResult = 3;
        }

        CMsg* pAnswer = g_pBSNet->AllocMsg(FALSE);
        pAnswer->SetOpcode(pMsg->GetOpcode());
        pAnswer->WriteBytes(&dwValue1, 4);
        pAnswer->WriteBytes(&dwValue2, 4);
        pAnswer->WriteBytes(&dwJID, 4);
        pAnswer->WriteBytes(&byResult, 1);
        BYTE byPCLevel = GObjPC_GetLevel(pPC);
        pAnswer->WriteBytes(&byPCLevel, 1);
        pAnswer->WriteBytes(&dwMinutes, 2);
        GetSingleton_CGame();
        GameMsg_SendBC00(pAnswer, 0xBD1B);
        pMsg->m_wReadPos = pMsg->m_wWritePos;
        pAnswer->m_wReadPos = pAnswer->m_wWritePos;
        g_pBSNet->ReleaseMsg(pAnswer);
        return;
    }

    CMsg* pOut = GObjPC_AllocClientMsg(pPC, wOpcode);
    WriteUnread(pOut, pMsg);
    GObjPC_SendClientMsg(pPC, pOut);
    pMsg->m_wReadPos = pMsg->m_wWritePos;
}

// sub_4169D0 (0x3C01, packet in eax): {DWORD JID, WORD request opcode, WORD error}: the failure
// answer (opcode 0x8000 | low 14 bits, {2, error}) to the client. 0x706D also clears the BYTE
// +7 of the player's state; a request without bit 0x4000 asserts.
void GameMsg_3C01_AuthorizeFailed(CMsg* pMsg)
{
    DWORD dwJID;
    WORD wRequest;
    WORD wError;
    pMsg->Read(dwJID);
    pMsg->Read(wRequest);
    pMsg->Read(wError);
    CGObjPC* pPC = Game_FindPCByJID(dwJID);
    if (!pPC)
        return;
    if (wRequest == 0x706D)
        GObjPC_StateBlock(pPC)[7] = 0;
    if (!(wRequest & 0x4000))
        BSAssertFail();
    CMsg* pOut = GObjPC_AllocClientMsg(pPC, (wRequest & 0x3FFF) | 0x8000);
    BYTE byResult = 2;
    pOut->WriteBytes(&byResult, 1);
    pOut->WriteBytes(&wError, 2);
    GObjPC_SendClientMsg(pPC, pOut);
}

// sub_416AD0 (0x3C03, packet in esi): the shard's local time {year, month, day, hour, minute,
// second}.
void GameMsg_3C03_ShardTime(CMsg* pMsg)
{
    SYSTEMTIME st;
    memset(&st, 0, sizeof(st));
    pMsg->Read(st.wYear);
    pMsg->Read(st.wMonth);
    pMsg->Read(st.wDay);
    pMsg->Read(st.wHour);
    pMsg->Read(st.wMinute);
    pMsg->Read(st.wSecond);
    SetLocalTime(&st);
}

// sub_416BD0 (0x3C04, packet in eax): {DWORD JID, BYTE 1: kind and time / 2: kind} sets or
// clears the extra value of the player's command source.
void GameMsg_3C04_Punishment(CMsg* pMsg)
{
    DWORD dwJID;
    pMsg->Read(dwJID);
    CGObjPC* pPC = Game_FindPCByJID(dwJID);
    if (!pPC)
        return;
    CCmdSrcNet* pSource = GObjPC_GetCmdSource(pPC);
    BYTE byType;
    pMsg->Read(byType);
    if (byType == 1)
    {
        BYTE byKind;
        SYSTEMTIME st;
        pMsg->Read(byKind);
        pMsg->Read(st);
        pSource->SetExtra(byKind, (const DWORD*)&st);
    }
    else if (byType == 2)
    {
        BYTE byKind;
        pMsg->Read(byKind);
        pSource->ClearExtra(byKind);
    }
}

// sub_416D00 (0x3122, packet in eax): {DWORD JID, WORD value}: stored with the player, then
// 0x3122 {value, the two meter rate hours} to the client.
void GameMsg_3122_PlayTime(CMsg* pMsg)
{
    DWORD dwJID = pMsg->ReadForwardOnly<DWORD>();
    WORD wValue = pMsg->ReadForwardOnly<WORD>();
    CGObjPC* pPC = Game_FindPCByJID(dwJID);
    if (!pPC)
        return;
    GObjPC_SetEnterGameValue(pPC, wValue);
    CMsg* pOut = GObjPC_AllocClientMsg(pPC, 0x3122);
    pOut->WriteBytes(&wValue, 2);
    BYTE abHours[2];
    *(WORD*)abHours = *(const WORD*)MeterRateConfig_GetStatic();
    pOut->WriteBytes(&abHours[0], 1);
    pOut->WriteBytes(&abHours[1], 1);
    GObjPC_SendClientMsg(pPC, pOut);
}

// sub_416DB0 (0x38E9, packet in eax): the special goods sale (0xC09 started, 0xC0A finished,
// 0xC08 a notice only; anything else asserts); the type goes to every player as 0x300C.
void GameMsg_38E9_SpecialGoodsSale(CMsg* pMsg)
{
    WORD wType;
    pMsg->Read(wType);
    switch (wType)
    {
    case 0xC08:
        break;
    case 0xC09:
        GetSingleton_CMainProcess()->m_ShardInfo.b05 = 1;
        LogPrintf(0x1000000, "Started Selling Special Goods");
        break;
    case 0xC0A:
        GetSingleton_CMainProcess()->m_ShardInfo.b05 = 0;
        LogPrintf(0x1000000, "Finished Selling Special Goods");
        break;
    default:
        BSAssertFail();
        break;
    }
    CMsg* pOut = g_pBSNet->AllocMsg(FALSE);
    pOut->SetOpcode(0x300C);
    pOut->WriteBytes(&wType, 2);
    GameWorldMgr_Broadcast(GetSingleton_CGameWorldMgr(), pOut);
    g_pBSNet->ReleaseMsg(pOut);
}

// sub_4185A0 (0x7C85): {string name, DWORD, DWORD} for the player of the name.
void GameMsg_7C85_MentorExpBuff(CMsg* pMsg)
{
    std::string strName;
    DWORD dwFirst = 0;
    DWORD dwSecond = 0;
    *pMsg >> strName;
    pMsg->Read(dwFirst);
    pMsg->Read(dwSecond);
    CGObjPC* pPC = Game_FindPCByName(strName.c_str());
    if (pPC)
        GObjPC_4E4580(pPC, 0, dwSecond, dwFirst);
}

// sub_4186D0 (0xB11B, packet in eax): {DWORD JID, DWORD object ID, payload} relayed as 0xB11A to
// the player when the object is still the player.
void GameMsg_B11B_RelayToClient(CMsg* pMsg)
{
    DWORD dwJID = 0;
    DWORD dwID = 0;
    pMsg->Read(dwJID);
    pMsg->Read(dwID);
    CGObjPC* pPC = Game_FindPCByJID(dwJID);
    if (!pPC)
    {
        LogPrintf(0x2000001, "pPC is NULL");
        return;
    }
    if (dwID != *(DWORD*)((BYTE*)pPC + 8))
    {
        LogPrintf(0x2000001, "PC is not same");
        return;
    }
    CMsg* pOut = GObjPC_AllocClientMsg(pPC, 0xB11A);
    pOut->CopyPayloadFrom(pMsg, 1);
    GObjPC_SendClientMsg(pPC, pOut);
}

// sub_4187C0 (0x3C90, packet in esi): the exp ratio event (1 start: 1.2, 2 stop: 1.0); the
// notice 0x300C (0xC0E / 0xC0F) goes to every player, empty for an unknown type.
void GameMsg_OnChangeExpRatioEvent(CMsg* pMsg)
{
    CMsg* pOut = g_pBSNet->AllocMsg(FALSE);
    pOut->SetOpcode(0x300C);
    BYTE byType = 2;
    pMsg->Read(byType);
    if (byType == 1)
    {
        g_fExpRatio = 1.2f;
        g_fExpRatio2 = 1.2f;
        WORD wNotice = 0xC0E;
        pOut->WriteBytes(&wNotice, 2);
        LogPrintf(0x2000001, "OnChangeExpRatioEvent CHANGE_EXP_RATIO_EVENT_START (%f)",
                  (double)1.2f);
    }
    else if (byType == 2)
    {
        g_fExpRatio = 1.0f;
        g_fExpRatio2 = 1.0f;
        WORD wNotice = 0xC0F;
        pOut->WriteBytes(&wNotice, 2);
        LogPrintf(0x2000001, "OnChangeExpRatioEvent CHANGE_EXP_RATIO_EVENT_STOP");
    }
    else
    {
        LogPrintf(0x2000001, "OnChangeExpRatioEvent, Unhandled Msg has been detected! (%d)",
                  byType);
    }
    // BUG(GS-061): the notice is never released.
    GameWorldMgr_Broadcast(GetSingleton_CGameWorldMgr(), pOut);
}

// sub_4193D0 (packet in edi): {DWORD 0 register / 1 unregister, DWORD count, count JIDs} of
// the suspected users.
static void OnSuspectUsers(CMsg* pMsg)
{
    DWORD dwType = 0;
    pMsg->Read(dwType);
    DWORD dwCount = 0;
    pMsg->Read(dwCount);
    for (DWORD i = 0; i < dwCount; ++i)
    {
        DWORD dwJID = 0;
        pMsg->Read(dwJID);
        if (dwType == 0)
        {
            if (!g_pSuspectUserManager)
                BSAssertFail();
            SuspectUserManager_Register(g_pSuspectUserManager, dwJID);
            LogPrintf(0x2000000, "Suspected User has been registered JID : %d", dwJID);
        }
        else if (dwType == 1)
        {
            if (!g_pSuspectUserManager)
                BSAssertFail();
            SuspectUserManager_Unregister(g_pSuspectUserManager, dwJID);
            LogPrintf(0x2000000, "Suspected User has been unregistered JID : %d", dwJID);
        }
    }
}

// sub_419390 (0x3CC3, packet in eax): {DWORD kind}; kind 0 is the suspected users.
void GameMsg_3CC3_SuspectedUser(CMsg* pMsg)
{
    DWORD dwKind = 0;
    pMsg->Read(dwKind);
    if (!dwKind)
        OnSuspectUsers(pMsg);
}

// sub_419520 (0xBCDC, packet in esi): {BYTE 0: two reputation blocks / 1: the check failed}.
void GameMsg_BCDC_AssociationReputation(CMsg* pMsg)
{
    BYTE byType;
    pMsg->Read(byType);
    if (byType)
    {
        if (byType == 1)
            LogPrintf(0, "Association Reputation Check is Failed ");
        return;
    }
    ASSOCIATION_REPUTATION ar[2];
    memset(ar, 0, sizeof(ar));
    for (int n = 0; n < 2; ++n)
    {
        for (int i = 0; i < 9; ++i)
            pMsg->Read(ar[n].ab[i]);
        pMsg->Read(ar[n].dw0C);
        pMsg->Read(ar[n].dw10);
    }
    if (!g_pGuildWarManager)
        BSAssertFail();
    if (!GuildWarManager_SetReputation(&ar[0], 0, g_pGuildWarManager))
        BSAssertFail();
    if (!g_pGuildWarManager)
        BSAssertFail();
    if (!GuildWarManager_SetReputation(&ar[1], 1, g_pGuildWarManager))
        BSAssertFail();
}

// sub_41B220 (0x3CE8, packet in eax): {WORD world, WORD instance, BYTE} as the notice 0xC1A
// (0x300C) to the players of the instance.
void GameMsg_3CE8_GameWorldRemainTime(CMsg* pMsg)
{
    WORD wWorldID;
    WORD wInstanceID;
    BYTE byValue;
    pMsg->Read(wWorldID);
    pMsg->Read(wInstanceID);
    pMsg->Read(byValue);
    CGameWorld* pWorld = GameWorldMgr_FindWorld(GetSingleton_CGameWorldMgr(), wWorldID);
    if (!pWorld || !GameWorld_GetInstance(pWorld, wInstanceID))
        return;
    CMsg* pOut = g_pBSNet->AllocMsg(FALSE);
    pOut->SetOpcode(0x300C);
    WORD wNotice = 0xC1A;
    pOut->WriteBytes(&wNotice, 2);
    pOut->WriteBytes(&byValue, 1);
    // BUG(GS-061): the notice is never released.
    GameWorld_SendToInstance(pWorld, wInstanceID, pOut);
}

// sub_41B320: a jump to sub_676AA0 (0x34FE).
void GameMsg_34FE_ScheduleNotify(CMsg* pMsg)
{
    ServerEvent_OnMsg34FE(pMsg);
}

// sub_41B3C0 (0xBD1B, packet in esi): {DWORD JID}: the packet itself goes to the client.
void GameMsg_BD1B_InstanceEnterCheckAck(CMsg* pMsg)
{
    DWORD dwJID;
    pMsg->Read(dwJID);
    CGObjPC* pPC = MapFindValue(GetSingleton_CGame()->m_mapPCByJID, dwJID);
    if (pPC)
        GObjPC_SendClientMsg(pPC, pMsg);
}

// sub_41B420 (0x3542, packet in esi): {BYTE 0: DWORD, string / 1: DWORD, BYTE} of the siege.
void GameMsg_3542_SiegeFortressIntroduction(CMsg* pMsg)
{
    BYTE byType = 0xFF;
    DWORD dwID = 0xFFFFFFFF;
    pMsg->Read(byType);
    pMsg->Read(dwID);
    if (byType == 0)
    {
        std::string strName;
        *pMsg >> strName;
        SiegeFortressMgr_631FB0(GetSingleton_CSiegeFortressMgr(), dwID, &strName);
    }
    else if (byType == 1)
    {
        pMsg->Read(byType);
        SiegeFortressMgr_631FE0(GetSingleton_CSiegeFortressMgr(), dwID, byType);
    }
    else
    {
        BSAssertFail();
    }
}
