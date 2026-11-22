#include "SR_GameServer/GObjPC_Social.h"

#include <math.h>
#include <string>
#include <string.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/GuildCommon.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/TrainingCampCommon.h"
#include "SR_ShardManager/PackedDateTime.h"
#include "SR_GameServer/BattleArena.h"          // CBattleArenaManager::AreEnemies / WriteToStream
#include "SR_GameServer/AsyncQuery_CharDataLoader.h"
#include "SR_GameServer/FlagWorld.h"
#include "SR_GameServer/FleaMarket.h"
#include "SR_GameServer/Formulae.h"
#include "SR_GameServer/GameExtern.h"
#include "EngineCommon/EngineMath.h"           // Region_GetOffset
#include "SR_GameServer/GameNet.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GCharAbnormalStatusMgr.h"
#include "SR_GameServer/GCharAutoCommandActor.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GItemExpendable.h"
#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/GObjCOS_Summoned.h"
#include "SR_GameServer/GObjNPC.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPCState.h"         // GObjPC_SetPKState
#include "SR_GameServer/GStorageOP.h"
#include "ServerCommon/Guild.h"
#include "SR_GameServer/OpenMarketAgent.h"
#include "SR_GameServer/OverlappedJobMgr.h"
#include "SR_GameServer/Party.h"
#include "SR_GameServer/TradeMgr.h"
#include "SR_GameServer/Transaction.h"

namespace
{

inline CInstancePC* PCRecord(CGObjPC* pPC)
{
    return (CInstancePC*)pPC->m_pRecord;
}

inline CGuildCommon* PCGuild(CGObjPC* pPC)
{
    return (CGuildCommon*)pPC->m_pGuildMember;
}

// The party of a player (Party.h).
inline CParty* PCParty(CGObjPC* pPC)
{
    return (CParty*)pPC->m_pParty;
}

// sub_4E7310 and the like: the update flag of the _Char table (dword_D1FBF4 bit 0).
inline BOOL PCTableUpdatable()
{
    return (CInstancePC::s_TableInfo.m_dwFlags & DBTABLE_UPDATE) != 0;
}

// The opcodes of the murder values.
const WORD MSG_PK_PENALTY_POINT     = 0x30CD;
const WORD MSG_DAILY_PK             = 0x30CE;
const WORD MSG_TOTAL_PK             = 0x30D3;
const WORD MSG_GUILD_INFO           = 0x30FF;

const int PK_PENALTY_POINT_MAX      = 200000;
const int PK_COUNT_MAX              = 15;
// The penalty job of a murderer whose record cannot be inserted (kind 2, 172800 s).
const int PK_PENALTY_JOB_KIND       = 2;
const int PK_PENALTY_JOB_TIME       = 172800;

} // namespace

// ---------------------------------------------------------------------------------------------
// Trade

// sub_4EA050
BOOL GObjPC_CanStartTrade(CGObjPC* pPC)
{
    if (pPC->QB_IsBlocked(0x100))
        return FALSE;
    if (pPC->GetLifeState() != 1)
        return FALSE;
    BYTE* pState = pPC->m_pLifeState;
    if (pState[6] || pState[7] == 1)
        return FALSE;
    if (pPC->m_dwTradeID)
        BSAssertFail();
    return TRUE;
}

// sub_4EA0A0
void GObjPC_SetTradeID(CGObjPC* pPC, DWORD dwTradeID)
{
    pPC->m_dwTradeID = dwTradeID;
    if (dwTradeID)
        GStorage_ProtectItemsFromPenaltyDrop(&pPC->m_Inventory, 1);
    else
        GStorage_ProtectItemsFromPenaltyDrop(&pPC->m_Inventory, 0);
}

