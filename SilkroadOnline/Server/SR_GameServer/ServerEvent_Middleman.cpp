#include "SR_GameServer/ServerEvent_Middleman.h"

#include <string>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"       // LogPrintf
#include "ServerCommon/InstanceRecords.h"           // CInstanceServerEventReward
#include "ServerCommon/PoolObject.h"
#include "ServerCommon/RefRecords.h"                // RefSkill
#include "ServerCommon/ReferenceData.h"             // RefServerEvent, RefServerEventReward*
#include "SR_GameServer/GameTime.h"
#include "SR_GameServer/GameExtern.h"                  // GameReferenceData_FindObj
#include "SR_GameServer/GameServerExtern.h"            // CGame::FindPCByJID, GetSingleton_*
#include "SR_GameServer/GameWorld.h"
#include "SR_GameServer/GameWorldExtern.h"             // GameWorld_FindRegion, g_pRegionManager
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameEventArg.h"
#include "SR_GameServer/ZoeZoeRnd.h"
#include "SR_GameServer/GObjChar.h"                    // CGObjChar::m_SkillBlock
#include "SR_GameServer/MapFind.h"                     // MapFindValue
#include "SR_GameServer/GObjPC.h"                      // AllocMsgForPeer, GetID64
#include "BSNet/IBSNet.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet
#include "NavMesh_new/RegionManagerBody.h"
#include "SR_GameServer/MainProcess.h"                 // CMainProcess::SendToShardManager

// ServerEvent.cpp: the members of CServerEvent_Middleman (ServerEvent.h) ported so far.

namespace
{

// The reference data of the game server is laid out as CReferenceData.
inline CReferenceData* ServerEvent_GetRefData()
{
    return reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData());
}

// The exp / SP bonus of the server events stays within [0, 1].
inline void ServerEvent_ClampBonus()
{
    if (g_fServerEventExpBonus >= 0.0f)
    {
        if (g_fServerEventExpBonus >= 1.0f)
            g_fServerEventExpBonus = 1.0f;
    }
    else
    {
        g_fServerEventExpBonus = 0.0f;
    }
    if (g_fServerEventSPBonus < 0.0f)
        g_fServerEventSPBonus = 0.0f;
    else if (g_fServerEventSPBonus >= 1.0f)
        g_fServerEventSPBonus = 1.0f;
}

}

// ---------------------------------------------------------------------------------------------
// Chunk 87: the destructor and Clear

// 0xD6AA00: set by the constructor of the static object (sub_66F010), cleared by the destructor.
CServerEvent_Middleman* g_pServerEventMiddleman = NULL;

// sub_66F170
CServerEvent_Middleman::~CServerEvent_Middleman()
{
    Clear();
    g_pServerEventMiddleman = NULL;     // after the members (sub_66F120, sub_426F90, sub_66F0D0)
}

// sub_66F220. The maps are walked with checked iterators (sub_673A50 / sub_673AC0).
void CServerEvent_Middleman::Clear()
{
    for (EventDataMap::iterator it = m_mapEventData.begin(); it != m_mapEventData.end(); ++it)
    {
        if (it->second)
            it->second->Release();
        else
            BSAssertFail();
    }
    for (RemainRewardTimeMap::iterator it = m_mapRemainRewardTime.begin();
         it != m_mapRemainRewardTime.end(); ++it)
    {
        if (it->second)
            it->second->Release();
        else
            BSAssertFail();
    }
    m_mapEventData.clear();
    m_mapRemainRewardTime.clear();
    m_setFinished.clear();
}

// ---------------------------------------------------------------------------------------------
// Chunk 81: the detecting notifications (0x3CF1)

namespace
{

const WORD MSG_SERVER_EVENT_DETECTING   = 0x3CF1;

} // namespace

// sub_66F880
BOOL CServerEvent_Middleman::IsTargetFinished(DWORD dwTarget)
{
    return m_setFinished.find(dwTarget) != m_setFinished.end();
}

