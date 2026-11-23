#include "ServerCommon/GuildCommon.h"

#include <string>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/GameExtern.h"          // GetSingleton_CGuildManager
#include "SR_GameServer/Guild.h"

#include <winsock2.h>
#include <windows.h>
#include "SR_GameServer/GameServerExtern.h"    // CMainProcess::SendToShardManager
#include "SR_GameServer/GameWorldExtern.h"     // ASSOCIATION_REPUTATION
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/GObjPC.h"              // m_Trijob

// Alliance.cpp: the game server's members of CAlliance (GuildCommon.h). The guild of a slot is
// looked up in the guild manager, which is asserted for every slot that holds a guild.

// GuildWarManager.cpp: the leaf functions of the guild war manager (CGuildWarManager,
// 0xD6A988; the class itself belongs to a later chunk). The manager keeps the reputation values
// of the two associations at +0x04 and +0x18 (0x14 bytes each).

namespace
{

const int ALLIANCE_SLOT_COUNT = 8;

inline CGuild* FindAllyGuild(DWORD dwGuildID)
{
    return GetSingleton_CGuildManager()->FindGuild(dwGuildID);
}

inline ASSOCIATION_REPUTATION* GuildWarManager_Reputation(CGuildWarManager* pMgr, DWORD dwOffset)
{
    return (ASSOCIATION_REPUTATION*)((BYTE*)pMgr + dwOffset);
}

}  // namespace

// sub_5B8C70
void CAlliance::SetGuild(DWORD dwGuildID, BYTE bySlot)
{
    if (m_pRecord->Ally[bySlot])
    {
        BSAssertFail();
        LogPrintf(0x1000000,
                  "Anohter Alliance guild is set in that index!! AllianceID[%d] GuildID[%d] Index[%d]",
                  m_pRecord->ID, dwGuildID, bySlot);
        return;
    }
    m_pRecord->SetAlly(bySlot, (int)dwGuildID);
}

// sub_5B9000
void CAlliance::NotifyGuildInfo(CGuild* pGuild, BYTE byMask)
{
    if (!pGuild)
        return;
    DWORD dwOwnID = ((CGuildCommon*)pGuild)->GetID();
    for (int i = 0; i < ALLIANCE_SLOT_COUNT; ++i)
    {
        DWORD dwGuildID = (DWORD)m_pRecord->Ally[i];
        if (dwGuildID && dwOwnID != dwGuildID)
        {
            CGuild* pAlly = FindAllyGuild(dwGuildID);
            if (pAlly)
                pAlly->NotifyAllyInfo(pGuild, byMask);
        }
    }
}

// sub_5B9350
int CAlliance::GetCurCrestRevChecked() const
{
    if (!m_pRecord)
        BSAssertFail();
    return m_pRecord->CurCrestRev;
}

// sub_5B9190
void CAlliance::BroadcastMsg(CMsg* pMsg)
{
    if (!pMsg)
        return;
    for (BYTE i = 0; i < ALLIANCE_SLOT_COUNT; ++i)
    {
        DWORD dwGuildID = (DWORD)m_pRecord->Ally[i];
        if (!dwGuildID)
            continue;
        CGuild* pGuild = FindAllyGuild(dwGuildID);
        if (!pGuild)
            continue;
        CMsg* pCopy = g_pBSNet->AllocMsg(FALSE);
        if (!pCopy)
            return;
        pCopy->SetOpcode(pMsg->GetOpcode());
        pCopy->CopyPayloadFrom(pMsg, 0);
        pGuild->BroadcastToLocalMember(pCopy, 0);
    }
    g_pBSNet->ReleaseMsg(pMsg);
}

// sub_5B90E0
BOOL CAlliance::BroadcastToMemberRegions(CMsg* pMsg)
{
    for (int i = 0; i < ALLIANCE_SLOT_COUNT; ++i)
    {
        DWORD dwGuildID = (DWORD)m_pRecord->Ally[i];
        if (!dwGuildID)
            continue;
        CGuild* pGuild = FindAllyGuild(dwGuildID);
        if (!pGuild)
            continue;
        CMsg* pCopy = g_pBSNet->AllocMsg(FALSE);
        pCopy->SetOpcode(pMsg->GetOpcode());
        pCopy->CopyPayloadFrom(pMsg, 0);
        pGuild->BroadcastToMemberRegions(pCopy);
    }
    return g_pBSNet->ReleaseMsg(pMsg);
}

