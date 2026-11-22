#include "SR_GameServer/Game.h"
#include "SR_GameServer/FlagWorld.h"
#include "SR_GameServer/GObjPC.h"

#include <string>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/MapFind.h"
#include "SR_GameServer/ServerEvent_Middleman.h"

// The packets of the game world: the shard manager's notices, the managers' answers and the
// players' commands (the rest goes to the command dispatcher).

// sub_414260
void CGame::OnUnhandledMsg(CMsg* pMsg)
{
    try
    {
        switch (pMsg->GetOpcode())
        {
        case 0x3122:
            GameMsg_3122_PlayTime(pMsg);
            break;
        case 0x3167:
        {
            WORD wItemID = pMsg->ReadForwardOnly<WORD>();
            DWORD dwChildID = pMsg->ReadForwardOnly<DWORD>();
            BYTE byValue = pMsg->ReadForwardOnly<BYTE>();
            SILKMALL_VIEW* pMall = (SILKMALL_VIEW*)GetSingleton_CSilkmall();
            CSilkmallItem* pItem = MapFindValue(pMall->mapItem, (DWORD)wItemID);
            if (pItem)
            {
                // sub_411AD0: the child of the entry.
                SilkmallChildMap& mapChild = ((SILKMALL_ITEM_VIEW*)pItem)->mapChild;
                void* pChild = MapFindValue(mapChild, dwChildID);
                if (pChild)
                    ShopStock_ReduceQuantity(pChild, byValue);
            }
            break;
        }
        case 0x34B1:
            GetSingleton_CFlagWorldManager()->OnMsg34B1(pMsg);
            break;
        case 0x34BA:
        {
            DWORD dwValue = 0;
            BYTE byValue = 0;
            *pMsg >> dwValue;
            *pMsg >> byValue;
            if (!g_pManager_D6A9B0)
                BSAssertFail();
            Manager_D6A9B0_OnMsg(g_pManager_D6A9B0, dwValue, byValue);
            break;
        }
        case 0x34BB:
            GameMsg_34BB_SpawnMonster(pMsg);
            break;
        case 0x34D2:
            GameMsg_667760(GetSingleton_CBattleArenaManager(), pMsg);
            break;
        case 0x34F2:
            GetSingleton_CServerEventMiddleman()->OnMsg34F2(pMsg);
            break;
        case 0x34FE:
            GameMsg_34FE_ScheduleNotify(pMsg);
            break;
        case 0x3542:
            GameMsg_3542_SiegeFortressIntroduction(pMsg);
            break;
        case 0x3809:
            m_Map.OnShardMsg(pMsg);                         // sub_414880
            break;
        case 0x3833:
            GetSingleton_CCallUserMgr();
            GameMsg_5BA170(pMsg);
            break;
        case 0x385F:
            GameMsg_62EE90(GetSingleton_CSiegeFortressMgr(), pMsg);
            break;
        case 0x3864:
            GameMsg_5BEB80(GetSingleton_CPartyManager(), pMsg);
            break;
        case 0x38E9:
            GameMsg_38E9_SpecialGoodsSale(pMsg);
            break;
        case 0x38F5:
            GameMsg_5C9BD0(GetSingleton_CGuildManager(), pMsg);
            break;
        case 0x3908:
            GameMsg_5E8140(GetSingleton_CVoteManager(), pMsg);
            break;
        case 0x3B07:
            GetSingleton_CMessengerMgr();
            GameMsg_5D7D20(pMsg);
            break;
        case 0x3C01:
            GameMsg_3C01_AuthorizeFailed(pMsg);
            break;
        case 0x3C03:
            GameMsg_3C03_ShardTime(pMsg);
            break;
        case 0x3C04:
            GameMsg_3C04_Punishment(pMsg);
            break;
        case 0x3C15:
            GetSingleton_CGameWorldMgr()->OnMsg3C15(pMsg);
            break;
        case 0x3C80:
            GameMsg_5E0190(GetSingleton_CTrainingCampManager(), pMsg);
            break;
        case 0x3C90:
            GameMsg_OnChangeExpRatioEvent(pMsg);
            break;
        case 0x3C92:
            GameMsg_3C92_ChinsTombGate(pMsg);
            break;
        case 0x3CC3:
            GameMsg_3CC3_SuspectedUser(pMsg);
            break;
        case 0x3CDE:
            GameMsg_419900(pMsg);
            break;
        case 0x3CE8:
            GameMsg_3CE8_GameWorldRemainTime(pMsg);
            break;
        case 0x74B7:
            GetSingleton_CFlagWorldManager()->OnParticipantLevelsReq(pMsg);
            break;
        case 0x74D1:
            GetSingleton_CBattleArenaManager()->OnJoinCheckReq(pMsg);
            break;
        case 0x780B:
            OnGMCommand(pMsg);
            break;
        case 0x7C00:
            GameMsg_7C00_AuthorizeReq(pMsg);
            break;
        case 0x7C85:
            GameMsg_7C85_MentorExpBuff(pMsg);
            break;
        case 0xB11B:
            GameMsg_B11B_RelayToClient(pMsg);
            break;
        case 0xB4B0:
            GetSingleton_CFlagWorldManager()->OnParticipationResult(pMsg);
            break;
        case 0xB4D0:
            GetSingleton_CBattleArenaManager()->OnMsgB4D0(pMsg);
            break;
        case 0xB808:
            OnShardMsg(pMsg);
            break;
        case 0xB866:
        case 0xB8F7:
        case 0xBB06:
        case 0xBC14:
        case 0xBC80:
        {
            DWORD dwJobID = pMsg->ReadForwardOnly<DWORD>();
            GetSingleton_COverlappedJobMgr()->OnJobResult(dwJobID, pMsg);
            break;
        }
        case 0xBC10:
            GetSingleton_CGameWorldMgr()->OnMsgBC10(pMsg);
            break;
        case 0xBCDC:
            GameMsg_BCDC_AssociationReputation(pMsg);
            break;
        case 0xBCE6:
            GameMsg_BCE6_TempleTeleport(pMsg);
            break;
        case 0xBD1B:
            GameMsg_BD1B_InstanceEnterCheckAck(pMsg);
            break;
        default:
            m_CmdDispatcher.Dispatch(pMsg);
            break;
        }
    }
    catch (...)
    {
        // The opcode is read but the log gets 0.
        if (pMsg)
        {
            pMsg->SkipRemaining();
            pMsg->GetOpcode();
        }
        LogPrintf(0x2000001, " An Exception occurred in CGame::ProcessMessage() MsgID : %x", 0);
    }
}

