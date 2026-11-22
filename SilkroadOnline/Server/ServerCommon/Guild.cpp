#include "ServerCommon/Guild.h"

#include <set>
#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSLib/Util/TimeSpan.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet
#include "SR_GameServer/GameServerExtern.h"    // MainProcess_SendToShardManager
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/InstanceItem.h"         // GObjPC_GetRecord
#include "SR_GameServer/FleaMarket.h"          // GObj_SendToRegion
#include "SR_GameServer/Game.h"                // CGame::FindPCByName
#include "SR_GameServer/GameExtern.h"          // GetSingleton_CGuildManager
#include "SR_GameServer/GameNet.h"             // GameMsg_Alloc
#include "SR_GameServer/GameWorldExtern.h"     // Game_FindPCByName
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPC_Exp.h"          // Guild_GatherSkillPoints
#include "SR_GameServer/GItemExpendable.h"     // GObjPC_RegisterTimedJob
#include "SR_GameServer/GObjPC_Social.h"       // GObjPC_SetGuild, GObjPC_SendGuildInfo
#include "SR_GameServer/LogBuilder.h"
#include "SR_GameServer/TimedJob.h"
#include "SR_GameServer/TradeMgr.h"            // Trs_PostWaitResponse
#include "SR_GameServer/AsyncQuery_CharDataLoader.h"          // GObjPC_GetGuildID
#include "SR_GameServer/Object/GObjPC_MsgHandler.h"        // GuildManager_CheckAllianceInvite
#include "SR_GameServer/Vote.h"

namespace
{

const WORD MSG_GUILD_B114_ACK           = 0xB114;

const WORD GUILD_ERROR_FAILED           = 2;
const WORD GUILD_ERROR_NO_GUILD         = 0x4C0D;
const WORD GUILD_ERROR_NO_BOOTY         = 0x4C45;
const WORD GUILD_ERROR_NOT_ENOUGH_GOLD  = 0x4C31;
const WORD GUILD_ERROR_NOT_ENOUGH_GP    = 0x4C32;

// The guild level-up costs (0xADE910: __int64 gold, 0xADE8EC: GP) by the current level; index 0
// is never read (the binary's tables overlap other data there).
const __int64 GUILD_LEVEL_UP_GOLD[5] = { 0, 3000000, 9000000, 15000000, 21000000 };
const int GUILD_LEVEL_UP_GP[5] = { 0, 5400, 50400, 135000, 378000 };

inline CGuildCommon* PC_Guild(CGObjPC* pPC)                         // +0x1CBC
{
    return (CGuildCommon*)pPC->m_pGuildMember;
}

} // namespace

// ---------------------------------------------------------------------------------------------
// The guild and its record

BYTE Guild_GetLevel(CGuildCommon* pGuild)
{
    if (!pGuild->m_pRecord)
        return 0;
    return pGuild->m_pRecord->Lvl;
}

DWORD Guild_GetAllianceID(CGuild* pGuild)
{
    const CInstanceGuild* pRecord = ((CGuildCommon*)pGuild)->m_pRecord;
    if (!pRecord)
        return 0;
    return pRecord->Alliance;
}

DWORD Guild_GetID(CGuild* pGuild)
{
    return Guild_GetRecordID(((CGuildCommon*)pGuild)->m_pRecord);
}

DWORD GuildMember_GetGuildID(CGuildMemberGS* pMember)
{
    // The same function (sub_5E4390): the record pointer at +4, its ID at +0x18.
    return Guild_GetID((CGuild*)pMember);
}

// sub_5D0F80
BOOL Guild_HasPermission(DWORD dwCharID, CGuildCommon* pGuild, DWORD dwPermission)
{
    CGuildMember* pMember = pGuild->FindMember(dwCharID);
    if (!pMember)
        return FALSE;
    CInstanceGuildMember* pRecord = pMember->m_pRecord;
    if (!pRecord)
    {
        BSAssertFail();
        return FALSE;
    }
    return (dwPermission & (DWORD)pRecord->Permission) == dwPermission;
}

// sub_5C36C0
void Guild_SendChat(const std::string& strText, const std::string& strName, CGuildCommon* pGuild,
                    int nType)
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(0x78FE);
    BYTE byKind = 7;
    pMsg->WriteBytes(&byKind, 1);
    DWORD dwGuildID = Guild_GetID((CGuild*)pGuild);
    BYTE byType = (BYTE)nType;
    pMsg->WriteBytes(&dwGuildID, 4);
    pMsg->WriteBytes(&byType, 1);
    *pMsg << strName.c_str();
    *pMsg << strText.c_str();
    MainProcess_SendToShardManager(pMsg);
}

CGuildMember* Guild_FindMemberByName(const char* pszName, CGuildCommon* pGuild)
{
    if (!pszName || lstrlenA(pszName) < 2)
        return NULL;

    for (GuildMemberMap::iterator it = pGuild->m_mapMember.begin();
         it != pGuild->m_mapMember.end(); ++it)
    {
        CGuildMember* pMember = it->second;
        const char* pszMember = pMember->m_pRecord->CharName.c_str();
        int nLen = lstrlenA(pszName);
        if (CompareStringA(LOCALE_USER_DEFAULT, NORM_IGNORECASE | NORM_IGNOREKANATYPE, pszMember,
                           lstrlenA(pszMember), pszName, nLen) == CSTR_EQUAL)
            return pMember;
    }
    return NULL;
}

