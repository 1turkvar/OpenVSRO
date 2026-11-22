#include "SR_GameServer/SiegeFortressCommon.h"
#include "SR_GameServer/SiegeFortressMgr.h"

#include <map>
#include <string>

#include "BSLib/Util/TimeSpan.h"
#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/AsyncQuery_Siege.h"             // AQ_Siege
#include "SR_GameServer/AsyncQuery_CharDataLoader.h"          // CGObjPC::GetGuildID
#include "SR_GameServer/Game.h"                // CGame::GetGameServerIDByIndex
#include "SR_GameServer/GameExtern.h"          // GetSingleton_CGuildManager
#include "SR_GameServer/GObjRelationMgr.h"
#include "SR_GameServer/GameServerExtern.h"    // GetSingleton_CGameWorldMgr
#include "SR_GameServer/GObj.h"                // GObj_Cast
#include "SR_GameServer/GObjPC.h"              // AllocMsgForPeer / SendMsgToPeer
#include "SR_GameServer/GObjSiegeStruct.h"
#include "SR_GameServer/Guild.h"
#include "SR_GameServer/Transaction.h"
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/InstanceItem.h"
#include "ServerCommon/ShardDB.h"               // GetSingleton_CShardDB
#include "ServerCommon/RefDataObj.h"            // RefObjCommon
#include "ServerCommon/RefRecords.h"            // RefSiegeQuest
#include "ServerCommon/ReferenceData.h"
#include "NavMesh_new/RegionID.h"               // RegionID::GetOffsetXZ
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjExtern.h"           // GameReferenceData_GetLevelData
#include "SR_GameServer/Party.h"                // CParty::m_listMember

namespace
{

// The record of the fortress (+0x04; the callers assert it before each read).
inline CInstanceSiegeFortress* AssertedRecord(CInstanceSiegeFortress* pRecord)
{
    if (!pRecord)
        BSAssertFail();
    return pRecord;
}

}  // namespace

// sub_62E550
void SiegeQuestAccumulateDamage_Release(sSiegeQuestAccumulateDamage** ppEntry)
{
    sSiegeQuestAccumulateDamage* pEntry = *ppEntry;
    if (!pEntry)
        return;
    if (pEntry->m_bInUse)
    {
        pEntry->m_bInUse = 0;
        pEntry->m_dwCharID = 0;
        pEntry->m_dwQuestType = 0;
        pEntry->m_byCount = 0;
        g_SiegeQuestAccumulateDamagePool.Free(pEntry);
    }
    *ppEntry = NULL;
}

// CSiegeFortressMgr::dtor (the scalar deleting 0x62E430): the members (m_map30, m_map24,
// m_vec14, m_mapFortress), then g_pSiegeFortressMgr is cleared; here the global is cleared
// before the implicit member destructors run. The fortresses are not deleted.
CSiegeFortressMgr::~CSiegeFortressMgr()
{
    g_pSiegeFortressMgr = NULL;
}

// CSiegeFortressMgr::vf01
BOOL CSiegeFortressMgr::Initialize()
{
    BOOL bResult = LoadFortresses();
    if (!bResult)
        return bResult;
    AddSlot14();
    return TRUE;
}

// sub_62E680: every record of instance table 0x25 (_SiegeFortress, SelectAll on connection 6)
// becomes a CSiegeFortress (operator new 0x100, slot 1 SetRecord) in the map by FortressID.
// BUG(GS-2315): a fortress whose SetRecord fails is neither deleted nor put into the map (a
// leak), and the records of the rest of the list are left unused.
BOOL CSiegeFortressMgr::LoadFortresses()
{
    CDBRecordList listRecord;
    CDBTable* pTable = GetSingleton_CShardDB()->GetTable(0x25);
    if (!pTable)
    {
        LogPrintf(0x2000000, "Can't find Siege Fortress Instance Table");
        return FALSE;
    }
    if (!pTable->SelectAll(6, &listRecord))
    {
        LogPrintf(0x2000000, "Failed to Load Siege Fortress Instance Table");
        return FALSE;
    }
    for (CDBRecordList::iterator it = listRecord.begin(); it != listRecord.end(); ++it)
    {
        CSiegeFortress* pFortress = new CSiegeFortress;
        if (!pFortress->SetRecord(static_cast<CInstanceSiegeFortress*>(*it)))
        {
            LogPrintf(0x2000000, "Failed to Create Siege Fortress Instance");
            return FALSE;
        }
        DWORD dwFortressID = (DWORD)AssertedRecord(pFortress->GetRecord())->FortressID;
        m_mapFortress.insert(FortressMap::value_type(dwFortressID, pFortress));
    }
    return LoadFortressData();
}

// sub_62EAD0 (manager in eax; LoadFortresses): slot 2 (Load) of every fortress; a NULL
// fortress or a failed Load is asserted and ends with FALSE.
BOOL CSiegeFortressMgr::LoadFortressData()
{
    for (FortressMap::iterator it = m_mapFortress.begin(); it != m_mapFortress.end(); ++it)
    {
        CSiegeFortress* pFortress = it->second;
        if (!pFortress || !pFortress->Load())
        {
            BSAssertFail();
            return FALSE;
        }
    }
    return TRUE;
}

// sub_631D10 (manager in eax; Initialize): m_vec14 gets 7 elements (sub_635910 builds an empty
// map on the stack and resizes the vector with it, sub_636EC0).
void CSiegeFortressMgr::AddSlot14()
{
    m_vec14.resize(SIEGE_QUEST_TYPE_COUNT, SiegeQuestCountMap());
}

