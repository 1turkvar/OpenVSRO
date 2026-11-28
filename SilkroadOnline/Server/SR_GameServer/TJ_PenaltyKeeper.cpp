#include "SR_GameServer/TJ_PenaltyKeeper.h"
#include "SR_GameServer/UsedItemLimit.h"         // CCompositeItemWork

#include <string>

#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/AsyncQuery.h"              // AQ_BrutalQuery
#include "SR_GameServer/GObjPC.h"

#include "SR_GameServer/TJ_PremiumKeeper.h"
#include "SR_GameServer/TJ_CoolTimeKeeper.h"
#include "SR_GameServer/TJ_CompositeItemKeeper.h"
#include "SR_GameServer/TJ_CharParamKeeper.h"
#include <string.h>
#include <time.h>
#include <strsafe.h>
#include "BSLib/BSDebug.h"
#include "BSLib/DB/Database.h"             // CDBTable::FreeRecord
#include "BSLib/Util/TimeSpan.h"            // CDateTime, CTimeSpan
#include "ServerCommon/RefRecords.h"
#include "ServerCommon/RefDataObj.h"            // RefObjItem::CoolTimeID
#include "ServerCommon/ShardDB.h"               // g_pShardDB
#include "ServerCommon/ReferenceData.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/AsyncQuery_TimedJob.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"     // CGObjPC::Disconnect
#include "NavMesh_new/RegionManagerBody.h"      // IRegionManager::ResolveMove (slot 12)
#include "SR_GameServer/ZoeZoeRnd.h"
#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/GSkillObject.h"        // Buff_End, SkillParamBlock_New
#include "SR_GameServer/SkillData.h"
#include "SR_GameServer/skill/SkillGlobal.h"         // EngageSkill, SKILLPTR_*
#include "BSNet/IBSNet.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet
#include "SR_GameServer/TriggeredActor.h"
#include <algorithm>
#include <list>
#include <map>
#include "ServerCommon/ByteStream.h"
#include "SR_GameServer/GItemEquip.h"          // CGObjPC::IsInFreeBattleTeam
#include "SR_GameServer/GItemMonsterCapsule.h" // GameReferenceData_FindSkillByCodeName
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/MainProcess.h"         // GetSingleton_CMainProcess (m_ShardInfo)
#include "SR_GameServer/Region.h"              // CRegion
#include "SR_GameServer/GObjStruct.h"
#include "ServerCommon/RefDataObj.h"
#include "SR_GameServer/FleaMarket.h"              // CGObj::SendToRegion
#include "SR_GameServer/GObjRelationMgr.h"
#include "SR_ShardManager/PackedDateTime.h"   // PackedDateTime_GetLocal (game server copy)
#include <stdlib.h>
#include "SR_GameServer/GObjFactory.h"
#include "SR_GameServer/GObjPoolT.h"
#include "SR_GameServer/Game.h"                // CGame::FindPCByJID
#include "SR_GameServer/AsyncJobMgr.h"         // AJ_POINT_RECORD::Get48
#include "SR_GameServer/GameExtern.h"          // GameReferenceData_FindObjByCodeName
#include "SR_GameServer/PublicInstance.h"      // CPublicInstanceWorldMgr
#include "SR_GameServer/EventArg.h"            // CGameWorldMgr::FindWorld, CGameWorldLayer
#include "SR_GameServer/GameAI.h"              // CGameAI::FindForRef
#include "SR_GameServer/GameWorld.h"           // CGameWorld::GetLayer
#include "SR_GameServer/GObjChar.h"            // DBTable_ReleaseRecord
#include "SR_GameServer/Transaction.h"         // GetSingleton_CLogBuilder

namespace
{

// The fields of the skill reference row the cool times read.
inline DWORD CoolSkill_GetID(const CSkillData* pSkill)
{
    return *(const DWORD*)((const BYTE*)pSkill + 0x04);
}

inline BYTE CoolSkill_GetActivity(const CSkillData* pSkill)
{
    return *((const BYTE*)pSkill + 0x65);
}

inline DWORD CoolSkill_GetChainCode(const CSkillData* pSkill)
{
    return *(const DWORD*)((const BYTE*)pSkill + 0x68);
}

inline DWORD CoolSkill_GetActionDuration(const CSkillData* pSkill)
{
    return *(const DWORD*)((const BYTE*)pSkill + 0x78);
}

inline DWORD CoolSkill_GetReuseDelay(const CSkillData* pSkill)
{
    return *(const DWORD*)((const BYTE*)pSkill + 0x7C);
}

inline BYTE CoolSkill_GetCoolTimeGroup(const CSkillData* pSkill)
{
    return *((const BYTE*)pSkill + 0x8F);
}

// CSkillData is only forward-declared in the rewrite (its layout comes with its class), so the
// fields StartSkillCoolTime reads are taken by offset like the ones above.
inline DWORD CoolSkill_GetCastingTime(const CSkillData* pSkill)
{
    return *(const DWORD*)((const BYTE*)pSkill + 0x74);
}

inline DWORD CoolSkill_GetCoolTime(const CSkillData* pSkill)
{
    return *(const DWORD*)((const BYTE*)pSkill + 0x80);
}

// The DWORD +0x358 of the skill (meaning not known): a skill with it set and no reuse delay
// starts no cool time entry.
inline DWORD CoolSkill_GetDword358(const CSkillData* pSkill)
{
    return *(const DWORD*)((const BYTE*)pSkill + 0x358);
}

// The record after its slot was cleared: written back while slots are left, else out of the set.
void CommitRecord(CInstanceTimedJob* pRecord, PC_BLOCK_1F40* pBlock, CInstanceTimedJob** ppRecord)
{
    if (pRecord->GetTimeToKeep())
    {
        std::string strQuery;
        pRecord->BuildUpdate(strQuery, -1);
        AQ_BrutalQuery::Post(strQuery.c_str());
    }
    else
    {
        pBlock->m_setRecord.erase(*ppRecord);
    }
}

// The entries of one cool time map in OnEnterWorld's packet.
void WriteCoolTimes(CMsg* pMsg, PC_BLOCK_1F40::CoolTimeMap& map)
{
    BYTE byCount = (BYTE)map.size();
    pMsg->WriteBytes(&byCount, 1);
    if (!byCount)
        return;
    for (PC_BLOCK_1F40::CoolTimeMap::iterator it = map.begin(); it != map.end(); ++it)
    {
        sCoolTimeInfo* pInfo = it->second;
        if (pInfo->pRecord)
        {
            DWORD dwKey = it->first;
            pMsg->WriteBytes(&dwKey, 4);
            pMsg->WriteBytes(&pInfo->dwDuration, 4);
        }
    }
}

// ---------------------------------------------------------------------------------------------
// CTJ_SkillKeeper (chunk 8)


inline ITimedJobCommonData* RecordOf(CTimedJob* pJob)
{
    return (ITimedJobCommonData*)pJob->m_pRecord;
}

// sub_404CA0 (asserts) + sub_46C1F0 on the skill map +0x888 of the reference data: NULL for an
// unknown ID.
const CSkillData* FindRefSkill(DWORD dwSkillID)
{
    const CReferenceData::RefSkillMap& skills =
        reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData())->m_mapSkill;
    CReferenceData::RefSkillMap::const_iterator it = skills.find(dwSkillID);
    return it == skills.end() ? NULL : reinterpret_cast<const CSkillData*>(it->second);
}

// A new parameter block of the job's action (sub_5A9AE0 and the stores of vf12).
BYTE* NewSkillParams(const CSkillData* pSkill)
{
    BYTE* pParams = SkillParamBlock_New();
    *(DWORD*)(pParams + 0x10) = 0;
    *(DWORD*)(pParams + 0x14) = 0;
    pParams[0x18] = 0;
    *(const CSkillData**)(pParams + 8) = pSkill;
    pParams[0x4C] = 0;
    return pParams;
}

// The statement of the record every 300 seconds of the job (AQ_BrutalQuery::Post of slot 1).
void SaveEvery300(CTJ_SkillKeeper* pJob)
{
    if (pJob->m_f0C < 300.0)
        return;
    pJob->m_f0C = (float)(pJob->m_f0C - 300.0);
    std::string strQuery;
    pJob->BuildSaveQuery(&strQuery);
    AQ_BrutalQuery::Post(strQuery.c_str());
}

}  // namespace

// GetTickCount_wrap_11 (0x648230)
BOOL CFlagWorldManager::IsIntervalElapsed()
{
    DWORD dwTick = GetTickCount() - 10000 - m_dwTickBase;
    if (dwTick - m_dwLastTick <= 10000)
        return FALSE;
    m_dwLastTick = dwTick;
    return TRUE;
}

// sub_648270. g_pMap is only asserted (GetSingleton_CMap); the region ID is read before the
// world / layer.
BOOL CFlagWorldManager::CanParticipate(DWORD dwJID)
{
    CGObjPC* pPC = CGame::FindPCByJID(dwJID);
    if (!pPC)
        return FALSE;
    CGObj* pObj = GObj_Cast(pPC);
    if (!pObj->IsPC())
        return FALSE;
    if (pObj->GetLifeState() != 1)
        return FALSE;
    BYTE byState = pObj->m_pLifeState[6];
    if (byState == 7 || byState == 4 || byState == 6 || byState == 2 || pObj->GetJobState() != 4
        || pPC->IsInFreeBattleTeam() || pPC->GetGuildByte44())
    {
        return FALSE;
    }
    GetSingleton_CMap();
    WORD wRegionID;
    wRegionID = *pObj->GetRegionID(&wRegionID);
    GOBJ_POSITION pos;
    CRegion* pRegion = (CRegion*)CMap::FindRegion((DWORD*)pObj->GetWorldID(&pos), wRegionID);
    if (!pRegion)
    {
        BSAssertFail();
        return FALSE;
    }
    if (((const BYTE*)pRegion->m_pRef)[2] == 1)
        return FALSE;
    return pObj->QB_IsBlocked(0x40000) != 1;
}

// sub_648360. The JIDs are read while 4 bytes are left.
void CFlagWorldManager::OnParticipantLevelsReq(CMsg* pMsg)
{
    CMsg* pOut = g_pBSNet->AllocMsg(FALSE);
    pOut->SetOpcode(0xB4B7);
    while (pMsg->GetUnreadSize() >= 4)
    {
        DWORD dwJID;
        *pMsg >> dwJID;
        BYTE byResult;
        if (!CGame::FindPCByJID(dwJID))
        {
            byResult = 2;
            pOut->WriteBytes(&dwJID, 4);
        }
        else
        {
            BOOL bCan = CanParticipate(dwJID);
            pOut->WriteBytes(&dwJID, 4);
            byResult = bCan ? 1 : 0;
        }
        pOut->WriteBytes(&byResult, 1);
    }
    CMainProcess::SendToShardManager(pOut);
}

// ---------------------------------------------------------------------------------------------
// Chunk 81: the Roc top manager and the opening of the Roc top world

// 0xD6A9F8
CManager_D6A9F8* g_pRocTopManager = NULL;

// 0xD159D0 (dynamic initializer sub_649DA0, atexit destructor sub_649E30).
CManager_D6A9F8 g_RocTopManager;

// sub_649DA0
CManager_D6A9F8::CManager_D6A9F8()
{
    if (g_pRocTopManager)
        BSAssertFail();
    g_pRocTopManager = this;
    m_WorldKey.wWorldID = 1;
    m_WorldKey.wLayer = 1;
    m_dw00 = 1;
}

// sub_649E90. The reference is the game world row (its first DWORD is passed as the world).
void CManager_D6A9F8::Open(WORD wLayer)
{
    const BYTE* pWorldRef = GameReferenceData_FindWorldByCodeName(std::string("INS_ROC_TOP", 0x0B),
                                                                  GetSingleton_CGameReferenceData());
    if (!pWorldRef)
    {
        LogPrintf(0x2000000, "Can't open RocTop instance!! reference data is not exists!!");
        BSAssertFail();
        return;
    }
    if (OpenWorld(*(const DWORD*)pWorldRef, wLayer))
        RocTop_SendNotice(std::string("UIIT_MSG_QUEST_ROC_APPEAR"));
}

// sub_64A110
BOOL CManager_D6A9F8::OpenWorld(DWORD dwWorldID, WORD wLayer)
{
    BOOL bResult = OpenGate(dwWorldID, wLayer);
    if (!bResult)
        return bResult;
    LogPrintf(0, "RocTop gate is now opened!!");
    LogPrintf(0, "RocWorld opened!");
    m_dw00 = 0;
    m_n18 = 8;
    return TRUE;
}

// sub_64A150. The teleport links are read through GetLink (the range and NULL checks of the
// inlined code); the code name is copied into a second string for the lookup.
BOOL CManager_D6A9F8::OpenGate(DWORD dwWorldID, WORD wLayer)
{
    if ((WORD)dwWorldID == 0xFFFF)
        BSAssertFail();
    DWORD dwKey = MAKELONG((WORD)dwWorldID, wLayer);
    if (!g_pPublicInstanceWorldMgr)
        BSAssertFail();
    CPublicInstance* pInstance = g_pPublicInstanceWorldMgr->Find(&dwKey);
    if (!pInstance)
    {
        BSAssertFail();
        return FALSE;
    }
    if (!g_pPublicInstanceWorldMgr)
        BSAssertFail();
    if (pInstance != g_pPublicInstanceWorldMgr->BindWorldLayer(LOWORD(dwKey), HIWORD(dwKey)))
        BSAssertFail();

    std::string strGate("STORE_RC_TAHOMET_GATE", 0x15);
    const RefObjCommon* pRef = reinterpret_cast<const RefObjCommon*>(
        GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(),
                                            std::string(strGate.c_str())));
    if (!pRef || !pRef->pTeleport)
        return FALSE;
    RefTeleportRow* pTeleport = pRef->pTeleport;
    int nCount = pTeleport->GetLinkCount();
    RefTeleLink* pLink = NULL;
    for (int i = 0; i < nCount; ++i)
    {
        RefTeleLink* pEntry = pRef->pTeleport->GetLink(i);
        if (!pEntry || !pEntry->pTargetTeleport)
            continue;
        const char* pszName = pEntry->pTargetTeleport->CodeName128.c_str();
        int nTargetLen = lstrlenA("GATE_RC_ROC_GATE");
        int nNameLen = lstrlenA(pszName);
        if (CompareStringA(0x400, 0x10001, pszName, nNameLen, "GATE_RC_ROC_GATE", nTargetLen) ==
            CSTR_EQUAL)
        {
            pLink = pEntry;
            break;
        }
    }
    if (!pLink || !pLink->pTargetTeleport)
    {
        BSAssertFail();
        return FALSE;
    }
    Vector3 vPos;
    WORD wRegionID = 0;
    WORD wGenWorld;
    reinterpret_cast<const AJ_POINT_RECORD*>(pLink->pTargetTeleport)->Get48(&vPos, &wRegionID,
                                                                            &wGenWorld);
    GOBJ_SPAWN_INFO info;
    GAME_POINT aPoint[5];
    for (int j = 0; j < 5; ++j)
        GamePoint_InitTarget(&aPoint[j]);
    info.x.nKind = GOBJ_SPAWN_NOT_IN_SET;
    aPoint[0].dw00 = 2;
    if (dwWorldID >= 0xFFFF)
        BSAssertFail();
    aPoint[0].dw08 = MAKELONG((WORD)dwWorldID, wLayer);
    aPoint[0].wRegionID = wRegionID;
    aPoint[0].x = vPos.x;
    aPoint[0].y = vPos.y;
    aPoint[0].z = vPos.z;
    info.vecPoint.push_back(aPoint[0]);
    if (!CGObjStruct::AttachTeleportByCodeNameRef(1, strGate, &info))
        return FALSE;
    if (pInstance->m_pWorld)
        pInstance->m_pWorld->CheckWorldLayer((const WORD*)&dwKey);
    return TRUE;
}