// sub_4EA0D0: the parameters of the query type (jump table 0x4EA149): 2, 3, 7 the value; 4, 8
// the value and the three DWORDs; 10 three DWORDs the value points to; 1, 5, 6, 9 nothing;
// other types assert. A job that does not start is deleted.
BOOL Trs_PostWaitResponse(BYTE byQueryType, DWORD dwValue, CGObjChar* pTarget,
                          DWORD dwRequesterID, DWORD dwRequestValue, DWORD dw38, DWORD dw3C,
                          DWORD dw40)
{
    trs_wait_response* pJob = new trs_wait_response(pTarget->m_dwGameID, 0x3080);
    pJob->m_dwRequester = dwRequesterID;
    pJob->m_dwSubjectID = dwRequestValue;
    pJob->m_byQueryType = byQueryType;
    pJob->m_dwTarget = pTarget->m_dwGameID;
    switch (byQueryType)
    {
    case 1:
    case 5:
    case 6:
    case 9:
        break;
    case 2:
    case 3:
    case 7:
        pJob->m_dwParam1 = dwValue;
        break;
    case 4:
    case 8:
        pJob->m_dwParam1 = dwValue;
        pJob->m_dwParam2 = dw38;
        pJob->m_dwParam3 = dw3C;
        pJob->m_dwParam4 = dw40;
        break;
    case 10:
    {
        const DWORD* pdwData = (const DWORD*)dwValue;
        DWORD* pdwJob = (DWORD*)&pJob->m_GuildJob;
        pdwJob[0] = pdwData[0];
        pdwJob[1] = pdwData[1];
        pdwJob[2] = pdwData[2];
        break;
    }
    default:
        BSAssertFail();
        break;
    }
    if (!Trs_Start(pJob))
    {
        delete pJob;
        return FALSE;
    }
    return TRUE;
}

// sub_4E7310
BOOL Trs_Start(transaction* pJob)
{
    if (!g_pOverlappedJobMgr)
        BSAssertFail();
    if (g_pOverlappedJobMgr->Start(pJob) == 1)
        return TRUE;
    pJob->OnFailure(2);
    return FALSE;
}

// ---------------------------------------------------------------------------------------------
// Party

// sub_4EA200
BYTE GObjPC_GetPartyFlags(CGObjChar* pPC)
{
    CGObjPC* pPlayer = static_cast<CGObjPC*>(pPC);
    if (!pPlayer->m_pParty)
        BSAssertFail();
    return PCParty(pPlayer)->m_byType;
}

// sub_4EA230
int GObjPC_GetPartyMemberCount(CGObjChar* pPC)
{
    CGObjPC* pPlayer = static_cast<CGObjPC*>(pPC);
    if (!pPlayer->m_pParty)
        BSAssertFail();
    return (int)PCParty(pPlayer)->m_listMember.size();
}

// sub_4EA260
void GObjPC_SetParty(void* pParty, CGObjPC* pPC)
{
    pPC->m_pParty = pParty;
    if (pParty)
        pPC->m_pLifeState[7] = 2;
    else
        pPC->m_pLifeState[7] = 0;
}

// sub_4EA280
DWORD GObjPC_GetPartyID(CGObj* pPC)
{
    CParty* pParty = PCParty(static_cast<CGObjPC*>(pPC));
    if (!pParty)
        return 0;
    return pParty->m_dwID;
}

// sub_5BDB30: the distance with the Y offset, its square summed as a float.
BOOL Party_IsInShareRange(const GOBJ_PLACE* pPlace, CGObjChar* pChar)
{
    if (!pChar)
        return FALSE;
    CGObj* pObj = GObj_Cast(pChar);
    const GOBJ_PLACE* pCharPlace = (const GOBJ_PLACE*)((const BYTE*)pObj + 0x7C);
    float vFrom[3] = { pCharPlace->x, pCharPlace->y, pCharPlace->z };
    WORD wRegion;
    const WORD* pCharRegion = pObj->GetRegionID(&wRegion);
    float vOffset[3];
    Region_GetOffset(vOffset, &pPlace->x, vFrom, pCharRegion, &pPlace->wRegionID);
    float fSquare = vOffset[1] * vOffset[1] + vOffset[0] * vOffset[0] + vOffset[2] * vOffset[2];
    return sqrt((double)fSquare) <= 1000.0;
}