// sub_66EF20
int CServerEvent_Middleman::SetTargetFinished(DWORD dwTarget)
{
    if (IsTargetFinished(dwTarget))
        return 0;
    m_setFinished.insert(dwTarget);
    return 1;
}

// sub_66F8C0
void CServerEvent_Middleman::NotifyDetecting(DWORD dwTarget, DWORD dwValue)
{
    if (IsTargetFinished(dwTarget) == 1)
        return;
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    if (!pMsg)
    {
        BSAssertFail();
        return;
    }
    pMsg->SetOpcode(MSG_SERVER_EVENT_DETECTING);
    BYTE byType = 1;
    pMsg->WriteBytes(&dwTarget, 4);
    pMsg->WriteBytes(&byType, 1);
    pMsg->WriteBytes(&dwValue, 4);
    CMainProcess::SendToShardManager(pMsg);
}

// sub_66F940
void CServerEvent_Middleman::NotifyDetectingCount(DWORD dwTarget, DWORD dwValue, DWORD dwCount)
{
    if (IsTargetFinished(dwTarget) == 1)
        return;
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    if (!pMsg)
    {
        BSAssertFail();
        return;
    }
    pMsg->SetOpcode(MSG_SERVER_EVENT_DETECTING);
    BYTE byType = 2;
    pMsg->WriteBytes(&dwTarget, 4);
    pMsg->WriteBytes(&byType, 1);
    pMsg->WriteBytes(&dwValue, 4);
    pMsg->WriteBytes(&dwCount, 4);
    CMainProcess::SendToShardManager(pMsg);
}

// sub_671500
ServerEventData* CServerEvent_Middleman::FindEventData(DWORD dwServerEventID)
{
    return MapFindValue(m_mapEventData, dwServerEventID);
}

// sub_671400
int CServerEvent_Middleman::SetEventData(DWORD dwServerEventID, DWORD dwValue0C,
                                         DWORD dwValue10)
{
    ServerEventData* pData = FindEventData(dwServerEventID);
    if (!pData)
    {
        pData = PoolObject_Alloc<ServerEventData>();
        if (!pData)
        {
            BSAssertFail();
            return 0;
        }
        pData->m_dwServerEventID = dwServerEventID;
        m_mapEventData.insert(EventDataMap::value_type(dwServerEventID, pData));
    }
    if (dwValue0C != (DWORD)-1)
        pData->m_dwValue0C = dwValue0C;
    if (dwValue10 != (DWORD)-1)
        pData->m_dwValue10 = dwValue10;
    return 1;
}

// sub_671480
int CServerEvent_Middleman::RemoveEventData(DWORD dwServerEventID)
{
    EventDataMap::iterator it = m_mapEventData.find(dwServerEventID);
    if (it != m_mapEventData.end())
    {
        ServerEventData* pData = it->second;
        if (!pData)
            return 0;
        pData->Release();
        m_mapEventData.erase(it);
    }
    return 1;
}

// sub_671620 (the shared map find)
RemainServerEventRewardTime* CServerEvent_Middleman::FindRemainRewardTime(DWORD dwRewardID)
{
    return MapFindValue(m_mapRemainRewardTime, dwRewardID);
}

// sub_671560
int CServerEvent_Middleman::SetRemainRewardTime(DWORD dwRewardID, DWORD dwServerEventID,
                                                DWORD dwRemainTime)
{
    RemainServerEventRewardTime* pTime = FindRemainRewardTime(dwRewardID);
    if (!pTime)
    {
        pTime = PoolObject_Alloc<RemainServerEventRewardTime>();
        if (!pTime)
        {
            BSAssertFail();
            return 0;
        }
        pTime->m_dwServerEventID = dwServerEventID;
        pTime->m_dwRewardID = dwRewardID;
        m_mapRemainRewardTime.insert(RemainRewardTimeMap::value_type(dwRewardID, pTime));
    }
    pTime->m_dwRemainTime = dwRemainTime;
    return 1;
}