// sub_649FD0 (chunk 110)
void CManager_D6A9F8::Close(WORD wLayer)
{
    const BYTE* pWorldRef = GameReferenceData_FindWorldByCodeName(std::string("INS_ROC_TOP", 0x0B),
                                                                  GetSingleton_CGameReferenceData());
    if (!pWorldRef)
    {
        LogPrintf(0x2000000, "Can't open RocTop instance!! reference data is not exists!!");
        BSAssertFail();
        return;
    }
    if (CloseWorld(*(const DWORD*)pWorldRef, wLayer, 1))
        RocTop_SendNotice(std::string("UIIT_MSG_QUEST_ROC_DISAPPEAR"));
}

// sub_64A700 (chunk 110)
BOOL CManager_D6A9F8::CloseWorld(DWORD dwWorldID, WORD wLayer, int bCloseWorld)
{
    if (!CloseGate(dwWorldID, wLayer, bCloseWorld) || m_dw00 == 1)
        return FALSE;
    LogPrintf(0, "RocTop gate is now closed!!");
    m_dw00 = 1;
    return TRUE;
}

// sub_64A740 (chunk 110). The structure lookup uses the world key { 1, 0 }.
BOOL CManager_D6A9F8::CloseGate(DWORD dwWorldID, WORD wLayer, int bCloseWorld)
{
    if (dwWorldID >= 0xFFFF)
        BSAssertFail();
    DWORD dwKey = MAKELONG((WORD)dwWorldID, wLayer);
    if (!g_pPublicInstanceWorldMgr)
        BSAssertFail();
    if (!g_pPublicInstanceWorldMgr->Find(&dwKey))
        return FALSE;
    if (bCloseWorld == 1)
    {
        if (!g_pGameWorldMgr)
            BSAssertFail();
        g_pGameWorldMgr->Sub5F75F0((const WORD*)&dwKey);
        if (!g_pPublicInstanceWorldMgr)
            BSAssertFail();
        g_pPublicInstanceWorldMgr->UnbindWorldLayer(LOWORD(dwKey), HIWORD(dwKey));
        LogPrintf(0, "RocWorld Closed!");
    }
    return CGObjStruct::DetachTeleportByCodeName(MAKELONG(1, 0),
                                                 std::string("STORE_RC_TAHOMET_GATE", 0x15));
}

// sub_64A600: the twin of sub_605B10 in this object file (the description by pointer).
int CGObjStruct::AttachTeleportByCodeNameRef(DWORD dwWorldID, const std::string& strCodeName,
                                             const GOBJ_SPAWN_INFO* pInfo)
{
    typedef CClassLink<CGObjStruct> StructLink;
    for (StructLink* pLink = StructLink::IterFirst(); pLink; pLink = StructLink::IterNext())
    {
        CGObjStruct* pStruct = (CGObjStruct*)((BYTE*)pLink - FIELD_OFFSET(CGObjStruct, m_Link));
        if (!pStruct->IsStruct())
            continue;
        GOBJ_POSITION pos;
        if (*(const DWORD*)pStruct->GetWorldID(&pos) != dwWorldID)
            continue;
        const char* pszName = strCodeName.c_str();
        const char* pszCodeName = pStruct->GetCodeName();
        int nNameLen = lstrlenA(pszName);
        int nCodeNameLen = lstrlenA(pszCodeName);
        if (CompareStringA(0x400, 0x10001, pszCodeName, nCodeNameLen, pszName, nNameLen) ==
            CSTR_EQUAL)
            return pStruct->AttachCustomTeleportCapability((DWORD)pInfo);
    }
    return 0;
}

// sub_64A890
BOOL CGObjStruct::DetachTeleportByCodeName(DWORD dwWorldID, const std::string& strCodeName)
{
    typedef CClassLink<CGObjStruct> StructLink;
    for (StructLink* pLink = StructLink::IterFirst(); pLink; pLink = StructLink::IterNext())
    {
        CGObjStruct* pStruct = (CGObjStruct*)((BYTE*)pLink - FIELD_OFFSET(CGObjStruct, m_Link));
        if (!pStruct->IsStruct())
            continue;
        GOBJ_POSITION pos;
        if (*(const DWORD*)pStruct->GetWorldID(&pos) != dwWorldID)
            continue;
        const char* pszName = strCodeName.c_str();
        const char* pszCodeName = pStruct->GetCodeName();
        int nNameLen = lstrlenA(pszName);
        int nCodeNameLen = lstrlenA(pszCodeName);
        if (CompareStringA(0x400, 0x10001, pszCodeName, nCodeNameLen, pszName, nNameLen) ==
            CSTR_EQUAL)
        {
            pStruct->DetachCustomTeleportCapability();
            return TRUE;
        }
    }
    return FALSE;
}

// CGameWorld_RocTop::SetField_0x1 (0x64A980)
DWORD CManager_D6A9F8::SetWorldKey(DWORD dwKey)
{
    *(DWORD*)&m_WorldKey = dwKey;
    return dwKey;
}

// sub_64A990
ROC_WORLD_KEY* CManager_D6A9F8::GetWorldKey(ROC_WORLD_KEY* pOut)
{
    *pOut = m_WorldKey;
    return pOut;
}

// sub_64ABA0
BOOL CManager_D6A9F8::IsCounter18Empty()
{
    return m_n18 <= 0;
}

// sub_64ABB0 (chunk 94)
CManager_D6A9F8* CManager_D6A9F8::DecrementCounter18()
{
    --m_n18;
    return this;
}

// sub_64A9A0
CGObj* CManager_D6A9F8::SpawnMonster(const ROC_WORLD_KEY* pKey, std::string strCodeName,
                                     GOBJ_PLACE place)
{
    CGameWorld* pWorld = GetSingleton_CGameWorldMgr()->FindWorld(pKey->wWorldID);
    if (!pWorld)
        return NULL;
    if (!pWorld->GetLayer(pKey->wLayer))
        return NULL;
    const RefObjCommon* pRef = (const RefObjCommon*)GameReferenceData_FindObjByCodeName(
        GetSingleton_CGameReferenceData(), std::string(strCodeName.c_str()));
    if (!pRef)
        return NULL;
    BYTE byRarity = ((const BYTE*)pRef)[0x89];
    void* pAI = GetSingleton_CGameAI()->FindForRef(pRef, byRarity);
    if (!pAI)
        return NULL;
    return (CGObj*)GetSingleton_CGameWorldMgr()->SpawnMonster(
        &place, *(const DWORD*)pKey, 0, (const BYTE*)pRef, 0, (int)(INT_PTR)pAI, 0.0f, 0.0f,
        (BYTE)(byRarity & 0x0F), 0, 0, 0.0f, 1);
}

// sub_64ABC0
CGObjChar* CManager_D6A9F8::CreateStruct(const std::string* pCodeName, DWORD dwWorldLayer)
{
    CDBTable* pTable = GetSingleton_CShardDB()->GetTable(0x1B);
    if (!pTable)
        return NULL;
    const RefObjCommon* pRef = (const RefObjCommon*)GameReferenceData_FindObjByCodeName(
        GetSingleton_CGameReferenceData(), *pCodeName);
    if (!pRef)
        return NULL;
    int nRefObjID = pRef->ID;
    CInstanceStruct* pRecord = static_cast<CInstanceStruct*>(DBTable_CreateBoundHelper(pTable));
    pRecord->m_nRefObjID = nRefObjID;       // raw store, no setter
    if (!nRefObjID)
        BSAssertFail();
    CGObjChar* pObj = CGObjFactory::CreateNPC(dwWorldLayer, pRecord, NULL, NULL, 1);
    if (!pObj)
    {
        DBTable_ReleaseRecord(pTable, pRecord);
        return NULL;
    }
    return pObj;
}

// sub_64AD00. The objects are walked with checked iterators (sub_487A50).
void CManager_D6A9F8::SendToLayer(DWORD dwWorldLayer, BYTE byKind, BYTE byValue,
                                  const std::string* pText)
{
    CGameWorld* pWorld = GetSingleton_CGameWorldMgr()->FindWorld(LOWORD(dwWorldLayer));
    if (!pWorld)
        return;
    CGameWorldLayer* pLayer = pWorld->GetLayer(HIWORD(dwWorldLayer));
    if (!pLayer)
        return;
    GObjUserMap* pUsers = pLayer->GetUsers();
    for (GObjUserMap::iterator it = pUsers->begin(); it != pUsers->end(); ++it)
    {
        CGObj* pObj = it->second;
        if (!pObj)
            continue;
        CMsg* pMsg = pObj->AllocMsgForPeer(0x300C);
        WORD wKind;
        switch (byKind)
        {
        case 0:
            wKind = 0x0C14;
            pMsg->WriteBytes(&wKind, 2);
            pMsg->WriteBytes(&byValue, 1);
            pObj->SendMsgToPeer(pMsg);
            break;
        case 1:
            wKind = 0x0C15;
            pMsg->WriteBytes(&wKind, 2);
            pMsg->WriteBytes(&byValue, 1);
            pObj->SendMsgToPeer(pMsg);
            break;
        case 2:
            wKind = 0x0C16;
            pMsg->WriteBytes(&wKind, 2);
            *pMsg << *pText;
            pObj->SendMsgToPeer(pMsg);
            break;
        case 3:
            g_pBSNet->ReleaseMsg(pMsg);
            pObj->EnterScriptMode((DWORD)(DWORD_PTR)pText->c_str(), byValue);
            break;
        default:
            g_pBSNet->ReleaseMsg(pMsg);
            BSAssertFail();
            break;
        }
    }
}

// sub_64AC80
LONG RocTop_SendNotice(const std::string& strText)
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    if (!pMsg)
        return 0;
    pMsg->SetOpcode(0x7808);
    WORD wInner = 0x300C;
    WORD wKind = 0x0C16;
    pMsg->WriteBytes(&wInner, 2);
    pMsg->WriteBytes(&wKind, 2);
    *pMsg << strText;
    CMainProcess::SendToShardManager(pMsg);
    // BUG(GS-1250): CMainProcess::SendToShardManager already gave the packet back to the pool
    // when a shard manager session exists; it is released a second time here.
    return g_pBSNet->ReleaseMsg(pMsg);
}

// sub_64AEE0 (chunk 95). The users are walked with checked iterators (sub_487A50).
void CManager_D6A9F8::ExpelUsersToMountainGate(const ROC_WORLD_KEY* pKey)
{
    std::string strGate("STORE_RC_TAHOMET_GATE", 0x15);
    const RefObjCommon* pRef = reinterpret_cast<const RefObjCommon*>(
        GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(), strGate));
    if (!pRef || !pRef->pTeleport)
        return;
    const char* pszName = pRef->pTeleport->CodeName128.c_str();
    int nLinkLen = lstrlenA("GATE_RC_MOUNTAIN_GATE");
    int nNameLen = lstrlenA(pszName);
    if (CompareStringA(0x400, 0x10001, pszName, nNameLen, "GATE_RC_MOUNTAIN_GATE", nLinkLen) !=
        CSTR_EQUAL)
        BSAssertFail();
    if (!pRef->pTeleport)
    {
        BSAssertFail();
        return;
    }
    Vector3 vPos;
    WORD wRegionID = 0;
    WORD wGenWorld;
    reinterpret_cast<const AJ_POINT_RECORD*>(pRef->pTeleport)->Get48(&vPos, &wRegionID,
                                                                       &wGenWorld);
    CGameWorld* pWorld = GetSingleton_CGameWorldMgr()->FindWorld(pKey->wWorldID);
    if (!pWorld)
        return;
    CGameWorldLayer* pLayer = pWorld->GetLayer(pKey->wLayer);
    if (!pLayer)
        return;
    GObjUserMap* pUsers = pLayer->GetUsers();
    for (GObjUserMap::iterator it = pUsers->begin(); it != pUsers->end(); ++it)
    {
        CGObj* pUser = it->second;
        if (!pUser)
            continue;
        GOBJ_POSITION pos;
        if (*(DWORD*)pUser->GetWorldID(&pos) != *(const DWORD*)pKey)
            continue;
        DWORD dwWorld = MAKELONG(1, 1);
        pUser->MoveTo(&dwWorld, wRegionID, vPos.x, vPos.y, vPos.z, 2);
    }
}

// sub_64B7C0
void sCoolTimeInfo::ReleaseItemRecord(PC_BLOCK_1F40* pBlock)
{
    CInstanceTimedJob* pRec = pRecord;
    int nMask = pRec->GetTimeToKeep();
    switch (dwKind)
    {
    case 1:
        nMask ^= 1;
        pRecord->SetData1(0);
        pRecord->SetData2(0);
        pRecord->SetData3(0);
        pRecord->SetData4(0);
        pRecord->SetData5(0);
        break;
    case 2:
        nMask ^= 2;
        pRecord->SetData6(0);
        pRecord->SetData7(0);
        pRecord->SetData8(0);
        pRecord->SetSerial64(0);
        break;
    }
    pRecord->SetTimeToKeep(nMask);
    CommitRecord(pRecord, pBlock, &pRecord);
}

// sub_64B930
void sCoolTimeInfo::ReleaseSkillRecord(PC_BLOCK_1F40* pBlock)
{
    int nMask = pRecord->GetTimeToKeep();
    switch (dwKind)
    {
    case 1:
        nMask ^= 1;
        pRecord->SetData1(0);
        pRecord->SetData2(0);
        break;
    case 2:
        nMask ^= 2;
        pRecord->SetData3(0);
        pRecord->SetData4(0);
        break;
    case 4:
        nMask ^= 4;
        pRecord->SetData5(0);
        pRecord->SetData6(0);
        break;
    case 8:
        nMask ^= 8;
        pRecord->SetData7(0);
        pRecord->SetData8(0);
        break;
    case 0x10:
        nMask ^= 0x10;
        pRecord->SetSerial64(0);
        break;
    }
    pRecord->SetTimeToKeep(nMask);
    CommitRecord(pRecord, pBlock, &pRecord);
    pRecord = NULL;
}

