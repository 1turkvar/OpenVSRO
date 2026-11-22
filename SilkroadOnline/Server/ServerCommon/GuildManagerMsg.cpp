#include "ServerCommon/Guild.h"

#include <string>

#include "BSLib/BSDebug.h"
#include "BSLib/DB/Database.h"
#include "BSLib/Util/TimeSpan.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/ShardDB.h"
#include "SR_GameServer/Game.h"                // CGame::FindPCByName
#include "SR_GameServer/GameExtern.h"          // GetSingleton_CGuildManager
#include "SR_GameServer/GameNet.h"             // GameMsg_Alloc
#include "SR_GameServer/GameServerExtern.h"    // GetSingleton_CGame, Game_FindPCByJID
#include "SR_GameServer/FleaMarket.h"          // GObj_SendToRegion
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/LogBuilder.h"

// GuildManagerMsg.cpp: the guild manager's answers to the shard manager's guild messages and
// the readers of the records they carry (Guild.h).

namespace
{

const WORD MSG_GUILD_NOTIFY             = 0x38F5;

const BYTE GUILD_NOTIFY_PERMISSIONS     = 20;
const BYTE GUILD_NOTIFY_WAR_BEGUN       = 25;
const BYTE GUILD_NOTIFY_WAR_SURRENDERED = 26;
const BYTE GUILD_NOTIFY_WAR_WON         = 27;
const BYTE GUILD_NOTIFY_WAR_WON_RESULT  = 28;
const BYTE GUILD_NOTIFY_WAR_KILL        = 29;
const BYTE GUILD_NOTIFY_WAR_TIME_LEFT   = 31;

const BYTE GUILD_CHAT_ALLIANCE          = 11;
const BYTE ALLIANCE_CHANGE_DISBANDED    = 3;

// The instance tables of the records the messages carry.
const unsigned int TABLE_GUILD_MEMBER   = 0x0C;
const unsigned int TABLE_GUILD_WAR      = 0x0E;
const unsigned int TABLE_GP_HISTORY     = 0x0F;

inline void Msg_WriteByte(CMsg* pMsg, BYTE byValue)
{
    pMsg->WriteBytes(&byValue, 1);
}

// The packed local time (PackedDateTime.h) as a point in time.
CDateTime PackedDateTime_ToDateTime(DWORD dwPacked)
{
    return CDateTime((dwPacked & 0x3F) + 2000, (dwPacked >> 6) & 0xF, (dwPacked >> 10) & 0x1F,
                     (dwPacked >> 15) & 0x1F, (dwPacked >> 20) & 0x3F, dwPacked >> 26);
}

CDateTime Timestamp_ToDateTime(const TIMESTAMP_STRUCT& t)
{
    return CDateTime(t.year, t.month, t.day, t.hour, t.minute, t.second);
}

// A guild war message {kind, war ID, value} to the local members of a guild.
void SendWarValue(CGuild* pGuild, BYTE byKind, const DWORD* pdwWarID, const void* pValue)
{
    CMsg* pMsg = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    Msg_WriteByte(pMsg, byKind);
    pMsg->WriteBytes(pdwWarID, 4);
    if (pValue)
        pMsg->WriteBytes(pValue, 4);
    pGuild->BroadcastToLocalMember(pMsg, 0);
}

// The other guild's name of 0x38F5 kind 29: an extra empty string before a name from the packet
// (see GS-1734), else the member's name.
void WriteWarKillName(CMsg* pMsg, const std::string& strUnused, const std::string& strName,
                      CGuildMember* pMember)
{
    if (strName.size())
    {
        // BUG(GS-1734): the never read string goes first.
        *pMsg << strUnused.c_str();
        *pMsg << strName.c_str();
    }
    else
    {
        *pMsg << pMember->GetCharName();
    }
}

} // namespace

// ---------------------------------------------------------------------------------------------
// The readers

// sub_5CFC20
void GuildRecord_ReadFromMsg(BYTE byMask, CInstanceGuild* pRecord, CMsg* pMsg)
{
    if (byMask & 0x01)
        *pMsg >> pRecord->ID;
    if (byMask & 0x02)
        *pMsg >> pRecord->Name;
    if (byMask & 0x04)
        *pMsg >> pRecord->Lvl;
    if (byMask & 0x08)
        *pMsg >> pRecord->GatheredSP;
    if (byMask & 0x10)
    {
        *pMsg >> pRecord->MasterCommentTitle;
        *pMsg >> pRecord->MasterComment;
    }
    if (byMask & 0x20)
        *pMsg >> pRecord->CurCrestRev;
    if (byMask & 0x40)
        *pMsg >> pRecord->MercenaryAttr;
}