// sub_414890
void CGame::OnShardMsg(CMsg* pMsg)
{
    WORD wOpcode;
    *pMsg >> wOpcode;
    switch (wOpcode)
    {
    case 0xAA00:
        OnShardMsg_AA00(pMsg);
        break;
    case 0x300C:
        OnShardMsg_300C_Notice(pMsg);
        break;
    case 0xB010:
        OnShardMsg_B010_GMCommandAck(pMsg);
        break;
    case 0x7025:
    case 0xB025:
        OnShardMsg_7025_Chat(pMsg, wOpcode);
        break;
    case 0xB832:
        // Only the getter of the manager 0xD6A98C is left.
        GetSingleton_CCallUserMgr();
        break;
    }
}

// sub_414930
void CGame::OnShardMsg_AA00(CMsg* pMsg)
{
    DWORD dwJID = pMsg->ReadForwardOnly<DWORD>();
    CGObjPC* pPC = MapFindValue(m_mapPCByJID, dwJID);
    if (!pPC)
    {
        pMsg->SkipRemaining();
        return;
    }
    GObjPC_OnShardMsgAA00(pPC, pMsg);
}

// sub_414970: a unique monster appeared (0xC05) or was killed (0xC06), or a notice (0xC16);
// the packet goes to every player and the first two are logged.
void CGame::OnShardMsg_300C_Notice(CMsg* pMsg)
{
    CMsg* pOut;
    WORD wSubOpcode = pMsg->ReadForwardOnly<WORD>();
    switch (wSubOpcode)
    {
    case 0xC05:
    {
        DWORD dwRefObjID = pMsg->ReadForwardOnly<DWORD>();
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        WORD wRegionID = 0;
        *pMsg >> wRegionID >> x >> y >> z;
        pOut = g_pBSNet->AllocMsg(FALSE);
        pOut->SetOpcode(0x300C);
        WORD wType = 0xC05;
        pOut->WriteBytes(&wType, 2);
        pOut->WriteBytes(&dwRefObjID, 4);
        std::string strName("UnknownUnique");
        const BYTE* pRefObj = GameReferenceData_FindObj(GetSingleton_CGameReferenceData(),
                                                        dwRefObjID);
        if (pRefObj)
            strName.assign(((const std::string*)(pRefObj + 0x10))->c_str());
        LogPrintf(0x2000001, "Unique Monster Entered! UNIQUE[%s] POS[rid:%d (%.2f,%.2f,%.2f)]",
                  strName.c_str(), wRegionID, (double)x, (double)y, (double)z);
        break;
    }
    case 0xC06:
    {
        DWORD dwRefObjID = pMsg->ReadForwardOnly<DWORD>();
        std::string strKiller;
        *pMsg >> strKiller;
        pOut = g_pBSNet->AllocMsg(FALSE);
        pOut->SetOpcode(0x300C);
        WORD wType = 0xC06;
        pOut->WriteBytes(&wType, 2);
        pOut->WriteBytes(&dwRefObjID, 4);
        *pOut << strKiller.c_str();
        std::string strName("UnknownUnique");
        const BYTE* pRefObj = GameReferenceData_FindObj(GetSingleton_CGameReferenceData(),
                                                        dwRefObjID);
        if (pRefObj)
            strName.assign(((const std::string*)(pRefObj + 0x10))->c_str());
        LogPrintf(0x2000001, "Unique Monster Killed! UNIQUE[%s] by [%s]", strName.c_str(),
                  strKiller.c_str());
        break;
    }
    case 0xC16:
    {
        std::string strText;
        *pMsg >> strText;
        pOut = g_pBSNet->AllocMsg(FALSE);
        pOut->SetOpcode(0x300C);
        WORD wType = 0xC16;
        pOut->WriteBytes(&wType, 2);
        *pOut << strText;
        break;
    }
    default:
        return;
    }
    GetSingleton_CGameWorldMgr()->Broadcast(pOut);
    g_pBSNet->ReleaseMsg(pOut);
}