// sub_6353A0: the binary returns the WORD in ax; the upper half of eax is that of the fortress
// pointer (0 without a fortress).
DWORD CSiegeFortressMgr::Sub6353A0(DWORD dwID)
{
    CSiegeFortress* pFortress = FindFortress(dwID);
    if (!pFortress)
        return 0;
    return ((DWORD)(DWORD_PTR)pFortress & 0xFFFF0000) | pFortress->GetWord10();
}

// sub_62E540
sSiegeQuestAccumulateDamage* SiegeQuestAccumulateDamage_New()
{
    sSiegeQuestAccumulateDamage* pEntry = g_SiegeQuestAccumulateDamagePool.Alloc();
    pEntry->m_bInUse = 1;
    return pEntry;
}

// sub_62E5C0
sSiegeQuestPCStatus* SiegeQuestPCStatus_New()
{
    sSiegeQuestPCStatus* pEntry = g_SiegeQuestPCStatusPool.Alloc();
    pEntry->m_bInUse = 1;
    return pEntry;
}

// sub_62E5D0
void SiegeQuestPCStatus_Release(sSiegeQuestPCStatus** ppEntry)
{
    sSiegeQuestPCStatus* pEntry = *ppEntry;
    if (!pEntry)
        return;
    if (pEntry->m_bInUse)
    {
        pEntry->m_bInUse = 0;
        pEntry->m_dwVictimGameID = 0;
        pEntry->m_dwAttackerID = 0;
        pEntry->m_dwDamage = 0;
        g_SiegeQuestPCStatusPool.Free(pEntry);
    }
    *ppEntry = NULL;
}

// sub_62EBE0. The stream asserts and throws when it is full (CByteStream::Write).
void CSiegeFortressMgr::WriteGuildInfo(CMsgStream* pStream, DWORD dwGuildID)
{
    DWORD dwCollected = 0;
    pStream->Write<BYTE>(0);
    pStream->Write<BYTE>((BYTE)m_mapFortress.size());
    for (FortressMap::iterator it = m_mapFortress.begin(); it != m_mapFortress.end(); ++it)
    {
        if (!it->second)
            BSAssertFail();
        it->second->WriteGuildInfo(pStream, dwGuildID, &dwCollected);
    }
    DWORD dwFlags = IsSiegeRunning();
    if (IsRequestPeriod())
        dwFlags |= 2;
    if (IsTaxPeriod())
        dwFlags |= 4;
    pStream->Write<BYTE>((BYTE)dwFlags);
    pStream->Write<DWORD>(dwCollected);
}

// sub_62ED60
int CSiegeFortressMgr::HasStruct(DWORD dwSpotID)
{
    for (FortressMap::iterator it = m_mapFortress.begin(); it != m_mapFortress.end(); ++it)
    {
        if (!it->second)
            BSAssertFail();
        if (it->second->FindStruct(dwSpotID))
            return 1;
    }
    return 0;
}

// sub_62EDF0: the state is tested as a WORD (ax).
int CSiegeFortressMgr::HasActiveStruct(DWORD dwSpotID)
{
    for (FortressMap::iterator it = m_mapFortress.begin(); it != m_mapFortress.end(); ++it)
    {
        if (!it->second)
            BSAssertFail();
        CGObj* pStruct = it->second->FindStruct(dwSpotID);
        if (pStruct && ((CGObjSiegeStruct*)pStruct)->GetState())
            return 1;
    }
    return 0;
}

// sub_62EB50
BOOL CSiegeFortressMgr::IsSiegeRunning()
{
    return GetSingleton_CMainProcess()->GetShardInfo().bSiegeRunning == 1;
}

// sub_62EB80
BOOL CSiegeFortressMgr::IsRequestPeriod()
{
    return GetSingleton_CMainProcess()->GetShardInfo().bRequestPeriod == 1;
}

// sub_62EBB0
BOOL CSiegeFortressMgr::IsTaxPeriod()
{
    return GetSingleton_CMainProcess()->GetShardInfo().bTaxPeriod == 1;
}

// sub_631FE0: IntroductionModificationPermission is the column of the dirty group 10.
void CSiegeFortressMgr::SetIntroductionPermission(DWORD dwID, BYTE byValue)
{
    CSiegeFortress* pFortress = FindFortress(dwID);
    if (!pFortress)
    {
        BSAssertFail();
        return;
    }
    CInstanceSiegeFortress* pRecord = pFortress->GetRecord();
    if (!pRecord)
    {
        BSAssertFail();
        return;
    }
    pRecord->SetColumn(&InstanceSiegeFortressData::IntroductionModificationPermission, byValue);
}

// sub_631FB0
void CSiegeFortressMgr::SetIntroduction(DWORD dwID, const std::string* pText)
{
    CSiegeFortress* pFortress = FindFortress(dwID);
    if (pFortress)
        pFortress->SetIntroduction(pText);
    else
        BSAssertFail();
}

// NoOp_11 (0x62ED40)
void CSiegeFortressMgr::Broadcast(CMsg* pMsg)
{
    GetSingleton_CGameWorldMgr()->Broadcast(pMsg);
}