// sub_5CF940
void GuildMemberRecord_ReadFromMsg(CMsg* pMsg, CInstanceGuildMember* pRecord)
{
    *pMsg >> pRecord->CharID;
    *pMsg >> pRecord->CharName;
    *pMsg >> pRecord->MemberClass;
    *pMsg >> pRecord->CharLevel;
    *pMsg >> pRecord->GP_Donation;
    *pMsg >> pRecord->Permission;
    *pMsg >> pRecord->Contribution;
    *pMsg >> pRecord->GuildWarKill;
    *pMsg >> pRecord->GuildWarKilled;
    *pMsg >> pRecord->Nickname;
    *pMsg >> pRecord->RefObjID;
    *pMsg >> pRecord->SiegeAuthority;
}

// sub_5CF600
void GuildGPHistory_ReadFromMsg(CMsg* pMsg, CInstanceGPHistory* pRecord)
{
    *pMsg >> pRecord->ID;
    *pMsg >> pRecord->GuildID;
    DWORD dwTime = 0;
    *pMsg >> dwTime;
    *pMsg >> pRecord->CharName;
    *pMsg >> pRecord->UsedGP;
    *pMsg >> pRecord->Reason;
    CDateTime dt((__time32_t)dwTime);
    TIMESTAMP_STRUCT& t = pRecord->UsedTime;
    t.year = (SQLSMALLINT)dt.GetYear();
    t.month = (SQLUSMALLINT)dt.GetMonth();
    t.day = (SQLUSMALLINT)dt.GetDay();
    t.hour = (SQLUSMALLINT)dt.GetHour();
    t.minute = (SQLUSMALLINT)dt.GetMinute();
    t.second = (SQLUSMALLINT)dt.GetSecond();
    t.fraction = 0;
}

// sub_5CF7D0
void GuildWarRecord_ReadFromMsg(CInstanceGuildWar* pWar, CMsg* pMsg)
{
    *pMsg >> pWar->ID;
    DWORD dwPackedEnd = 0;
    *pMsg >> dwPackedEnd;
    *pMsg >> pWar->VictoryPointIndex;
    *pMsg >> pWar->LodgedGold;
    *pMsg >> pWar->Guild[0];
    *pMsg >> pWar->Guild[1];
    *pMsg >> pWar->PointGain[0];
    *pMsg >> pWar->PointGain[1];
    if (dwPackedEnd)
    {
        PackedDateTime_ToTimestamp(&pWar->WarEndTime, &dwPackedEnd);
        return;
    }
    TIMESTAMP_STRUCT& t = pWar->WarEndTime;
    t.second = 0;
    t.minute = 0;
    t.hour = 0;
    t.day = 0;
    t.month = 0;
    t.year = 0;
}

// sub_5CF8E0
TIMESTAMP_STRUCT* PackedDateTime_ToTimestamp(TIMESTAMP_STRUCT* pTime, const DWORD* pdwPacked)
{
    DWORD dwPacked = *pdwPacked;
    pTime->year = (SQLSMALLINT)((dwPacked & 0x3F) + 2000);
    pTime->month = (SQLUSMALLINT)((dwPacked >> 6) & 0xF);
    pTime->day = (SQLUSMALLINT)((dwPacked >> 10) & 0x1F);
    pTime->hour = (SQLUSMALLINT)((dwPacked >> 15) & 0x1F);
    pTime->minute = (SQLUSMALLINT)((dwPacked >> 20) & 0x3F);
    pTime->second = (SQLUSMALLINT)(dwPacked >> 26);
    pTime->fraction = 0;
    return pTime;
}

// sub_5CD020
void GuildManager_LogGuildCrestRegisterFailed(trs_wait_response* pJob)
{
    CGObjPC* pPC = Game_FindPCByJID(pJob->m_dwRequester);
    if (pPC)
    {
        std::string strGuild;
        pPC->GetGuildName(&strGuild);
        LogPrintf(0x1000000, "Failed to register guild crest for [%s] guild", strGuild.c_str());
    }
}

// sub_5CD100
void GuildManager_LogGuildCrestUnregisterFailed(trs_wait_response* pJob)
{
    CGObjPC* pPC = Game_FindPCByJID(pJob->m_dwRequester);
    if (pPC)
    {
        std::string strGuild;
        pPC->GetGuildName(&strGuild);
        LogPrintf(0x1000000, "Failed to unregister guild crest for [%s] guild",
                  strGuild.c_str());
    }
}

// ---------------------------------------------------------------------------------------------
// CGuildManager