// sub_64B5F0: the unsigned compares of the binary (the remaining time against 1000 * elapsed).
BOOL PC_BLOCK_1F40::RestoreItemCoolTime(DWORD dwRemain, CInstanceTimedJob* pRecord, DWORD dwKind,
                                        DWORD dwRefObjID, int nElapsed)
{
    const RefObjItem* pRef = reinterpret_cast<const RefObjItem*>(
        reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData())
            ->FindRefObj((int)dwRefObjID));
    if (!pRef || !dwRemain)
        return FALSE;
    DWORD dwLeft = dwRemain;
    if (nElapsed > 0)
    {
        DWORD dwElapsedMs = 1000 * nElapsed;
        if (dwRemain <= dwElapsedMs)
            return FALSE;
        dwLeft = dwRemain - dwElapsedMs;
    }
    if (dwLeft <= 3)
        return FALSE;
    sCoolTimeInfo* pInfo = g_CoolTimeInfoPool.Alloc();                 // sub_64CDD0
    BYTE byGroup = (BYTE)pRef->CoolTimeID;
    pInfo->dwKind = dwKind;
    pInfo->dwDuration = dwLeft;
    pInfo->dwStartTick = GetTickCount();
    pInfo->byGroup = byGroup;
    pInfo->pRecord = pRecord;
    m_mapItem[dwRefObjID] = pInfo;
    for (int nShift = 0; nShift < 32; nShift += 8)
    {
        BYTE byByte = (BYTE)((DWORD)pRef->CoolTimeID >> nShift);
        if (byByte)
            m_mapGroup[byByte] = pInfo;
    }
    return TRUE;
}

// sub_64B6E0
BOOL PC_BLOCK_1F40::RestoreSkillCoolTime(int nElapsed, CInstanceTimedJob* pRecord, DWORD dwKind,
                                         DWORD dwSkillID)
{
    const CSkillData* pSkill = FindRefSkill(dwSkillID);
    if (!pSkill)
        return FALSE;
    int nDelay = (int)CoolSkill_GetReuseDelay(pSkill);
    if (CoolSkill_GetActivity(pSkill) == 2)
    {
        int nAction = (int)CoolSkill_GetActionDuration(pSkill);
        if (nAction)
            nDelay -= nAction + (int)CoolSkill_GetCastingTime(pSkill);
    }
    if (nDelay <= 0)
        return FALSE;
    DWORD dwLeft = (DWORD)nDelay;
    if (nElapsed > 0)
    {
        DWORD dwElapsedMs = 1000 * nElapsed;
        if ((DWORD)nDelay <= dwElapsedMs)
            return FALSE;
        dwLeft = (DWORD)nDelay - dwElapsedMs;
    }
    if (dwLeft <= 3)
        return FALSE;
    BYTE byGroup = CoolSkill_GetCoolTimeGroup(pSkill);
    sCoolTimeInfo* pInfo = g_CoolTimeInfoPool.Alloc();                 // sub_64CDD0
    pInfo->dwKind = dwKind;
    pInfo->dwDuration = dwLeft;
    pInfo->dwStartTick = GetTickCount();
    pInfo->byGroup = byGroup;
    pInfo->pRecord = pRecord;
    m_mapSkill[dwSkillID] = pInfo;
    if (byGroup)
        m_mapGroup[byGroup] = pInfo;
    return TRUE;
}

// sub_64BC40: the elapsed seconds are now (_time32) less the start time of the slot. The last
// skill slot reads Serial64 twice (the low DWORD the start time, the high DWORD the skill ID).
int PC_BLOCK_1F40::RestoreFromRecord(CInstanceTimedJob* pRecord)
{
    DWORD dwSlots = (DWORD)pRecord->GetTimeToKeep();
    __time32_t tNow = 0;
    _time32(&tNow);
    BOOL bCleared = FALSE;
    if (pRecord->GetJobID() == 100)
    {
        if (dwSlots & 1)
        {
            int nElapsed = tNow - pRecord->GetData2();
            DWORD dwRemain = (DWORD)pRecord->GetData3();
            DWORD dwRefObjID = (DWORD)pRecord->GetData1();
            if (!RestoreItemCoolTime(dwRemain, pRecord, 1, dwRefObjID, nElapsed))
            {
                dwSlots ^= 1;
                pRecord->SetData1(0);
                pRecord->SetData2(0);
                pRecord->SetData3(0);
                pRecord->SetData4(0);
                pRecord->SetData5(0);
                bCleared = TRUE;
            }
        }
        if (dwSlots & 2)
        {
            int nElapsed = tNow - pRecord->GetData7();
            DWORD dwRemain = (DWORD)pRecord->GetData8();
            DWORD dwRefObjID = (DWORD)pRecord->GetData6();
            if (!RestoreItemCoolTime(dwRemain, pRecord, 2, dwRefObjID, nElapsed))
            {
                dwSlots ^= 2;
                pRecord->SetData6(0);
                pRecord->SetData7(0);
                pRecord->SetData8(0);
                pRecord->SetSerial64(0);
                bCleared = TRUE;
            }
        }
    }
    else if (pRecord->GetJobID() == 200)
    {
        if (dwSlots & 1)
        {
            int nElapsed = tNow - pRecord->GetData2();
            if (!RestoreSkillCoolTime(nElapsed, pRecord, 1, (DWORD)pRecord->GetData1()))
            {
                dwSlots ^= 1;
                pRecord->SetData1(0);
                pRecord->SetData2(0);
                bCleared = TRUE;
            }
        }
        if (dwSlots & 2)
        {
            int nElapsed = tNow - pRecord->GetData4();
            if (!RestoreSkillCoolTime(nElapsed, pRecord, 2, (DWORD)pRecord->GetData3()))
            {
                dwSlots ^= 2;
                pRecord->SetData3(0);
                pRecord->SetData4(0);
                bCleared = TRUE;
            }
        }
        if (dwSlots & 4)
        {
            int nElapsed = tNow - pRecord->GetData6();
            if (!RestoreSkillCoolTime(nElapsed, pRecord, 4, (DWORD)pRecord->GetData5()))
            {
                dwSlots ^= 4;
                pRecord->SetData5(0);
                pRecord->SetData6(0);
                bCleared = TRUE;
            }
        }
        if (dwSlots & 8)
        {
            int nElapsed = tNow - pRecord->GetData8();
            if (!RestoreSkillCoolTime(nElapsed, pRecord, 8, (DWORD)pRecord->GetData7()))
            {
                dwSlots ^= 8;
                pRecord->SetData7(0);
                pRecord->SetData8(0);
                bCleared = TRUE;
            }
        }
        if (dwSlots & 0x10)
        {
            int nElapsed = tNow - (int)pRecord->GetSerial64();
            DWORD dwSkillID = (DWORD)((unsigned __int64)pRecord->GetSerial64() >> 32);
            if (!RestoreSkillCoolTime(nElapsed, pRecord, 0x10, dwSkillID))
            {
                dwSlots ^= 0x10;
                pRecord->SetSerial64(0);
                bCleared = TRUE;
            }
        }
    }
    pRecord->SetTimeToKeep((int)dwSlots);
    if (pRecord->GetTimeToKeep())
    {
        if (bCleared)
        {
            std::string strQuery;
            pRecord->BuildUpdate(strQuery, -1);
            AQ_BrutalQuery::Post(strQuery.c_str());
        }
        m_setRecord.insert(pRecord);                                    // sub_64CF10
        return 1;
    }
    m_setRecord.erase(pRecord);                                         // sub_64CFF0
    return 0;
}

// sub_64C040: the group's slot is set to NULL through operator[] (only the byte that was found).
BOOL PC_BLOCK_1F40::IsCoolTimeOver(int nCoolTimeID, DWORD dwRefObjID)
{
    if (nCoolTimeID)
    {
        sCoolTimeInfo* pInfo = NULL;
        BYTE byGroup;
        int nShift = 0;
        for (;;)
        {
            byGroup = (BYTE)((DWORD)nCoolTimeID >> nShift);
            if (byGroup)
            {
                GroupMap::iterator it = m_mapGroup.find(byGroup);
                if (it != m_mapGroup.end())
                {
                    pInfo = it->second;
                    if (pInfo && pInfo->dwDuration)
                        break;
                }
            }
            nShift += 8;
            if (nShift >= 32)
                return TRUE;
        }
        if (pInfo->dwDuration <= GetTickCount() - pInfo->dwStartTick)
        {
            pInfo->dwDuration = 0;
            if (pInfo->pRecord)
                pInfo->ReleaseItemRecord(this);
            m_mapGroup[byGroup] = NULL;
            return TRUE;
        }
        return FALSE;
    }
    CoolTimeMap::iterator it = m_mapItem.find(dwRefObjID);
    if (it == m_mapItem.end())
        return TRUE;
    sCoolTimeInfo* pInfo = it->second;
    if (!pInfo->dwDuration)
        return TRUE;
    if (pInfo->dwDuration > GetTickCount() - pInfo->dwStartTick)
        return FALSE;
    if (pInfo->pRecord)
        pInfo->ReleaseItemRecord(this);
    pInfo->dwDuration = 0;
    return TRUE;
}

// sub_64C1A0
BOOL PC_BLOCK_1F40::IsSkillReady(const CSkillData* pSkill, int nFlag, BYTE bAnySkill)
{
    if ((!bAnySkill && !m_pOwner->m_SkillBlock.FindUsableSkill(CoolSkill_GetID(pSkill)))
        || !CoolSkill_GetReuseDelay(pSkill))
    {
        return TRUE;
    }
    if (GetTickCount() - m_dwCommonTick < m_dwCommonDelay
        || (nFlag && CoolSkill_GetActivity(pSkill) == 2 && CoolSkill_GetActionDuration(pSkill)
            && !CoolSkill_GetChainCode(pSkill) && GetTickCount() - m_dwChainTick < m_dwChainDelay))
    {
        return FALSE;
    }
    BYTE byGroup = CoolSkill_GetCoolTimeGroup(pSkill);
    if (byGroup)
    {
        GroupMap::iterator it = m_mapGroup.find(byGroup);
        if (it == m_mapGroup.end())
            return TRUE;
        sCoolTimeInfo* pInfo = it->second;
        if (!pInfo || !pInfo->dwDuration)
            return TRUE;
        if (pInfo->dwDuration <= GetTickCount() - pInfo->dwStartTick)
        {
            pInfo->dwDuration = 0;
            if (pInfo->pRecord)
                pInfo->ReleaseSkillRecord(this);
            m_mapGroup[byGroup] = NULL;
            return TRUE;
        }
        return FALSE;
    }
    CoolTimeMap::iterator it = m_mapSkill.find(CoolSkill_GetID(pSkill));
    if (it == m_mapSkill.end())
        return TRUE;
    sCoolTimeInfo* pInfo = it->second;
    if (!pInfo->dwDuration)
        return TRUE;
    if (pInfo->dwDuration > GetTickCount() - pInfo->dwStartTick)
        return FALSE;
    if (pInfo->pRecord)
        pInfo->ReleaseSkillRecord(this);
    pInfo->dwDuration = 0;
    return TRUE;
}

// sub_64B140
PC_BLOCK_1F40::PC_BLOCK_1F40()
    : m_pOwner(NULL)
{
    m_dwCommonTick = 0;
    m_dwCommonDelay = 0;
    m_dwChainTick = 0;
    m_dwChainDelay = 0;
}

// sub_64B2C0: the members in reverse order (nothing in the body).
PC_BLOCK_1F40::~PC_BLOCK_1F40()
{
}

// sub_64B340
void PC_BLOCK_1F40::Clear()
{
    m_pOwner = NULL;
    m_dwCommonTick = 0;
    m_dwCommonDelay = 0;
    m_dwChainTick = 0;
    m_dwChainDelay = 0;
    for (CoolTimeMap::iterator it = m_mapItem.begin(); it != m_mapItem.end(); ++it)
        g_CoolTimeInfoPool.Free(it->second);
    for (CoolTimeMap::iterator it = m_mapSkill.begin(); it != m_mapSkill.end(); ++it)
        g_CoolTimeInfoPool.Free(it->second);
    m_setRecord.clear();
    m_mapItem.clear();
    m_mapSkill.clear();
    m_mapGroup.clear();
}

// sub_64BAE0
void PC_BLOCK_1F40::OnEnterWorld()
{
    CMsg* pMsg = m_pOwner->AllocMsgForPeer(0x3077);
    // BUG(GS-2050): the count includes the entries that are skipped below.
    WriteCoolTimes(pMsg, m_mapItem);
    WriteCoolTimes(pMsg, m_mapSkill);
    m_pOwner->SendMsgToPeer(pMsg);
}

// sub_64CC40
PC_BLOCK_1F40* PC_BLOCK_1F40::ResetDelays()
{
    m_dwCommonTick = 0;
    m_dwCommonDelay = 0;
    m_dwChainTick = 0;
    m_dwChainDelay = 0;
    return this;
}

// GetTickCount_wrap_12 (0x64B120)
void sCoolTimeInfo::Set(DWORD dwNewKind, DWORD dwNewDuration, BYTE byNewGroup,
                        CInstanceTimedJob* pNewRecord)
{
    dwKind = dwNewKind;
    dwDuration = dwNewDuration;
    dwStartTick = GetTickCount();
    byGroup = byNewGroup;
    pRecord = pNewRecord;
}