// sub_632020 (the job of the kind 3, 0xB05E): {3, 1, NPCHired} for a fortress, else {3, 2, WORD
// 3}. The record is asserted. eax: the send's result.
int CSiegeFortressMgr::Sub632020(CGObjPC* pPC, CMsg* pMsg, CGObjChar* /*pNPC*/)
{
    CMsg* pAck = pPC->AllocMsgForPeer(0xB05E);
    BYTE byValue = 3;
    pAck->WriteBytes(&byValue, 1);
    DWORD dwFortressID;
    *pMsg >> dwFortressID;
    CSiegeFortress* pFortress = FindFortress(dwFortressID);
    if (pFortress)
    {
        BYTE byHired = AssertedRecord(pFortress->GetRecord())->NPCHired;
        byValue = 1;
        pAck->WriteBytes(&byValue, 1);
        pAck->WriteBytes(&byHired, 1);
    }
    else
    {
        WORD wError = 3;
        byValue = 2;
        pAck->WriteBytes(&byValue, 1);
        pAck->WriteBytes(&wError, 2);
    }
    return pPC->SendMsgToPeer(pAck);
}

// sub_630CB0 (the caller: CWicket::vf10 kind 8). The count is read as 0xFF without a record
// (then nothing is stored).
void CSiegeFortressMgr::OnDungeonCreated(DWORD dwFortressID, const DWORD* pdwWorldKey)
{
    CSiegeFortress* pFortress = FindFortress(dwFortressID);
    if (!pFortress)
    {
        BSAssertFail();
        return;
    }
    SiegeFortressDungeon& dungeon = pFortress->GetDungeon();
    dungeon.m_by40 = 1;
    if (pFortress->IsOnThisServer() == TRUE)
    {
        CInstanceSiegeFortress* pRecord = pFortress->GetRecord();
        BYTE byCount = (BYTE)((pRecord ? pRecord->CreatedDungeonCount : 0xFF) + 1);
        if (pRecord)
            DBRecord_SetColumn(pRecord, CInstanceSiegeFortress::s_TableInfo,
                               pRecord->CreatedDungeonCount, byCount, 9);
        dungeon.m_dw04 = *pdwWorldKey;
        DWORD dwCharID = 0;
        CGObjPC* pPC = CGame::FindPCByJID(dungeon.m_Param.m_dw0);
        if (pPC)
            dwCharID = (DWORD)pPC->GetID64();       // slot 224, the low DWORD
        GetSingleton_CLogBuilder()->LogSiegeFortress(dwFortressID, NULL, 12, dwCharID, 0, 0);
    }
    DWORD dwGuildID = (DWORD)AssertedRecord(pFortress->GetRecord())->GuildID;
    CGuild* pGuild = GetSingleton_CGuildManager()->FindGuild(dwGuildID);
    if (!pGuild)
    {
        BSAssertFail();
        LogPrintf(0x2000001, "Create dungeon. Not found Guild[%d]",
                  AssertedRecord(pFortress->GetRecord())->GuildID);
        return;
    }
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    if (!pMsg)
        return;
    pMsg->SetOpcode(0x385F);
    BYTE byKind = 21;
    pMsg->WriteBytes(&byKind, 1);
    CGuildManager* pGuildMgr = GetSingleton_CGuildManager();
    CAlliance* pAlliance = pGuildMgr->FindAlliance(pGuild->GetAllianceIDChecked());
    if (pAlliance)
        pAlliance->BroadcastMsg(pMsg);
    else
        pGuild->BroadcastToLocalMember(pMsg, 0);
}

// sub_630E50 (the callers: sub_5F7B50 / sub_5F80B0, CGameWorldMgr, for the worlds of the kind 8)
void CSiegeFortressMgr::CloseDungeon(DWORD dwFortressID)
{
    CSiegeFortress* pFortress = FindFortress(dwFortressID);
    if (!pFortress)
    {
        BSAssertFail();
        return;
    }
    SiegeFortressDungeon& dungeon = pFortress->GetDungeon();
    if (!dungeon.m_by40)
        return;
    dungeon.m_by40 = 0;
    if (pFortress->IsOnThisServer() == TRUE)
    {
        pFortress->PostQuery7();
        dungeon.m_by41 = 0;
        GetSingleton_CLogBuilder()->LogSiegeFortress(dwFortressID, NULL, 13, 0, 0, 0);
    }
    DWORD dwGuildID = (DWORD)AssertedRecord(pFortress->GetRecord())->GuildID;
    CGuild* pGuild = GetSingleton_CGuildManager()->FindGuild(dwGuildID);
    if (!pGuild)
    {
        BSAssertFail();
        LogPrintf(0x2000001, "Close dungeon. Not found Guild[%d]",
                  AssertedRecord(pFortress->GetRecord())->GuildID);
        return;
    }
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    if (!pMsg)
        return;
    pMsg->SetOpcode(0x385F);
    BYTE byKind = 22;
    pMsg->WriteBytes(&byKind, 1);
    CGuildManager* pGuildMgr = GetSingleton_CGuildManager();
    CAlliance* pAlliance = pGuildMgr->FindAlliance(pGuild->GetAllianceIDChecked());
    if (pAlliance)
        pAlliance->BroadcastMsg(pMsg);
    else
        pGuild->BroadcastToLocalMember(pMsg, 0);
}

// ---------------------------------------------------------------------------------------------
// The siege quests (0x630F90 .. 0x631D10)

// sub_630F90
int CSiegeFortressMgr::GetSiegeQuestType(CGObjChar* pChar)
{
    if (!pChar)
    {
        BSAssertFail();
        return 0;
    }
    if (pChar->IsSiegeStructType2())
        return 1;
    if (pChar->IsSiegeStructType3())
        return 2;
    if (pChar->IsSiegeStructType1())
        return 3;
    if (pChar->IsSiegeObjectType2())
        return 4;
    if (pChar->IsSiegeStructType5())
        return 5;
    if (pChar->IsSiegeObjectType1() || pChar->IsSiegeObjectType4())
        return 6;
    return pChar->IsPC() != 0 ? 7 : 0;
}

