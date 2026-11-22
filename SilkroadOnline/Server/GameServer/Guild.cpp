#include "GameServer/Guild.h"

#include <string>

#include "BSLib/BSDebug.h"
#include "BSLib/Util/TimeSpan.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerFramework/MassiveMsg.h"     // g_pBSNet
#include "GameServer/GameServerExtern.h"    // MainProcess_SendToShardManager
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "GameServer/BuyBackList.h"         // GObjPC_GetRecord
#include "GameServer/GObjPC.h"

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