// sub_5CA040
void CGuildManager::OnChat(CMsg* pMsg)
{
    DWORD dwGuildID = pMsg->ReadForwardOnly<DWORD>();
    CGuild* pGuild = FindGuild(dwGuildID);
    if (!pGuild)
        return;
    BYTE byType = pMsg->ReadForwardOnly<BYTE>();
    std::string strName;
    std::string strText;
    *pMsg >> strName;
    *pMsg >> strText;
    if (byType == GUILD_CHAT_ALLIANCE)
    {
        CAlliance* pAlliance = FindAlliance(Guild_GetAllianceID(pGuild));
        if (!pAlliance)
            return;
        pAlliance->SendChatToLocal(GUILD_CHAT_ALLIANCE, strName, strText);
    }
    else
    {
        pGuild->SendChatToLocal(strText, strName, byType);
    }
}

// sub_5CA1B0
void CGuildManager::OnGuildDisbanded(CMsg* pMsg)
{
    DWORD dwGuildID = pMsg->ReadForwardOnly<DWORD>();
    GuildMap::iterator itGuild = m_mapGuild.find(dwGuildID);
    if (itGuild == m_mapGuild.end())
        return;
    CGuild* pGuild = static_cast<CGuild*>(itGuild->second);
    std::string strName;
    pGuild->GetName(strName);
    pGuild->OnDisbanded();
    GuildNameHashMap::iterator itName = m_hashGuildByName.find(strName);
    if (itName == m_hashGuildByName.end())
        BSAssertFail();
    if (itName != m_hashGuildByName.end())
        m_hashGuildByName.erase(itName);
    if (pGuild)
        delete pGuild;
    m_mapGuild.erase(itGuild);
}

// sub_5CA3F0
void CGuildManager::OnMemberJoined(CMsg* pMsg)
{
    DWORD dwGuildID = pMsg->ReadForwardOnly<DWORD>();
    CGuild* pGuild = FindGuild(dwGuildID);
    if (!pGuild)
        return;
    CDBTable* pTable = GetSingleton_CShardDB()->GetTable(TABLE_GUILD_MEMBER);
    CInstanceGuildMember* pRecord = (CInstanceGuildMember*)pTable->CreateRecord();
    GuildMemberRecord_ReadFromMsg(pMsg, pRecord);
    pGuild->AddMemberAndNotify(pRecord);
}

// sub_5CA480
void CGuildManager::OnMemberValueChanged(CMsg* pMsg)
{
    DWORD dwGuildID = pMsg->ReadForwardOnly<DWORD>();
    CGuild* pGuild = FindGuild(dwGuildID);
    if (pGuild)
        pGuild->OnMemberValueChanged(pMsg);
}

// sub_5CA4B0
void CGuildManager::OnInfoChanged(CMsg* pMsg)
{
    DWORD dwGuildID;
    *pMsg >> dwGuildID;
    CGuild* pGuild = FindGuild(dwGuildID);
    if (pGuild)
        pGuild->OnInfoChanged(pMsg);
}

// sub_5CA500
void CGuildManager::OnDonateGP(CMsg* pMsg)
{
    DWORD dwGuildID;
    DWORD dwCharID;
    DWORD dwGP;
    *pMsg >> dwGuildID;
    *pMsg >> dwCharID;
    *pMsg >> dwGP;
    CGuild* pGuild = FindGuild(dwGuildID);
    if (pGuild)
        pGuild->OnDonateGP((int)dwGP, dwCharID);
}

// sub_5CA850
BYTE CGuildManager::OnAllianceChanged(CMsg* pMsg)
{
    BYTE byKind;
    DWORD dwAllianceID;
    *pMsg >> byKind;
    *pMsg >> dwAllianceID;
    if (byKind == ALLIANCE_CHANGE_DISBANDED)
        return GetSingleton_CGuildManager()->DisbandAlliance(dwAllianceID);
    DWORD dwGuildID;
    *pMsg >> dwGuildID;
    GetSingleton_CGuildManager();
    return RemoveAllianceGuild(dwAllianceID, dwGuildID, byKind);
}

// sub_5CD3B0
BYTE CGuildManager::RemoveAllianceGuild(DWORD dwAllianceID, DWORD dwGuildID, BYTE byReason)
{
    CAlliance* pAlliance = GetSingleton_CGuildManager()->FindAlliance(dwAllianceID);
    if (!pAlliance)
    {
        BSAssertFail();
        return 0;
    }
    pAlliance->RemoveGuild(dwGuildID, byReason);
    return 1;
}

