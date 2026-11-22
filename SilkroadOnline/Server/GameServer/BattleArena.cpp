#include "GameServer/BattleArena.h"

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
    CGameWorld* pWorld = GameWorldMgr_FindWorld(pMgr, m_w2C);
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