// sub_6715D0
int CServerEvent_Middleman::SetRemainRewardTime(const CInstanceServerEventReward* pRecord)
{
    return SetRemainRewardTime(pRecord->RewardID, pRecord->ServerEventID,
                               pRecord->RemainRewardTime);
}

// sub_6715F0
int CServerEvent_Middleman::RemoveRemainRewardTime(DWORD dwRewardID)
{
    RemainServerEventRewardTime* pTime = FindRemainRewardTime(dwRewardID);
    if (!pTime)
        return 0;
    pTime->Release();
    m_mapRemainRewardTime.erase(dwRewardID);
    return 1;
}

// SendServerEventDataForEnterGame (0x66F4B0, middleman in eax, player pushed): 0x34F2 {2, 3,
// count, every state: event ID, two values}. Nothing without states; a failed allocation and a
// NULL state are logged with the low DWORD of the player's ID (slot 224) and asserted, the
// message of the NULL state is released first. eax is not used by the caller.
void CServerEvent_Middleman::SendServerEventDataForEnterGame(CGObjPC* pPC)
{
    if (!m_mapEventData.size())
        return;
    CMsg* pMsg = pPC->AllocMsgForPeer(0x34F2);
    if (!pMsg)
    {
        LogPrintf(0x2000001, "SendServerEventDataForEnterGame()!! Failed to alloc msg for peer!! "
                  "PC_ID[%d]", (DWORD)pPC->GetID64());
        BSAssertFail();
        return;
    }
    DWORD dwCount = m_mapEventData.size();
    BYTE byType = 2;
    BYTE bySubType = 3;
    pMsg->WriteBytes(&byType, 1);
    pMsg->WriteBytes(&bySubType, 1);
    pMsg->WriteBytes(&dwCount, 4);
    for (EventDataMap::iterator it = m_mapEventData.begin(); it != m_mapEventData.end(); ++it)
    {
        ServerEventData* pData = it->second;
        if (!pData)
        {
            LogPrintf(0x2000001, "SendServerEventDataForEnterGame()!! Abnormal ServerEventData "
                      "pointer!! PC_ID[%d]", (DWORD)pPC->GetID64());
            g_pBSNet->ReleaseMsg(pMsg);
            BSAssertFail();
            return;
        }
        pMsg->WriteBytes(&pData->m_dwServerEventID, 4);
        pMsg->WriteBytes(&pData->m_dwValue0C, 4);
        pMsg->WriteBytes(&pData->m_dwValue10, 4);
    }
    pPC->SendMsgToPeer(pMsg);
}