// sub_5CD400
BYTE CGuildManager::DisbandAlliance(DWORD dwAllianceID)
{
    CAlliance* pAlliance = FindAlliance(dwAllianceID);
    if (!pAlliance)
    {
        BSAssertFail();
        return 0;
    }
    pAlliance->Disband();
    RemoveAlliance(dwAllianceID);
    return 1;
}

// sub_5CA910
void CGuildManager::OnMasterChanged(CMsg* pMsg)
{
    DWORD dwGuildID;
    DWORD dwNewMasterID;
    DWORD dwOldMasterID;
    *pMsg >> dwGuildID;
    *pMsg >> dwNewMasterID;
    *pMsg >> dwOldMasterID;
    CGuild* pGuild = GetSingleton_CGuildManager()->FindGuild(dwGuildID);
    if (!pGuild)
        return;
    pGuild->ChangeMaster(dwNewMasterID, dwOldMasterID);
    if (!Guild_GetAllianceID(pGuild))
        return;
    CAlliance* pAlliance =
        GetSingleton_CGuildManager()->FindAlliance(Guild_GetAllianceID(pGuild));
    if (pAlliance)
    {
        pAlliance->NotifyGuildInfo(pGuild, 4);
    }
    else
    {
        BSAssertFail();
        DWORD dwAllianceID = Guild_GetAllianceID(pGuild);
        LogPrintf(0x2000001, "Ooops!! Alliance is invalid!!! GUILD[%d], ALLIANCE[%d]",
                  Guild_GetID(pGuild), dwAllianceID);
    }
}

// sub_5CAA20
void CGuildManager::OnPermissionsChanged(CMsg* pMsg)
{
    DWORD dwGuildID;
    BYTE byCount;
    *pMsg >> dwGuildID;
    *pMsg >> byCount;
    CGuild* pGuild = GetSingleton_CGuildManager()->FindGuild(dwGuildID);
    if (!pGuild)
        return;
    GuildValuePairVector vecChange(byCount);
    for (BYTE i = 0; i < byCount; ++i)
    {
        *pMsg >> vecChange[i].first;
        *pMsg >> vecChange[i].second;
    }
    pGuild->ApplyPermissions(vecChange);

    CMsg* pNotify = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    Msg_WriteByte(pNotify, GUILD_NOTIFY_PERMISSIONS);
    pNotify->WriteBytes(&byCount, 1);
    for (GuildValuePairVector::iterator it = vecChange.begin(); it != vecChange.end(); ++it)
    {
        pNotify->WriteBytes(&it->first, 4);
        pNotify->WriteBytes(&it->second, 4);
    }
    pGuild->BroadcastToLocalMember(pNotify, 0);
}

// sub_5CAC40
void CGuildManager::OnGuildWarSurrendered(CMsg* pMsg)
{
    DWORD dwWarID;
    DWORD dwGuildID;
    *pMsg >> dwWarID;
    *pMsg >> dwGuildID;
    CInstanceGuildWar* pWar = FindGuildWar(dwWarID);
    if (!pWar)
    {
        BSAssertFail();
        return;
    }
    CGuild* pGuild = FindGuild(dwGuildID);
    DWORD dwOtherID = (DWORD)pWar->Guild[0];
    if (dwOtherID == dwGuildID)
        dwOtherID = (DWORD)pWar->Guild[1];
    CGuild* pOther = FindGuild(dwOtherID);
    if (!pOther || !pGuild)
    {
        BSAssertFail();
        return;
    }
    SendWarValue(pGuild, GUILD_NOTIFY_WAR_SURRENDERED, &dwWarID, NULL);
    SendWarValue(pOther, GUILD_NOTIFY_WAR_WON, &dwWarID, NULL);
    // Log 76 takes the war record and the surrendering guild's ID.
    DWORD dwMasterID = pGuild->m_pMasterRecord->CharID;
    GetSingleton_CLogBuilder()->LogCharByID(NULL, dwMasterID, 76, (DWORD)pWar,
                                            Guild_GetID(pGuild));
    dwMasterID = pOther->m_pMasterRecord->CharID;
    GetSingleton_CLogBuilder()->LogCharByID(NULL, dwMasterID, 76, (DWORD)pWar,
                                            Guild_GetID(pGuild));
}