// sub_64C320 (__thiscall block; RefObjID, CoolTimeID, duration, the serial as two DWORDs). The
// record loop is the one of StartSkillCoolTime with the JobID 100 records (TimeToKeep bits 1 /
// 2; a record whose mask is 3 is skipped); the group bytes are set before the mask.
void PC_BLOCK_1F40::StartItemCoolTime(DWORD dwRefObjID, int nCoolTimeID, int nCoolTime,
                                      __int64 nSerial)
{
    DWORD dwDuration = (DWORD)nCoolTime;
    if (!dwDuration)
        return;
    DWORD dwCoolTimeID = (DWORD)nCoolTimeID;
    int nSerialLow = (int)(DWORD)nSerial;
    int nSerialHigh = (int)(nSerial >> 32);
    sCoolTimeInfo* pInfo = NULL;
    CoolTimeMap::iterator itItem = m_mapItem.find(dwRefObjID);
    if (itItem != m_mapItem.end())
        pInfo = itItem->second;

    if (dwDuration < 300000)
    {
        if (!pInfo)
        {
            pInfo = g_CoolTimeInfoPool.Alloc();     // sub_64CDD0
            m_mapItem[dwRefObjID] = pInfo;
        }
        pInfo->Set(0, dwDuration, (BYTE)dwCoolTimeID, NULL);
        for (int nShift = 0; nShift < 32; nShift += 8)
        {
            BYTE byGroup = (BYTE)(dwCoolTimeID >> nShift);
            if (byGroup)
                m_mapGroup[byGroup] = pInfo;        // sub_64D1B0
        }
        return;
    }

    for (std::set<CInstanceTimedJob*>::iterator it = m_setRecord.begin(); it != m_setRecord.end();
         ++it)
    {
        CInstanceTimedJob* pRecord = *it;
        int nMask = pRecord->GetTimeToKeep();
        if (pRecord->GetJobID() != 100 || nMask == 3)
            continue;
        if (!pInfo)
        {
            pInfo = g_CoolTimeInfoPool.Alloc();
            m_mapItem[dwRefObjID] = pInfo;
        }
        __time32_t tNow = 0;
        DWORD dwKind;
        if (!(nMask & 1))
        {
            nMask |= 1;
            pRecord->SetData1((int)dwRefObjID);
            _time32(&tNow);
            pRecord->SetData2((int)tNow);
            pRecord->SetData3((int)dwDuration);
            pRecord->SetData4(nSerialHigh);
            pRecord->SetData5(nSerialLow);
            dwKind = 1;
        }
        else if (!(nMask & 2))
        {
            nMask |= 2;
            pRecord->SetData6((int)dwRefObjID);
            _time32(&tNow);
            pRecord->SetData7((int)tNow);
            pRecord->SetData8((int)dwDuration);
            pRecord->SetSerial64(nSerial);
            dwKind = 2;
        }
        else
        {
            // Both slots are used, but the mask has other bits set.
            BSAssertFail();
            continue;
        }
        pInfo->Set(dwKind, dwDuration, (BYTE)dwCoolTimeID, pRecord);
        for (int nShift = 0; nShift < 32; nShift += 8)
        {
            BYTE byGroup = (BYTE)(dwCoolTimeID >> nShift);
            if (byGroup)
                m_mapGroup[byGroup] = pInfo;
        }
        pRecord->SetTimeToKeep(nMask);
        std::string strQuery;
        pRecord->BuildUpdate(strQuery, -1);
        AQ_BrutalQuery::Post(strQuery.c_str());
        return;
    }

    // No record with a free slot: a new timed job (category 6, job ID 100) keeps the cool time.
    __time32_t tNow;
    _time32(&tNow);
    CGObjPC* pOwner = m_pOwner;
    if (pOwner->vf374())
    {
        ((CTimedJobManager*)pOwner->vf374())->AddJob(6, 100, 1, (int)dwRefObjID, (int)tNow,
                                                      (int)dwDuration, nSerialHigh, nSerialLow,
                                                      0, 0, 0);
    }
}

// sub_64C700. The x87 code: the action time is an unsigned sum stored as float, the rest of the
// reuse delay a float, the scaled time a float (parameter * time / 100.0); both delays are
// truncated through 64-bit integers.
void PC_BLOCK_1F40::StartSkillCoolTime(const CSkillData* pSkill)
{
    if (!pSkill)
        return;

    DWORD dwDuration;
    DWORD dwChainDelay = 0;
    if (CoolSkill_GetActivity(pSkill) == 2 && CoolSkill_GetActionDuration(pSkill))
    {
        float fActionTime =
            (float)(DWORD)(CoolSkill_GetCastingTime(pSkill) + CoolSkill_GetActionDuration(pSkill));
        float fRemain = (float)((double)CoolSkill_GetReuseDelay(pSkill) - (double)fActionTime);
        float fScaled = (float)((double)m_pOwner->GetParam(140) * (double)fActionTime / 100.0);
        if (fRemain < 0.0f)
            fRemain = 0.0f;
        dwDuration = (DWORD)(__int64)((double)fScaled + (double)fRemain);
        dwChainDelay = (DWORD)(__int64)fScaled;
    }
    else
    {
        dwDuration = CoolSkill_GetReuseDelay(pSkill);
    }
    if (CoolSkill_GetCoolTime(pSkill))
    {
        m_dwCommonTick = GetTickCount();
        m_dwCommonDelay = CoolSkill_GetCoolTime(pSkill);
    }
    if (CoolSkill_GetActivity(pSkill) == 2 && CoolSkill_GetActionDuration(pSkill))
    {
        m_dwChainTick = GetTickCount();
        m_dwChainDelay = dwChainDelay;
    }
    if (!dwDuration && CoolSkill_GetDword358(pSkill))
        return;

    BYTE byGroup = CoolSkill_GetCoolTimeGroup(pSkill);
    DWORD dwSkillID = CoolSkill_GetID(pSkill);
    sCoolTimeInfo* pInfo = NULL;
    CoolTimeMap::iterator itSkill = m_mapSkill.find(dwSkillID);
    if (itSkill != m_mapSkill.end())
        pInfo = itSkill->second;

    if (dwDuration < 300000)
    {
        if (!pInfo)
        {
            pInfo = g_CoolTimeInfoPool.Alloc();     // sub_64CDD0
            m_mapSkill[dwSkillID] = pInfo;
        }
        pInfo->Set(0, dwDuration, byGroup, NULL);
        if (byGroup)
            m_mapGroup[byGroup] = pInfo;
        return;
    }

    for (std::set<CInstanceTimedJob*>::iterator it = m_setRecord.begin(); it != m_setRecord.end();
         ++it)
    {
        CInstanceTimedJob* pRecord = *it;
        int nMask = pRecord->GetTimeToKeep();
        if (pRecord->GetJobID() != 200 || nMask == 31)
            continue;
        if (!pInfo)
        {
            pInfo = g_CoolTimeInfoPool.Alloc();
            m_mapSkill[dwSkillID] = pInfo;
        }
        __time32_t tNow;
        DWORD dwKind;
        if (!(nMask & 1))
        {
            nMask |= 1;
            pRecord->SetData1((int)dwSkillID);
            _time32(&tNow);
            pRecord->SetData2((int)tNow);
            dwKind = 1;
        }
        else if (!(nMask & 2))
        {
            nMask |= 2;
            pRecord->SetData3((int)dwSkillID);
            _time32(&tNow);
            pRecord->SetData4((int)tNow);
            dwKind = 2;
        }
        else if (!(nMask & 4))
        {
            nMask |= 4;
            pRecord->SetData5((int)dwSkillID);
            _time32(&tNow);
            pRecord->SetData6((int)tNow);
            dwKind = 4;
        }
        else if (!(nMask & 8))
        {
            nMask |= 8;
            pRecord->SetData7((int)dwSkillID);
            _time32(&tNow);
            pRecord->SetData8((int)tNow);
            dwKind = 8;
        }
        else if (!(nMask & 0x10))
        {
            nMask |= 0x10;
            _time32(&tNow);
            pRecord->SetSerial64(((__int64)dwSkillID << 32) | (DWORD)tNow);
            dwKind = 0x10;
        }
        else
        {
            // The five slots are used, but the mask has other bits set.
            BSAssertFail();
            continue;
        }
        pInfo->Set(dwKind, dwDuration, byGroup, pRecord);
        pRecord->SetTimeToKeep(nMask);
        if (byGroup)
            m_mapGroup[byGroup] = pInfo;
        std::string strQuery;
        pRecord->BuildUpdate(strQuery, -1);
        AQ_BrutalQuery::Post(strQuery.c_str());
        return;
    }

    // No record with a free slot: a new timed job keeps the cool time.
    __time32_t tNow;
    _time32(&tNow);
    CGObjPC* pOwner = m_pOwner;
    if (pOwner->vf374())
    {
        ((CTimedJobManager*)pOwner->vf374())->AddJob(6, 200, 1, (int)dwSkillID, (int)tNow, 0, 0,
                                                      0, 0, 0, 0);
    }
}

// CCompositeItemWork::vf05 (UsedItemLimit.h; this .obj by the address): the job is asserted,
// then tested again.
BOOL CCompositeItemWork::BuildInsertQuery(std::string* pstrQuery)
{
    if (m_pJob)
        return m_pJob->BuildInsertQuery(pstrQuery);
    BSAssertFail();
    if (m_pJob)
        return m_pJob->BuildInsertQuery(pstrQuery);
    return FALSE;
}

// CCompositeItemWork::vf06
BOOL CCompositeItemWork::BuildDeleteQuery(std::string* pstrQuery)
{
    if (m_pJob)
        return m_pJob->BuildDeleteQuery(pstrQuery);
    BSAssertFail();
    if (m_pJob)
        return m_pJob->BuildDeleteQuery(pstrQuery);
    return FALSE;
}

// sub_650930: the float first, then the vftable and the other fields.
CTimedJob::CTimedJob()
{
    m_f0C = 0.0f;
    m_pOwner = NULL;
    m_pRecord = NULL;
    m_pPeer = NULL;
}

// 0x650970: the vftable store, then a jump into slot 9's body.
CTimedJob::~CTimedJob()
{
    CTimedJob::Slot09();
}

// CTimedJob::vf01 (0x650C90)
INT_PTR CTimedJob::BuildSaveQuery(std::string* pstrQuery)
{
    pstrQuery->clear();
    INT_PTR nResult = 0;
    if (m_pRecord)
    {
        nResult = GetRecord()->GetID();
        if (nResult)
            return GetRecord()->BuildUpdate(*pstrQuery, -1);
    }
    return nResult;
}

// CTimedJob::vf02 (0x650C20): the second assert only fires for a record that has an ID.
void CTimedJob::SetRecordID(int nID)
{
    if (!m_pRecord)
    {
        BSAssertFail();
        return;
    }
    if (GetRecord()->GetID())
        BSAssertFail();
    GetRecord()->SetID(nID);
}

// CTimedJob::vf03 (0x650C50)
int CTimedJob::Initialize(CTimedJobManager* pMgr, CGObjChar* pOwner, ITimedJobCommonData* pRecord,
                          int /*nArg4*/)
{
    if (m_pRecord)
        BSAssertFail();
    m_pPeer = pMgr;
    m_pOwner = pOwner;
    m_pRecord = pRecord;
    Slot13();
    return 1;
}

// CTimedJob::vf04 (0x6500A0)
int CTimedJob::GetTimeToKeep()
{
    return GetRecord()->GetTimeToKeep();
}

// CTimedJob::vf05 (0x6500B0)
int CTimedJob::GetData1()
{
    return GetRecord()->GetData1();
}

// CTimedJob slot 6 (0x650980): the getters run from JID back to CharID (the push order of the
// format).
BOOL CTimedJob::BuildInsertQuery(std::string* pstrQuery)
{
    if (!((CGObj*)m_pOwner)->IsPC())
    {
        BSAssertFail();
        return FALSE;
    }
    ITimedJobCommonData* pRecord = GetRecord();
    char szQuery[0xC00];
    memset(szQuery, 0, sizeof(szQuery));
    int nJID = pRecord->GetJID();
    __int64 nSerial64 = pRecord->GetSerial64();
    int nData8 = pRecord->GetData8();
    int nData7 = pRecord->GetData7();
    int nData6 = pRecord->GetData6();
    int nData5 = pRecord->GetData5();
    int nData4 = pRecord->GetData4();
    int nData3 = pRecord->GetData3();
    int nData2 = pRecord->GetData2();
    int nData1 = pRecord->GetData1();
    int nTimeToKeep = pRecord->GetTimeToKeep();
    int nJobID = pRecord->GetJobID();
    BYTE byCategory = pRecord->GetCategory();
    int nCharID = pRecord->GetCharID();
    if (StringCchPrintfA(szQuery, 0xC00,
                         "{?=CALL _ADDTIMEDJOB (%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%I64d,%d)}",
                         nCharID, byCategory, nJobID, nTimeToKeep, nData1, nData2, nData3,
                         nData4, nData5, nData6, nData7, nData8, nSerial64, nJID))
    {
        BSAssertFail();
        return FALSE;
    }
    pstrQuery->assign(szQuery, strlen(szQuery));
    return TRUE;
}

// CTimedJob slot 7 (0x650AF0): a failed format is asserted, the string is still assigned.
BOOL CTimedJob::BuildDeleteQuery(std::string* pstrQuery)
{
    if (!((CGObj*)m_pOwner)->IsPC())
    {
        BSAssertFail();
        return FALSE;
    }
    if (!GetRecordID())
        return FALSE;
    char szQuery[0xC00];
    if (StringCchPrintfA(szQuery, 0xC00, "DELETE _TIMEDJOB WHERE ID = %d", GetRecordID()))
        BSAssertFail();
    pstrQuery->assign(szQuery, strlen(szQuery));
    return TRUE;
}

// CTimedJob slot 9 (0x650BA0)
int CTimedJob::Slot09()
{
    ITimedJobCommonData* pRecord = GetRecord();
    if (pRecord)
    {
        if (g_pShardDB)
        {
            CDBTable* pTable = pRecord->GetOwner();
            if (pTable)
                pTable->FreeRecord(pRecord);                            // sub_972210
            else
                LogPrintf(0x2000000, "TimedJob ");
        }
        m_pRecord = NULL;
    }
    int nResult = (int)(INT_PTR)m_pPeer;
    if (m_pPeer)
    {
        nResult = m_pPeer->RemoveFromKinds(this);
        m_pPeer = NULL;
    }
    m_pOwner = NULL;
    m_f0C = 0.0f;
    return nResult;
}

// ReturnConst_0_6 (0x559C70, shared by several vtables)
int CTimedJob::Slot11()
{
    return 0;
}

// nullsub_1 (0x66B100, shared): empty; eax is left as it was (0 here).
int CTimedJob::Slot13()
{
    return 0;
}

// nullsub_2 (0x9371F0, shared)
void CTimedJob::OnOwnerStateChanged(int /*nKind*/, int /*nValue*/)
{
}

// sub_650C00
// sub_6508F0 (chunk 95)
BOOL CTimedJobManager::HasJob(CTimedJob* pJob)
{
    return m_setJobs.find(pJob) != m_setJobs.end();
}

// sub_650C00
int CTimedJob::GetRecordID()
{
    if (m_pRecord)
        return GetRecord()->GetID();
    return 0;
}

// 0x6500C0
#pragma warning(push)
#pragma warning(disable: 4355)  // the member trigger keeps a pointer to its job
CTJ_SkillKeeper::CTJ_SkillKeeper()
    : m_Trigger(this)
{
    m_Trigger.m_pfnTrigger = &CTJ_SkillKeeper::OnTrigger;
    m_fTick = 0.0f;
    m_bActive = 1;
    m_bStopRequested = 0;
}
#pragma warning(pop)

// CTJ_SkillKeeper::vf01 (0x6514A0)
INT_PTR CTJ_SkillKeeper::BuildSaveQuery(std::string* pstrQuery)
{
    INT_PTR nResult = GetRecordID();
    if (!nResult)
        return nResult;
    if (m_bActive)
        return CTimedJob::BuildSaveQuery(pstrQuery);
    char szQuery[0xC00];
    szQuery[0] = 0;
    if (StringCchPrintfA(szQuery, 0xC00, "DELETE _TIMEDJOB WHERE ID = %d",
                         GetRecordID()))
    {
        BSAssertFail();
    }
    pstrQuery->assign(szQuery, strlen(szQuery));
    return (INT_PTR)pstrQuery;
}