// SendServerEventRemainRewardTimeForEnterGame (0x66F640, middleman in eax, player pushed):
// 0x34F2 {7, count, every remaining time: the reward's ServerEventID, ID and Type, its dw18 and
// rates (only Type 1, ExpUPForPlayers), the remaining time}. A failed allocation is only
// asserted; a NULL entry, an unknown reward (both with the player's ID) and another Type are
// logged, the message released and asserted.
void CServerEvent_Middleman::SendServerEventRemainRewardTimeForEnterGame(CGObjPC* pPC)
{
    if (!m_mapRemainRewardTime.size())
        return;
    CMsg* pMsg = pPC->AllocMsgForPeer(0x34F2);
    if (!pMsg)
    {
        BSAssertFail();
        return;
    }
    DWORD dwCount = m_mapRemainRewardTime.size();
    BYTE byType = 7;
    pMsg->WriteBytes(&byType, 1);
    pMsg->WriteBytes(&dwCount, 4);
    for (RemainRewardTimeMap::iterator it = m_mapRemainRewardTime.begin();
         it != m_mapRemainRewardTime.end(); ++it)
    {
        RemainServerEventRewardTime* pTime = it->second;
        if (!pTime)
        {
            LogPrintf(0x2000001, "SendServerEventRemainRewardTimeForEnterGame()!! Abnormal "
                      "ServerEventReward pointer!! PC_ID[%d]", (DWORD)pPC->GetID64());
            g_pBSNet->ReleaseMsg(pMsg);
            BSAssertFail();
            return;
        }
        RefServerEventReward* pReward =
            ServerEvent_GetRefData()->FindServerEventReward(pTime->m_dwRewardID);
        if (!pReward)
        {
            LogPrintf(0x2000001, "SendServerEventRemainRewardTimeForEnterGame()!! Not found "
                      "RefReward[%d] ServerEventID[%d] PC_ID[%d]", pTime->m_dwRewardID,
                      pTime->m_dwServerEventID, (DWORD)pPC->GetID64());
            g_pBSNet->ReleaseMsg(pMsg);
            BSAssertFail();
            return;
        }
        pMsg->WriteBytes(&pReward->ServerEventID, 4);
        pMsg->WriteBytes(&pReward->ID, 4);
        pMsg->WriteBytes(&pReward->Type, 1);
        if (pReward->Type != RefServerEventReward::TYPE_EXP_UP_FOR_PLAYERS)
        {
            LogPrintf(0x2000001, "SendServerEventRemainRewardTimeForEnterGame()!! Not supported "
                      "RegisterRemainRewardTime[%d] RewardClass[%d]", pTime->m_dwRewardID,
                      pReward->Type);
            g_pBSNet->ReleaseMsg(pMsg);
            BSAssertFail();
            return;
        }
        RefServerEventReward_ExpUPForPlayers* pExp =
            static_cast<RefServerEventReward_ExpUPForPlayers*>(pReward);
        pMsg->WriteBytes(&pExp->dw18, 4);
        pMsg->WriteBytes(&pExp->fRate1, 4);
        pMsg->WriteBytes(&pExp->fRate2, 4);
        pMsg->WriteBytes(&pTime->m_dwRemainTime, 4);
    }
    pPC->SendMsgToPeer(pMsg);
}

// ProcessingNotifyMsg_UpdateRemainRewardTime (0x671230)
int CServerEvent_Middleman::OnUpdateRemainRewardTime(CMsg* pMsg)
{
    DWORD dwCount = 0;
    *pMsg >> dwCount;
    for (DWORD i = 0; i < dwCount; ++i)
    {
        DWORD dwServerEventID = 0;
        DWORD dwRewardID = 0;
        DWORD dwRemainTime = 0;
        *pMsg >> dwServerEventID;
        *pMsg >> dwRewardID;
        *pMsg >> dwRemainTime;
        if (!SetRemainRewardTime(dwRewardID, dwServerEventID, dwRemainTime))
        {
            LogPrintf(0x2000001, "ProcessingNotifyMsg_UpdateRemainRewardTime()!! Not found "
                      "RemainRewardTime[%d]. ServerEventID[%d]", dwRewardID, dwServerEventID);
            BSAssertFail();
        }
    }
    return 1;
}