// Inlined in sub_631900, sub_6317D0, sub_631A80 and sub_631BD0.
__int64 CSiegeFortressMgr::GetSiegeQuestKey(CGObjChar* pChar)
{
    if (pChar->IsPC())
        return pChar->GetID64();
    return -(__int64)pChar->GetGameID();
}

// sub_631900
sSiegeQuestPCStatus* CSiegeFortressMgr::FindTopAttacker(CGObjChar* pChar)
{
    if (!pChar)
    {
        BSAssertFail();
        return NULL;
    }
    SiegeQuestTopMap::iterator it = m_map30.find(GetSiegeQuestKey(pChar));
    if (it == m_map30.end())
        return NULL;
    return it->second;
}

// sub_6319A0
sSiegeQuestAccumulateDamage* CSiegeFortressMgr::AddQuestKill(DWORD dwCharID, int nQuestType)
{
    if (nQuestType <= SIEGE_QUEST_TYPE_COUNT && nQuestType)
    {
        SiegeQuestCountMap& counts = m_vec14.at(nQuestType - 1);
        sSiegeQuestAccumulateDamage* pEntry = counts[dwCharID];
        if (!pEntry)
        {
            pEntry = SiegeQuestAccumulateDamage_New();
            if (pEntry)
            {
                pEntry->m_dwCharID = dwCharID;
                pEntry->m_dwQuestType = nQuestType;
                counts[dwCharID] = pEntry;
            }
        }
        if (pEntry)
        {
            ++pEntry->m_byCount;
            return pEntry;
        }
    }
    BSAssertFail();
    return NULL;
}

// sub_631A30
void CSiegeFortressMgr::UpdateTopAttacker(sSiegeQuestPCStatus* pStatus, __int64 nVictimKey)
{
    if (!pStatus)
    {
        BSAssertFail();
        return;
    }
    sSiegeQuestPCStatus* pTop = m_map30[nVictimKey];
    if (!pTop || (pTop->m_dwAttackerID != pStatus->m_dwAttackerID
                  && pTop->m_dwDamage < pStatus->m_dwDamage))
        m_map30[nVictimKey] = pStatus;
}

// sub_6317D0: only an attacking player and a victim with a quest type count.
void CSiegeFortressMgr::AddQuestDamage(CGObjChar* pAttacker, CGObjChar* pChar, int nDamage)
{
    if (!pAttacker || !pChar)
    {
        BSAssertFail();
        return;
    }
    if (!pAttacker->IsPC() || !GetSiegeQuestType(pChar))
        return;
    __int64 nVictimKey = GetSiegeQuestKey(pChar);
    SiegeQuestDamageMap& damage = m_map24[nVictimKey];
    sSiegeQuestPCStatus* pStatus = damage[(DWORD)pAttacker->GetID64()];
    if (pStatus)
    {
        pStatus->m_dwDamage += nDamage;
    }
    else
    {
        pStatus = SiegeQuestPCStatus_New();
        if (!pStatus)
        {
            BSAssertFail();
            return;
        }
        pStatus->m_dwVictimGameID = pChar->GetGameID();
        pStatus->m_dwAttackerID = (DWORD)pAttacker->GetID64();
        pStatus->m_dwDamage = nDamage;
        damage[(DWORD)pAttacker->GetID64()] = pStatus;
    }
    UpdateTopAttacker(pStatus, nVictimKey);
}

// sub_631BD0
void CSiegeFortressMgr::RemoveTopAttacker(CGObjChar* pChar)
{
    if (!pChar)
    {
        BSAssertFail();
        return;
    }
    SiegeQuestTopMap::iterator it = m_map30.find(GetSiegeQuestKey(pChar));
    if (it != m_map30.end())
        m_map30.erase(it);
}

// sub_631A80
void CSiegeFortressMgr::ClearQuestDamage(CGObjChar* pChar)
{
    if (!pChar)
    {
        BSAssertFail();
        return;
    }
    SiegeQuestVictimMap::iterator it = m_map24.find(GetSiegeQuestKey(pChar));
    if (it == m_map24.end())
        return;
    SiegeQuestDamageMap& damage = it->second;
    for (SiegeQuestDamageMap::iterator itDamage = damage.begin(); itDamage != damage.end();
         ++itDamage)
        SiegeQuestPCStatus_Release(&itDamage->second);
    damage.clear();
    m_map24.erase(it);
    RemoveTopAttacker(pChar);
}

// sub_631C70
void CSiegeFortressMgr::ResetQuestKills(int nQuestType, DWORD dwCharID)
{
    if (nQuestType > SIEGE_QUEST_TYPE_COUNT || !nQuestType)
    {
        BSAssertFail();
        return;
    }
    SiegeQuestCountMap& counts = m_vec14.at(nQuestType - 1);
    SiegeQuestCountMap::iterator it = counts.find(dwCharID);
    if (it == counts.end())
    {
        BSAssertFail();
        return;
    }
    sSiegeQuestAccumulateDamage* pEntry = it->second;
    if (!pEntry)
    {
        BSAssertFail();
        return;
    }
    pEntry->m_byCount = 0;
}