// CTJ_SkillKeeper::vf08 (0x6511D0): the whole seconds of the tick (64-bit truncation) leave it;
// the stop of an ended job (m_bActive 0 without a stop request) ends the buff of the job's
// skill and reports event 111 to the peer.
int CTJ_SkillKeeper::Update(float fElapsed)
{
    ITimedJobCommonData* pRecord = RecordOf(this);
    m_f0C = fElapsed + m_f0C;
    m_fTick = fElapsed + m_fTick;
    if (m_fTick > 1.0)
    {
        DWORD dwSeconds = (DWORD)(__int64)m_fTick;
        if (pRecord->GetData2() == 1)
        {
            DWORD dwNow = (DWORD)time(NULL);
            if ((DWORD)pRecord->GetTimeToKeep() <= dwNow)
            {
                m_bActive = 0;
                m_f0C = 0.0f;
                m_fTick = 0.0f;
            }
            else
            {
                m_fTick = (float)(m_fTick - (double)dwSeconds);
                SaveEvery300(this);
            }
        }
        else if (pRecord->GetData2())
        {
            BSAssertFail();
        }
        else if ((DWORD)pRecord->GetTimeToKeep() <= dwSeconds)
        {
            pRecord->SetTimeToKeep(0);
            m_f0C = 0.0f;
            m_bActive = 0;
            m_fTick = 0.0f;
        }
        else
        {
            pRecord->SetTimeToKeep(pRecord->GetTimeToKeep() - dwSeconds);
            m_fTick = (float)(m_fTick - (double)dwSeconds);
            SaveEvery300(this);
        }
    }
    if (!m_bActive && !m_bStopRequested)
    {
        CGObjChar* pOwner = (CGObjChar*)m_pOwner;
        void* pBuff =
            pOwner->m_SkillBlock.FindBuff((DWORD)pRecord->GetJobID(), 0);
        if (pBuff)
            Buff_End(pBuff, 1);
        // Slot 5 (LogItem): the record goes in the item argument (the binary pushes m_pRecord).
        m_pPeer->LogItem(111, 0, 0, 0, RecordOf(this)->GetJobID(), NULL, (CGItem*)m_pRecord,
                         NULL);
    }
    return m_bActive;
}

// CTJ_SkillKeeper::vf09 (0x650D20)
int CTJ_SkillKeeper::Slot09()
{
    int nResult = CTimedJob::Slot09();
    m_fTick = 0.0f;
    m_bStopRequested = 0;
    return nResult;
}

// CTJ_SkillKeeper::vf10 (0x650CE0). The binary's eax is a pool leftover.
void __stdcall CTJ_SkillKeeper::ReturnToPool()
{
    Slot09();
    g_TJSkillKeeperPool.Free(this);
}

// CTJ_SkillKeeper::vf12 (0x650E70): the target block's +0x18 is the duration in ms and +0x1C the
// job's trigger; the action (state 0x3000, kind 2) joins the owner's buffs, the cast is announced
// (0xB070 kind 1, 0xB071 kind 1) and gets a second parameter block (the first goes back to its
// pool) whose action ID (+0x0C, as the pool left it) goes out with 0x3206 {8 and the COS game ID
// / 0, action ID, duration}; then the overlaps are set and the skill is engaged.
void CTJ_SkillKeeper::Start()
{
    ITimedJobCommonData* pRecord = RecordOf(this);
    m_fTick = 0.0f;
    BOOL bValid = pRecord->GetTimeToKeep() != 0;
    if (pRecord->GetData2() == 1)
        bValid = (DWORD)time(NULL) < (DWORD)pRecord->GetTimeToKeep();
    if (!bValid)
    {
        m_bActive = 0;
        return;
    }
    BYTE* pTargets = SkillTargetBlock_New();
    BYTE* pParams = SkillParamBlock_New();
    CSkillAction* pAction = SkillAction_New();
    Skill::sSkillPreEngageData* pBlock = (Skill::sSkillPreEngageData*)pTargets;
    pBlock->dw14 = 0;
    pBlock->dwTargetID = 0;
    pBlock->byFlag = 12;
    DWORD* pdwDuration = (DWORD*)(pTargets + 0x18);
    LONG nSeconds;
    if (pRecord->GetData2() == 1)
    {
        CDateTime dtNow((__time32_t)time(NULL));
        CDateTime dtEnd((__time32_t)pRecord->GetTimeToKeep());
        CTimeSpan span(dtEnd - dtNow);
        nSeconds = span.GetTotalSeconds();
    }
    else
    {
        nSeconds = pRecord->GetTimeToKeep();
    }
    *pdwDuration = 1000 * nSeconds;
    pBlock->dwSkillID = (DWORD)pRecord->GetJobID();
    *(void**)(pTargets + 0x1C) = &m_Trigger;
    // BUG(GS-1351): an unknown skill ID of the record is read through NULL.
    const CSkillData* pSkill = FindRefSkill((DWORD)RecordOf(this)->GetJobID());
    if (*pdwDuration > *SkillData_Ptr(pSkill, SKILLPTR_dura))
    {
        const char* pszCode = reinterpret_cast<const RefSkill*>(pSkill)->Basic_Code.c_str();
        if (CompareStringA(LOCALE_USER_DEFAULT, 0, pszCode, lstrlenA(pszCode),
                           "SKILL_MALL_PRE_APRU_4W_01",
                           lstrlenA("SKILL_MALL_PRE_APRU_4W_01")) != CSTR_EQUAL)
        {
            *pdwDuration = *SkillData_Ptr(pSkill, SKILLPTR_dura);
        }
    }
    *(BYTE**)((BYTE*)pAction + 0x14) = pTargets;
    *(BYTE**)((BYTE*)pAction + 0x18) = pParams;
    *(DWORD*)(pParams + 0x10) = 0;
    *(DWORD*)(pParams + 0x14) = 0;
    pParams[0x18] = 0;
    *(const CSkillData**)(pParams + 8) = pSkill;
    pParams[0x4C] = 0;
    *(WORD*)((BYTE*)pAction + 6) = 0x3000;
    *(DWORD*)((BYTE*)pAction + 8) = GetTickCount();
    *(DWORD*)((BYTE*)pAction + 0x0C) = 2;
    CGObjChar* pOwner = (CGObjChar*)m_pOwner;
    CGCharSkillBlock& block = pOwner->m_SkillBlock;
    block.AddAction(pAction);
    block.SendCastStart(SkillAction_Params(pAction), *(WORD*)((BYTE*)pAction + 6),
                        SkillAction_Targets(pAction));
    block.SendResult(1, 0, *(DWORD*)(SkillAction_Params(pAction) + 0x0C), 0);
    BYTE* pNewParams = NewSkillParams(pSkill);
    SkillActorData_Delete((Skill::sSkillActorData**)((BYTE*)pAction + 0x18));
    *(BYTE**)((BYTE*)pAction + 0x18) = pNewParams;
    block.SendBuffData(pNewParams, pSkill);
    CMsg* pMsg = m_pPeer->AllocMsg(0x3206);
    if (pMsg)
    {
        BYTE byKind;
        if (GObj_Cast(pOwner)->IsPet())
        {
            DWORD dwGameID = GObj_Cast(pOwner)->GetGameID();
            byKind = 8;
            pMsg->WriteBytes(&byKind, 1);
            pMsg->WriteBytes(&dwGameID, 4);
        }
        else
        {
            byKind = 0;
            pMsg->WriteBytes(&byKind, 1);
        }
        pMsg->WriteBytes(SkillAction_Params(pAction) + 0x0C, 4);
        pMsg->WriteBytes(pdwDuration, 4);
        m_pPeer->SendMsg(pMsg);
    }
    *(DWORD*)((BYTE*)pAction + 8) = GetTickCount();
    const RefSkill* pRow = reinterpret_cast<const RefSkill*>(pSkill);
    if (pRow->Action_Overlap)
        block.SetOverlapBits((DWORD)pRow->Action_Overlap, 0);
    const DWORD* pOvl2 = SkillData_Ptr(pSkill, SKILLPTR_ovl2);
    if (pOvl2)
        block.SetOverlapBits(*pOvl2, 0);
    EngageSkill(pOwner, pAction);
    m_bActive = 1;
}

// sub_651480
int CTJ_SkillKeeper::OnTrigger(DWORD dwKind, DWORD dwArg)
{
    if (dwKind == 1)
    {
        m_bActive = 0;
        m_bStopRequested = 1;
    }
    return 0;
}

// sub_650D40
BOOL CTJ_SkillKeeper::CanEngage(DWORD dwSkillID, CGObjChar* pChar)
{
    BYTE* pTargets = SkillTargetBlock_New();
    Skill::sSkillPreEngageData* pBlock = (Skill::sSkillPreEngageData*)pTargets;
    pBlock->byFlag = 0;
    pBlock->dw14 = 0;
    pBlock->dwTargetID = 0;
    pBlock->dwSkillID = dwSkillID;
    // BUG(GS-1351): an unknown skill ID is read through NULL here too.
    const CSkillData* pSkill = FindRefSkill(dwSkillID);
    const DWORD* pDura = SkillData_Ptr(pSkill, SKILLPTR_dura);
    WORD wError;
    if (pDura)
    {
        if (*(DWORD*)(pTargets + 0x18) > *pDura)
        {
            BSAssertFail();
            *(DWORD*)(pTargets + 0x18) = *SkillData_Ptr(pSkill, SKILLPTR_dura);
        }
        wError = CheckSkillPreEngageCondition_2(pChar, pTargets, 255, NULL);
    }
    else
    {
        BSAssertFail();
        wError = 0x3003;
    }
    SkillTargetBlock_Delete(&pTargets);
    if (wError)
    {
        if (GObj_Cast(pChar)->IsCOS())
        {
            CGObjChar* pOwner = ((CGObjCOS*)pChar)->m_pOwner;
            if (pOwner)
            {
                CMsg* pMsg = pOwner->AllocMsgForPeer(0xB070);
                BYTE byKind = 2;
                pMsg->WriteBytes(&byKind, 1);
                pMsg->WriteBytes(&wError, 2);
                pOwner->SendMsgToPeer(pMsg);
                return wError == 0;
            }
        }
        else
        {
            pChar->m_SkillBlock.SendError(wError);
        }
    }
    return wError == 0;
}

// ---------------------------------------------------------------------------------------------
// CTJ_PenaltyKeeper (chunk 53)

namespace
{

const int PENALTY_PK_PERIOD = 172800;     // seconds of one TotalPK point (two days)

// The packed local time (PackedDateTime.h) as a point in time.
CDateTime PenaltyKeeper_PackedToDateTime(DWORD dwPacked)
{
    return CDateTime((dwPacked & 0x3F) + 2000, (dwPacked >> 6) & 0xF, (dwPacked >> 10) & 0x1F,
                     (dwPacked >> 15) & 0x1F, (dwPacked >> 20) & 0x3F, dwPacked >> 26);
}

// The PC record of the owner (+0x34).
inline CInstancePC* PenaltyKeeper_PCRecord(void* pOwner)
{
    return (CInstancePC*)((CGObj*)pOwner)->m_pRecord;
}

}  // namespace

// CTJ_PremiumKeeper::ctor (0x650260)
CTJ_PremiumKeeper::CTJ_PremiumKeeper()
{
    m_f14 = 0.0f;
    m_f18 = 0.0f;
    m_dw20 = 0;
    m_f1C = 0.0f;
}

// sub_6502C0 (the eh vector destructor of the pool): CTimedJob's destructor only.
CTJ_PremiumKeeper::~CTJ_PremiumKeeper()
{
}

// CTJ_CoolTimeKeeper::ctor (0x650310)
CTJ_CoolTimeKeeper::CTJ_CoolTimeKeeper()
{
}

// sub_650370 (the eh vector destructor of the pool): CTimedJob's destructor only.
CTJ_CoolTimeKeeper::~CTJ_CoolTimeKeeper()
{
}

// CTJ_CompositeItemKeeper::ctor (0x650520)
CTJ_CompositeItemKeeper::CTJ_CompositeItemKeeper()
{
    m_pWork = NULL;
}

// 0x6503C0
CTJ_PenaltyKeeper::CTJ_PenaltyKeeper()
{
    m_bActive = 1;
}

// sub_650420
CTJ_PenaltyKeeper::~CTJ_PenaltyKeeper()
{
}

// CTJ_PenaltyKeeper::vf01
INT_PTR CTJ_PenaltyKeeper::BuildSaveQuery(std::string* pstrQuery)
{
    switch (GetRecord()->GetJobID())
    {
    case 0:
    {
        DWORD dwPacked = 0;
        PackedDateTime_GetLocal(&dwPacked);
        GetRecord()->SetData1((int)dwPacked);
        return CTimedJob::BuildSaveQuery(pstrQuery);
    }
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 7:
    case 8:
    case 9:
    case 10:
        break;
    default:
        BSAssertFail();
        break;
    }
    return CTimedJob::BuildSaveQuery(pstrQuery);
}

// CTJ_PenaltyKeeper::vf03: the TimeToKeep is time(0) plus the span (CTimeSpan::operator+=).
int CTJ_PenaltyKeeper::Initialize(CTimedJobManager* pMgr, CGObjChar* pOwner,
                                  ITimedJobCommonData* pRecord, int bNew)
{
    int nResult = CTimedJob::Initialize(pMgr, pOwner, pRecord, 0);
    if (!nResult)
        return nResult;
    CTimeSpan spanAdd;
    switch (GetRecord()->GetJobID())
    {
    case 0:
        if (!pOwner->IsPC())
        {
            BSAssertFail();
            return 0;
        }
        if (PenaltyKeeper_PCRecord(pOwner)->PKPenaltyPoint <= 0)
            return 1;
        LogPrintf(0x2000001, "kek! PenaltyKeeper created but you have penalty points still... "
                  "-_-; [ID: %s]", pOwner->GetCharName());
        m_bActive = 0;
        return 1;
    case 1:
        if ((BYTE)bNew != 1)
            return 1;
        spanAdd = CTimeSpan(3, 0, 0, 0);
        break;
    case 2:
        if ((BYTE)bNew != 1)
            return 1;
        spanAdd = CTimeSpan(7, 0, 0, 0);
        break;
    case 3:
    case 4:
    case 5:
        if ((BYTE)bNew != 1)
            return 1;
        spanAdd = CTimeSpan(0, 0, 0, pRecord->GetTimeToKeep());
        break;
    case 7:
        if ((BYTE)bNew != 1)
            return 1;
        spanAdd = CTimeSpan(604800);
        break;
    case 8:
    case 9:
        if ((BYTE)bNew != 1)
            return 1;
        spanAdd = CTimeSpan(86400);
        break;
    case 10:
        if ((BYTE)bNew != 1)
            return 1;
        spanAdd = CTimeSpan(259200);
        break;
    default:
        BSAssertFail();
        return 0;
    }
    CTimeSpan spanEnd((LONG)_time32(NULL));
    spanEnd += spanAdd;
    pRecord->SetTimeToKeep(spanEnd.GetTotalSeconds());
    return 1;
}