// sub_5B92F0
void CAlliance::SetCurCrestRev(int nCrestRev)
{
    if (!m_pRecord)
        BSAssertFail();
    m_pRecord->SetColumn(&InstanceAlliedClanData::CurCrestRev, nCrestRev);
    if (!nCrestRev)
        m_pRecord->SetColumn(&InstanceAlliedClanData::LastCrestRev, 0);
}

// sub_5B9370
void CAlliance::WriteGuildNames(CMsg* pMsg)
{
    BYTE byCount = CountGuilds();
    pMsg->WriteBytes(&byCount, 1);
    std::string strName;
    for (int i = 0; i < ALLIANCE_SLOT_COUNT; ++i)
    {
        DWORD dwGuildID = (DWORD)m_pRecord->Ally[i];
        if (!dwGuildID)
            continue;
        CGuild* pGuild = FindAllyGuild(dwGuildID);
        if (pGuild)
        {
            pGuild->GetName(strName);
            *pMsg << strName.c_str();
        }
    }
}

// sub_5B9080
void CAlliance::SendChatToLocal(BYTE byType, const std::string& strName,
                                const std::string& strText)
{
    for (int i = 0; i < ALLIANCE_SLOT_COUNT; ++i)
    {
        DWORD dwGuildID = (DWORD)m_pRecord->Ally[i];
        if (!dwGuildID)
            continue;
        CGuild* pGuild = FindAllyGuild(dwGuildID);
        if (pGuild)
            pGuild->SendChatToLocal(strText, strName, byType);
    }
}

// sub_5B8F80
void CAlliance::NotifyGuildJoined(CGuild* pGuild)
{
    if (!pGuild)
    {
        BSAssertFail();
        return;
    }
    DWORD dwOwnID = ((CGuildCommon*)pGuild)->GetID();
    for (int i = 0; i < ALLIANCE_SLOT_COUNT; ++i)
    {
        DWORD dwGuildID = (DWORD)m_pRecord->Ally[i];
        if (dwGuildID && dwGuildID != dwOwnID)
        {
            CGuild* pAlly = FindAllyGuild(dwGuildID);
            if (pAlly)
                pAlly->NotifyAllyJoined(pGuild);
        }
    }
}

// DB_Delete_allied (0x5B8CF0)
BOOL CAlliance::RemoveGuild(DWORD dwGuildID, BYTE byReason)
{
    for (BYTE i = 0; i < ALLIANCE_SLOT_COUNT; ++i)
    {
        DWORD dwSlotGuildID = (DWORD)m_pRecord->Ally[i];
        if (!dwSlotGuildID)
            continue;
        CGuild* pGuild = FindAllyGuild(dwSlotGuildID);
        if (!pGuild)
        {
            BSAssertFail();
            LogPrintf(0x1000000,
                      "Delete allied guild error!! (guild is not alliance) Alliance[%d] Guild [%d]",
                      m_pRecord->ID, dwGuildID);
            return FALSE;
        }
        pGuild->OnAllianceGuildRemoved(dwGuildID, byReason);
        if (dwSlotGuildID == dwGuildID)
            m_pRecord->SetAlly(i, 0);
    }
    return TRUE;
}

// sub_5B8DD0
void CAlliance::Disband()
{
    if (!m_pRecord)
        return;
    for (int i = 0; i < ALLIANCE_SLOT_COUNT; ++i)
    {
        DWORD dwGuildID = (DWORD)m_pRecord->Ally[i];
        if (!dwGuildID)
            continue;
        m_pRecord->SetAlly(i, 0);
        CGuild* pGuild = FindAllyGuild(dwGuildID);
        if (pGuild)
            pGuild->OnAllianceDisbanded();
    }
    ReleaseRecord();
}