namespace
{

// The member checks of sub_6313E0 / sub_631630: alive (slot 62 is 1), in the world of the
// player (slot 5) and within 1000 of him (the X / Z offset).
BOOL SiegeQuest_IsMemberInRange(CGObjPC* pMember, CGObjPC* pPC)
{
    if (pMember->GetLifeState() != 1)
        return FALSE;
    GOBJ_POSITION posPC;
    GOBJ_POSITION posMember;
    DWORD dwWorld = *(DWORD*)pPC->GetWorldID(&posPC);
    if (dwWorld != *(DWORD*)pMember->GetWorldID(&posMember))
        return FALSE;
    Vector3 vMember = GObj_Cast(pMember)->GetPlace().pos;
    Vector3 vPC = GObj_Cast(pPC)->GetPlace().pos;
    WORD wMemberRegion;
    WORD wPCRegion;
    const WORD* pMemberRegion = GObj_Cast(pMember)->GetRegionID(&wMemberRegion);
    const WORD* pPCRegion = GObj_Cast(pPC)->GetRegionID(&wPCRegion);
    Vector3 vOffset;
    RegionID::GetOffsetXZ(&vOffset, &vPC, &vMember, pPCRegion, pMemberRegion);
    return vOffset.Length() <= 1000.0;
}

}  // namespace

// sub_6313E0
void CSiegeFortressMgr::GiveQuestItemToParty(CParty* pParty, CGObjPC* pPC, DWORD dwFortressID,
                                             DWORD dwRefItemID, DWORD dwCount)
{
    if (!pPC || !pParty)
    {
        BSAssertFail();
        return;
    }
    const RefObjCommon* pRef = reinterpret_cast<CReferenceData*>(
        GetSingleton_CGameReferenceData())->FindRefObj(dwRefItemID);
    if (!pRef)
    {
        BSAssertFail();
        return;
    }
    for (PartyMemberList::iterator it = pParty->m_listMember.begin();
         it != pParty->m_listMember.end(); ++it)
    {
        sPartyMember* pMember = *it;
        if (!pMember)
        {
            BSAssertFail();
            return;
        }
        CGObjPC* pMemberPC = CGame::FindPCByJID(pMember->m_Info.m_dwID);
        if (!pMemberPC || !SiegeQuest_IsMemberInRange(pMemberPC, pPC))
            continue;
        DWORD dwResult = 1;     // AddItem_EXT's result (its low WORD is tested)
        pMemberPC->AddItem_EXT(0, pRef->CodeName128.c_str(), dwCount, &dwResult, 6, 0, 0, 0, 0,
                               1, 0, 0);
        BYTE byOperation;
        if ((WORD)dwResult == 1)
        {
            byOperation = 26;
        }
        else
        {
            CMsg* pMsg = pMemberPC->AllocMsgForPeer(0x385F);
            if (!pMsg)
            {
                BSAssertFail();
                return;
            }
            BYTE byKind = 24;
            pMsg->WriteBytes(&byKind, 1);
            pMemberPC->SendMsgToPeer(pMsg);
            byOperation = 27;
        }
        CLogBuilder* pLog = GetSingleton_CLogBuilder();
        pLog->LogSiegeFortress(dwFortressID, "Item", byOperation,
                               (DWORD)pMemberPC->GetID64(), dwRefItemID, dwCount);
    }
}

// sub_631630: the skill points go to OffsetExpPoint as a sign-extended 64-bit value (the low
// and high DWORD in the fourth and fifth argument).
void CSiegeFortressMgr::GiveQuestSPToParty(CParty* pParty, DWORD dwFortressID, CGObjPC* pPC,
                                           int nSP)
{
    if (!pPC || !pParty)
    {
        BSAssertFail();
        return;
    }
    for (PartyMemberList::iterator it = pParty->m_listMember.begin();
         it != pParty->m_listMember.end(); ++it)
    {
        sPartyMember* pMember = *it;
        if (!pMember)
        {
            BSAssertFail();
            return;
        }
        CGObjPC* pMemberPC = CGame::FindPCByJID(pMember->m_Info.m_dwID);
        if (!pMemberPC || !SiegeQuest_IsMemberInRange(pMemberPC, pPC))
            continue;
        pMemberPC->OffsetExpPoint(0, 0, 0, nSP, nSP < 0 ? -1 : 0, 0);
        CLogBuilder* pLog = GetSingleton_CLogBuilder();
        pLog->LogSiegeFortress(dwFortressID, "Skill Point", 26, (DWORD)pMemberPC->GetID64(), 0,
                               (DWORD)nSP);
    }
}