DWORD* Guild_GetMercenaryAttrCost(DWORD* pdwGP, BYTE byAttr, DWORD* pdwGold)
{
    switch (byAttr)
    {
    case 0:
        *pdwGold = 500000;
        *pdwGP = 10000;
        break;
    case 1:
    case 2:
    case 4:
    case 8:
    case 0x10:
        *pdwGold = 500000;
        *pdwGP = 50000;
        break;
    default:
        *pdwGold = 100000000;
        *pdwGP = 100000000;
        break;
    }
    return pdwGP;
}

void GuildWarRecord_WriteToMsg(const CInstanceGuildWar* pWar, CMsg* pMsg, DWORD dwValue)
{
    pMsg->WriteBytes(&pWar->ID, 4);
    pMsg->WriteBytes(&dwValue, 4);
    pMsg->WriteBytes(&pWar->VictoryPointIndex, 1);
    pMsg->WriteBytes(&pWar->LodgedGold, 4);
    pMsg->WriteBytes(&pWar->Guild[0], 4);
    pMsg->WriteBytes(&pWar->Guild[1], 4);
    pMsg->WriteBytes(&pWar->PointGain[0], 4);
    pMsg->WriteBytes(&pWar->PointGain[1], 4);
}

void GuildGPHistory_WriteToMsgShort(const CInstanceGPHistory* pRecord, CMsg* pMsg)
{
    const TIMESTAMP_STRUCT& t = pRecord->UsedTime;
    CDateTime dt(t.year, t.month, t.day, t.hour, t.minute, t.second);
    DWORD dwTime = (DWORD)dt.GetTime();
    pMsg->WriteBytes(&dwTime, 4);
    *pMsg << pRecord->CharName.c_str();
    pMsg->WriteBytes(&pRecord->UsedGP, 4);
    pMsg->WriteBytes(&pRecord->Reason, 1);
}

// ---------------------------------------------------------------------------------------------
// The members

BOOL GuildMember_IsSiegeCommander(CGuildMember* pMember)
{
    return GuildMember_GetSiegeAuthority(pMember) == 1;
}

BOOL GuildMember_IsSiegeDeputy(CGuildMember* pMember)
{
    return GuildMember_GetSiegeAuthority(pMember) == 2;
}

BOOL GuildMember_IsSiegeAuthority4(CGuildMember* pMember)
{
    return GuildMember_GetSiegeAuthority(pMember) == 4;
}

void GObjPC_GuildSub5C6080(CGObjPC* pPC)
{
    if (!pPC)
        return;
    CGuildCommon* pGuild = PC_Guild(pPC);
    if (!pGuild)
        return;
    // Slot 224 (GetID64): its low DWORD is the CharID.
    CGuildMember* pMember = pGuild->FindMember((DWORD)pPC->GetID64());
    if (pMember)
        pMember->m_pUser = NULL;
}

// ---------------------------------------------------------------------------------------------
// The guild manager

WORD GuildManager_Sub5C72A0(CGObjPC* pPC)
{
    if (!pPC)
        return GUILD_ERROR_FAILED;
    CGuildCommon* pGuild = PC_Guild(pPC);
    if (!pGuild)
        return GUILD_ERROR_NO_GUILD;
    DWORD dwBooty = pGuild->m_pRecord->Booty;
    if (!dwBooty)
        return GUILD_ERROR_NO_BOOTY;

    CMsg* pMsg = pPC->AllocMsgForPeer(MSG_GUILD_B114_ACK);
    BYTE byResult = 1;
    pMsg->WriteBytes(&byResult, 1);
    pMsg->WriteBytes(&dwBooty, 4);
    pPC->SendMsgToPeer(pMsg);
    return 1;
}

template <WORD wOpcode>
void WaitResponse_SendFailure(trs_wait_response* pJob, WORD wError)
{
    CGObjPC* pPC = Game_FindPCByJID(pJob->m_dwRequester);
    if (pPC)
    {
        CMsg* pMsg = pPC->AllocMsgForPeer(wOpcode);
        BYTE byResult = 2;
        pMsg->WriteBytes(&byResult, 1);
        pMsg->WriteBytes(&wError, 2);
        pPC->SendMsgToPeer(pMsg);
    }
}

// sub_5CCFB0 / sub_5CD260 / sub_5CD2D0 / sub_5CD340
template void WaitResponse_SendFailure<0xB256>(trs_wait_response* pJob, WORD wError);
template void WaitResponse_SendFailure<0xB258>(trs_wait_response* pJob, WORD wError);
template void WaitResponse_SendFailure<0xB259>(trs_wait_response* pJob, WORD wError);
template void WaitResponse_SendFailure<0xB0FF>(trs_wait_response* pJob, WORD wError);

// sub_5CCB20, sub_5CCAF0, sub_5CCD30, sub_5CCD60, sub_5CCD90, sub_5CCDC0, sub_5CCDF0, sub_5CCE20
template void WaitResponse_SendError<0xB0F1>(trs_wait_response* pJob, WORD wError);
template void WaitResponse_SendErrorByParam2<0xB0F2, 0xB0F4>(trs_wait_response* pJob,
                                                             WORD wError);
template void WaitResponse_SendError<0xB0FC>(trs_wait_response* pJob, WORD wError);
template void WaitResponse_SendError<0xB0FD>(trs_wait_response* pJob, WORD wError);
template void WaitResponse_SendError<0xB103>(trs_wait_response* pJob, WORD wError);
template void WaitResponse_SendError<0xB104>(trs_wait_response* pJob, WORD wError);
template void WaitResponse_SendError<0xB113>(trs_wait_response* pJob, WORD wError);
template void WaitResponse_SendError<0xB115>(trs_wait_response* pJob, WORD wError);

void GuildManager_LogCrestRegisterFailed(trs_wait_response* pJob)
{
    CGObjPC* pPC = Game_FindPCByJID(pJob->m_dwRequester);
    if (pPC)
        LogPrintf(0x1000000, "Failed to register alliance crest by char [%s]",
                  pPC->GetCharName());
}

