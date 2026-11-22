#include "GameServer/BattleArena.h"

#include "BSLib/BSDebug.h"

#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerFramework/MassiveMsg.h"     // g_pBSNet (dword_C8258C)
#include "GameServer/GameServerExtern.h"    // MainProcess_SendToShardManager
#include <string.h>
#include "GameServer/GameConfig.h"          // ShardInfo_IsBattleArenaEnabled
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "GameServer/GObj.h"
#include "GameServer/MainProcess.h"         // GetSingleton_CMainProcess

namespace
{

const WORD MSG_SHARD_BATTLE_ARENA = 0x74D0;

} // namespace

// sub_662150
CBattleArenaInfo* CBattleArenaInfo::Set58(DWORD dwValue)
{
    m_dw58 = dwValue;
    return this;
}

// sub_662290
BYTE CBattleArenaInfo::GetTeam(DWORD dwJID)
{
    std::map<DWORD, BYTE>::iterator it = m_mapTeamByJID.find(dwJID);
    if (it == m_mapTeamByJID.end())
        return 0xFF;
    return it->second;
}

// sub_662830
float CBattleArenaInfo::GetRate(BYTE byIndex)
{
    if (byIndex >= 3)
        return 1.0f;
    return m_afRate[byIndex];
}

// sub_6675C0
CBattleArenaInfo* CBattleArenaManager::FindArena(DWORD dwWorld)
{
    stdext::hash_map<DWORD, CBattleArenaInfo*>::iterator it = m_hmArena.find(dwWorld);
    if (it == m_hmArena.end())
        return NULL;
    return it->second;
}

// sub_6676A0
DWORD CBattleArenaManager::GetTableValue(BYTE byRow, BYTE byColumn)
{
    return m_abTable[byRow][byColumn];
}

// sub_669440
BOOL CBattleArenaManager::IsRegistered(DWORD dwJID)
{
    return m_mapRegistered.find(dwJID) != m_mapRegistered.end();
}

// sub_6697F0: the bytes are taken before the message is allocated (IBSNet slot 18 with FALSE).
int CBattleArenaManager::SendRegistration(DWORD dwJID)
{
    std::map<DWORD, DWORD>::iterator it = m_mapRegistered.find(dwJID);
    if (it == m_mapRegistered.end())
        return 0;
    DWORD dwValue = it->second;
    BYTE byLow = (BYTE)dwValue;
    BYTE byHigh = (BYTE)(dwValue >> 16);
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(MSG_SHARD_BATTLE_ARENA);
    BYTE byTwo = 2;
    pMsg->WriteBytes(&byTwo, 1);
    pMsg->WriteBytes(&dwJID, 4);
    pMsg->WriteBytes(&byHigh, 1);
    pMsg->WriteBytes(&byLow, 1);
    MainProcess_SendToShardManager(pMsg);
    return 1;
}

// sub_662320
DWORD CBattleArenaInfo::GetGameWorldID()
{
    CGameWorldMgr* pMgr = GetSingleton_CGameWorldMgr();
    CGameWorld* pWorld = pMgr->FindWorld(m_w2C);
    if (pWorld)
        return *(DWORD*)((BYTE*)pWorld + 4);
    LogPrintf(0x2000000, "Failed to find GameWorld in Battle Arena %d!!", m_w2C);
    return 0;
}

// sub_669DD0
WORD CBattleArenaManager::GetNPCFlags(CGObjChar* pPC, CGObjChar* pNPC)
{
    if (!pNPC || !pPC || !GObj_Cast(pNPC)->IsNPCNPC() || !GObj_Cast(pPC)->IsPC())
        return 0;
    if (!ShardInfo_IsBattleArenaEnabled(&GetSingleton_CMainProcess()->m_ShardInfo))
        return 0;
    if (!strstr(GObj_Cast(pNPC)->GetCodeName(), "NPC_BATTLE_ARENA_MANAGER"))
        return 0;
    DWORD dwJID = GObj_Cast(pPC)->GetJID();
    if (m_mapRegistered.find(dwJID) == m_mapRegistered.end())
        return 0x8000;
    return (WORD)(m_w10E | m_w10C);
}

// sub_662840: the killer's game ID is taken before the drop (the binary pushes the five zero
// arguments of ForceDropItem before the GetGameID call).
int CBattleArenaInfo::DropTicket(CGObj* pVictim, CGObj* pKiller)
{
    int nResult = m_Rnd.Roll(m_byTicketDropRate, 1111);
    if (!nResult)
        return nResult;
    DWORD dwOwnerID = pKiller->GetGameID();
    return pVictim->ForceDropItem((DWORD)(DWORD_PTR)"ITEM_ETC_BATTLE_ARENA_TICKET", 1, dwOwnerID,
                                  0, 0, 0, 0, 0);
}

// ---------------------------------------------------------------------------------------------
// CBattleArenaInfoPoint

