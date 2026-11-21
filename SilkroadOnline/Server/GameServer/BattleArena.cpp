#include "GameServer/BattleArena.h"

#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerFramework/MassiveMsg.h"     // g_pBSNet (dword_C8258C)
#include "GameServer/GameServerExtern.h"    // MainProcess_SendToShardManager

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