// sub_414E40: the messenger of the shard manager. 0x7025: a notice to everybody (6 / 7) or a
// message to one player (2); 0xB025: the answer to a player's message.
void CGame::OnShardMsg_7025_Chat(CMsg* pMsg, WORD wOpcode)
{
    BYTE byType;
    if (wOpcode == 0x7025)
    {
        *pMsg >> byType;
        if (byType == 2)
        {
            DWORD dwJID;
            *pMsg >> dwJID;
            CGObjPC* pPC = MapFindValue(GetSingleton_CGame()->m_mapPCByJID, dwJID);
            if (!pPC)
                return;
            std::string strSender;
            std::string strText;
            *pMsg >> strSender >> strText;
            if (GObjPC_CheckMessenger((BYTE*)&pPC->m_WhisperMgr, strSender) != 2)
            {
                CMsg* pOut = GObjPC_AllocClientMsg(pPC, 0x3026);
                BYTE byOutType = 2;
                pOut->WriteBytes(&byOutType, 1);
                *pOut << strSender.c_str();
                *pOut << strText.c_str();
                GObjPC_SendClientMsg(pPC, pOut);
            }
        }
        else if (byType == 6)
        {
            std::string strSender;
            std::string strText;
            *pMsg >> strSender >> strText;
            CMsg* pOut = g_pBSNet->AllocMsg(FALSE);
            pOut->SetOpcode(0x3026);
            BYTE byOutType = 6;
            pOut->WriteBytes(&byOutType, 1);
            *pOut << strSender << strText;
            GetSingleton_CGameWorldMgr()->Broadcast(pOut);
            g_pBSNet->ReleaseMsg(pOut);
        }
        else if (byType == 7)
        {
            std::string strText;
            *pMsg >> strText;
            CMsg* pOut = g_pBSNet->AllocMsg(FALSE);
            pOut->SetOpcode(0x3026);
            BYTE byOutType = 7;
            pOut->WriteBytes(&byOutType, 1);
            *pOut << strText.c_str();
            GetSingleton_CGameWorldMgr()->Broadcast(pOut);
            g_pBSNet->ReleaseMsg(pOut);
        }
        return;
    }

    if (wOpcode != 0xB025)
    {
        BSAssertFail();
        return;
    }
    *pMsg >> byType;
    if (byType != 2)
    {
        BSAssertFail();
        return;
    }
    WORD wResult;
    DWORD dwJID;
    BYTE byValue;
    *pMsg >> wResult >> dwJID >> byValue;
    CGObjPC* pPC = MapFindValue(m_mapPCByJID, dwJID);
    if (!pPC)
        return;
    CMsg* pOut = GObjPC_AllocClientMsg(pPC, 0xB025);
    BYTE byResult;
    if (wResult == 1)
    {
        byResult = 1;
        pOut->WriteBytes(&byResult, 1);
    }
    else
    {
        byResult = 2;
        pOut->WriteBytes(&byResult, 1);
        pOut->WriteBytes(&wResult, 2);
    }
    pOut->WriteBytes(&byType, 1);
    pOut->WriteBytes(&byValue, 1);
    GObjPC_SendClientMsg(pPC, pOut);
}

// sub_4152E0: the answer of a GM request of the player (1: a text; 8 / 31: move the player).
void CGame::OnShardMsg_B010_GMCommandAck(CMsg* pMsg)
{
    DWORD dwJID = pMsg->ReadForwardOnly<DWORD>();
    WORD wType = pMsg->ReadForwardOnly<WORD>();
    CGObjPC* pPC = MapFindValue(m_mapPCByJID, dwJID);
    if (!pPC)
        return;

    if (wType == 1)
    {
        std::string strText;
        *pMsg >> strText;
        CMsg* pOut = GObjPC_AllocClientMsg(pPC, 0xB010);
        BYTE byResult = 1;
        pOut->WriteBytes(&byResult, 1);
        pOut->WriteBytes(&wType, 2);
        *pOut << strText.c_str();
        GObjPC_SendClientMsg(pPC, pOut);
    }
    else if (wType == 8 || wType == 31)
    {
        WORD wRegionID = pMsg->ReadForwardOnly<WORD>();
        float x;
        float y;
        float z;
        *pMsg >> x >> y >> z;
        WORD wWorldID = pMsg->ReadForwardOnly<WORD>();
        if (wWorldID == 0xFFFF)
            BSAssertFail();
        // {WORD world, WORD 1}
        DWORD dwWorldRegion = MAKELONG(wWorldID, 1);
        GObjChar_MoveTo((CGObjChar*)pPC, &dwWorldRegion, wRegionID, x, y, z, 2);
    }
}