// ProcessingNotifyMsg_RegisterRemainRewardTime (0x6710B0)
int CServerEvent_Middleman::RegisterRemainRewardTime()
{
    if (!m_mapRemainRewardTime.size())
        return 1;
    for (RemainRewardTimeMap::iterator it = m_mapRemainRewardTime.begin();
         it != m_mapRemainRewardTime.end(); ++it)
    {
        RemainServerEventRewardTime* pTime = it->second;
        if (!pTime)
        {
            BSAssertFail();
            return 0;
        }
        RefServerEvent* pEvent = ServerEvent_GetRefData()->FindServerEvent(pTime->m_dwServerEventID);
        if (!pEvent)
        {
            LogPrintf(0x2000001, "ProcessingNotifyMsg_RegisterRemainRewardTime()!! Not found "
                      "RefServerEvent[%d]", pTime->m_dwServerEventID);
            BSAssertFail();
            return 0;
        }
        RefServerEventReward* pReward =
            ServerEvent_GetRefData()->FindServerEventReward(pTime->m_dwRewardID);
        if (!pReward)
        {
            LogPrintf(0x2000001, "ProcessingNotifyMsg_RegisterRemainRewardTime()!! Not found "
                      "RefServerEventReward[%d]", pTime->m_dwRewardID);
            BSAssertFail();
            return 0;
        }
        if (pReward->Type == RefServerEventReward::TYPE_EXP_UP_FOR_PLAYERS)
        {
            // BUG(GS-1770): the reward is copied through the base-only constructor; the rates
            // ExpUpForPlayers adds are the uninitialised stack of the copy.
            RefServerEventReward_ExpUPForPlayers reward(*pReward);
            if (ExpUpForPlayers(pEvent->b50, &reward, pEvent->ID))
                continue;
            LogPrintf(0x2000001, "ProcessingNotifyMsg_RegisterRemainRewardTime()!! Failed to "
                      "ExpUPForPlayers!!. ServerEventID[%d], RewardID[%d]", pEvent->ID,
                      pReward->ID);
        }
        else
        {
            LogPrintf(0x2000001, "ProcessingNotifyMsg_RegisterRemainRewardTime()!! Not support "
                      "RewardClass[%d] ServerEventID[%d] RewardID[%d]", pReward->Type,
                      pEvent->ID, pReward->ID);
        }
        BSAssertFail();
    }
    return 1;
}

// sub_671680
int CServerEvent_Middleman::ExpUpForPlayers(BYTE byTarget,
                                            const RefServerEventReward_ExpUPForPlayers* pReward,
                                            DWORD dwServerEventID)
{
    if (byTarget != 1)
    {
        LogPrintf(0x2000001, "Not supported another reward target value. only supported "
                  "players!! SeverEventID[%d], RewardID[%d]", dwServerEventID, pReward->ID);
        BSAssertFail();
        return 0;
    }
    g_fServerEventExpBonus = pReward->fRate1 + g_fServerEventExpBonus;
    g_fServerEventSPBonus = pReward->fRate2 + g_fServerEventSPBonus;
    ServerEvent_ClampBonus();
    return 1;
}

// sub_671B50
void CServerEvent_Middleman::RollbackExpUpForPlayers(
    const RefServerEventReward_ExpUPForPlayers* pReward)
{
    g_fServerEventExpBonus = g_fServerEventExpBonus - pReward->fRate1;
    g_fServerEventSPBonus = g_fServerEventSPBonus - pReward->fRate2;
    ServerEvent_ClampBonus();
}