void GuildManager_LogCrestUnregisterFailed(trs_wait_response* pJob)
{
    CGObjPC* pPC = Game_FindPCByJID(pJob->m_dwRequester);
    if (pPC)
        LogPrintf(0x1000000, "Failed to unregister alliance crest by char [%s]",
                  pPC->GetCharName());
}

// sub_5C6240
WORD Guild_CheckLevelUpCost(CGObjPC* pPC, BYTE byLevel)
{
    if (!pPC)
    {
        BSAssertFail();
        return GUILD_ERROR_FAILED;
    }
    __int64 nGold = GObjPC_GetRecord(pPC)->RemainGold;
    int nGP = PC_Guild(pPC)->m_pRecord->GatheredSP;
    switch (byLevel)
    {
    case 1:
    case 2:
    case 3:
    case 4:
        if (nGold < GUILD_LEVEL_UP_GOLD[byLevel])
            return GUILD_ERROR_NOT_ENOUGH_GOLD;
        if (nGP < GUILD_LEVEL_UP_GP[byLevel])
            return GUILD_ERROR_NOT_ENOUGH_GP;
        break;
    default:
        BSAssertFail();
        break;
    }
    return 1;
}

// ---------------------------------------------------------------------------------------------
// CGuild

namespace
{

const WORD MSG_GUILD_NOTIFY             = 0x38F5;
const WORD MSG_GUILD_CHAT_LOCAL         = 0x3026;
const WORD MSG_SM_GUILD                 = 0x78FE;
const WORD MSG_GUILD_LEFT_REGION        = 0x3100;
const WORD MSG_GUILD_SIEGE_AUTH_REGION  = 0x3103;

// The 0x38F5 kinds.
const BYTE GUILD_NOTIFY_DISBANDED       = 1;
const BYTE GUILD_NOTIFY_MEMBER_JOINED   = 2;
const BYTE GUILD_NOTIFY_MEMBER_LEFT     = 3;
const BYTE GUILD_NOTIFY_GUILD_INFO      = 5;
const BYTE GUILD_NOTIFY_MEMBER_INFO     = 6;
const BYTE GUILD_NOTIFY_ALLY_JOINED     = 13;
const BYTE GUILD_NOTIFY_ALLIANCE_LEFT   = 18;
const BYTE GUILD_NOTIFY_MEMBER_LIST     = 22;
const BYTE GUILD_NOTIFY_HOSTILE_RENAMED = 35;

// The member fields of the 0x38F5 member info / list (the guild info uses the GuildRecord
// masks).
const BYTE GUILD_MEMBER_CLASS           = 0x04;
const BYTE GUILD_MEMBER_DONATION        = 0x08;
const BYTE GUILD_MEMBER_PERMISSION      = 0x10;
const BYTE GUILD_MEMBER_NAME            = 0x20;
const BYTE GUILD_MEMBER_SIEGE_AUTHORITY = 0x40;
const BYTE GUILD_INFO_GATHERED_SP       = 0x08;

const BYTE GUILD_MASTER_CLASS           = 0;
const BYTE GUILD_MEMBER_CLASS_DEFAULT   = 10;
const DWORD GUILD_PERMISSION_LOCKABLE   = 4;
const size_t GUILD_MAX_LOCKABLE_MEMBERS = 12;
// The guild timed job of a member who left (kind 2): three days.
const DWORD GUILD_LEAVE_JOB_SECONDS     = 259200;

// The guild chest size by guild level (0xC6B5F0).
const int g_anGuildChestSize[6] = { 0, 0, 30, 60, 90, 120 };

// The player of an online member (+0x10; CUser* in the shared class).
inline CGObjPC* Member_PC(const CGuildMember* pMember)
{
    return (CGObjPC*)pMember->m_pUser;
}

inline void Msg_WriteByte(CMsg* pMsg, BYTE byValue)
{
    pMsg->WriteBytes(&byValue, 1);
}

inline void Msg_WriteDword(CMsg* pMsg, DWORD dwValue)
{
    pMsg->WriteBytes(&dwValue, 4);
}

// 0x3103 {guild ID, member name, authority} to the region of the member's player.
void SendSiegeAuthorityToRegion(CGuild* pGuild, CGuildMember* pMember, CGObjPC* pPC,
                                BYTE byAuthority)
{
    CMsg* pMsg = GameMsg_Alloc(MSG_GUILD_SIEGE_AUTH_REGION);
    Msg_WriteDword(pMsg, Guild_GetID(pGuild));
    *pMsg << pMember->GetCharName();
    Msg_WriteByte(pMsg, byAuthority);
    GObj_SendToRegion((CGObjChar*)pPC, pMsg);
}

} // namespace

// sub_5C34D0
BOOL CGuild::SendChatToLocal(const std::string& strText, const std::string& strName, BYTE byType)
{
    CMsg* pMsg = GameMsg_Alloc(MSG_GUILD_CHAT_LOCAL);
    pMsg->WriteBytes(&byType, 1);
    *pMsg << strName.c_str();
    *pMsg << strText.c_str();
    return BroadcastToLocalMember(pMsg, 0);
}

// sub_5C3540
void CGuild::OnMemberLevel(DWORD dwCharID, DWORD dwLevel)
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(MSG_SM_GUILD);
    Msg_WriteByte(pMsg, 6);
    Msg_WriteDword(pMsg, Guild_GetID(this));
    pMsg->WriteBytes(&dwCharID, 4);
    Msg_WriteByte(pMsg, 1);
    pMsg->WriteBytes(&dwLevel, 4);
    MainProcess_SendToShardManager(pMsg);
}