namespace
{

const WORD MSG_BATTLE_ARENA_NOTIFY = 0x34D2;
const BYTE BATTLE_ARENA_NOTIFY_POINTS = 0x40;
const BYTE BATTLE_ARENA_NOTIFY_SCORE_BOARD = 0x41;
const DWORD BATTLE_ARENA_PLAYER_KILL_POINTS = 6;
const DWORD BATTLE_ARENA_SCORE_INTERVAL = 3000;

} // namespace

// 0x663380: the top five entries stay uninitialised.
CBattleArenaInfoPoint::CBattleArenaInfoPoint()
{
    m_byTopCount = 0;
    m_adwScore[0] = 0;
    m_adwScore[1] = 0;
    m_dwLastScoreTick = 0;
    m_bScorePending = 0;
}

// 0x663490: the members only (list, monster map, point map), then the base.
CBattleArenaInfoPoint::~CBattleArenaInfoPoint()
{
}

// CBattleArenaInfoPoint::vf02
void CBattleArenaInfoPoint::FlushScore()
{
    if (m_bScorePending)
    {
        SendScoreBoard();
        m_dwLastScoreTick = GetTickCount();
        m_bScorePending = 0;
    }
}

// CBattleArenaInfoPoint::vf03: unsigned compare; the sbb / add of the binary on the whole eax.
int CBattleArenaInfoPoint::GetWinner()
{
    DWORD dwScore0 = m_adwScore[0];
    DWORD dwScore1 = m_adwScore[1];
    DWORD dwHigh = dwScore0 & ~0xFFu;
    if (dwScore0 > dwScore1)
        return (int)dwHigh;
    return (int)((dwHigh | (dwScore0 < dwScore1 ? 0xFFu : 0u)) + 2);
}

// CBattleArenaInfoPoint::vf07
void CBattleArenaInfoPoint::OnPlayerKilled(CGObj* pVictim, CGObj* pKiller)
{
    if (!pVictim || !pKiller || !pKiller->IsPC())
        return;
    AddPoints(pKiller, BATTLE_ARENA_PLAYER_KILL_POINTS);
    if (m_byTicketDropRate)
        DropTicket(pVictim, pKiller);
}

// CBattleArenaInfoPoint::vf08: the respawn tick is taken before the list node is made; an
// unknown monster is only asserted.
void CBattleArenaInfoPoint::OnMonsterKilled(CGObj* pMonster, CGObj* pKiller)
{
    if (!pMonster || !pKiller || !pKiller->IsPC())
        return;
    std::map<CGObj*, const SBattleArenaNPCData*>::iterator it = m_mapMonster.find(pMonster);
    if (it == m_mapMonster.end())
    {
        BSAssertFail();
        return;
    }
    const SBattleArenaNPCData* pData = it->second;
    DWORD dwPoints = pData->m_dwPoints;
    RESPAWN respawn;
    respawn.pData = pData;
    respawn.dwRespawnTick = GetTickCount() + 1000 * pData->m_dwRespawnSec;
    m_listRespawn.push_back(respawn);
    m_mapMonster.erase(it);
    if (dwPoints)
        AddPoints(pKiller, dwPoints);
    if (m_byTicketDropRate)
        DropTicket(pMonster, pKiller);
}

// sub_663910: the players of the top five are looked up once before the members are walked;
// a missing one gets an empty name (the local empty std::string).
void CBattleArenaInfoPoint::SendScoreBoard()
{
    std::string strEmpty;
    CGObjPC* apTop[5];
    for (int i = 0; i < m_byTopCount; ++i)
        apTop[i] = Game_FindPCByJID(m_aTop[i].dwJID);

    for (std::list<DWORD>::iterator it = m_listMember.begin(); it != m_listMember.end(); ++it)
    {
        CGObjPC* pPC = Game_FindPCByJID(*it);
        if (!pPC)
            continue;
        CMsg* pMsg = GObj_Cast(pPC)->AllocMsgForPeer(MSG_BATTLE_ARENA_NOTIFY);
        BYTE byFF = 0xFF;
        BYTE byKind = BATTLE_ARENA_NOTIFY_SCORE_BOARD;
        pMsg->WriteBytes(&byFF, 1);
        pMsg->WriteBytes(&byKind, 1);
        pMsg->WriteBytes(&m_adwScore[0], 4);
        pMsg->WriteBytes(&m_adwScore[1], 4);
        pMsg->WriteBytes(&m_byTopCount, 1);
        for (int i = 0; i < m_byTopCount; ++i)
        {
            BYTE byTeam = GetTeam(m_aTop[i].dwJID);
            pMsg->WriteBytes(&byTeam, 1);
            if (apTop[i])
                *pMsg << GetMemberName(GObj_Cast(apTop[i]));
            else
                *pMsg << strEmpty;
            pMsg->WriteBytes(&m_aTop[i].dwPoints, 4);
        }
        GObj_Cast(pPC)->SendMsgToPeer(pMsg);
    }
}