// sub_4EA5C0
BOOL GObjPC_IsPartyMaster(CGObjPC* pPC)
{
    CParty* pParty = PCParty(pPC);
    if (!pParty)
        return FALSE;
    return pPC->GetJID() == pParty->m_dwMasterJID;
}

// sub_4EACA0: a gold item picked up; the party shares it when its flags share the items, else
// (or when the party does not take it) the player gets it (reason 0x19). More than 1000 is
// saved.
void GObjPC_AddGold(CGObjChar* pPC, int nAmount)
{
    CGObjPC* pPlayer = static_cast<CGObjPC*>(pPC);
    DWORD dwAmount = (DWORD)nAmount;
    if (dwAmount == 0)
        return;
    if (!pPlayer->m_pParty || !(GObjPC_GetPartyFlags(pPlayer) & 2) ||
        !((CParty*)pPlayer->m_pParty)->ShareGold(pPlayer, dwAmount,
                         *(GOBJ_PLACE*)&pPlayer->m_WorldContext.m_dw08))
    {
        pPlayer->OffsetGold((__int64)dwAmount, 0x19, 1, 0);
    }
    if (dwAmount > 1000)
        pPlayer->BackupData(0x80, 0);
}

// ---------------------------------------------------------------------------------------------
// Guild

// sub_4EA290
void GObjPC_SetGuild(void* pGuild, CGObjPC* pPC)
{
    CInstancePC* pRecord = PCRecord(pPC);
    DWORD dwGuildID = 0;
    pPC->m_pGuildMember = pGuild;
    int nOld = pRecord->GuildID;
    if (pGuild)
        dwGuildID = Guild_GetID((CGuild*)pGuild);
    if ((int)dwGuildID == nOld)
        return;
    // BUG(GS-693): stored without the dirty bit of the column group.
    if (PCTableUpdatable())
        pRecord->GuildID = (int)dwGuildID;
    else
        BSAssertFail();
    pPC->NotifyRelations(0x10);
}

// sub_4EA580
DWORD GObjPC_GetGuildID(CGObjPC* pPC)
{
    if (!pPC->m_pGuildMember)
        return 0;
    return Guild_GetID((CGuild*)pPC->m_pGuildMember);
}

// sub_4EA630
DWORD GObjPC_GetAllianceID(CGObjPC* pPC)
{
    if (!pPC->m_pGuildMember)
        return 0;
    return Guild_GetAllianceID((CGuild*)pPC->m_pGuildMember);
}

// sub_4EA670
BYTE GObjPC_GetGuildMercenaryFlags(CGObjPC* pPC)
{
    if (!pPC->m_pGuildMember)
        return 0;
    return (BYTE)PCGuild(pPC)->m_pRecord->MercenaryAttr;
}

// sub_4EB3D0
BYTE GObjPC_GetGuildByte44(CGObjPC* pPC)
{
    if (!pPC->m_pGuildMember)
        return 0;
    return *((BYTE*)pPC->m_pGuildMember + 0x44);
}

// sub_4EA590
BOOL GObjPC_IsGuildMaster(CGObjPC* pPC)
{
    CGuildCommon* pGuild = PCGuild(pPC);
    if (!pGuild)
        return FALSE;
    return pGuild->IsMemberMaster((DWORD)pPC->GetID64());
}

// CGObjPC::vf94 (0x4EA640): the name of the guild, empty without one. Returns what
// STL_string_clear / the name leave in eax.
BOOL CGObjPC::GetGuildName(std::string* pstrName)
{
    pstrName->erase();
    if (m_pGuildMember)
        Guild_GetName((CGuild*)m_pGuildMember, pstrName);
    return (BOOL)m_pGuildMember;
}