// sub_5C35E0
void CGuild::Recall(const float* pPos, DWORD* pdwWorldRegion, WORD wRegionID)
{
    for (GuildMemberMap::iterator it = m_mapMember.begin(); it != m_mapMember.end(); ++it)
    {
        const char* pszName = it->second->m_pRecord->CharName.c_str();
        CGObjPC* pPC = GetSingleton_CGame()->FindPCByName(pszName);
        if (pPC)
            pPC->MoveTo(pdwWorldRegion, wRegionID, pPos[0], pPos[1], pPos[2], 2);
    }
}

// sub_5C3D80
void CGuild::OnDisbanded()
{
    CMsg* pMsg = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    Msg_WriteByte(pMsg, GUILD_NOTIFY_DISBANDED);
    BroadcastToLocalMember(pMsg, 0);
    if ((BYTE)m_mapHostile.size())
        BSAssertFail();

    for (GuildMemberMap::iterator it = m_mapMember.begin(); it != m_mapMember.end(); ++it)
    {
        CGuildMember* pMember = it->second;
        CLogBuilder* pLog = GetSingleton_CLogBuilder();
        BOOL bMaster = pMember->IsMaster();
        pLog->LogCharByID(NULL, pMember->GetCharID(), 63, bMaster, 0);
        CGObjPC* pPC = Member_PC(pMember);
        if (pPC)
        {
            GObjPC_SetGuild(NULL, pPC);
            CMsg* pLeft = GameMsg_Alloc(MSG_GUILD_LEFT_REGION);
            Msg_WriteDword(pLeft, pPC->m_dwGameID);
            GObj_SendToRegion((CGObjChar*)pPC, pLeft);
        }
    }
}

// sub_5C4070
void CGuild::AddMemberAndNotify(CInstanceGuildMember* pRecord)
{
    AddMember(1, pRecord, NULL);
    CGuildMember* pMember = FindMember(pRecord->CharID);
    CMsg* pMsg = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    Msg_WriteByte(pMsg, GUILD_NOTIFY_MEMBER_JOINED);
    pMember->WriteToMsg(pMsg);
    BroadcastToLocalMember(pMsg, pRecord->CharID);

    CAlliance* pAlliance = GetSingleton_CGuildManager()->FindAlliance(m_pRecord->Alliance);
    if (pAlliance)
        pAlliance->NotifyGuildInfo(this, 8);
}

// sub_5C4110
void CGuild::OnDonateGP(int nGP, DWORD dwCharID)
{
    CGuildMember* pMember = FindMember(dwCharID);
    if (!pMember)
        return;
    m_pRecord->SetColumn(&InstanceGuildData::GatheredSP, m_pRecord->GatheredSP + nGP);
    CInstanceGuildMember* pMemberRecord = pMember->m_pRecord;
    pMemberRecord->SetColumn(&InstanceGuildMemberData::GP_Donation,
                             pMemberRecord->GP_Donation + nGP);

    CMsg* pMsg = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    Msg_WriteByte(pMsg, GUILD_NOTIFY_GUILD_INFO);
    Msg_WriteByte(pMsg, GUILD_INFO_GATHERED_SP);
    pMsg->WriteBytes(&m_pRecord->GatheredSP, 4);
    BroadcastToLocalMember(pMsg, 0);

    CMsg* pMemberMsg = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    DWORD dwDonation = pMember->m_pRecord->GP_Donation;
    Msg_WriteByte(pMemberMsg, GUILD_NOTIFY_MEMBER_INFO);
    pMemberMsg->WriteBytes(&dwCharID, 4);
    Msg_WriteByte(pMemberMsg, GUILD_MEMBER_DONATION);
    pMemberMsg->WriteBytes(&dwDonation, 4);
    BroadcastToLocalMember(pMemberMsg, 0);
}

// sub_5C44F0
void CGuild::NotifyAllyJoined(CGuild* pAlly)
{
    if (!pAlly)
    {
        BSAssertFail();
        return;
    }
    CMsg* pMsg = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    Msg_WriteByte(pMsg, GUILD_NOTIFY_ALLY_JOINED);
    pAlly->WriteInfo(pMsg, 0xFF);
    BroadcastToLocalMember(pMsg, 0);
}

// sub_5C45B0
void CGuild::OnAllianceGuildRemoved(DWORD dwGuildID, BYTE byReason)
{
    if (!m_pRecord)
        return;
    if (dwGuildID == Guild_GetID(this))
        m_pRecord->SetColumn(&InstanceGuildData::Alliance, 0);
    CMsg* pMsg = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    Msg_WriteByte(pMsg, GUILD_NOTIFY_ALLIANCE_LEFT);
    pMsg->WriteBytes(&byReason, 1);
    pMsg->WriteBytes(&dwGuildID, 4);
    BroadcastToLocalMember(pMsg, 0);
}

// sub_5C4650
void CGuild::OnAllianceDisbanded()
{
    CInstanceGuild* pRecord = m_pRecord;
    if (!pRecord || !pRecord->Alliance)
    {
        BSAssertFail();
        return;
    }
    pRecord->SetColumn(&InstanceGuildData::Alliance, 0);
    CMsg* pMsg = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    Msg_WriteByte(pMsg, GUILD_NOTIFY_ALLIANCE_LEFT);
    Msg_WriteByte(pMsg, 3);
    BroadcastToLocalMember(pMsg, 0);
}