// sub_663E00
void CBattleArenaInfoPoint::AddPoints(CGObj* pKiller, DWORD dwPoints)
{
    if (!dwPoints)
        return;
    DWORD dwJID = pKiller->GetJID();
    BYTE byTeam = GetTeam(dwJID);
    if (byTeam == 0xFF)
        return;

    CMsg* pMsg = pKiller->AllocMsgForPeer(MSG_BATTLE_ARENA_NOTIFY);
    BYTE byFF = 0xFF;
    BYTE byKind = BATTLE_ARENA_NOTIFY_POINTS;
    pMsg->WriteBytes(&byFF, 1);
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&dwPoints, 4);
    pKiller->SendMsgToPeer(pMsg);

    m_adwScore[byTeam] += dwPoints;
    std::map<DWORD, DWORD>::iterator it = m_mapPoints.find(dwJID);
    if (it == m_mapPoints.end())
    {
        m_mapPoints.insert(std::map<DWORD, DWORD>::value_type(dwJID, dwPoints));
    }
    else
    {
        dwPoints += it->second;
        it->second = dwPoints;
    }

    if (m_byTopCount)
    {
        UpdateTopFive(dwJID, dwPoints);
    }
    else
    {
        m_byTopCount = 1;
        m_aTop[0].dwPoints = dwPoints;
        m_aTop[0].dwJID = dwJID;
    }

    DWORD dwTick = GetTickCount();
    if (dwTick - m_dwLastScoreTick <= BATTLE_ARENA_SCORE_INTERVAL)
    {
        m_bScorePending = 1;
    }
    else
    {
        SendScoreBoard();
        m_dwLastScoreTick = dwTick;
    }
}

// sub_663F90: a known player's entry takes the new total and the walk starts above it; an
// unknown one is appended while there is room and the walk starts at the last entry. Every
// entry with fewer points (unsigned) moves down one place (not past the fifth).
int CBattleArenaInfoPoint::UpdateTopFive(DWORD dwJID, DWORD dwPoints)
{
    int i = 0;
    if (m_byTopCount)
    {
        while (m_aTop[i].dwJID != dwJID)
        {
            ++i;
            if (i >= m_byTopCount)
                break;
        }
        if (i < m_byTopCount)
            m_aTop[i--].dwPoints = dwPoints;
    }

    BYTE byCount = m_byTopCount;
    if (i == byCount)
    {
        if (byCount < 5)
        {
            m_aTop[byCount].dwPoints = dwPoints;
            m_aTop[m_byTopCount++].dwJID = dwJID;
        }
        --i;
    }

    for (; i >= 0; --i)
    {
        if (m_aTop[i].dwPoints >= dwPoints)
            break;
        if (i < 4)
            m_aTop[i + 1] = m_aTop[i];
        m_aTop[i].dwPoints = dwPoints;
        m_aTop[i].dwJID = dwJID;
    }
    return i;
}

// sub_662180
void CBattleArenaInfo::AddTeamMember(DWORD dwJID, BYTE byTeam)
{
    m_mapTeamByJID.insert(std::map<DWORD, BYTE>::value_type(dwJID, byTeam));
}

// sub_6621B0
void CBattleArenaInfo::AddMember(DWORD dwJID)
{
    for (std::list<DWORD>::iterator it = m_listMember.begin(); it != m_listMember.end(); ++it)
    {
        if (*it == dwJID)
        {
            BSAssertFail();
            return;
        }
    }
    m_listMember.push_back(dwJID);
}

// sub_6622F0
CBattleArenaInfo* CBattleArenaInfo::SetKind(BYTE byKind, BYTE by32)
{
    m_byKind = byKind;
    m_by32 = by32;
    return this;
}

// sub_662300
CBattleArenaInfo* CBattleArenaInfo::SetWorld(WORD w2C, WORD w2E)
{
    m_w2C = w2C;
    m_w2E = w2E;
    return this;
}

// sub_6627E0
void CBattleArenaInfo::SetTeamAndInitialize(BYTE byValue)
{
    if (byValue > 6)
        BSAssertFail();
    m_by30 = byValue;
    Initialize();
}

// sub_667620
void CBattleArenaManager::ResetSlot(BYTE byRow, BYTE byColumn)
{
    int nIndex = byRow * 3 + byColumn;
    m_ab00[nIndex] = 0;
    m_adw68[nIndex] = (DWORD)-1;
}

// sub_669270
void BattleArena_SendNotify(CGObj* pPC, BYTE byValue)
{
    if (!pPC)
        return;
    CMsg* pMsg = pPC->AllocMsgForPeer(0x34D2);
    BYTE byFlag = 0xFF;
    pMsg->WriteBytes(&byFlag, 1);
    pMsg->WriteBytes(&byValue, 1);
    pPC->SendMsgToPeer(pMsg);
}

// sub_6692D0
void BattleArena_SendNotify2(CGObj* pPC, BYTE byValue1, BYTE byValue2)
{
    if (!pPC)
        return;
    CMsg* pMsg = pPC->AllocMsgForPeer(0x34D2);
    BYTE abHead[2] = { 0xFF, 0 };
    pMsg->WriteBytes(&abHead[0], 1);
    pMsg->WriteBytes(&abHead[1], 1);
    pMsg->WriteBytes(&byValue1, 1);
    pMsg->WriteBytes(&byValue2, 1);
    pPC->SendMsgToPeer(pMsg);
}