// sub_631050: the kill of a victim with a quest type; the top attacker (or, when he is
// offline, the killer) counts it, then every quest row of the type whose target count he has
// reached gives its rewards (item 1, skill points 2; to his party when he has one) and a row that
// does not accumulate starts his count again.
void CSiegeFortressMgr::OnQuestKill(DWORD dwFortressID, CGObjChar* pAttacker, CGObjChar* pChar,
                                    int nQuestType)
{
    if (!pAttacker || !pChar)
    {
        BSAssertFail();
        return;
    }
    if (!nQuestType || nQuestType > SIEGE_QUEST_TYPE_COUNT)
        return;
    if (nQuestType == 6 && !IsSiegeRunning())
        return;
    sSiegeQuestPCStatus* pTop = FindTopAttacker(pChar);
    if (!pTop)
    {
        BSAssertFail();
        return;
    }
    sSiegeQuestAccumulateDamage* pCount = AddQuestKill(pTop->m_dwAttackerID, nQuestType);
    if (!pCount)
    {
        BSAssertFail();
        return;
    }
    // BUG(GS-2332): with the top attacker offline the killer gets the rewards and the count
    // reset below uses the killer's CharID: the top attacker's count stays (asserted when the
    // killer has no count of the type).
    CGObjPC* pPC = CGame::FindPCByCharID(pTop->m_dwAttackerID);
    if (!pPC)
        pPC = (CGObjPC*)pAttacker;
    ClearQuestDamage(pChar);

    CReferenceData* pRefData =
        reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData());
    typedef CReferenceData::RefSiegeQuestMap QuestMap;
    typedef CReferenceData::RefSiegeQuestRewardMap RewardMap;
    std::pair<QuestMap::iterator, QuestMap::iterator> quests =
        pRefData->m_mmapSiegeQuest.equal_range((int)(BYTE)nQuestType);
    for (QuestMap::iterator itQuest = quests.first; itQuest != quests.second; ++itQuest)
    {
        const RefSiegeQuest* pQuest = itQuest->second;
        if (!pQuest)
        {
            BSAssertFail();
            return;
        }
        if (pCount->m_byCount != pQuest->RewardConditionTargetCount)
            continue;
        pRefData = reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData());
        std::pair<RewardMap::iterator, RewardMap::iterator> rewards =
            pRefData->m_mmapSiegeQuestReward.equal_range(pQuest->QuestID);
        for (RewardMap::iterator it = rewards.first; it != rewards.second; ++it)
        {
            const RefSiegeQuestRewardData* pReward = it->second;
            if (!pReward)
            {
                BSAssertFail();
                return;
            }
            if (pReward->RewardType == 1)
            {
                if (pPC->m_pParty)
                {
                    GiveQuestItemToParty(pPC->m_pParty, pPC, dwFortressID, pReward->RewardRefID,
                                         pReward->RewardValue);
                    continue;
                }
                const RefObjCommon* pRef = reinterpret_cast<CReferenceData*>(
                    GetSingleton_CGameReferenceData())->FindRefObj(pReward->RewardRefID);
                if (!pRef)
                {
                    BSAssertFail();
                    return;
                }
                DWORD dwResult = 1;     // AddItem_EXT's result (its low WORD is tested)
                pPC->AddItem_EXT(0, pRef->CodeName128.c_str(), pReward->RewardValue, &dwResult,
                                 6, 0, 0, 0, 0, 1, 0, 0);
                BYTE byOperation;
                if ((WORD)dwResult == 1)
                {
                    byOperation = 26;
                }
                else
                {
                    CMsg* pMsg = pPC->AllocMsgForPeer(0x385F);
                    if (!pMsg)
                    {
                        BSAssertFail();
                        return;
                    }
                    BYTE byKind = 24;
                    pMsg->WriteBytes(&byKind, 1);
                    pPC->SendMsgToPeer(pMsg);
                    byOperation = 27;
                }
                CLogBuilder* pLog = GetSingleton_CLogBuilder();
                pLog->LogSiegeFortress(dwFortressID, "Item", byOperation,
                                       (DWORD)pPC->GetID64(), pReward->RewardRefID,
                                       pReward->RewardValue);
            }
            else if (pReward->RewardType == 2)
            {
                // The skill points per GUST_Mob_Exp (+0x1C) of the level row: a party shares
                // those of its average level by its member count (unsigned division).
                CParty* pParty = pPC->m_pParty;
                if (pParty)
                {
                    const BYTE* pLevelData = GameReferenceData_GetLevelData(
                        GetSingleton_CGameReferenceData(), (int)pParty->m_dwAvgLevel);
                    if (!pLevelData)
                    {
                        BSAssertFail();
                        return;
                    }
                    DWORD dwSP = *(const DWORD*)(pLevelData + 0x1C) * pReward->RewardValue
                                 / (DWORD)pParty->m_listMember.size();
                    GiveQuestSPToParty(pParty, dwFortressID, pPC, (int)dwSP);
                    continue;
                }
                const BYTE* pLevelData = GameReferenceData_GetLevelData(
                    GetSingleton_CGameReferenceData(), pPC->GetLevel());
                if (!pLevelData)
                {
                    BSAssertFail();
                    return;
                }
                int nSP = *(const int*)(pLevelData + 0x1C) * pReward->RewardValue;
                pPC->OffsetExpPoint(0, 0, 0, nSP, 0, 0);
                CLogBuilder* pLog = GetSingleton_CLogBuilder();
                pLog->LogSiegeFortress(dwFortressID, "Skill Point", 26, (DWORD)pPC->GetID64(),
                                       (DWORD)nSP, 0);
            }
        }
        if (!pQuest->IsAccumulation)
            ResetQuestKills(nQuestType, (DWORD)pPC->GetID64());
    }
}

// The owner check of the tax / NPC jobs: the fortress's owner guild is the player's guild and
// the player (slot 224, the low DWORD) is its master. 0, 0x2806 (not the owner guild) or 0x2807
// (not the master).
static WORD SiegeJob_CheckOwnerMaster(CSiegeFortress* pFortress, CGObjPC* pPC)
{
    CGuild* pGuild = pFortress->GetOwnerGuild();
    if (!pGuild || pGuild->GetID() != pPC->GetGuildID())
        return 0x2806;
    if (!pGuild->IsMemberMaster((DWORD)pPC->GetID64()))
        return 0x2807;
    return 0;
}