// sub_5B9280
void CAlliance::NotifyGuildRenamed(CGuild* pGuild)
{
    DWORD dwOwnID = ((CGuildCommon*)pGuild)->GetID();
    for (int i = 0; i < ALLIANCE_SLOT_COUNT; ++i)
    {
        DWORD dwGuildID = (DWORD)m_pRecord->Ally[i];
        if (dwGuildID && dwGuildID != dwOwnID)
        {
            CGuild* pAlly = FindAllyGuild(dwGuildID);
            if (pAlly)
                pAlly->NotifyAllyRenamed(pGuild);
        }
    }
}

// sub_5B8EB0. The guilds come from the guild manager's hash map (the folded find 0x411600).
void CAlliance::WriteToMsg(CMsg* pMsg)
{
    pMsg->WriteBytes(&m_pRecord->ID, 4);
    pMsg->WriteBytes(&m_pRecord->CurCrestRev, 4);
    DWORD dwMasterGuildID = GetMasterGuildID();
    pMsg->WriteBytes(&dwMasterGuildID, 4);
    BYTE byCount = CountGuilds();
    pMsg->WriteBytes(&byCount, 1);
    for (int i = 0; i < ALLIANCE_SLOT_COUNT; ++i)
    {
        DWORD dwGuildID = (DWORD)m_pRecord->Ally[i];
        if (!dwGuildID)
            continue;
        CGuild* pGuild = FindAllyGuild(dwGuildID);
        if (pGuild)
            pGuild->WriteInfo(pMsg, 0xFF);
    }
}

// sub_5B9750 (block in eax, index in dl, manager in ecx)
BOOL GuildWarManager_GetReputation(ASSOCIATION_REPUTATION* pOut, BYTE byIndex,
                                   CGuildWarManager* pMgr)
{
    if (byIndex == 0)
    {
        *pOut = *GuildWarManager_Reputation(pMgr, 0x04);
        return TRUE;
    }
    if (byIndex == 1)
    {
        *pOut = *GuildWarManager_Reputation(pMgr, 0x18);
        return TRUE;
    }
    return FALSE;
}

// sub_5B97B0 (block in eax, index in dl, manager in ecx): the index is compared as a BYTE.
BOOL GuildWarManager_SetReputation(ASSOCIATION_REPUTATION* pBlock, int nIndex,
                                   CGuildWarManager* pMgr)
{
    if ((BYTE)nIndex == 0)
    {
        *GuildWarManager_Reputation(pMgr, 0x04) = *pBlock;
        return TRUE;
    }
    if ((BYTE)nIndex == 1)
    {
        *GuildWarManager_Reputation(pMgr, 0x18) = *pBlock;
        return TRUE;
    }
    return FALSE;
}

// sub_5B9810 (GuildWarManager_Broadcast, sub_5B9840, only calls it): the empty request 0x7CDC
// to the shard manager. eax: the result of CMainProcess::SendToShardManager.
int GuildWarManager_RequestState()
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    *pMsg->m_pOpcode = 0x7CDC;
    return CMainProcess::SendToShardManager(pMsg);
}

// sub_5B9910. A job above 3 leaves the list NULL and crashes on it (the job types are 0 .. 3).
BOOL GuildWarManager_RemoveTempleUser(CGObjPC* pPC, CGuildWarManager* pMgr)
{
    if (pPC->IsPC() != 1)
        return FALSE;
    PC_TRIJOB_BLOCK* pTrijob = &pPC->m_Trijob;
    if (!pTrijob)
    {
        BSAssertFail();
        return FALSE;
    }
    GuildWarTempleUserList* pList = NULL;
    switch (pTrijob->GetJobType())
    {
    case 0:
        return FALSE;
    case 1:
        pList = GuildWarManager_TempleUsers(pMgr, 0x2C);
        break;
    case 2:
        pList = GuildWarManager_TempleUsers(pMgr, 0x44);
        break;
    case 3:
        pList = GuildWarManager_TempleUsers(pMgr, 0x38);
        break;
    default:
        break;
    }
    for (GuildWarTempleUserList::iterator it = pList->begin(); it != pList->end(); ++it)
    {
        if ((*it)->m_dwGameID == pPC->m_dwGameID)
        {
            pList->erase(it);
            return TRUE;
        }
    }
    return FALSE;
}