// sub_5CADE0
void CGuildManager::OnGuildWarBegun(CMsg* pMsg)
{
    CDBTable* pTable = GetSingleton_CShardDB()->GetTable(TABLE_GUILD_WAR);
    CInstanceGuildWar* pWar = (CInstanceGuildWar*)pTable->CreateRecord();
    pWar->InitData();
    GuildWarRecord_ReadFromMsg(pWar, pMsg);
    DWORD dwPackedNow = 0;
    *pMsg >> dwPackedNow;

    CGuild* pGuild1 = FindGuild(pWar->Guild[0]);
    CGuild* pGuild2 = FindGuild(pWar->Guild[1]);
    if (pGuild1 == pGuild2)
        BSAssertFail();
    if (!pGuild1 || !pGuild2)
    {
        // BUG(GS-1736): the new war record is not released.
        BSAssertFail();
        return;
    }
    if (!AddGuildWar(pWar))
    {
        // BUG(GS-1736): as above.
        BSAssertFail();
        LogPrintf(0x2000001, "OnGuildWarBegun can't AddGuildWar Failed!!! WARID[%d]", pWar->ID);
        return;
    }

    CGObjPC* pMaster1 =
        GetSingleton_CGame()->FindPCByName(pGuild1->m_pMasterRecord->CharName.c_str());
    CGObjPC* pMaster2 =
        GetSingleton_CGame()->FindPCByName(pGuild2->m_pMasterRecord->CharName.c_str());
    std::string strName1;
    std::string strName2;
    pGuild1->GetName(strName1);
    pGuild2->GetName(strName2);

    int nSecondsLeft = 0x7FFFFFFF;
    const TIMESTAMP_STRUCT& tEnd = pWar->WarEndTime;
    if (tEnd.year || tEnd.month || tEnd.day)
    {
        CDateTime dtNow = PackedDateTime_ToDateTime(dwPackedNow);
        CDateTime dtEnd = Timestamp_ToDateTime(tEnd);
        nSecondsLeft = (dtEnd - dtNow).GetTotalSeconds();
    }

    CMsg* pNotify1 = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    Msg_WriteByte(pNotify1, GUILD_NOTIFY_WAR_BEGUN);
    GuildWarRecord_WriteToMsg(pWar, pNotify1, nSecondsLeft);
    *pNotify1 << strName2.c_str();
    pGuild1->BroadcastToLocalMember(pNotify1, 0);

    CMsg* pNotify2 = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    Msg_WriteByte(pNotify2, GUILD_NOTIFY_WAR_BEGUN);
    GuildWarRecord_WriteToMsg(pWar, pNotify2, nSecondsLeft);
    *pNotify2 << strName1.c_str();
    pGuild2->BroadcastToLocalMember(pNotify2, 0);

    // Log 75 takes the war record.
    if (pMaster1)
    {
        CLogBuilder* pLog = GetSingleton_CLogBuilder();
        pLog->LogCharByID(NULL, (DWORD)pMaster1->GetID64(), 75, (DWORD)pWar, 0);
    }
    if (pMaster2)
    {
        CLogBuilder* pLog = GetSingleton_CLogBuilder();
        pLog->LogCharByID(NULL, (DWORD)pMaster2->GetID64(), 75, (DWORD)pWar, 0);
    }
}

// sub_5CB430
void CGuildManager::OnGuildWarKill(CMsg* pMsg)
{
    std::string strKillerName;
    std::string strVictimName;
    std::string strUnused;
    DWORD dwWarID;
    int nPoint;
    DWORD dwKillerGuildID;
    DWORD dwKillerCharID;
    DWORD dwVictimGuildID;
    DWORD dwVictimCharID;
    *pMsg >> dwWarID;
    *pMsg >> nPoint;
    *pMsg >> dwKillerGuildID;
    *pMsg >> dwKillerCharID;
    *pMsg >> strKillerName;
    *pMsg >> dwVictimGuildID;
    *pMsg >> dwVictimCharID;
    *pMsg >> strVictimName;

    CInstanceGuildWar* pWar = FindGuildWar(dwWarID);
    if (!pWar)
    {
        BSAssertFail();
        return;
    }
    CGuild* pKillerGuild = FindGuild(dwKillerGuildID);
    CGuild* pVictimGuild = FindGuild(dwVictimGuildID);
    if (!pKillerGuild || !pVictimGuild)
    {
        BSAssertFail();
        return;
    }
    CGuildMember* pKiller = pKillerGuild->FindMember(dwKillerCharID);
    CGuildMember* pVictim = pVictimGuild->FindMember(dwVictimCharID);
    if (!pKiller || !pVictim)
    {
        BSAssertFail();
        return;
    }

    DWORD nSide = (pWar->Guild[0] != (int)dwKillerGuildID) ? 1 : 0;
    GuildWarRecord_SetPointGain(pWar, nSide, nPoint + pWar->PointGain[nSide]);
    CInstanceGuildMember* pKillerRecord = pKiller->m_pRecord;
    pKillerRecord->SetColumn(&InstanceGuildMemberData::Contribution,
                             nPoint + pKillerRecord->Contribution);
    pKillerRecord->SetColumn(&InstanceGuildMemberData::GuildWarKill,
                             pKillerRecord->GuildWarKill + 1);
    CInstanceGuildMember* pVictimRecord = pVictim->m_pRecord;
    pVictimRecord->SetColumn(&InstanceGuildMemberData::GuildWarKilled,
                             pVictimRecord->GuildWarKilled + 1);

    CMsg* pKillerMsg = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    Msg_WriteByte(pKillerMsg, GUILD_NOTIFY_WAR_KILL);
    Msg_WriteByte(pKillerMsg, 1);
    pKillerMsg->WriteBytes(&dwWarID, 4);
    pKillerMsg->WriteBytes(&nPoint, 4);
    pKillerMsg->WriteBytes(&dwKillerCharID, 4);
    WriteWarKillName(pKillerMsg, strUnused, strVictimName, pVictim);
    pKillerGuild->BroadcastToLocalMember(pKillerMsg, 0);

    CMsg* pVictimMsg = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    Msg_WriteByte(pVictimMsg, GUILD_NOTIFY_WAR_KILL);
    Msg_WriteByte(pVictimMsg, 2);
    pVictimMsg->WriteBytes(&dwWarID, 4);
    pVictimMsg->WriteBytes(&nPoint, 4);
    pVictimMsg->WriteBytes(&dwVictimCharID, 4);
    WriteWarKillName(pVictimMsg, strUnused, strKillerName, pKiller);
    pVictimGuild->BroadcastToLocalMember(pVictimMsg, 0);
}