// sub_5C46E0
void CGuild::ChangeMaster(DWORD dwNewMasterID, DWORD dwOldMasterID)
{
    if (!m_pRecord)
        return;
    CGuildMember* pNew = FindMember(dwNewMasterID);
    CGuildMember* pOld = FindMember(dwOldMasterID);
    if (!pNew || !pOld)
    {
        BSAssertFail();
        return;
    }
    m_pMasterRecord = pNew->m_pRecord;
    pNew->m_pRecord->SetColumn(&InstanceGuildMemberData::MemberClass, GUILD_MASTER_CLASS);
    pNew->m_pRecord->SetColumn(&InstanceGuildMemberData::Permission, -1);
    pOld->m_pRecord->SetColumn(&InstanceGuildMemberData::MemberClass, GUILD_MEMBER_CLASS_DEFAULT);
    pOld->m_pRecord->SetColumn(&InstanceGuildMemberData::Permission, 0);
    pOld->m_pRecord->SetColumn(&InstanceGuildMemberData::SiegeAuthority, (BYTE)0);
    pNew->m_pRecord->SetColumn(&InstanceGuildMemberData::SiegeAuthority, (BYTE)1);

    CMsg* pMsg = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    Msg_WriteByte(pMsg, GUILD_NOTIFY_MEMBER_LIST);
    Msg_WriteByte(pMsg, 2);
    Msg_WriteByte(pMsg, GUILD_MEMBER_CLASS | GUILD_MEMBER_PERMISSION |
                        GUILD_MEMBER_SIEGE_AUTHORITY);
    pMsg->WriteBytes(&dwNewMasterID, 4);
    Msg_WriteByte(pMsg, GUILD_MASTER_CLASS);
    pMsg->WriteBytes(&pNew->m_pRecord->Permission, 4);
    Msg_WriteByte(pMsg, 1);
    pMsg->WriteBytes(&dwOldMasterID, 4);
    Msg_WriteByte(pMsg, GUILD_MEMBER_CLASS_DEFAULT);
    pMsg->WriteBytes(&pOld->m_pRecord->Permission, 4);
    Msg_WriteByte(pMsg, 0);
    BroadcastToLocalMember(pMsg, 0);
    OnMasterChanged(pNew, pOld);
}

// sub_5C4910
void CGuild::SetGatheredSP(int nGP)
{
    m_pRecord->SetColumn(&InstanceGuildData::GatheredSP, nGP);
    CMsg* pMsg = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    Msg_WriteByte(pMsg, GUILD_NOTIFY_GUILD_INFO);
    Msg_WriteByte(pMsg, GUILD_INFO_GATHERED_SP);
    pMsg->WriteBytes(&m_pRecord->GatheredSP, 4);
    BroadcastToLocalMember(pMsg, 0);
}

// sub_5C49A0
BOOL CGuild::CanApplyPermissions(const GuildValuePairVector& vecChange)
{
    std::set<DWORD> setLockable;
    for (GuildMemberMap::iterator it = m_mapMember.begin(); it != m_mapMember.end(); ++it)
    {
        DWORD dwCharID = it->first;
        if (Guild_HasPermission(dwCharID, this, GUILD_PERMISSION_LOCKABLE))
            setLockable.insert(dwCharID);
    }
    int nCount = (int)vecChange.size();
    for (int i = 0; i < nCount; ++i)
    {
        const std::pair<DWORD, DWORD>& change = vecChange[i];
        std::set<DWORD>::iterator it = setLockable.find(change.first);
        if (it == setLockable.end())
        {
            if (change.second & GUILD_PERMISSION_LOCKABLE)
                setLockable.insert(change.first);
        }
        else if (!(change.second & GUILD_PERMISSION_LOCKABLE))
        {
            setLockable.erase(it);
        }
    }
    return setLockable.size() <= GUILD_MAX_LOCKABLE_MEMBERS;
}

// sub_5C4BA0
int CGuild::GetChestSize()
{
    return g_anGuildChestSize[Guild_GetLevel(this)];
}

// sub_5C4BB0
void CGuild::ApplyPermissions(const GuildValuePairVector& vecChange)
{
    if (!m_pRecord)
        return;
    CGuildMember* pMaster = FindMember(m_pMasterRecord->CharID);
    if (!pMaster)
    {
        BSAssertFail();
        return;
    }
    CGObjPC* pMasterPC = Member_PC(pMaster);
    CMsg* pList = NULL;
    if (pMasterPC)
    {
        pList = pMasterPC->AllocMsgForPeer(MSG_GUILD_NOTIFY);
        Msg_WriteByte(pList, GUILD_NOTIFY_MEMBER_LIST);
        Msg_WriteByte(pList, (BYTE)vecChange.size());
        Msg_WriteByte(pList, GUILD_MEMBER_PERMISSION);
    }
    for (GuildValuePairVector::const_iterator it = vecChange.begin(); it != vecChange.end(); ++it)
    {
        CGuildMember* pMember = FindMember(it->first);
        if (!pMember)
        {
            // BUG(GS-1730): the list for the master is neither sent nor freed.
            BSAssertFail();
            return;
        }
        pMember->m_pRecord->SetColumn(&InstanceGuildMemberData::Permission, (int)it->second);
        if (pList)
        {
            pList->WriteBytes(&it->first, 4);
            pList->WriteBytes(&it->second, 4);
        }
        CGObjPC* pPC = Member_PC(pMember);
        if (pPC)
        {
            CMsg* pMsg = pPC->AllocMsgForPeer(MSG_GUILD_NOTIFY);
            Msg_WriteByte(pMsg, GUILD_NOTIFY_MEMBER_INFO);
            pMsg->WriteBytes(&it->first, 4);
            Msg_WriteByte(pMsg, GUILD_MEMBER_PERMISSION);
            pMsg->WriteBytes(&it->second, 4);
            pPC->SendMsgToPeer(pMsg);
        }
    }
    if (pList)
        pMasterPC->SendMsgToPeer(pList);
}