// CTJ_PenaltyKeeper::vf08: JobID 0 counts the TimeToKeep (unsigned, as a double) down; at the
// end one TotalPK point goes (slot 17) and a new period starts while points are left. The
// other JobIDs check the end time every 10 seconds of the tick (+0x0C, a float).
int CTJ_PenaltyKeeper::Update(float fElapsed)
{
    if (!m_bActive)
        return 0;
    switch (GetRecord()->GetJobID())
    {
    case 0:
    {
        double dTime = (double)(DWORD)GetRecord()->GetTimeToKeep();
        if (fElapsed >= dTime)
        {
            int nLeft = OffsetTotalPK(-1, 1);
            if (nLeft > 0)
            {
                GetRecord()->SetTimeToKeep(PENALTY_PK_PERIOD);
                return 1;
            }
            GetRecord()->SetTimeToKeep(0);
            return 0;
        }
        dTime = (double)(DWORD)GetRecord()->GetTimeToKeep();
        GetRecord()->SetTimeToKeep((int)(__int64)(dTime - fElapsed));
        return 1;
    }
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 7:
    case 8:
    case 9:
    case 10:
    {
        float fTick = m_f0C + fElapsed;
        m_f0C = fTick;
        if (m_f0C < 10.0f)
            return m_bActive;
        CDateTime now = CDateTime::GetCurrent();
        CDateTime end((__time32_t)GetRecord()->GetTimeToKeep());
        if ((end - now).GetTotalSeconds() > 0)
        {
            m_f0C = (float)(m_f0C - 10.0);
            return m_bActive;
        }
        m_bActive = 0;
        return 0;
    }
    default:
        BSAssertFail();
        return 0;
    }
}

// The dynamic initializer 0x6576C0 (SetName 0x6591D0 with the class name).
CChunkAllocatorST<CTJ_PenaltyKeeper> g_TJPenaltyKeeperPool(NULL, 0, 500, "CTJ_PenaltyKeeper");

// CTJ_PenaltyKeeper::vf10
void CTJ_PenaltyKeeper::ReturnToPool()
{
    Slot09();
    g_TJPenaltyKeeperPool.Free(this);
}

// CTJ_PenaltyKeeper::vf12. JobID 0: a record without Data1 gets the packed local time; the
// seconds since that time (0 or less: nothing) against the TimeToKeep plus one period per
// TotalPK point beyond the first: past it the PK points are cleared (slot 16) and the job
// stops, else the points of the elapsed periods go (slot 17, the absolute value of
// TotalPK - periods left - 1) and the rest of the current period is the TimeToKeep. JobIDs 3 ..
// 5 send 0x320C {2, JobID, the seconds to the end} through the manager (its slot 8 also gets a
// NULL message).
void CTJ_PenaltyKeeper::Start()
{
    m_bActive = 1;
    BYTE byKind;
    switch (GetRecord()->GetJobID())
    {
    case 0:
    {
        if (!GetRecord()->GetData1())
        {
            DWORD dwPacked = 0;
            PackedDateTime_GetLocal(&dwPacked);
            GetRecord()->SetData1((int)dwPacked);
        }
        CDateTime start = PenaltyKeeper_PackedToDateTime((DWORD)GetRecord()->GetData1());
        CDateTime now((__time32_t)_time32(NULL));
        int nElapsed = (now - start).GetTotalSeconds();
        if (nElapsed <= 0)
            return;
        int nTotalPK = GetTotalPK();
        int nLimit = GetRecord()->GetTimeToKeep() + PENALTY_PK_PERIOD * nTotalPK -
                     PENALTY_PK_PERIOD;
        if (nElapsed >= nLimit)
        {
            ClearPK(1);
            GetRecord()->SetTimeToKeep(0);
            m_bActive = 0;
            return;
        }
        int nRemain = nLimit - nElapsed;
        int nPoints = abs(nTotalPK - nRemain / PENALTY_PK_PERIOD - 1);
        if (nPoints > 0)
            OffsetTotalPK(-nPoints, 1);
        GetRecord()->SetTimeToKeep(nRemain % PENALTY_PK_PERIOD);
        return;
    }
    case 1:
    case 2:
    case 7:
    case 8:
    case 9:
    case 10:
        m_bActive = 1;
        return;
    case 3:
        byKind = 3;
        break;
    case 4:
        byKind = 4;
        break;
    case 5:
        byKind = 5;
        break;
    default:
        BSAssertFail();
        return;
    }
    m_bActive = 1;
    CDateTime now = CDateTime::GetCurrent();
    CDateTime end((__time32_t)GetRecord()->GetTimeToKeep());
    DWORD dwRemain = (DWORD)(end - now).GetTotalSeconds();
    CMsg* pMsg = m_pPeer->AllocMsg(0x320C);
    if (pMsg)
    {
        BYTE byType = 2;
        pMsg->WriteBytes(&byType, 1);
        pMsg->WriteBytes(&byKind, 1);
        pMsg->WriteBytes(&dwRemain, 4);
    }
    m_pPeer->SendMsg(pMsg);
}

// CTJ_PenaltyKeeper::vf13. eax is not kept (the base's slot 13 is empty; the caller ignores it).
int CTJ_PenaltyKeeper::Slot13()
{
    if (!m_pPeer)
        return 0;
    switch (GetRecord()->GetJobID())
    {
    case 0:
        m_pPeer->RegisterPKStateJob(this);
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 7:
    case 8:
    case 9:
    case 10:
        break;
    default:
        BSAssertFail();
        break;
    }
    return 0;
}

// CTJ_PenaltyKeeper::vf14
void CTJ_PenaltyKeeper::OnOwnerStateChanged(int nKind, int nValue)
{
    switch (GetRecord()->GetJobID())
    {
    case 0:
        if (nKind == 7 && (BYTE)nValue == 2)
        {
            if (GetPKPenaltyPoint())
                m_bActive = 0;
            else
                LogPrintf(0x2000001, "kek! PenaltyKeeper State Error [ID: %s]",
                          ((CGObj*)m_pOwner)->GetCharName());
        }
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 7:
    case 8:
    case 9:
    case 10:
        break;
    default:
        BSAssertFail();
        break;
    }
}

// CTJ_PenaltyKeeper::vf15
int CTJ_PenaltyKeeper::GetTotalPK()
{
    if (((CGObj*)m_pOwner)->IsPC())
        return PenaltyKeeper_PCRecord(m_pOwner)->TotalPK;
    BSAssertFail();
    return 0;
}

// CTJ_PenaltyKeeper::vf16: the binary returns ClearPK's / the assert's eax (not kept).
void CTJ_PenaltyKeeper::ClearPK(BOOL bSave)
{
    if (((CGObj*)m_pOwner)->IsPC())
        ((CGObjPC*)m_pOwner)->ClearPK(bSave);
    else
        BSAssertFail();
}

// CTJ_PenaltyKeeper::vf17
int CTJ_PenaltyKeeper::OffsetTotalPK(int nAmount, BOOL bSave)
{
    if (((CGObj*)m_pOwner)->IsPC())
        return ((CGObjPC*)m_pOwner)->OffsetTotalPK(nAmount, bSave);
    BSAssertFail();
    return 0;
}

// CTJ_PenaltyKeeper::vf18
int CTJ_PenaltyKeeper::GetPKPenaltyPoint()
{
    if (((CGObj*)m_pOwner)->IsPC())
        return PenaltyKeeper_PCRecord(m_pOwner)->PKPenaltyPoint;
    BSAssertFail();
    return 0;
}

// ---------------------------------------------------------------------------------------------
// CTJ_SpecialTradeKeeper and the constructor of CTJ_OpenMarketTicketKeeper (chunk 67). The
// pools follow the other TJ pools (500 per block; their dynamic initializers are not ported).

CChunkAllocatorST<CTJ_SpecialTradeKeeper> g_TJSpecialTradeKeeperPool(NULL, 0, 500,
                                                                    "CTJ_SpecialTradeKeeper");

// 0x651870 (the ICF thunk of CreateJob's category 7): a job from the pool.
CTimedJob* TJ_SpecialTradeKeeper_PoolAlloc()
{
    return g_TJSpecialTradeKeeperPool.Alloc();
}

namespace
{

const WORD MSG_SPECIAL_TRADE_TIME       = 0x320C;

const BYTE SPECIAL_TRADE_TIME_KIND      = 7;

}  // namespace

// CTJ_SpecialTradeKeeper::ctor
CTJ_SpecialTradeKeeper::CTJ_SpecialTradeKeeper()
{
}

// CTJ_SpecialTradeKeeper::vf03. CTimeSpan(days, 0, minutes, seconds) (sub_975400).
int CTJ_SpecialTradeKeeper::Initialize(CTimedJobManager* pMgr, CGObjChar* pOwner,
                                       ITimedJobCommonData* pRecord, int nArg4)
{
    if (!CTimedJob::Initialize(pMgr, pOwner, pRecord, 0))
        return 0;
    if ((BYTE)nArg4 != 1)
        return 1;
    CTimeSpan spanAdd;
    switch (GetRecord()->GetJobID())
    {
    case 0:
        spanAdd = CTimeSpan(36500, 0, 1, 0);
        break;
    case 1:
        spanAdd = CTimeSpan(0, 0, 10, 0);
        break;
    default:
        BSAssertFail();
        return 0;
    }
    CTimeSpan spanEnd((LONG)time(NULL));
    spanEnd += spanAdd;
    pRecord->SetTimeToKeep(spanEnd.GetTotalSeconds());
    return 1;
}

// CTJ_SpecialTradeKeeper::vf08
int CTJ_SpecialTradeKeeper::Update(float fElapsed)
{
    float fSum = fElapsed + m_f0C;
    m_f0C = fSum;
    if ((double)fSum >= 10.0)
    {
        switch (GetRecord()->GetJobID())
        {
        case 0:
            break;
        case 1:
        {
            CDateTime dtNow = CDateTime::GetCurrent();
            CDateTime dtEnd(GetRecord()->GetTimeToKeep());
            if ((dtEnd - dtNow).GetTotalSeconds() <= 0)
                return 0;
            break;
        }
        default:
            BSAssertFail();
            return 0;
        }
        m_f0C = m_f0C - 10.0f;
    }
    return 1;
}

// CTJ_SpecialTradeKeeper::vf10
void CTJ_SpecialTradeKeeper::ReturnToPool()
{
    Slot09();
    g_TJSpecialTradeKeeperPool.Free(this);
}

// CTJ_SpecialTradeKeeper::vf12
void CTJ_SpecialTradeKeeper::Start()
{
    switch (GetRecord()->GetJobID())
    {
    case 0:
        return;
    case 1:
        break;
    default:
        BSAssertFail();
        return;
    }
    CDateTime dtNow = CDateTime::GetCurrent();
    CDateTime dtEnd(GetRecord()->GetTimeToKeep());
    int nSeconds = (dtEnd - dtNow).GetTotalSeconds();
    CMsg* pMsg = m_pPeer->AllocMsg(MSG_SPECIAL_TRADE_TIME);
    if (!pMsg)
        return;
    BYTE byKind = SPECIAL_TRADE_TIME_KIND;
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&nSeconds, 4);
    m_pPeer->SendMsg(pMsg);
}


// ---------------------------------------------------------------------------------------------
// CTJ_NoneSkillExpDateJob (chunk 76). The pool follows the other TJ pools (500 per block; its
// dynamic initializer is not ported).

CChunkAllocatorST<CTJ_NoneSkillExpDateJob> g_TJNoneSkillExpDateJobPool(NULL, 0, 500,
                                                                      "CTJ_NoneSkillExpDateJob");

// 0x651540 (the ICF thunk of CreateJob's category 4): a job from the pool.
CTimedJob* TJ_NoneSkillExpDateJob_PoolAlloc()
{
    return g_TJNoneSkillExpDateJobPool.Alloc();
}

namespace
{

const WORD MSG_NONE_SKILL_EXP_START     = 0x3209;

const WORD MSG_NONE_SKILL_EXP_REMAIN    = 0x320A;

const WORD MSG_NONE_SKILL_EXP_END       = 0x320B;

}  // namespace

// CTJ_NoneSkillExpDateJob::ctor
CTJ_NoneSkillExpDateJob::CTJ_NoneSkillExpDateJob()
{
    m_bActive = 1;
    m_dwInterval = 3600;
}

// sub_6517F0
int CTJ_NoneSkillExpDateJob::GetRemainSeconds()
{
    CDateTime dtNow((__time32_t)time(NULL));
    CDateTime dtEnd(GetRecord()->GetTimeToKeep());
    if (!(dtNow < dtEnd))
        return 0;
    return CTimeSpan(dtEnd - dtNow).GetTotalSeconds();
}

// CTJ_NoneSkillExpDateJob::vf08
int CTJ_NoneSkillExpDateJob::Update(float fElapsed)
{
    unsigned int nNow = (unsigned int)time(NULL);
    if (nNow > (unsigned int)GetRecord()->GetTimeToKeep())
    {
        m_bActive = 0;
        CMsg* pMsg = m_pPeer->AllocMsg(MSG_NONE_SKILL_EXP_END);
        if (pMsg)
        {
            int nData1 = GetRecord()->GetData1();
            int nJobID = GetRecord()->GetJobID();
            pMsg->WriteBytes(&nJobID, 4);
            pMsg->WriteBytes(&nData1, 4);
            m_pPeer->SendMsg(pMsg);
        }
        return m_bActive;
    }
    float fSum = m_fTick + fElapsed;
    m_fTick = fSum;
    float fInterval = (float)(double)m_dwInterval;
    if (fInterval < fSum)
    {
        m_fTick = fSum - fInterval;
        CMsg* pMsg = m_pPeer->AllocMsg(MSG_NONE_SKILL_EXP_REMAIN);
        if (pMsg)
        {
            int nData1 = GetRecord()->GetData1();
            int nRemain = GetRemainSeconds();
            int nJobID = GetRecord()->GetJobID();
            pMsg->WriteBytes(&nJobID, 4);
            pMsg->WriteBytes(&nRemain, 4);
            pMsg->WriteBytes(&nData1, 4);
            m_pPeer->SendMsg(pMsg);
        }
    }
    return m_bActive;
}

// CTJ_NoneSkillExpDateJob::vf09
int CTJ_NoneSkillExpDateJob::Slot09()
{
    int nResult = CTimedJob::Slot09();
    m_fTick = 0.0f;
    return nResult;
}

// CTJ_NoneSkillExpDateJob::vf10
void CTJ_NoneSkillExpDateJob::ReturnToPool()
{
    Slot09();
    g_TJNoneSkillExpDateJobPool.Free(this);
}

// CTJ_NoneSkillExpDateJob::vf12
void CTJ_NoneSkillExpDateJob::Start()
{
    m_fTick = 0.0f;
    unsigned int nNow = (unsigned int)time(NULL);
    if (nNow >= (unsigned int)GetRecord()->GetTimeToKeep())
    {
        m_bActive = 0;
        return;
    }
    // BUG(GS-2713): a NULL packet is released or sent below.
    CMsg* pMsg = m_pPeer->AllocMsg(MSG_NONE_SKILL_EXP_START);
    if (pMsg)
    {
        int nData1 = GetRecord()->GetData1();
        int nRemain = GetRemainSeconds();
        int nJobID = GetRecord()->GetJobID();
        pMsg->WriteBytes(&nJobID, 4);
        pMsg->WriteBytes(&nRemain, 4);
        pMsg->WriteBytes(&nData1, 4);
    }
    if (GetRecord()->GetJobID())
    {
        BSAssertFail();
        g_pBSNet->ReleaseMsg(pMsg);
        return;
    }
    m_dwInterval = 3600;
    m_bActive = 1;
    m_pPeer->SendMsg(pMsg);
}
// CTJ_OpenMarketTicketKeeper::ctor
CTJ_OpenMarketTicketKeeper::CTJ_OpenMarketTicketKeeper()
{
}