// sub_4EA2F0: game ID, guild ID, guild name, nickname in the guild, CurCrestRev of the guild,
// alliance ID, CurCrestRev of the alliance (0 without one), the siege authority and whether
// the byte +0x44 of the guild is 0.
void GObjPC_SendGuildInfo(CGObjPC* pPC)
{
    if (!pPC->m_pGuildMember)
        return;

    std::string strGuildName;
    Guild_GetName((CGuild*)pPC->m_pGuildMember, &strGuildName);
    std::string strNickname;
    DWORD dwAllianceID = Guild_GetAllianceID((CGuild*)pPC->m_pGuildMember);
    DWORD dwAllianceCrest = 0;
    CGuildMember* pMember = PCGuild(pPC)->FindMember((DWORD)pPC->GetID64());
    if (!pMember)
        BSAssertFail();
    const char* pszNickname = pMember->GetNickname();
    strNickname.assign(pszNickname, strlen(pszNickname));
    if (dwAllianceID)
    {
        if (!g_pGuildManager)
            BSAssertFail();
        CAlliance* pAlliance = g_pGuildManager->FindAlliance(dwAllianceID);
        if (pAlliance)
            dwAllianceCrest = Alliance_GetCurCrestRev(pAlliance);
    }

    CMsg* pMsg = GameMsg_Alloc(MSG_GUILD_INFO);
    DWORD dwGuildCrest = PCGuild(pPC)->m_pRecord->CurCrestRev;
    DWORD dwGuildID = GObjPC_GetGuildID(pPC);
    *pMsg << pPC->m_dwGameID;
    *pMsg << dwGuildID;
    *pMsg << strGuildName.c_str();
    *pMsg << strNickname.c_str();
    *pMsg << dwGuildCrest;
    *pMsg << dwAllianceID;
    *pMsg << dwAllianceCrest;
    BYTE byAuthority = GuildMember_GetSiegeAuthority(pMember);
    *pMsg << byAuthority;
    BYTE byFlag = *((BYTE*)pPC->m_pGuildMember + 0x44) == 0;
    *pMsg << byFlag;
    GObj_SendToRegion(pPC, pMsg);
}

// sub_4EB390: the guild of pOther asks its slot 7 for the guild of pChar.
BOOL GObjPC_IsHostileGuild(CGObjChar* pChar, CGObjPC* pOther)
{
    if (!pChar->IsPC())
        return FALSE;
    CGuildCommon* pOtherGuild = PCGuild(pOther);
    CGObjPC* pPC = static_cast<CGObjPC*>(pChar);
    if (!pOtherGuild || !pPC->m_pGuildMember)
        return FALSE;
    return pOtherGuild->IsHostileGuild(Guild_GetID((CGuild*)pPC->m_pGuildMember)) == 1;
}

// ---------------------------------------------------------------------------------------------
// Training camp

// sub_4EA5F0
DWORD GObjPC_GetTrainingCampID(CGObjPC* pPC)
{
    if (!pPC->m_pTrainingCamp)
        return 0;
    // sub_5E4390: the ID (+0x18) of the record (+4) of the object.
    return Guild_GetID((CGuild*)pPC->m_pTrainingCamp);
}

// sub_4EA600
DWORD GObjPC_GetHonorPoint(CGObjPC* pPC)
{
    if (!pPC->m_pTrainingCamp)
        return 0;
    TrainingCampMember* pMember = pPC->m_pTrainingCamp->FindMember((DWORD)pPC->GetID64());
    if (!pMember)
        return 0;
    return pMember->m_pRecord->HonorPoint;
}