// sub_5C4F20
void CGuild::AddBooty(int nAmount)
{
    m_pRecord->SetColumn(&InstanceGuildData::Booty, m_pRecord->Booty + nAmount);
}

// sub_5C4F60
void CGuild::SubBooty(int nAmount)
{
    m_pRecord->SetColumn(&InstanceGuildData::Booty, m_pRecord->Booty - nAmount);
}

// sub_5C5490
void CGuild::NotifyAllyRenamed(CGuild* pAlly)
{
    if (pAlly)
        NotifyAllyInfo(pAlly, 1);
    else
        BSAssertFail();
}

// sub_5C54B0
void CGuild::NotifyHostileRenamed(const std::string& strName, DWORD dwGuildID)
{
    CMsg* pMsg = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    Msg_WriteByte(pMsg, GUILD_NOTIFY_HOSTILE_RENAMED);
    pMsg->WriteBytes(&dwGuildID, 4);
    *pMsg << strName.c_str();
    BroadcastToLocalMember(pMsg, 0);
}

// sub_5C5510
void CGuild::OnLockChanged(BYTE byKind, DWORD dwCharID)
{
    switch (byKind)
    {
    case 1:
        SetLockMember(dwCharID);
        break;
    case 2:
        // BUG(GS-1731): no check of the lock member before its CharID is read.
        if (m_pLockMember->GetCharID() == dwCharID)
        {
            CGObjPC* pPC = Member_PC(m_pLockMember);
            if (pPC)
            {
                pPC->m_GuildChest.Clear();
                pPC->m_nGuildChestGold = 0;
            }
            ResetLockMember();
        }
        break;
    }
}

// sub_5C5590
void CGuild::SetCurCrestRev(int nCrestRev)
{
    if (!m_pRecord)
        BSAssertFail();
    m_pRecord->SetColumn(&InstanceGuildData::CurCrestRev, nCrestRev);
    if (!nCrestRev)
        m_pRecord->SetColumn(&InstanceGuildData::LastCrestRev, 0);
}

// sub_5C5600
void CGuild::SetMercenaryAttr(int nGP, BYTE byAttr)
{
    m_pRecord->SetColumn(&InstanceGuildData::MercenaryAttr, byAttr);
    m_pRecord->SetColumn(&InstanceGuildData::GatheredSP, nGP);
    CMsg* pMsg = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    const BYTE byMask = 0x48;
    Msg_WriteByte(pMsg, GUILD_NOTIFY_GUILD_INFO);
    Msg_WriteByte(pMsg, byMask);
    GuildRecord_WriteToMsg(pMsg, m_pRecord, byMask);
    BroadcastToLocalMember(pMsg, 0);
}

// sub_5C57C0
void CGuild::SetSiegeAuthority(DWORD dwCharID, BYTE byAuthority)
{
    CGuildMember* pMember = FindMember(dwCharID);
    if (!pMember)
        return;
    GuildMember_SetSiegeAuthority(pMember, byAuthority);
    CMsg* pMsg = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    Msg_WriteByte(pMsg, GUILD_NOTIFY_MEMBER_INFO);
    pMsg->WriteBytes(&dwCharID, 4);
    Msg_WriteByte(pMsg, GUILD_MEMBER_SIEGE_AUTHORITY);
    pMsg->WriteBytes(&byAuthority, 1);
    BroadcastToLocalMember(pMsg, 0);
    CGObjPC* pPC = Member_PC(pMember);
    if (pPC)
        SendSiegeAuthorityToRegion(this, pMember, pPC, byAuthority);
}

// sub_5C58C0
void CGuild::ResetSiegeAuthorities()
{
    std::vector<DWORD> vecCharID;
    CGuildMember* pLast = NULL;
    for (GuildMemberMap::iterator it = m_mapMember.begin(); it != m_mapMember.end(); ++it)
    {
        pLast = it->second;
        if (!pLast)
            BSAssertFail();
        BYTE byAuthority = GuildMember_GetSiegeAuthority(pLast);
        if (byAuthority == 4 || byAuthority == 8 || byAuthority == 16)
        {
            GuildMember_SetSiegeAuthority(pLast, 0);
            vecCharID.push_back(pLast->GetCharID());
        }
    }

    CMsg* pMsg = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    Msg_WriteByte(pMsg, GUILD_NOTIFY_MEMBER_LIST);
    Msg_WriteByte(pMsg, (BYTE)vecCharID.size());
    Msg_WriteByte(pMsg, GUILD_MEMBER_SIEGE_AUTHORITY);
    for (size_t i = 0; i < vecCharID.size(); ++i)
    {
        pMsg->WriteBytes(&vecCharID[i], 4);
        Msg_WriteByte(pMsg, 0);
    }
    BroadcastToLocalMember(pMsg, 0);

    for (size_t i = 0; i < vecCharID.size(); ++i)
    {
        CGuildMember* pMember = FindMember(vecCharID[i]);
        // The original tests the last member of the first loop, not the one just found.
        if (pLast)
        {
            CGObjPC* pPC = Member_PC(pMember);
            if (pPC)
                SendSiegeAuthorityToRegion(this, pMember, pPC, 0);
        }
    }
}

// sub_5C52E0
void CGuild::SetMemberName(DWORD dwCharID, std::string strName)
{
    GuildMemberMap::iterator it = m_mapMember.find(dwCharID);
    if (it == m_mapMember.end())
    {
        BSAssertFail();
        return;
    }
    CInstanceGuildMember* pRecord = it->second->m_pRecord;
    pRecord->SetColumn(&InstanceGuildMemberData::CharName, std::string(strName.c_str()));
    pRecord->ClearAllDirty();

    CMsg* pMsg = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    Msg_WriteByte(pMsg, GUILD_NOTIFY_MEMBER_INFO);
    pMsg->WriteBytes(&dwCharID, 4);
    Msg_WriteByte(pMsg, GUILD_MEMBER_NAME);
    *pMsg << strName.c_str();
    BroadcastToLocalMember(pMsg, 0);
}