// ---------------------------------------------------------------------------------------------
// CFlagWorldManager (chunk 75; the .obj range of TJ_PenaltyKeeper.cpp in files.tsv)

// sub_646EA0
void CFlagWorldManager::OnGateSelected(CGObj* pObj)
{
    GOBJ_POSITION pos;
    BYTE byTeam = 0;
    CFlagWorldMatch* pMatch = NULL;
    MatchMap::iterator itMatch = m_mapMatch.find(*(DWORD*)pObj->GetWorldID(&pos));
    if (itMatch != m_mapMatch.end())
        pMatch = itMatch->second;
    if (pMatch)
    {
        byTeam = pMatch->GetTeamOfJID(pObj->GetJID());
        pMatch->m_vecScore.at(byTeam) = 1;
    }
    else
    {
        // BUG(GS-2693): the match is read below anyway.
        BSAssertFail();
    }
    DWORD dwGate = 0;
    int nIndex = 0;
    for (std::vector<const BYTE*>::reverse_iterator it = m_vecGatePos.rbegin();
         it != m_vecGatePos.rend(); ++it, ++nIndex)
    {
        if (nIndex == byTeam)
        {
            dwGate = *(const DWORD*)*it;
            break;
        }
    }
    for (CFlagWorldMatch::TeamByJIDMap::iterator it = pMatch->m_mapTeam.begin();
         it != pMatch->m_mapTeam.end(); ++it)
    {
        CGObjPC* pPC = CGame::FindPCByJID(it->first);
        if (!pPC)
            continue;
        GOBJ_POSITION posPC;
        if (*(DWORD*)GObj_Cast(pPC)->GetWorldID(&posPC) != pMatch->GetWorldLayer())
            continue;
        CMsg* pMsg = GObj_Cast(pPC)->AllocMsgForPeer(0x34B1);
        BYTE abyKind[2] = { 0xFF, 0x0B };
        pMsg->WriteBytes(&abyKind[0], 1);
        pMsg->WriteBytes(&abyKind[1], 1);
        pMsg->WriteBytes(&dwGate, 4);
        pMsg->WriteBytes(&byTeam, 1);
        *pMsg << pObj->GetCharName();
        GObj_Cast(pPC)->SendMsgToPeer(pMsg);
    }
}

// sub_6473B0
void CFlagWorldManager::ReleaseFlag(CGObj* pObj)
{
    if (!pObj || !pObj->IsPC())
        return;
    GOBJ_POSITION pos;
    MatchMap::iterator it = m_mapMatch.find(*(DWORD*)pObj->GetWorldID(&pos));
    if (it == m_mapMatch.end() || !it->second)
        return;
    CFlagWorldMatch* pMatch = it->second;
    if (pMatch->m_dwHolderJID)
        return;
    for (int i = 0; i < 3; ++i)
    {
        FlagWorldTeamState& state = pMatch->m_aState[i];
        if (state.m_dw0C && (!state.m_dw08 || state.m_dw08 == pObj->GetJID()))
        {
            state.m_dw0C = 0;
            state.m_dw04 = 1;
            state.m_dw08 = 0;
        }
    }
    ((CGObjPC*)pObj)->SetAsyncQueryPending(0);
    ((CGObjPC*)pObj)->vf426();
}

// ---------------------------------------------------------------------------------------------
// CFlagWorldManager: the flag holder (chunk 95)

namespace
{

// 0x34B1 {0xFF, byKind} to the object.
void FlagWorld_SendNotice(CGObj* pObj, BYTE byKind)
{
    CMsg* pMsg = pObj->AllocMsgForPeer(0x34B1);
    BYTE byFF = 0xFF;
    pMsg->WriteBytes(&byFF, 1);
    pMsg->WriteBytes(&byKind, 1);
    pObj->SendMsgToPeer(pMsg);
}

}  // namespace

// sub_6470A0. The match lookup is the folded CPartyManager::FindParty code.
void CFlagWorldManager::TakeFlagNPC(CGObj* pNPC, CGObj* pPC)
{
    if (!pPC || !pNPC || !pPC->IsPC() || !pNPC->IsNPC())
        return;
    GOBJ_PLACE place = pPC->GetPlace();
    if (g_pRegionManager->ResolveMove(1, 1, &pNPC->GetPlace(), &place, NULL, NULL) == 1)
    {
        FlagWorld_SendNotice(pPC, 0x18);
        return;
    }
    pNPC->SetLifeState(3, 0xFF, 0.0f);
    GOBJ_POSITION pos;
    MatchMap::iterator it = m_mapMatch.find(*(DWORD*)pPC->GetWorldID(&pos));
    if (it == m_mapMatch.end() || !it->second)
    {
        BSAssertFail();
        return;
    }
    DWORD dwJID = pPC->GetJID();
    GOBJ_POSITION posKey;
    SetFlagHolder((const DWORD*)pPC->GetWorldID(&posKey), dwJID);
    ((CGObjPC*)pPC)->vf426();
}

// sub_6471D0. The checked tree iterators of the team map are walked as plain iterators; for a
// player that is not the holder the loop stops at its first entry (no message).
void CFlagWorldManager::OnPlayerDead(CGObj* pObj)
{
    if (!pObj)
        return;
    GOBJ_POSITION pos;
    MatchMap::iterator itMatch = m_mapMatch.find(*(DWORD*)pObj->GetWorldID(&pos));
    if (itMatch == m_mapMatch.end() || !itMatch->second)
        return;
    CFlagWorldMatch* pMatch = itMatch->second;
    BOOL bHolder = FALSE;
    if (pMatch->m_dwHolderJID == pObj->GetJID())
    {
        bHolder = TRUE;
        if (!g_pFlagWorldManager)
            BSAssertFail();
        GOBJ_POSITION posKey;
        if (!SpawnMonsterAt("NPC_EVENT_FLAGWAR_FLAG", &pObj->GetPlace(),
                            (const WORD*)pObj->GetWorldID(&posKey), 0.0f))
        {
            BSAssertFail();
            return;
        }
        GOBJ_POSITION posHolder;
        SetFlagHolder((const DWORD*)pObj->GetWorldID(&posHolder), 0);
        for (int i = 0; i < 3; ++i)
        {
            pMatch->m_aState[i].m_dw0C = 0;
            pMatch->m_aState[i].m_dw08 = 0;
            pMatch->m_aState[i].m_dw04 = 1;
        }
    }
    for (CFlagWorldMatch::TeamByJIDMap::iterator it = pMatch->m_mapTeam.begin();
         it != pMatch->m_mapTeam.end(); ++it)
    {
        if (!bHolder)
            break;
        CGObjPC* pPC = CGame::FindPCByJID(it->first);
        if (!pPC)
            continue;
        GOBJ_POSITION posPC;
        if (*(DWORD*)GObj_Cast(pPC)->GetWorldID(&posPC) != pMatch->GetWorldLayer())
            continue;
        FlagWorld_SendNotice(GObj_Cast(pPC), 0x0F);
    }
}

// sub_647D40. The checked tree iterators of the team map are walked as plain iterators.
void CFlagWorldManager::SetFlagHolder(const DWORD* pdwWorldLayer, DWORD dwJID)
{
    MatchMap::iterator itMatch = m_mapMatch.find(*pdwWorldLayer);
    if (itMatch == m_mapMatch.end() || !itMatch->second)
    {
        BSAssertFail();
        return;
    }
    CFlagWorldMatch* pMatch = itMatch->second;
    if (!dwJID)
    {
        if (pMatch->m_dwHolderJID)
        {
            CGObjPC* pOld = CGame::FindPCByJID(pMatch->m_dwHolderJID);
            if (pOld)
            {
                BYTE byTeam = pMatch->GetTeamOfJID(pMatch->m_dwHolderJID);
                if (byTeam > 1)
                {
                    BSAssertFail();
                    LogPrintf(0x2000001, "Abnormal Team Number!!. TeamNo : %d", byTeam);
                    return;
                }
                pMatch->m_dwC4 = 0;
                const RefSkill* pSkill = byTeam ? m_pFlagSkill2 : m_pFlagSkill1;
                ((CGObjChar*)pOld)->m_SkillBlock.EndBuff((DWORD)pSkill->ID);
                pOld->SetAsyncQueryPending(0);
            }
        }
        pMatch->SetHolderJID(dwJID);
        return;
    }
    if (dwJID == pMatch->m_dwHolderJID)
    {
        pMatch->SetHolderJID(dwJID);
        return;
    }
    CGObjPC* pPC = CGame::FindPCByJID(dwJID);
    if (!pPC)
    {
        pMatch->SetHolderJID(dwJID);
        return;
    }
    BYTE byTeam = pMatch->GetTeamOfJID(dwJID);
    if (byTeam > 1)
    {
        LogPrintf(0x2000001, "Abnormal TeamNumber for Flagworld!!. TeamNo : %d", byTeam);
        BSAssertFail();
        return;
    }
    const RefSkill* pSkill = byTeam ? m_pFlagSkill2 : m_pFlagSkill1;
    if (!pSkill)
    {
        LogPrintf(0x2000001, "EngageBuffSkill Failed. m_pSkillEffect[ %d ] == NULL", byTeam);
        BSAssertFail();
        return;
    }
    // The binary tests the address of the skill block (+0xA30) for NULL.
    if ((DWORD_PTR)pPC == (DWORD_PTR)0 - FIELD_OFFSET(CGObjChar, m_SkillBlock))
    {
        LogPrintf(0x2000001, "SkillManager is NULL!!!");
        BSAssertFail();
        return;
    }
    if (!((CGObjChar*)pPC)->m_SkillBlock.UseSkill(reinterpret_cast<const CSkillData*>(pSkill),
                                                  0, 0))
    {
        LogPrintf(0x2000001, "EngageBuffSkill Failed( %s). TeamNo : %d",
                  pSkill->Basic_Code.c_str(), byTeam);
        BSAssertFail();
        return;
    }
    pMatch->m_dwC4 = GetTickCount();
    for (CFlagWorldMatch::TeamByJIDMap::iterator it = pMatch->m_mapTeam.begin();
         it != pMatch->m_mapTeam.end(); ++it)
    {
        BYTE byEntryTeam = it->second;
        CGObjPC* pMember = CGame::FindPCByJID(it->first);
        if (!pMember)
            continue;
        GOBJ_POSITION pos;
        if (*(DWORD*)GObj_Cast(pMember)->GetWorldID(&pos) != pMatch->GetWorldLayer())
            continue;
        CMsg* pMsg = GObj_Cast(pMember)->AllocMsgForPeer(0x34B1);
        BYTE byFF = 0xFF;
        pMsg->WriteBytes(&byFF, 1);
        if (byEntryTeam == byTeam)
        {
            BYTE byKind = 9;
            pMsg->WriteBytes(&byKind, 1);
            *pMsg << GObj_Cast(pPC)->GetCharName();
        }
        else
        {
            BYTE byKind = 10;
            pMsg->WriteBytes(&byKind, 1);
        }
        GObj_Cast(pMember)->SendMsgToPeer(pMsg);
    }
    pPC->SetAsyncQueryPending(0);
    pMatch->SetHolderJID(dwJID);
}

// DB_AddFlagEventParticipant (0x6480E0)
// sub_6484E0
void CFlagWorldManager::BeginParticipation(DWORD dwEntryOpen)
{
    m_bEntryOpen = dwEntryOpen;
    OnMsgKind2();
}

// sub_6484F0. The broadcast of kind 3 is inlined (SendKindToWorlds' code).
void CFlagWorldManager::EndParticipation()
{
    m_listParticipant.clear();
    SendKindToWorlds(3);
}

// sub_648550
void CFlagWorldManager::SendKindToWorlds(BYTE byKind)
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(0x34B1);
    pMsg->WriteBytes(&byKind, 1);
    GetSingleton_CGameWorldMgr()->Broadcast(pMsg);
}

// sub_6485A0
void CFlagWorldManager::FinishFlagWorld()
{
    OnFinished();
}

// DB_AddFlagEventParticipant (0x6480E0)
BOOL CFlagWorldManager::AddEventParticipant(CGObjPC* pPC)
{
    if (!pPC || !GObj_Cast(pPC)->IsPC())
        return FALSE;
    char szQuery[0xC00];
    StringCchPrintfA(szQuery, 0xC00, "exec _AddFlagEventParticipant %d",
                     GObj_Cast(pPC)->GetJID());
    std::string strQuery(szQuery);
    AQ_BrutalQuery::Post(strQuery.c_str());
    FlagWorld_SendNotice(GObj_Cast(pPC), 0x0C);
    return TRUE;
}

// Rewrite helpers of sub_647460 / sub_647880 (both bodies repeat this code inline).
namespace
{

// The player gets the move command 0x7021 to 10 from the flag on the line from the flag to him
// (GetOffsetXZ with the flag's position and region first); every product and sum is stored as a
// float before the cast to int. A refused message is skipped and released.
void FlagWorld_MoveToFlag(CGObj* pPC, CGObj* pFlag)
{
    Vector3 vPC = pPC->GetPlace().pos;
    Vector3 vFlag = pFlag->GetPlace().pos;
    WORD wPCRegion;
    const WORD* pwPCRegion = pPC->GetRegionID(&wPCRegion);
    WORD wFlagRegion;
    const WORD* pwFlagRegion = pFlag->GetRegionID(&wFlagRegion);
    Vector3 vDir;
    RegionID::GetOffsetXZ(&vDir, &vFlag, &vPC, pwFlagRegion, pwPCRegion);
    vDir.Normalize();
    GOBJ_MOVE_INFO move;
    move.byType = 1;
    move.bySpeedMode = 1;
    WORD wRegion;
    move.wRegionID = *pFlag->GetRegionID(&wRegion);
    Vector3 vBase = pFlag->GetPlace().pos;
    float fX = (float)(vDir.x * 10.0);
    float fY = (float)(vDir.y * 10.0);
    float fZ = (float)(10.0 * vDir.z);
    float fDestX = fX + vBase.x;
    float fDestY = vBase.y + fY;
    float fDestZ = vBase.z + fZ;
    move.x = (int)fDestX;
    move.y = (int)fDestY;
    move.z = (int)fDestZ;
    CCmdSource* pSource = static_cast<CGObjChar*>(pPC)->m_pCmdSource;
    CMsg* pMsg = pSource->AllocCmdMsg(0x7021);
    MoveInfo_Write(&move, pMsg, FALSE);
    if (!static_cast<CGObjChar*>(pPC)->m_pCmdSource->PushCmd(pMsg))
    {
        pMsg->SkipRemaining();
        static_cast<CGObjChar*>(pPC)->m_pCmdSource->ReleaseCmdMsg(pMsg);
    }
}

// Every player object of the layer of pPC gets 0x34B1 {0x0A, the game ID of pPC};
// bReleaseAgain: the message is released once more after the send (sub_647880).
void FlagWorld_NotifyLayer(CGObj* pPC, BOOL bReleaseAgain)
{
    GObjUserMap* pUsers = pPC->m_WorldContext.m_pLayer->GetUsers();
    for (GObjUserMap::iterator it = pUsers->begin(); it != pUsers->end(); ++it)
    {
        CGObj* pUser = it->second;
        if (!pUser || !pUser->IsPC())
            continue;
        CMsg* pMsg = pUser->AllocMsgForPeer(0x34B1);
        DWORD dwGameID = pPC->GetGameID();
        BYTE byKind = 0x0A;
        pMsg->WriteBytes(&byKind, 1);
        pMsg->WriteBytes(&dwGameID, 4);
        pUser->SendMsgToPeer(pMsg);
        if (bReleaseAgain)
            g_pBSNet->ReleaseMsg(pMsg);     // BUG(GS-2710): SendMsgToPeer released it already.
    }
}

} // namespace