// sub_4EA690
int GObjPC_Sub4EA690(CGObjPC* pPC)
{
    pPC->m_COSManager.ApplyMercenaryGuildBonus();
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Enemies

// sub_4EB320 (declared in GCharAbnormalStatusMgr.h): the other is a player in another free
// battle team (or one of the two in team 5); without the flag, members of the same party are
// never enemies.
BOOL GObjPC_CanDamageByAbnormal(CGObjChar* pOwner, CGObjChar* pOther, BYTE bIgnoreParty)
{
    CGObjPC* pPC = static_cast<CGObjPC*>(pOwner);
    if (!pOther || !pOther->IsPC())
        return FALSE;
    CGObjPC* pOtherPC = static_cast<CGObjPC*>(pOther);
    if (!bIgnoreParty && pPC->m_pParty &&
        GObjPC_GetPartyID(pPC) == GObjPC_GetPartyID(pOtherPC))
    {
        return FALSE;
    }
    BYTE byTeam = pPC->m_byFreeBattleTeam;
    BYTE byOtherTeam = pOtherPC->m_byFreeBattleTeam;
    if (!byTeam || !byOtherTeam)
        return FALSE;
    if (byTeam != byOtherTeam)
        return TRUE;
    if (byTeam == 5 || byOtherTeam == 5)
        return TRUE;
    return FALSE;
}

// sub_4EB620: returns what the other's slot 7 left (0) when the other is not a player.
BOOL GObjPC_IsJobEnemyOf(CGObjChar* pPC, CGObjChar* pOther)
{
    BOOL bPC = pOther->IsPC();
    if (!bPC)
        return bPC;
    BYTE byJob = pPC->GetJobState();
    BYTE byOtherJob = pOther->GetJobState();
    if (byJob == 3)
        return byOtherJob == 2;
    if (byJob == 2)
        return byOtherJob == 3 || byOtherJob == 1;
    if (byJob == 1)
        return byOtherJob == 2;
    return FALSE;
}

// CGObjPC::vf339 (0x4EB5C0): the other (a COS stands for its owner) must be a player (both
// asserted).
int CGObjPC::IsJobEnemy(DWORD dwArg1)
{
    CGObjChar* pOther = (CGObjChar*)dwArg1;
    if (pOther->IsCOS() != 1 && pOther->IsPC() != 1)
        BSAssertFail();
    if (pOther->IsCOS() == 1)
        pOther = static_cast<CGObjCOS*>(pOther)->m_pOwner;
    if (pOther->IsPC() != 1)
        BSAssertFail();
    return GObjPC_IsJobEnemyOf(this, pOther);
}

// sub_4E6590: 0 for a missing one, 6 in a siege world while a siege runs, 2 for enemies of a
// running flag world (10 s after its start) or of the arena, then by the caster: an NPC 1 when
// it is a thief / hunter monster the owner's job (3 / 1 thief, 2 hunter) fights, else 4; a
// player (a COS: its owner) 2 for a free battle enemy, 1 for a job enemy wearing a job suit, 5
// for a hostile guild, else 3.
DWORD GObjPC_GetAbnormalPvPValue(CGObjChar* pCaster, CGObjChar* pOwner)
{
    if (!pOwner || !pCaster)
        return 0;
    if (!g_pSiegeFortressMgr)
        BSAssertFail();
    if (g_pSiegeFortressMgr->IsSiegeRunning() == 1)
    {
        if (!g_pGameWorldMgr)
            BSAssertFail();
        GOBJ_POSITION pos;
        CGameWorldMgr* pWorldMgr = g_pGameWorldMgr;
        if (pWorldMgr->IsSiegeWorld(*(DWORD*)pOwner->GetWorldID(&pos)) == 1)
            return 6;
    }
    if (!g_pFlagWorldManager)
        BSAssertFail();
    CFlagWorldManager* pFlagMgr = g_pFlagWorldManager;
    if (*(DWORD*)((BYTE*)pFlagMgr + 0x50) + 10000 <= GetTickCount())
    {
        if (!g_pFlagWorldManager)
            BSAssertFail();
        pFlagMgr = g_pFlagWorldManager;
        GOBJ_POSITION pos;
        if (pFlagMgr->HasWorld((const DWORD*)pOwner->GetWorldID(&pos)) &&
            GetSingleton_CFlagWorldManager()->Sub646160(pOwner, pCaster))
        {
            return 2;
        }
    }
    if (!g_pBattleArenaManager)
        BSAssertFail();
    CBattleArenaManager* pArenaMgr = g_pBattleArenaManager;
    {
        GOBJ_POSITION pos;
        if (BattleArenaManager_HasWorld(pArenaMgr, (const DWORD*)pOwner->GetWorldID(&pos)))
        {
            if (!g_pBattleArenaManager)
                BSAssertFail();
            if (g_pBattleArenaManager->AreEnemies(pOwner, pCaster))
                return 2;
        }
    }
    if (pCaster->IsNPC())
    {
        switch (pOwner->GetJobState())
        {
        case 1:
        case 3:
            if (pCaster->IsThiefMonster())
                return 1;
            if (pCaster->IsHunterMonster())
                return 1;
            break;
        case 2:
            if (pCaster->IsHunterMonster())
                return 1;
            break;
        }
        return 4;
    }
    if (pCaster->IsCOS())
        pCaster = static_cast<CGObjCOS*>(pCaster)->m_pOwner;
    if (!pCaster || !pCaster->IsPC())
        return 0;
    if (GObjPC_CanDamageByAbnormal(pOwner, pCaster, 1))
        return 2;
    CGItem* pSuit = pCaster->GetInventoryItem(8);
    if (pSuit && pSuit->IsJobSuit() && GObjPC_IsJobEnemyOf(pOwner, pCaster))
        return 1;
    return GObjPC_IsHostileGuild(pOwner, static_cast<CGObjPC*>(pCaster)) != 1 ? 3 : 5;
}

// ---------------------------------------------------------------------------------------------
// Murder (PK) values

// sub_4EAE70: a nonzero penalty point is the murder state 2; at 0 the state is 1 while the map
// +0x2030 has entries, else 0 unless the player is dead (life state 2). With murders (TotalPK)
// and no penalty point, a failed penalty job registration sets the point to 1 (state 2).
void GObjPC_OffsetPKPenaltyPoint(int nAmount, CGObjPC* pPC)
{
    if (!nAmount)
        return;
    CInstancePC* pRecord = PCRecord(pPC);
    int nOld = pRecord->PKPenaltyPoint;
    int nValue = nAmount + nOld;
    if (nValue < 0)
        nValue = 0;
    else if (nValue >= PK_PENALTY_POINT_MAX)
        nValue = PK_PENALTY_POINT_MAX;
    if (nValue == nOld)
        return;
    pRecord->SetColumn(&InstancePCData::PKPenaltyPoint, nValue);

    if (PCRecord(pPC)->PKPenaltyPoint)
    {
        GObjPC_SetPKState(pPC, 2);
    }
    else
    {
        if (pPC->m_map2030.size())
            GObjPC_SetPKState(pPC, 1);
        else if (pPC->GetLifeState() != 2)
            GObjPC_SetPKState(pPC, 0);
        if (PCRecord(pPC)->TotalPK > 0)
        {
            DWORD dwNow = 0;
            PackedDateTime_GetLocal(&dwNow);                           // sub_4F9320
            if (!GObjServiceSet_Sub655BE0((GOBJ_SERVICE_SET*)&pPC->m_TimedJobMgr,
                                          PK_PENALTY_JOB_KIND, 0, PK_PENALTY_JOB_TIME,
                                          (int)dwNow, 0, 0, 0, 0, 0, 0))
            {
                // sub_4F95A0: the column setter of PKPenaltyPoint.
                PCRecord(pPC)->SetColumn(&InstancePCData::PKPenaltyPoint, 1);
                GObjPC_SetPKState(pPC, 2);
                LogPrintf(0x2000001, "kek! Penalty ( record intert failed ) -_-; [ID: %s]",
                          pPC->GetCharName());
            }
        }
    }

    CMsg* pMsg = pPC->AllocMsgForPeer(MSG_PK_PENALTY_POINT);
    *pMsg << PCRecord(pPC)->PKPenaltyPoint;
    pPC->SendMsgToPeer(pMsg);
}

// sub_4EAFD0
int GObjPC_OffsetTotalPK(int nAmount, CGObjPC* pPC, BOOL bSave)
{
    CInstancePC* pRecord = PCRecord(pPC);
    int nOld = pRecord->TotalPK;
    int nValue = nOld;
    if (!nAmount)
        return nValue;
    nValue += nAmount;
    if (nValue < 0)
        nValue = 0;
    else if (nValue >= PK_COUNT_MAX)
        nValue = PK_COUNT_MAX;
    if (nValue == nOld)
        return nValue;
    pRecord->SetColumn(&InstancePCData::TotalPK, (short)nValue);
    if (bSave)
        pPC->BackupData(0x80, 0);
    CMsg* pMsg = pPC->AllocMsgForPeer(MSG_TOTAL_PK);
    *pMsg << PCRecord(pPC)->TotalPK;
    pPC->SendMsgToPeer(pMsg);
    return nValue;
}

// sub_4EB080: nothing when TotalPK is 0 already.
void GObjPC_ClearPK(CGObjPC* pPC, BOOL bSave)
{
    CInstancePC* pRecord = PCRecord(pPC);
    if (pRecord->TotalPK == 0)
        return;
    pRecord->SetColumn(&InstancePCData::TotalPK, (short)0);
    PCRecord(pPC)->SetColumn(&InstancePCData::PKPenaltyPoint, 0);
    if (bSave)
        pPC->BackupData(0x80, 0);
    CMsg* pMsg = pPC->AllocMsgForPeer(MSG_TOTAL_PK);
    *pMsg << PCRecord(pPC)->TotalPK;
    pPC->SendMsgToPeer(pMsg);
}

// sub_4EB140: the byte is read signed. The message goes before the save.
void GObjPC_OffsetDailyPK(int nAmount, CGObjPC* pPC, BOOL bSave)
{
    if (!nAmount)
        return;
    if (nAmount > PK_COUNT_MAX)
        nAmount = PK_COUNT_MAX;
    CInstancePC* pRecord = PCRecord(pPC);
    int nOld = (char)pRecord->DailyPK;
    int nValue = nAmount + nOld;
    if (nValue < 0)
        nValue = 0;
    else if (nValue >= PK_COUNT_MAX)
        nValue = PK_COUNT_MAX;
    if (nOld == nValue)
        return;
    pRecord->SetColumn(&InstancePCData::DailyPK, (BYTE)nValue);
    CMsg* pMsg = pPC->AllocMsgForPeer(MSG_DAILY_PK);
    *pMsg << PCRecord(pPC)->DailyPK;
    pPC->SendMsgToPeer(pMsg);
    if (bSave)
        pPC->BackupData(0x80, 0);
}

// sub_4EB200
void GObjPC_OnDayChanged(CGObjPC* pPC)
{
    char chDailyPK = (char)PCRecord(pPC)->DailyPK;
    if (chDailyPK > 0)
        GObjPC_OffsetDailyPK(-(int)chDailyPK, pPC, TRUE);
}

// sub_4EB6B0: the murder of an NPC lowers the penalty point by the level grade (NPC level
// against the player's: 10, 7, 5, 3, 1; another grade asserts and lowers by 0).
void GObjPC_OnKillNPC(CGObjChar* pNPC, CGObjChar* pPC)
{
    CGObjPC* pPlayer = static_cast<CGObjPC*>(pPC);
    if (PCRecord(pPlayer)->PKPenaltyPoint <= 0)
        return;
    int nDelta = 0;
    BYTE byNPCLevel = pNPC->GetLevel();
    BYTE byLevel = pPlayer->GetLevel();
    switch (CFormulae::GetLevelGrade(byNPCLevel, byLevel))
    {
    case 0:
        nDelta = 10;
        break;
    case 1:
        nDelta = 7;
        break;
    case 2:
        nDelta = 5;
        break;
    case 3:
        nDelta = 3;
        break;
    case 4:
        nDelta = 1;
        break;
    default:
        BSAssertFail();
        break;
    }
    GObjPC_OffsetPKPenaltyPoint(-nDelta, pPlayer);
}