// sub_62F4E0 (the job of the kind 0, 0xB05E; packet in eax, manager and player pushed): {0, 1,
// WriteTaxInfo} for a fortress, else {0, 2, WORD 3}. A tax income (slot 4) that differs from the
// record's Tax is saved first (PostTaxAccumulate; "Failed Update Accumulated Tax[COLLECT_TAX] 2"
// when it fails) and set to the record's Tax (slot 5), then logged. eax: the send's result.
int CSiegeFortressMgr::Sub62F4E0(CGObjPC* pPC, CMsg* pMsg, CGObjChar* /*pNPC*/)
{
    CMsg* pAck = pPC->AllocMsgForPeer(0xB05E);
    BYTE byValue = 0;
    pAck->WriteBytes(&byValue, 1);
    DWORD dwFortressID;
    *pMsg >> dwFortressID;
    CSiegeFortress* pFortress = FindFortress(dwFortressID);
    if (pFortress)
    {
        byValue = 1;
        pAck->WriteBytes(&byValue, 1);
        pFortress->WriteTaxInfo(pAck);
        __int64 nTax = AssertedRecord(pFortress->GetRecord())->Tax;
        if (pFortress->GetTaxIncome() != nTax)
        {
            if (!pFortress->PostTaxAccumulate())
                LogPrintf(0x2000000, "Failed Update Accumulated Tax[COLLECT_TAX] 2");
            pFortress->SetTaxIncome(AssertedRecord(pFortress->GetRecord())->Tax);
            LogPrintf(0x2000001, "Before COLLECT_TAX DB work 2 :: CurrentTax = %I64d",
                      AssertedRecord(pFortress->GetRecord())->Tax);
        }
    }
    else
    {
        WORD wError = 3;
        byValue = 2;
        pAck->WriteBytes(&byValue, 1);
        pAck->WriteBytes(&wError, 2);
    }
    return pPC->SendMsgToPeer(pAck);
}

// sub_62F640 (the job of the kind 1, 0xB05E; packet in eax, player in edi, manager pushed): the
// fortress ID and the new tax ratio (-20 .. 20, else 0x2815). Outside the tax period 0x2808, no
// fortress 3, the same ratio 0x2838, the owner check, else PostTaxRatio: its non-zero result
// is returned without an answer; 0 becomes the error 2. The error: {1, 2, WORD error}.
int CSiegeFortressMgr::Sub62F640(CGObjPC* pPC, CMsg* pMsg, CGObjChar* /*pNPC*/)
{
    DWORD dwFortressID;
    short nTaxRatio;
    *pMsg >> dwFortressID;
    *pMsg >> nTaxRatio;
    DWORD dwError;
    if ((WORD)(nTaxRatio + 20) > 40)
    {
        dwError = 0x2815;
    }
    else if (!IsTaxPeriod())
    {
        dwError = 0x2808;
    }
    else
    {
        CSiegeFortress* pFortress = FindFortress(dwFortressID);
        if (!pFortress)
        {
            dwError = 3;
        }
        else if ((short)pFortress->GetTaxRatio() == nTaxRatio)
        {
            dwError = 0x2838;
        }
        else
        {
            dwError = SiegeJob_CheckOwnerMaster(pFortress, pPC);
            if (!dwError)
            {
                int nResult = pFortress->PostTaxRatio(pPC, nTaxRatio);
                if (nResult)
                    return nResult;
                dwError = 2;
            }
        }
    }
    CMsg* pAck = pPC->AllocMsgForPeer(0xB05E);
    BYTE byKind = 1;
    BYTE byResult = 2;
    pAck->WriteBytes(&byKind, 1);
    pAck->WriteBytes(&byResult, 1);
    pAck->WriteBytes(&dwError, 2);
    return pPC->SendMsgToPeer(pAck);
}

// sub_62F7C0 (the job of the kind 2, 0xB05E; packet in eax, player in edi, manager pushed): the
// fortress ID and the tax to collect (a negative QWORD becomes 0). Outside the tax period
// 0x2808, no fortress 3, the owner check, else PostTaxCollect (its non-zero result returned
// without an answer; 0: error 2). The error: {2, 2, WORD error}.
int CSiegeFortressMgr::Sub62F7C0(CGObjPC* pPC, CMsg* pMsg, CGObjChar* /*pNPC*/)
{
    DWORD dwFortressID;
    __int64 nTax;
    *pMsg >> dwFortressID;
    *pMsg >> nTax;
    if (nTax < 0)
        nTax = 0;
    DWORD dwError;
    if (!IsTaxPeriod())
    {
        dwError = 0x2808;
    }
    else
    {
        CSiegeFortress* pFortress = FindFortress(dwFortressID);
        if (!pFortress)
        {
            dwError = 3;
        }
        else
        {
            dwError = SiegeJob_CheckOwnerMaster(pFortress, pPC);
            if (!dwError)
            {
                int nResult = pFortress->PostTaxCollect(pPC, nTax);
                if (nResult)
                    return nResult;
                dwError = 2;
            }
        }
    }
    CMsg* pAck = pPC->AllocMsgForPeer(0xB05E);
    BYTE byKind = 2;
    BYTE byResult = 2;
    pAck->WriteBytes(&byKind, 1);
    pAck->WriteBytes(&byResult, 1);
    pAck->WriteBytes(&dwError, 2);
    return pPC->SendMsgToPeer(pAck);
}