// sub_5CB9A0
void CGuildManager::OnBootyPaid(CMsg* pMsg)
{
    if (!GetSingleton_CShardDB()->GetTable(TABLE_GUILD_WAR))
    {
        BSAssertFail();
        return;
    }
    DWORD dwGuildID;
    DWORD dwAmount;
    *pMsg >> dwGuildID;
    *pMsg >> dwAmount;
    CGuild* pGuild = FindGuild(dwGuildID);
    if (!pGuild)
    {
        BSAssertFail();
        return;
    }
    pGuild->SubBooty((int)dwAmount);
    CGuildMember* pMaster = pGuild->FindMember(pGuild->m_pMasterRecord->CharID);
    CGObjPC* pPC = (CGObjPC*)pMaster->m_pUser;
    if (pPC)
        pPC->OffsetGold((__int64)dwAmount, 11, 1, 0);
}

// sub_5CBAB0
void CGuildManager::OnWarRemainingTimes(CMsg* pMsg)
{
    DWORD dwPackedNow = 0;
    *pMsg >> dwPackedNow;
    NotifyWarRemainingTimes(dwPackedNow);
}

// sub_5C7D10
void CGuildManager::NotifyWarRemainingTimes(DWORD dwPackedNow)
{
    CDateTime dtNow = PackedDateTime_ToDateTime(dwPackedNow);
    for (GuildWarMap::iterator it = m_mapGuildWar.begin(); it != m_mapGuildWar.end(); ++it)
    {
        CInstanceGuildWar* pWar = it->second;
        const TIMESTAMP_STRUCT& tEnd = pWar->WarEndTime;
        if (!tEnd.year && !tEnd.month && !tEnd.day && !tEnd.hour && !tEnd.minute &&
            !tEnd.second)
        {
            continue;
        }
        CDateTime dtEnd = Timestamp_ToDateTime(tEnd);
        int nSecondsLeft = (dtEnd - dtNow).GetTotalSeconds();
        if (nSecondsLeft <= 0)
            continue;
        CGuild* pGuild1 = FindGuild(pWar->Guild[0]);
        CGuild* pGuild2 = FindGuild(pWar->Guild[1]);
        if (!pGuild1 || !pGuild2)
            continue;
        const DWORD* pdwWarID = (const DWORD*)&pWar->ID;
        SendWarValue(pGuild1, GUILD_NOTIFY_WAR_TIME_LEFT, pdwWarID, &nSecondsLeft);
        SendWarValue(pGuild2, GUILD_NOTIFY_WAR_TIME_LEFT, pdwWarID, &nSecondsLeft);
    }
}

// sub_5CBFD0
void CGuildManager::OnLockChanged(CMsg* pMsg)
{
    DWORD dwGuildID;
    DWORD dwCharID;
    BYTE byKind;
    *pMsg >> dwGuildID;
    *pMsg >> dwCharID;
    *pMsg >> byKind;
    CGuild* pGuild = FindGuild(dwGuildID);
    if (pGuild)
        pGuild->OnLockChanged(byKind, dwCharID);
    else
        BSAssertFail();
}