// sub_5C50B0
void CGuild::Rename(const std::string& strName)
{
    if (!m_pRecord)
        return;
    m_pRecord->SetColumn(&InstanceGuildData::Name, std::string(strName));
    m_pRecord->ClearAllDirty();

    for (GuildMemberMap::iterator it = m_mapMember.begin(); it != m_mapMember.end(); ++it)
    {
        CGuildMember* pMember = it->second;
        CGObjPC* pPC = Game_FindPCByName(pMember->GetCharName());
        if (Member_PC(pMember) != pPC)
            BSAssertFail();
        if (pPC)
            GObjPC_SendGuildInfo(pPC);
    }

    if (m_pRecord->Alliance)
    {
        CAlliance* pAlliance = GetSingleton_CGuildManager()->FindAlliance(m_pRecord->Alliance);
        if (pAlliance)
            pAlliance->NotifyGuildRenamed(this);
    }

    for (GuildHostileMap::iterator it = m_mapHostile.begin(); it != m_mapHostile.end(); ++it)
    {
        const GUILD_HOSTILE_ENTRY& entry = it->second;
        DWORD dwOther = (DWORD)entry.pWar->Guild[(entry.dwSide + 1) % 2];
        CGuild* pOther = GetSingleton_CGuildManager()->FindGuild(dwOther);
        // BUG(GS-1732): pOther is not checked for NULL.
        pOther->NotifyHostileRenamed(strName, Guild_GetID(this));
    }
}

// sub_5C3B50
void CGuild::OnMemberValueChanged(CMsg* pMsg)
{
    DWORD dwCharID = pMsg->ReadForwardOnly<DWORD>();
    CGuildMember* pMember = FindMember(dwCharID);
    if (!pMember)
        return;
    BYTE byKind = pMsg->ReadForwardOnly<BYTE>();
    DWORD dwValue = pMsg->ReadForwardOnly<DWORD>();

    CMsg* pNotify = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    Msg_WriteByte(pNotify, GUILD_NOTIFY_MEMBER_INFO);
    pNotify->WriteBytes(&dwCharID, 4);
    pNotify->WriteBytes(&byKind, 1);
    switch (byKind)
    {
    case 1:
        pMember->m_pRecord->SetColumn(&InstanceGuildMemberData::CharLevel, (BYTE)dwValue);
        Msg_WriteByte(pNotify, (BYTE)dwValue);
        BroadcastToLocalMember(pNotify, 0);
        break;
    case 2:
        pMember->m_dwState = dwValue;
        Msg_WriteByte(pNotify, (BYTE)dwValue);
        BroadcastToLocalMember(pNotify, 0);
        break;
    case 4:
    case 8:
        BSAssertFail();
        BroadcastToLocalMember(pNotify, 0);
        break;
    default:
        // BUG(GS-1733): the notification is neither sent nor freed.
        BSAssertFail();
        break;
    }
}

// sub_5C3C90
void CGuild::OnInfoChanged(CMsg* pMsg)
{
    BYTE byMask;
    *pMsg >> byMask;
    GuildRecord_ReadFromMsg(byMask, m_pRecord, pMsg);
    CMsg* pNotify = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    Msg_WriteByte(pNotify, GUILD_NOTIFY_GUILD_INFO);
    pNotify->WriteBytes(&byMask, 1);
    GuildRecord_WriteToMsg(pNotify, m_pRecord, byMask);
    BroadcastToLocalMember(pNotify, 0);

    BYTE byAllyMask = 0;
    if (byMask & 2)
        byAllyMask = 1;
    if (byMask & 4)
        byAllyMask |= 2;
    if (byAllyMask)
    {
        CAlliance* pAlliance = GetSingleton_CGuildManager()->FindAlliance(m_pRecord->Alliance);
        if (pAlliance)
            pAlliance->NotifyGuildInfo(this, byAllyMask);
    }
}

// sub_5D1350 / sub_5D13C0
BOOL CGuild::HasMemberWithSiegeAuthority(BYTE byAuthority)
{
    for (GuildMemberMap::iterator it = m_mapMember.begin(); it != m_mapMember.end(); ++it)
    {
        if (GuildMember_GetSiegeAuthority(it->second) == byAuthority)
            return TRUE;
    }
    return FALSE;
}

// sub_5D1120
BOOL CGuild::IsCandidateOfMasterVote(DWORD dwCharID)
{
    for (std::vector<CVote*>::iterator it = m_vecCandidate.begin(); it != m_vecCandidate.end();
         ++it)
    {
        if (!(*it)->m_byKind)
            return (*it)->IsCandidate(dwCharID);
    }
    return FALSE;
}

// sub_5D0090
void CGuildMember::SetCharName(const std::string& strName)
{
    if (!m_pRecord)
    {
        BSAssertFail();
        return;
    }
    m_pRecord->SetColumn(&InstanceGuildMemberData::CharName, std::string(strName));
}

// sub_5C5570
void CGuild::SetMemberCharName(DWORD dwCharID, const std::string& strName)
{
    CGuildMember* pMember = FindMember(dwCharID);
    if (pMember)
        pMember->SetCharName(strName);
}