// sub_632100 (the job of the kind 4, 0xB05E; packet in eax, player in edi, manager pushed): the
// fortress ID and the NPC bits to hire. While a siege runs 0x2818, no fortress 3, the owner
// check, a bit already hired 0x2809, less than 30000 gold of the player 0x280F, less than 3000
// GatheredSP of the guild 0x280E (its record is read unchecked), else PostHiredNPC with the old
// and the new bits (its non-zero result returned without an answer; 0: error 2). The error:
// {4, 2, WORD error}.
int CSiegeFortressMgr::Sub632100(CGObjPC* pPC, CMsg* pMsg, CGObjChar* /*pNPC*/)
{
    DWORD dwFortressID;
    BYTE byHire;
    *pMsg >> dwFortressID;
    *pMsg >> byHire;
    DWORD dwError;
    if (IsSiegeRunning())
    {
        dwError = 0x2818;
    }
    else
    {
        CSiegeFortress* pFortress = FindFortress(dwFortressID);
        if (!pFortress)
        {
            dwError = 3;
        }
        else
        {
            dwError = SiegeJob_CheckOwnerMaster(pFortress, pPC);
            if (!dwError)
            {
                BYTE byHired = pFortress->GetNPCHired();
                if (byHired & byHire)
                {
                    dwError = 0x2809;
                }
                else if (pPC->GetPCRecord()->RemainGold < 30000)
                {
                    dwError = 0x280F;
                }
                else if (pFortress->GetOwnerGuild()->m_pRecord->GatheredSP < 3000)
                {
                    dwError = 0x280E;
                }
                else
                {
                    int nResult = pFortress->PostHiredNPC(pPC, byHire | byHired);
                    if (nResult)
                        return nResult;
                    dwError = 2;
                }
            }
        }
    }
    CMsg* pAck = pPC->AllocMsgForPeer(0xB05E);
    BYTE byKind = 4;
    BYTE byResult = 2;
    pAck->WriteBytes(&byKind, 1);
    pAck->WriteBytes(&byResult, 1);
    pAck->WriteBytes(&dwError, 2);
    return pPC->SendMsgToPeer(pAck);
}

// sub_6351F0 (manager in eax; the closing of a server cord): every fortress of this server
// saves its tax (PostTaxAccumulate, the result ignored) and logs it. eax: the iterator leftover
// (ignored).
void CSiegeFortressMgr::OnServerClosed()
{
    for (FortressMap::iterator it = m_mapFortress.begin(); it != m_mapFortress.end(); ++it)
    {
        CSiegeFortress* pFortress = it->second;
        if (!pFortress || !pFortress->IsOnThisServer())
            continue;
        pFortress->PostTaxAccumulate();
        LogPrintf(0x2000001, "At Shutdown Server, Save Siege data :: CurrentTax = %I64d",
                  AssertedRecord(pFortress->GetRecord())->Tax);
    }
}

// sub_6322A0 (the job of the kind 5, 0xB05E). The schedule is the shard information's
// SYSTEMTIME +0x28 (the previous siege begin) and +0x38 (the next one); each WORD goes as its low
// byte.
int CSiegeFortressMgr::Sub6322A0(CGObjPC* pPC, CMsg* pMsg, CGObjChar* /*pNPC*/)
{
    CMsg* pAck = pPC->AllocMsgForPeer(0xB05E);
    BYTE byValue = 5;
    pAck->WriteBytes(&byValue, 1);
    DWORD dwFortressID;
    *pMsg >> dwFortressID;
    CSiegeFortress* pFortress = FindFortress(dwFortressID);
    if (pFortress)
    {
        const sShardInfo& info = GetSingleton_CMainProcess()->GetShardInfo();
        BYTE abySchedule[10];
        abySchedule[0] = (BYTE)info.stPrevSiegeBegin.wMonth;
        abySchedule[1] = (BYTE)info.stPrevSiegeBegin.wDay;
        abySchedule[2] = (BYTE)info.stPrevSiegeBegin.wDayOfWeek;
        abySchedule[3] = (BYTE)info.stPrevSiegeBegin.wHour;
        abySchedule[4] = (BYTE)info.stPrevSiegeBegin.wMinute;
        abySchedule[5] = (BYTE)info.stSiegeBegin.wMonth;
        abySchedule[6] = (BYTE)info.stSiegeBegin.wDay;
        abySchedule[7] = (BYTE)info.stSiegeBegin.wDayOfWeek;
        abySchedule[8] = (BYTE)info.stSiegeBegin.wHour;
        abySchedule[9] = (BYTE)info.stSiegeBegin.wMinute;
        byValue = 1;
        pAck->WriteBytes(&byValue, 1);
        for (int i = 0; i < 10; ++i)
            pAck->WriteBytes(&abySchedule[i], 1);   // one byte per write, like the binary
        pFortress->WriteHasOpenRequest(pAck);
    }
    else
    {
        DWORD dwError = 3;
        byValue = 2;
        pAck->WriteBytes(&byValue, 1);
        pAck->WriteBytes(&dwError, 2);
    }
    return pPC->SendMsgToPeer(pAck);
}

// sub_5C32D0
CSiegeFortress* CSiegeFortressMgr::FindFortressOfGuild(DWORD dwGuildID)
{
    for (FortressMap::iterator it = m_mapFortress.begin(); it != m_mapFortress.end(); ++it)
    {
        CSiegeFortress* pFortress = it->second;
        CInstanceSiegeFortress* pRecord = pFortress->GetRecord();
        if (!pRecord)
            BSAssertFail();
        BOOL bMatch;
        if (pFortress->GetRecord()->TempGuildID)
        {
            if (!pFortress->GetRecord())
                BSAssertFail();
            bMatch = (DWORD)pFortress->GetRecord()->TempGuildID == dwGuildID;
        }
        else
        {
            if (!pFortress->GetRecord())
                BSAssertFail();
            bMatch = (DWORD)pFortress->GetRecord()->GuildID == dwGuildID;
        }
        if (bMatch)
            return pFortress;
    }
    return NULL;
}