// sub_647460 (chunk 76, C75 pending). The team index loop compares the team object's game ID
// with the flag's (the flag's is read first).
void CFlagWorldManager::TakeFlag(CGObj* pFlag, CGObj* pObj)
{
    if (!pObj || !pFlag)
    {
        BSAssertFail();
        return;
    }
    if (!pObj->IsPC())
        return;
    GOBJ_POSITION pos;
    MatchMap::iterator itMatch = m_mapMatch.find(*(DWORD*)pObj->GetWorldID(&pos));
    if (itMatch == m_mapMatch.end() || !itMatch->second)
        return;
    CFlagWorldMatch* pMatch = itMatch->second;
    unsigned int nTeam = 0;
    for (;;)
    {
        CGObj* pTeamObj = pMatch->GetTeamObject(nTeam);
        DWORD dwFlagID = pFlag->GetGameID();
        if (pTeamObj->GetGameID() == dwFlagID)
            break;
        if (++nTeam >= 3)
            break;
    }
    switch (nTeam)
    {
    case 0:
        break;
    case 1:
        if (pMatch->GetTeamOfJID(pObj->GetJID()) != 1)
            return;
        break;
    case 2:
        if (pMatch->GetTeamOfJID(pObj->GetJID()) != 0)
            return;
        break;
    default:
        // BUG(GS-2711): no team object is the flag; m_aState[3] (m_dwC4 and past the match)
        // is used below.
        BSAssertFail();
        break;
    }
    FlagWorldTeamState* pState = &pMatch->m_aState[nTeam];
    if (pState->m_dw00 != 0)
        return;
    if (pState->m_dw0C)
    {
        CMsg* pMsg = pObj->AllocMsgForPeer(0x34B1);
        BYTE byResult = 0xFF;
        BYTE byKind = 0x12;
        pMsg->WriteBytes(&byResult, 1);
        pMsg->WriteBytes(&byKind, 1);
        pObj->SendMsgToPeer(pMsg);
        return;
    }
    if (!pObj->IsInRange(pFlag, 15.0f))
    {
        FlagWorld_MoveToFlag(pObj, pFlag);
        return;
    }
    FlagWorld_NotifyLayer(pObj, FALSE);
    pState->m_dw0C = GetTickCount() + 5000;
    pState->m_dw04 = 1;
    pState->m_dw08 = pObj->GetJID();
    ((CGObjPC*)pObj)->SetAsyncQueryPending(1);
    ((CGObjPC*)pObj)->vf426();
}

// sub_647880 (chunk 76, C75 pending). Here the team object's game ID is read first.
void CFlagWorldManager::ReturnFlag(CGObj* pFlag, CGObj* pObj)
{
    if (!pObj || !pFlag)
    {
        BSAssertFail();
        return;
    }
    if (!pObj->IsPC())
        return;
    GOBJ_POSITION pos;
    MatchMap::iterator itMatch = m_mapMatch.find(*(DWORD*)pObj->GetWorldID(&pos));
    if (itMatch == m_mapMatch.end() || !itMatch->second)
        return;
    CFlagWorldMatch* pMatch = itMatch->second;
    DWORD dwHolderJID = pMatch->m_dwHolderJID;
    if (pObj->GetJID() != dwHolderJID)
        return;
    unsigned int nTeam = 0;
    for (;;)
    {
        DWORD dwTeamObjID = pMatch->GetTeamObject(nTeam)->GetGameID();
        if (dwTeamObjID == pFlag->GetGameID())
            break;
        if (++nTeam >= 3)
            break;
    }
    switch (nTeam)
    {
    case 0:
        return;
    case 1:
        if (pMatch->GetTeamOfJID(pObj->GetJID()) != 0)
            return;
        break;
    case 2:
        if (pMatch->GetTeamOfJID(pObj->GetJID()) != 1)
            return;
        break;
    default:
        // BUG(GS-2711): as in TakeFlag, m_aState[3] is used below.
        BSAssertFail();
        break;
    }
    FlagWorldTeamState* pState = &pMatch->m_aState[nTeam];
    if (pState->m_dw00 != 1)
        return;
    if (pState->m_dw0C)
    {
        CMsg* pMsg = pObj->AllocMsgForPeer(0x34B1);
        BYTE byResult = 0xFF;
        BYTE byKind = 0x13;
        pMsg->WriteBytes(&byResult, 1);
        pMsg->WriteBytes(&byKind, 1);
        pObj->SendMsgToPeer(pMsg);
        return;
    }
    if (!pObj->IsInRange(pFlag, 15.0f))
    {
        FlagWorld_MoveToFlag(pObj, pFlag);
        return;
    }
    FlagWorld_NotifyLayer(pObj, TRUE);
    pState->m_dw0C = GetTickCount() + 5000;
    pState->m_dw04 = 0;
    pState->m_dw08 = 0;
    ((CGObjPC*)pObj)->SetAsyncQueryPending(1);
    ((CGObjPC*)pObj)->vf426();
}

#include "SR_GameServer/GObjChar.h"            // CGObjChar::m_pCmdSource
#include "SR_GameServer/CmdSrcNet.h"            // CCmdSource
#include "SR_GameServer/GObjMoverByCmd.h"       // GOBJ_MOVE_INFO, MoveInfo_Write
#include "SR_GameServer/EventArg.h"             // CGameWorldLayer::GetUsers
#include "NavMesh_new/RegionID.h"               // RegionID::GetOffsetXZ

// ---------------------------------------------------------------------------------------------
// Chunk 80: CFlagWorldManager::OpenEntry (TriggeredActor.h). files.tsv puts 0x646A20 in this
// file's range (0x6467B0 ..), like CloseEntry 0x646A70 (which an earlier chunk put in
// TriggeredActor.cpp).

// sub_646A20
void CFlagWorldManager::OpenEntry()
{
    if (m_bEntryOpen != 1)
    {
        CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
        pMsg->SetOpcode(0x74B0);
        BYTE byKind = 8;
        pMsg->WriteBytes(&byKind, 1);
        CMainProcess::SendToShardManager(pMsg);
        m_bEntryOpen = 1;
    }
}

// ---------------------------------------------------------------------------------------------
// Chunk 93

// sub_648030 (TJ_PenaltyKeeper.obj by the address)
void CFlagWorldManager::OnResurrect(CGObj* pObj)
{
    if (!pObj || !pObj->IsPC())
        return;
    GOBJ_POSITION pos;
    MatchMap::iterator it = m_mapMatch.find(*(DWORD*)pObj->GetWorldID(&pos));
    if (it == m_mapMatch.end() || !it->second)
        return;
    it->second->OnMemberResurrect(pObj);
}

// ---------------------------------------------------------------------------------------------
// Chunk 108

// sub_648080 (player in eax, manager in ecx; CGameWorld_Flag::OnPCLeave): the match lookup is the
// folded find of CPartyManager::FindParty (NULL without a match).
void CFlagWorldManager::OnPlayerLeave(CGObj* pObj)
{
    if (!pObj || !pObj->IsPC())
        return;
    OnPlayerDead(pObj);
    ReleaseFlag(pObj);
    GOBJ_POSITION pos;
    MatchMap::iterator it = m_mapMatch.find(*(DWORD*)pObj->GetWorldID(&pos));
    if (it == m_mapMatch.end() || !it->second)
        return;
    it->second->RemovePlayer(pObj);
}

// ---------------------------------------------------------------------------------------------
// Chunk 110: the flag poles of a match and the end of the flag world (files.tsv puts 0x646850 ..
// 0x647CA0 in this file's range)

// sub_646860. The team object getter / setter are CFlagWorldMatch::GetTeamObject /
// SetTeamObject (sub_644580 / sub_644590); the spot is a local FlagWorldTeamSpot used as the
// place (the same 0x18 byte layout as GOBJ_PLACE).
void CFlagWorldManager::ResetFlagPoles(const DWORD* pdwWorldLayer, int nTeam, int nKind)
{
    MatchMap::iterator it = m_mapMatch.find(*pdwWorldLayer);
    CFlagWorldMatch* pMatch = it != m_mapMatch.end() ? it->second : NULL;
    if (!pMatch)
    {
        BSAssertFail();
        return;
    }
    for (int i = 0; i < 3; ++i)
    {
        int nPoleKind = (i == nTeam && nKind == 1) ? 0 : 1;
        if (pMatch->GetTeamObject(i))
        {
            pMatch->GetTeamObject(i)->SetLifeState(3, 0xFF, 0.0f);
            pMatch->SetTeamObject(i, NULL);
            pMatch->m_aState[i].m_dw00 = 1;
        }
        if (pMatch->GetTeamObject(i))
            continue;
        FlagWorldTeamSpot spot;
        GOBJ_PLACE* pPlace = reinterpret_cast<GOBJ_PLACE*>(spot.SetForTeam(i));
        CGObj* pPole = SpawnMonsterAt(GetFlagPoleCodeName(i, nPoleKind), pPlace,
                                      (const WORD*)pdwWorldLayer, 0.0f);
        if (!pPole)
            BSAssertFail();
        pMatch = pMatch->SetTeamObject(i, pPole);
        pMatch->m_aState[i].m_dw00 = nPoleKind;
    }
}

// sub_646850
int CFlagWorldManager::SpawnInitialFlagPoles(const DWORD* pdwWorldLayer)
{
    ResetFlagPoles(pdwWorldLayer, 0, 1);
    return 1;
}

// sub_647CA0. The lengths are taken second string first.
int CFlagWorldManager::GetWinningTeam(const DWORD* pdwWorldLayer)
{
    MatchMap::iterator it = m_mapMatch.find(*pdwWorldLayer);
    CFlagWorldMatch* pMatch = it != m_mapMatch.end() ? it->second : NULL;
    if (!pMatch)
    {
        BSAssertFail();
        return -1;
    }
    for (int i = 0; i < 3; ++i)
    {
        if (!pMatch->GetTeamObject(i))
            continue;
        CGObj* pPole = pMatch->GetTeamObject(i);
        const char* pszFlap = GetFlagPoleCodeName(i, 0);
        const char* pszCodeName = pPole->GetCodeName();
        int nFlap = lstrlenA(pszFlap);
        int nCodeName = lstrlenA(pszCodeName);
        if (CompareStringA(0x400, 0x10001, pszCodeName, nCodeName, pszFlap, nFlap) ==
            CSTR_EQUAL)
            return i;
    }
    return -1;
}

// sub_646BE0. The game world manager is asserted before the broadcast; the item add result is
// not checked.
void CFlagWorldManager::AwardWinners()
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(0x34B1);
    BYTE byKind = 9;
    pMsg->WriteBytes(&byKind, 1);
    GetSingleton_CGameWorldMgr()->Broadcast(pMsg);
    m_bEntryOpen = 0;
    for (MatchMap::iterator it = m_mapMatch.begin(); it != m_mapMatch.end(); ++it)
    {
        CFlagWorldMatch* pMatch = it->second;
        if (!pMatch)
            continue;
        DWORD dwWorldLayer = pMatch->GetWorldLayer();
        int nWinner = GetWinningTeam(&dwWorldLayer);
        BYTE byWinnerTeam;
        if (nWinner == 1)
            byWinnerTeam = 0;
        else if (nWinner == 2)
            byWinnerTeam = 1;
        else
            byWinnerTeam = 0xFF;
        for (CFlagWorldMatch::TeamByJIDMap::iterator itTeam = pMatch->m_mapTeam.begin();
             itTeam != pMatch->m_mapTeam.end(); ++itTeam)
        {
            CGObjPC* pPC = CGame::FindPCByJID(itTeam->first);
            if (!pPC)
                continue;
            GOBJ_POSITION pos;
            if (pMatch->GetWorldLayer() != *(DWORD*)pPC->GetWorldID(&pos))
                continue;
            BYTE byFF = 0xFF;
            if (byWinnerTeam == pMatch->GetTeamOfJID(pPC->GetJID()))
            {
                DWORD dwResult = 0;
                pPC->AddItem_EXT(0, "ITEM_ETC_E080723_ICETROPHY", 1, &dwResult, 1, 0, 0, 0, 0, 1,
                                 0, 0);
                DWORD dwTime = (DWORD)m_dt60.GetTime();
                CLogBuilder* pLog = GetSingleton_CLogBuilder();
                DWORD dwLevel = (DWORD)pPC->GetLevel() << 8;
                pLog->LogChar(NULL, pPC, 0xEA, dwTime, dwLevel | 4);
                CMsg* pNotice = pPC->AllocMsgForPeer(0x34B1);
                BYTE byNotice = 0x11;
                pNotice->WriteBytes(&byFF, 1);
                pNotice->WriteBytes(&byNotice, 1);
                pPC->SendMsgToPeer(pNotice);
            }
            else
            {
                CMsg* pNotice = pPC->AllocMsgForPeer(0x34B1);
                pNotice->WriteBytes(&byFF, 1);
                BYTE byNotice = (nWinner == 1 || nWinner == 2) ? 0x16 : 0x17;
                pNotice->WriteBytes(&byNotice, 1);
                pPC->SendMsgToPeer(pNotice);
                pPC->LeaveWorldReq();
            }
        }
    }
}

// ---------------------------------------------------------------------------------------------
// The pool of the cool time entries (LINKGAP pass; no init function, 500 per block, the name
// "CoolTimeInfo" from its SetName instance 0x64D360).
CChunkAllocatorST<sCoolTimeInfo> g_CoolTimeInfoPool(NULL, 0, 500,
    "CoolTimeInfo");                                                // 0xD159F8, initializer 0x64CC50

// LINKGAP pass: the former placeholder of GItemExpendable.h is CTJ_SkillKeeper::CanEngage
// (sub_650D40, skill ID in eax, target in ebx).
BOOL GObjChar_CanTakeSkill(DWORD dwSkillID, CGObj* pTarget)
{
    return CTJ_SkillKeeper::CanEngage(dwSkillID, static_cast<CGObjChar*>(pTarget));
}