// sub_5CC590
void CGuildManager::OnMercenaryAttrChanged(CMsg* pMsg)
{
    DWORD dwGuildID;
    BYTE byAttr;
    DWORD dwGP;
    *pMsg >> dwGuildID;
    *pMsg >> byAttr;
    *pMsg >> dwGP;
    CGuild* pGuild = FindGuild(dwGuildID);
    if (pGuild)
        pGuild->SetMercenaryAttr((int)dwGP, byAttr);
    else
        BSAssertFail();
}

// sub_5CC630
void CGuildManager::OnGatheredSPChanged(CMsg* pMsg)
{
    DWORD dwGuildID;
    DWORD dwGP;
    *pMsg >> dwGuildID;
    *pMsg >> dwGP;
    CGuild* pGuild = FindGuild(dwGuildID);
    if (pGuild)
        pGuild->SetGatheredSP((int)dwGP);
    else
        BSAssertFail();
}

// sub_5CC6B0
void CGuildManager::OnSiegeAuthorityChanged(CMsg* pMsg)
{
    DWORD dwGuildID;
    DWORD dwCharID;
    BYTE byAuthority;
    *pMsg >> dwGuildID;
    *pMsg >> dwCharID;
    *pMsg >> byAuthority;
    CGuild* pGuild = FindGuild(dwGuildID);
    if (pGuild)
        pGuild->SetSiegeAuthority(dwCharID, byAuthority);
    else
        BSAssertFail();
}

// sub_5CC7A0
void CGuildManager::OnGPHistoryAdded(CMsg* pMsg)
{
    if (!pMsg || !pMsg->GetUnreadSize())
    {
        BSAssertFail();
        return;
    }
    CDBTable* pTable = GetSingleton_CShardDB()->GetTable(TABLE_GP_HISTORY);
    CInstanceGPHistory* pRecord = dynamic_cast<CInstanceGPHistory*>(pTable->CreateRecord());
    if (pRecord)
    {
        GuildGPHistory_ReadFromMsg(pMsg, pRecord);
        CGuild* pGuild = FindGuild(pRecord->GuildID);
        if (pGuild)
        {
            pGuild->AddGPHistory(pRecord, 1);
            return;
        }
    }
    // BUG(GS-1735): the new record is not released.
    BSAssertFail();
}

// sub_5CC750
void CGuildManager::OnSiegeAuthoritiesReset(CMsg* pMsg)
{
    DWORD dwGuildID;
    *pMsg >> dwGuildID;
    CGuild* pGuild = FindGuild(dwGuildID);
    if (pGuild)
        pGuild->ResetSiegeAuthorities();
    else
        BSAssertFail();
}

// sub_5CC840
void CGuildManager::OnGPHistoryPopped(CMsg* pMsg)
{
    if (!pMsg)
    {
        BSAssertFail();
        return;
    }
    DWORD dwGuildID = 0;
    BYTE byCount = 0;
    *pMsg >> dwGuildID;
    *pMsg >> byCount;
    CGuild* pGuild = FindGuild(dwGuildID);
    if (pGuild)
        pGuild->PopGPHistory(byCount);
}

// sub_5CA3B0
void CGuildManager::OnGuildCreated(CMsg* pMsg)
{
    DWORD dwGuildID = pMsg->ReadForwardOnly<DWORD>();
    CInstanceGuild* pRecord = LoadGuildById(dwGuildID);
    if (pRecord)
        CreateGuild(pRecord);
    else
        LogPrintf(0x2000001, "LoadGuild Data Failed!! GUILDID[%d]", dwGuildID);
}

// sub_5CA360
void CGuildManager::OnMemberLeft(CMsg* pMsg)
{
    DWORD dwGuildID = pMsg->ReadForwardOnly<DWORD>();
    DWORD dwCharID = pMsg->ReadForwardOnly<DWORD>();
    BYTE byReason = pMsg->ReadForwardOnly<BYTE>();
    CGuild* pGuild = FindGuild(dwGuildID);
    if (pGuild)
        pGuild->RemoveMember(dwCharID, byReason);
}