// sub_671740
int CServerEvent_Middleman::EngageBuffForPlayer(BYTE byTarget, DWORD dwServerEventID,
                                                DWORD dwJID, const RefServerEventReward* pReward)
{
    if (byTarget == 2)
    {
        if (!dwJID)
        {
            LogPrintf(0x2000001, "Abnormal user jid( zero ). ServerEventID[%d]. RewardID[%d]",
                      dwServerEventID, pReward->ID);
            BSAssertFail();
            return 0;
        }
        CGObjPC* pPC = CGame::FindPCByJID(dwJID);
        if (!pPC)
            return 1;
        const CReferenceData::RefSkillMap& skills = ServerEvent_GetRefData()->m_mapSkill;
        CReferenceData::RefSkillMap::const_iterator itSkill = skills.find(pReward->dw10);
        const RefSkill* pSkill = itSkill == skills.end() ? NULL : itSkill->second;
        if (!pSkill)
        {
            LogPrintf(0x2000001, "Not found RefSkill[%d]. ServerEventID[%d]. RewardID[%d]",
                      pReward->dw10, dwServerEventID, pReward->ID);
            BSAssertFail();
            return 0;
        }
        // The skill block of the player (+0xA30) is tested for NULL; the log then reads the
        // 64-bit ID through the object.
        CGCharSkillBlock* pBlock = &((CGObjChar*)pPC)->m_SkillBlock;
        if (!pBlock)
        {
            __int64 nID = GObj_Cast(pPC)->GetID64();
            LogPrintf(0x2000001, "Why not exists skillManager[%d]!!. Failed to EngageBuffSkill[%d]",
                      nID, pSkill->ID);
            BSAssertFail();
            return 0;
        }
        if (pBlock->FindBuff(pSkill->ID, 0)
            || pBlock->UseSkill((const CSkillData*)pSkill, 0, 0))
        {
            return 1;
        }
        LogPrintf(0x2000001, "Failed to EngageBuffSkill! ServerEvent[%d], UserJID[%d], "
                  "RefSkill[%d]", dwServerEventID, dwJID, pReward->dw10);
        BSAssertFail();
        return 0;
    }
    if (byTarget < 2 || byTarget > 4)
    {
        LogPrintf(0x2000001, "Not supported reward target for ServerEvent[%d]. RewardID[%d]. "
                  "RewardClass[%d]", dwServerEventID, pReward->ID, pReward->Type);
        BSAssertFail();
        return 0;
    }
    LogPrintf(0x2000001, "Not supported reward target for ServerEvent[%d]. RewardID[%d]",
              dwServerEventID, pReward->ID);
    BSAssertFail();
    return 0;
}

// sub_671900
int CServerEvent_Middleman::SpawnMonsters(DWORD dwServerEventID,
                                          const RefServerEventReward_SpawnMonster* pReward)
{
    CGameWorld* pWorld;
    {
        std::string strCodeName("INS_DEFAULT");
        pWorld = GetSingleton_CGameWorldMgr()->FindByCodeName(strCodeName);
    }
    CWorldMap* pMap = pWorld ? pWorld->GetWorldMap() : NULL;
    if (!pMap)
    {
        BSAssertFail();
        return 0;
    }
    for (BYTE byCount = 0; byCount < pReward->b14; ++byCount)
    {
        const BYTE* pRegion = GameWorld_FindRegion(pMap, pReward->w18);
        if (!pRegion || !*(const DWORD*)(pRegion + 0x0C))
            return 1;
        GOBJ_PLACE place;
        place.wRegionID = pReward->w18;
        place.x = pReward->vPos.x;
        place.y = pReward->vPos.y;
        place.z = pReward->vPos.z;
        place.dw00 = 0;
        place.dw04 = 0;
        place.w0A = 0;          // the original leaves the stack's high WORD here
        g_pRegionManager->ResolveCell(&place, 0);
        if (!place.dw00)
        {
            LogPrintf(0x2000001, "Failed to resolve cell and height. ServerEventID[%d]. "
                      "RewardID[%d]. MonsterID[%d]", dwServerEventID, pReward->ID,
                      pReward->dw10);
            BSAssertFail();
            return 0;
        }
        const BYTE* pRefObj = GameReferenceData_FindObj(GetSingleton_CGameReferenceData(),
                                                        pReward->dw10);
        if (!pRefObj)
        {
            LogPrintf(0x2000001, "Not found Monster[%d]. ServerEventID[%d]", pReward->dw10,
                      pReward->ServerEventID);
            BSAssertFail();
            return 0;
        }
        // World 1, layer 1; no owner, the flags 3 (only their low byte is set).
        if (!GetSingleton_CGameWorldMgr()->SpawnMonster(&place, 0x00010001, 0, pRefObj, 0, 0,
                                                        0.0f, 0.0f, 3, 0, 0, 0.0f, 0))
        {
            LogPrintf(0x2000001, "Failed to SpawnMonster[%d]. ServerEventID[%d]", pReward->dw10,
                      pReward->ServerEventID);
            BSAssertFail();
            return 0;
        }
    }
    return 1;
}
