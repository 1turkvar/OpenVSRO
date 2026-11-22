#include "SR_GameServer/BattleArena.h"

#include "BSLib/BSDebug.h"

#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet (dword_C8258C)
#include "SR_GameServer/GameServerExtern.h"    // CMainProcess::SendToShardManager
#include <string.h>
#include <strsafe.h>
#include "SR_GameServer/GameTime.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/ByteStream.h"
#include "SR_GameServer/GameWorld.h"
#include "SR_GameServer/GObjExtern.h"          // GameReferenceData_GetLevelData
#include "SR_GameServer/Transaction.h"
#include "SR_GameServer/Game.h"                // CGame::m_mapPCByJID
#include "SR_GameServer/GameExtern.h"          // GetSingleton_CBattleArenaManager
#include "SR_GameServer/MapFind.h"             // MapFindValue
#include "SR_GameServer/GItemEquip.h"          // CGObjPC::IsInFreeBattleTeam
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GObjCOS.h"            // CGObjCOS::m_pOwner
#include "SR_GameServer/GObjChar.h"           // GObjPC_GetRide
#include "SR_GameServer/GObjPC.h"             // m_COSManager
#include "SR_GameServer/Region.h"              // CRegion
#include "SR_GameServer/MainProcess.h"         // GetSingleton_CMainProcess

// sub_662D00 (__stdcall arena; CBattleArenaManager::BeginPlay): the manager singleton is only
// asserted. eax: the last send's result (ignored).
void CBattleArenaInfo::SendBeginPlay()
{
    GetSingleton_CBattleArenaManager();
    if (!BattleArena_HasGameWorld(m_w2C))
        return;
    for (std::list<DWORD>::iterator it = m_listMember.begin(); it != m_listMember.end(); ++it)
    {
        CGObjPC* pPC = CGame::FindPCByJID(*it);
        if (!pPC)
            continue;
        CMsg* pMsg = pPC->AllocMsgForPeer(0x34D2);
        BYTE byKind = 8;
        pMsg->WriteBytes(&byKind, 1);
        pMsg->WriteBytes(&m_dw58, 4);
        pPC->SendMsgToPeer(pMsg);
    }
}

// sub_662DD0 (chunk 60)
const char* CBattleArenaInfo::GetMemberName(CGObj* pPC)
{
    if (m_byKind == 3)
        return pPC->GetNickName();
    return pPC->GetCharName();
}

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

// sub_662320
DWORD CBattleArenaInfo::GetGameWorldID()
{
    CGameWorldMgr* pMgr = GetSingleton_CGameWorldMgr();
    CGameWorld* pWorld = pMgr->FindWorld(m_w2C);
    if (pWorld)
        return (DWORD)pWorld->GetRef();
    LogPrintf(0x2000000, "Failed to find GameWorld in Battle Arena %d!!", m_w2C);
    return 0;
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