// sub_5CB1E0
void CGuildManager::OnGuildWarWon(CMsg* pMsg)
{
    DWORD dwWarID;
    DWORD dwWinnerID;
    *pMsg >> dwWarID;
    *pMsg >> dwWinnerID;
    CInstanceGuildWar* pWar = FindGuildWar(dwWarID);
    if (!pWar)
    {
        BSAssertFail();
        LogPrintf(0x2000001, "GAME-SERVER HAS NO INFORMATION ABOUT GUILDWAR!![%d]", dwWarID);
        return;
    }
    CGuild* pWinner = FindGuild(dwWinnerID);
    if (!pWinner)
    {
        BSAssertFail();
        LogPrintf(0x2000001, "WINNER GUILD IS NOT EXISTS!!! WARID[%d] GUILDID[%d]", dwWarID,
                  dwWinnerID);
        return;
    }
    pWinner->AddBooty(pWar->LodgedGold);
    std::string strWinnerName;
    pWinner->GetName(strWinnerName);
    for (int i = 0; i < 2; ++i)
    {
        CMsg* pNotify = GameMsg_Alloc(MSG_GUILD_NOTIFY);
        Msg_WriteByte(pNotify, GUILD_NOTIFY_WAR_WON_RESULT);
        pNotify->WriteBytes(&dwWarID, 4);
        pNotify->WriteBytes(&dwWinnerID, 4);
        CGuild* pGuild;
        if ((DWORD)pWar->Guild[i] == dwWinnerID)
            pGuild = pWinner;
        else
            pGuild = FindGuild(pWar->Guild[i]);
        if (pGuild)
        {
            pGuild->BroadcastToLocalMember(pNotify, 0);
            DWORD dwMasterID = pGuild->m_pMasterRecord->CharID;
            GetSingleton_CLogBuilder()->LogCharByID(NULL, dwMasterID, 77, (DWORD)pWar,
                                                    (DWORD)strWinnerName.c_str());
        }
        // BUG(GS-1750): without the guild the notification is never sent nor freed.
    }
    RemoveGuildWar(pWar);
}

// sub_5CBB00
void CGuildManager::OnGuildRenamed(CMsg* pMsg)
{
    DWORD dwGuildID;
    std::string strName;
    *pMsg >> dwGuildID;
    *pMsg >> strName;
    std::string strFound;
    if (GetSingleton_CShardDB()->CheckSqlInjection(strName, strFound) == 1)
    {
        pMsg->SkipRemaining();
        return;
    }
    CGuild* pGuild = FindGuild(dwGuildID);
    if (!pGuild)
    {
        BSAssertFail();
        return;
    }
    std::string strOldName;
    pGuild->GetName(strOldName);
    GuildNameHashMap::iterator it = m_hashGuildByName.find(strOldName);
    if (it == m_hashGuildByName.end())
        BSAssertFail();
    if (it != m_hashGuildByName.end())
        m_hashGuildByName.erase(it);
    m_hashGuildByName.insert(GuildNameHashMap::value_type(strName, pGuild));
    pGuild->Rename(strName);
}

// sub_5CBDD0
void CGuildManager::OnMemberNameUpdated(CMsg* pMsg)
{
    DWORD dwGuildID;
    DWORD dwCharID;
    std::string strName;
    *pMsg >> dwGuildID;
    *pMsg >> dwCharID;
    *pMsg >> strName;
    std::string strFound;
    if (GetSingleton_CShardDB()->CheckSqlInjection(strName, strFound) == 1)
    {
        pMsg->SkipRemaining();
        return;
    }
    CGuild* pGuild = FindGuild(dwGuildID);
    if (!pGuild)
    {
        BSAssertFail();
        return;
    }
    pGuild->SetMemberName(dwCharID, strName);
}

// sub_5CC070
void CGuildManager::OnMemberCharRenamed(CMsg* pMsg)
{
    DWORD dwGuildID;
    DWORD dwCharID;
    std::string strName;
    *pMsg >> dwGuildID;
    *pMsg >> dwCharID;
    *pMsg >> strName;
    std::string strFound;
    if (GetSingleton_CShardDB()->CheckSqlInjection(strName, strFound) == 1)
    {
        pMsg->SkipRemaining();
        return;
    }
    CGuild* pGuild = FindGuild(dwGuildID);
    if (!pGuild)
    {
        BSAssertFail();
        return;
    }
    pGuild->SetMemberCharName(dwCharID, strName);
    CGuildMember* pMember = pGuild->FindMember(dwCharID);
    if (!pMember)
        BSAssertFail();

    CMsg* pNotify = GameMsg_Alloc(0x3256);
    pNotify->WriteBytes(&dwGuildID, 4);
    *pNotify << pMember->GetCharName();
    *pNotify << strName.c_str();
    pGuild->BroadcastToLocalMember(pNotify, 0);
    CUser* pUser = pMember->m_pUser;
    if (pUser)
    {
        pNotify = GameMsg_Alloc(0x3256);
        pNotify->WriteBytes(&dwGuildID, 4);
        *pNotify << pMember->GetCharName();
        *pNotify << strName.c_str();
        GObj_SendToRegion((CGObjChar*)pUser, pNotify);
    }
}