// sub_5C3EA0
void CGuild::RemoveMember(DWORD dwCharID, BYTE byReason)
{
    GuildMemberMap::iterator it = m_mapMember.find(dwCharID);
    if (it == m_mapMember.end())
        return;

    CGuildMember* pMember = it->second;
    CGObjPC* pPC = Member_PC(pMember);
    if (pPC)
        GObjPC_SetGuild(NULL, pPC);

    CMsg* pMsg = GameMsg_Alloc(MSG_GUILD_NOTIFY);
    Msg_WriteByte(pMsg, GUILD_NOTIFY_MEMBER_LEFT);
    pMsg->WriteBytes(&dwCharID, 4);
    pMsg->WriteBytes(&byReason, 1);
    BroadcastToLocalMember(pMsg, 0);

    if (pPC)
    {
        CMsg* pLeft = GameMsg_Alloc(MSG_GUILD_LEFT_REGION);
        Msg_WriteDword(pLeft, pPC->m_dwGameID);
        GObj_SendToRegion((CGObjChar*)pPC, pLeft);
        GObjPC_RegisterTimedJob(pPC, 2, 1, GUILD_LEAVE_JOB_SECONDS, 1, 0, 0, 0, 0, 0, 0);
    }
    else
    {
        for (GuildMemberMap::iterator itOnline = m_mapMember.begin();
             itOnline != m_mapMember.end(); ++itOnline)
        {
            CGObjPC* pOnline = Member_PC(itOnline->second);
            if (pOnline)
            {
                CTimedJobManager* pJobMgr = (CTimedJobManager*)pOnline->vf374();
                pJobMgr->AddGuildLeaveJob(dwCharID);
                break;
            }
        }
    }

    GuildMember_FreePtr(pMember);
    m_mapMember.erase(it);
    CAlliance* pAlliance = GetSingleton_CGuildManager()->FindAlliance(m_pRecord->Alliance);
    if (pAlliance)
        pAlliance->NotifyGuildInfo(this, 8);
    CountMembers();
}

// sub_5C3770. The member's user slot holds the player in the game server.
void CGuild::AttachPC(CGObjPC* pPC)
{
    if (!pPC)
        return;
    CGuildMember* pMember = FindMember((DWORD)GObj_Cast(pPC)->GetID64());
    if (!pMember)
        return;
    pMember->m_pUser = (CUser*)pPC;
    GObjPC_SetGuild(this, pPC);
}

// sub_5C62E0
WORD Guild_GatherSkillPoints(CGObjPC* pPC, int nPoints)
{
    if (!nPoints || !pPC)
        return 2;
    if (GObj_Cast(pPC)->GetLifeState() != 1)
        return 0x4C07;
    CGuild* pGuild = (CGuild*)pPC->m_pGuildMember;
    if (!pGuild)
        return 0x4C0D;
    if (Guild_GetLevel(pGuild) > 5)
        return 2;
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(0x78F7);
    DWORD dwCharID = (DWORD)GObj_Cast(pPC)->GetID64();
    DWORD dwGuildID = Guild_GetID(pGuild);
    BYTE byKind = 8;
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&dwGuildID, 4);
    pMsg->WriteBytes(&dwCharID, 4);
    pMsg->WriteBytes(&nPoints, 4);
    MainProcess_SendToShardManager(pMsg);
    return 1;
}

// ---------------------------------------------------------------------------------------------
// The alliance invitation check (0xB0FB)

namespace
{
const BYTE TRS_QUERY_ALLIANCE_INVITE    = 6;
const BYTE GUILD_LEVEL_FOR_ALLIANCE     = 2;
} // namespace

// sub_5C6550
WORD GuildManager_CheckAllianceInvite(CGObjPC* pPC, DWORD dwTargetID)
{
    if (!pPC)
        return 2;
    if (pPC->GetLifeState() != 1)
        return 0x4C07;
    CGuild* pGuild = (CGuild*)pPC->m_pGuildMember;
    if (!pGuild)
        return 0x4C0D;
    if (!pGuild->IsMemberMaster((DWORD)pPC->GetID64()))
        return 0x4C1E;
    CGuildManager* pMgr = GetSingleton_CGuildManager();
    CAlliance* pAlliance = pMgr->FindAlliance(Guild_GetAllianceID(pGuild));
    if (pAlliance && pAlliance->GetMasterGuildID() != Guild_GetID(pGuild))
        return 0x4C1E;
    if (Guild_GetLevel(pGuild) < GUILD_LEVEL_FOR_ALLIANCE)
        return 0x4C2A;

    CGObjChar* pTarget = Game_FindObjectByID(dwTargetID);
    if (!pTarget || pTarget->GetLifeState() != 1)
        return 3;
    // BUG(GS-2052): any object of the ID is read as a player (+0x1CBC).
    CGuild* pTargetGuild = (CGuild*)((CGObjPC*)pTarget)->m_pGuildMember;
    if (!pTargetGuild)
        return 0x4C25;
    if (pGuild->IsHostileGuild(Guild_GetID(pTargetGuild)) == TRUE)
        return 0x4C42;
    if (pGuild == pTargetGuild)
        return 0x4C26;
    if (Guild_GetLevel(pTargetGuild) < GUILD_LEVEL_FOR_ALLIANCE)
        return 0x4C2B;
    if (Guild_GetAllianceID(pTargetGuild))
        return 0x4C28;
    if (!pTargetGuild->IsMemberMaster((DWORD)pTarget->GetID64()))
        return 0x4C24;

    DWORD dwGuildID = GObjPC_GetGuildID(pPC);
    return Trs_PostWaitResponse(TRS_QUERY_ALLIANCE_INVITE, 0, pTarget, GObj_Cast(pPC)->m_dwGameID,
                                dwGuildID, 0, 0, 0) ? 1 : 3;
}
