#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameEventArg.h"

#include <hash_map>
#include <map>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/InstanceRecords.h"   // InstanceRecord_IsCOSTypeID4_3or4
#include "ServerCommon/RefDataObj.h"
#include "SR_GameServer/GameExtern.h"          // g_wGameServerIndex
#include "SR_GameServer/GameServerExtern.h"    // GetSingleton_CMap
#include "SR_GameServer/GameWorld.h"
#include "SR_GameServer/GameWorldExtern.h"     // g_pRegionManager, CGObj::GetPlace
#include "SR_GameServer/GItem.h"               // CMap::FitPlace
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/WorldLayerObjContainer.h"
#include "SR_GameServer/AINavDataManager.h"
#include "SR_GameServer/GObjPC.h"             // m_WorldContext
#include "NavMesh_new/RegionManagerBody.h"
#include "SR_GameServer/EventArg.h"
#include "SR_GameServer/BoxOffice.h"
#include "SR_GameServer/GObjExtern.h"          // GameReferenceData_GetLevelData
#include "BSLib/DB/Database.h"                   // CDBTable::FreeRecord
#include "ServerCommon/PoolObject.h"
#include "ServerCommon/RefDataMisc.h"            // RefTID_Is_1_2_4 / 1_2_5
#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/ShardDB.h"                // GetSingleton_CShardDB
#include "SR_GameServer/AgentMsg.h"
#include "SR_GameServer/AINest.h"                // AI::NestSpawnKind_GetFactor
#include "SR_GameServer/GameAI.h"
#include "SR_GameServer/GameTime.h"              // CharData
#include "SR_GameServer/GameTriggerAction.h"     // CGameTriggerVariable
#include "SR_GameServer/GObjMob.h"
#include "SR_GameServer/MainProcess.h"           // CMainProcess::SendToShardManager
#include "SR_GameServer/BattleArena.h"           // BattleArena_HasGameWorld
#include "SR_GameServer/BattleArenaInfoFlag.h"   // CBattleArenaManager::OnMemberEvent
#include "SR_GameServer/TriggeredActor.h"        // CFlagWorldManager
#include "SR_GameServer/Transaction.h"           // GetSingleton_CLogBuilder
#include "SR_GameServer/GObjChar.h"              // CGObjChar::StopMove

// sub_5ECFB0. Not a CWicket member (the wicket's +8 is its world key); the object's +8 is read
// through the pointer until its class is known.
BOOL Wicket_IsOnThisServer(const void* pObj)
{
    const WICKET_TARGET* pTarget = *(const WICKET_TARGET* const*)((const BYTE*)pObj + 8);
    return pTarget && pTarget->wServerIndex == g_wGameServerIndex;
}

// The members of a layer that GiveExp*Members rewards; bAlliance: the alliance ID with a guild.
static void GameWorld_GiveExpToMembers(CGameWorldLayer* pLayer, BOOL bAlliance, DWORD dwID,
                                       __int64 nMultiplier)
{
    GObjUserMap* pUsers = pLayer->GetUsers();
    for (GObjUserMap::iterator it = pUsers->begin(); it != pUsers->end(); ++it)
    {
        CGObj* pObj = it->second;
        if (!pObj || !pObj->IsPC())
            continue;
        CGObjPC* pPC = dynamic_cast<CGObjPC*>(pObj);
        if (!pPC)
            continue;
        if (bAlliance)
        {
            if (!pPC->GetGuildID() || pPC->GetAllianceID() != dwID)
                continue;
        }
        else if (pPC->GetGuildID() != dwID)
        {
            continue;
        }
        CGameReferenceData* pRef = GetSingleton_CGameReferenceData();
        BYTE byLevel = GObj_Cast(pPC)->GetLevel();
        // j_STL_vector_Xran_12 (0x411130): the level row.
        const BYTE* pLevel = GameReferenceData_GetLevelData(pRef, byLevel);
        if (!pLevel)
        {
            BSAssertFail();
            return;
        }
        __int64 nExp = (__int64)*(const DWORD*)(pLevel + 0x1C) * nMultiplier;
        // The sixth argument is a stale stack DWORD in the binary (slot 92 takes 0x18 bytes, five
        // are pushed); 0 here.
        GObj_Cast(pPC)->OffsetExpPoint(0, 0, 0, (int)(DWORD)nExp, (int)(DWORD)(nExp >> 32), 0);
    }
}

// sub_5ECCE0
void CGameWorld::GiveExpToGuildMembers(WORD wLayerID, DWORD dwGuildID, __int64 nMultiplier)
{
    CGameWorldLayer* pLayer = m_vecLayer.at(wLayerID);
    if (!pLayer)
    {
        BSAssertFail();
        return;
    }
    GameWorld_GiveExpToMembers(pLayer, FALSE, dwGuildID, nMultiplier);
}

// sub_5ECE20
void CGameWorld::GiveExpToAllianceMembers(WORD wLayerID, DWORD dwAllianceID,
                                          __int64 nMultiplier)
{
    CGameWorldLayer* pLayer = m_vecLayer.at(wLayerID);
    if (!pLayer)
    {
        BSAssertFail();
        return;
    }
    GameWorld_GiveExpToMembers(pLayer, TRUE, dwAllianceID, nMultiplier);
}

// ---------------------------------------------------------------------------------------------
// CGameWorld slots (chunk 49)

namespace
{

// 0xD01318: the agent message of the world sends (slots 24, 25, 33 .. 35).
CAgentMsg s_WorldAgentMsg;

enum GAMEWORLD_SEND_FILTER
{
    SEND_ALL        = 0,
    SEND_ALLIANCE   = 1,    // CGObjPC::GetAllianceID
    SEND_GUILD      = 2,    // CGObjPC::GetGuildID
};

// The players of the layer (the filter's ID matching) go to s_WorldAgentMsg; the count. A
// player without a client context is logged with pszLog.
int GameWorld_AddLayerClients(CGameWorldLayer* pLayer, int nFilter, DWORD dwID,
                              const char* pszLog)
{
    int nCount = 0;
    GObjUserMap* pUsers = pLayer->GetUsers();
    for (GObjUserMap::iterator it = pUsers->begin(); it != pUsers->end(); ++it)
    {
        CGObj* pObj = it->second;
        if (!pObj || !pObj->IsPC())
            continue;
        CGObjPC* pPC = static_cast<CGObjPC*>(pObj);
        if (nFilter == SEND_ALLIANCE && pPC->GetAllianceID() != dwID)
            continue;
        if (nFilter == SEND_GUILD && pPC->GetGuildID() != dwID)
            continue;
        if (pPC->GetClientContext())
        {
            s_WorldAgentMsg.AddTargetClient(pPC->GetClientContext());
            ++nCount;
        }
        else
        {
            LogPrintf(0x2000001, pszLog);
        }
    }
    return nCount;
}

} // namespace

// sub_5EB360: the controller +0x38 is not set here (CGameWorldMgr::Initialize sets it through
// slot 22 right after the world is made).
CGameWorld::CGameWorld()
    : m_pRef(NULL), m_pWorldMap(NULL), m_dw3C(0)
{
    CGameTriggerVariable::ClearMap(&m_mapVariable);                     // sub_5EB1B0
}

// CGameWorld::dtor (0x5EB410): slot 4's body called directly, then the members.
CGameWorld::~CGameWorld()
{
    CGameWorld::Release();
}

// CGameWorld::vf14 (0x5EC010). The slot vector is indexed checked (no WorldMaxCount test); the
// user limit counts the objects of the layer; event 0x20101 of the layer's triggers gets
// {world / layer, JID}.
BYTE CGameWorld::OnObjectEnter(WORD wLayerID, CGObj* pObj)
{
    CGameWorldLayer* pLayer = m_vecLayer.at(wLayerID);
    if (!pLayer)
    {
        BSAssertFail();
        return 8;
    }
    if (pObj->IsPC() != 1)
        return 1;
    if (!wLayerID)
        BSAssertFail();
    WORD wMaxUser = (WORD)m_pRef->WorldMaxUserCount;
    GObjUserMap* pUsers = pLayer->GetUsers();
    if (wMaxUser && (DWORD)wMaxUser <= (DWORD)pUsers->size()
        && static_cast<CGObjChar*>(pObj)->IsGM() != 1)
    {
        return 14;
    }
    if (pUsers->find(pObj->GetJID()) != pUsers->end())                  // STL_tree_LowerBound_3
    {
        BSAssertFail();
        return 10;
    }
    pUsers->insert(GObjUserMap::value_type(pObj->GetJID(), pObj));      // sub_534D20
    DWORD dwType = 0x20101;
    if ((DWORD)m_pRef->ID >= 0xFFFF)
        BSAssertFail();
    DWORD dwWorldLayer = MAKELONG((WORD)m_pRef->ID, wLayerID);
    CGameEventArg arg;
    DWORD dwJID = pObj->GetJID();
    arg.WriteDWORD(dwWorldLayer);
    arg.WriteDWORD(dwJID);
    if (!g_pGameWorldMgr)
        BSAssertFail();
    CGameWorldMgr::FireTriggerEvent(dwWorldLayer, &dwType, &arg);
    return 1;
}

// sub_5EC530 (world in esi; CGameWorldMgr::CreateInstanceWorld): 1 when the world may be
// returned to (CGameWorldMgr::CanReturnTo) or a layer slot from 1 on is empty; 0 without the
// reference (asserted) or a free slot.
BOOL CGameWorld::HasFreeLayerSlot()
{
    if (!m_pRef)
    {
        BSAssertFail();
        return FALSE;
    }
    if (!g_pGameWorldMgr)
        BSAssertFail();
    if (g_pGameWorldMgr->CanReturnTo((WORD)m_pRef->ID) == 1)
        return TRUE;
    for (DWORD i = 1; !m_vecLayer.empty() && i < (DWORD)m_vecLayer.size(); ++i)
    {
        if (!m_vecLayer.at(i))
            return TRUE;
    }
    return FALSE;
}

// CGameWorld::vf01. Slots 2 and 3 are called through the vtable.
int CGameWorld::Init(const RefGameWorld* pRef)
{
    m_pRef = pRef;
    InitLayers();
    CollectStartPositions();
    return CGameTriggerVariable::LoadVariables(pRef->ID, &m_mapVariable, "Gameworld");
}

// CGameWorld::vf02 (the slot vector is checked before the layer is taken from the pool).
CGameWorldLayer* CGameWorld::InitLayers()
{
    m_vecLayer.resize((WORD)m_pRef->WorldMaxCount + 1);                    // sub_5ED370
    CGameWorldLayer*& rLayer0 = m_vecLayer.at(0);
    rLayer0 = PoolObject_Alloc<CGameWorldLayer>();                          // sub_5F2640
    return rLayer0;
}

// CGameWorld::vf03
void CGameWorld::CollectStartPositions()
{
    CReferenceData* pRefData = (CReferenceData*)GetSingleton_CGameReferenceData();
    CReferenceData::RefInstanceWorldStartPosVector& vecPos =
        pRefData->m_vecInstanceWorldStartPos;
    for (CReferenceData::RefInstanceWorldStartPosVector::iterator it = vecPos.begin();
         it != vecPos.end(); ++it)
    {
        if ((*it)->WorldID == m_pRef->ID)
            m_vecStartPos.push_back(*it);                                   // sub_5ED100
    }
}

// CGameWorld::vf04. Slot 0 is freed through its slot pointer (the slot becomes NULL); the
// other layers through a copy (their slots keep the pointer until the vector is emptied).
int CGameWorld::Release()
{
    if (m_pRef)
    {
        PoolObject_FreePtr(m_vecLayer.at(0));                               // sub_5F2650
        WORD wCount = (WORD)m_vecLayer.size();
        for (int i = 1; i < (int)wCount; ++i)
        {
            CGameWorldLayer* pLayer = m_vecLayer.at(i);
            PoolObject_FreePtr(pLayer);
        }
        m_vecLayer.erase(m_vecLayer.begin(), m_vecLayer.end());             // sub_5ED430
    }
    for (LayerList::iterator it = m_listLayer.begin(); it != m_listLayer.end(); ++it)
    {
        CGameWorldLayer* pLayer = *it;
        PoolObject_FreePtr(pLayer);
    }
    m_listLayer.clear();
    if (m_pController)
    {
        WorldContextController_Delete(m_pController);
        m_pController = NULL;
    }
    m_pWorldMap = NULL;
    m_pRef = NULL;
    return 0;
}

// CGameWorld::vf05. The count is taken once.
void CGameWorld::ResetLayers()
{
    WORD wCount = (WORD)m_vecLayer.size();
    for (int i = 1; i < (int)wCount; ++i)
    {
        CGameWorldLayer* pLayer = m_vecLayer.at(i);
        if (!pLayer)
            continue;
        pLayer->ResetForPool();
        m_listLayer.push_back(pLayer);                                      // sub_5EDB40
        m_vecLayer.at(i) = NULL;
    }
}

// CGameWorld::vf06. The spawn kind is narrowed by the level of the reference (below 40 only
// some kinds stay; up to level 10 kind 4 becomes 1).
void* CGameWorld::SpawnObject(DWORD dwWorldRegion, int nOwner, const BYTE* pRefObj, int nArg6,
                              int nAI, GOBJ_PLACE* pPlace, float fAngle, DWORD dwFlags,
                              int nArg11, float f3)
{
    const RefObjChar* pRef = (const RefObjChar*)pRefObj;
    CGObj* pOwner = (CGObj*)(DWORD_PTR)nOwner;
    const int* pNestKey = (const int*)(DWORD_PTR)nArg6;
    RefTacticsRow* pTacticsRef = (RefTacticsRow*)(DWORD_PTR)nAI;
    CharData* pData = (CharData*)(DWORD_PTR)nArg11;
    if (!pPlace->dw00 || !pRef)
    {
        BSAssertFail();
        return NULL;
    }
    BYTE byKind = (BYTE)dwFlags;
    BYTE byLevel = pRef->Lvl;
    if (byLevel <= 10 && (byKind & 0x0F) == 4)
        byKind = (BYTE)((byKind & 0xF1) | 1);
    // The cases fall through like the binary's jump table.
    switch (byLevel / 10)
    {
    case 0:
        byKind &= 0x0F;
        // fall through
    case 1:
        if (byKind & 0x0F)
            byKind &= 0x0F;
        // fall through
    case 2:
        if ((byKind & 0x0F) && (byKind & 0x0F) != 1)
            byKind &= 0x0F;
        // fall through
    case 3:
        if ((byKind & 0x0F) && (byKind & 0x0F) != 1 && (byKind & 0x0F) != 4
            && (byKind & 0x0F) != 6)
        {
            byKind &= 0x0F;
        }
        break;
    default:
        break;
    }
    if (!pTacticsRef)
    {
        pTacticsRef = (RefTacticsRow*)GetSingleton_CGameAI()->FindForRef(pRef, byKind & 0x0F);
        if (!pTacticsRef)
        {
            LogPrintf(0x1000000, "::SpwanNPCAt() can't find tactics!! [CodeName: %s]",
                      pRef->CodeName128.c_str());
            return NULL;
        }
    }

    AI::CNest* pNest = NULL;
    CharData localData;
    int bLocalData = 0;
    CDBTable* pTable = NULL;
    CGObjChar* pObj;
    if (RefTID_Is_1_2_5(pRef->TypeID))
    {
        pObj = CreateSpawnObject(dwWorldRegion, pRef, &pData, &localData, &pTable, &bLocalData);
    }
    else if (RefTID_Is_1_2_4(pRef->TypeID))
    {
        pObj = CreateSpawnObject2(dwWorldRegion, pRef, &pData, &localData, &pTable,
                                  &bLocalData);
    }
    else
    {
        void* pConn = ShardDB_GetConnAt(GetSingleton_CShardDB(), 7);
        if (!pData)
        {
            WORD wTypeID = pRef->TypeID;
            float fFactor = 1.0f;
            if (TypeID_Is1_2_1(&wTypeID) == 1)
                fFactor = (float)AI::NestSpawnKind_GetFactor(&byKind);
            CInstanceCOS* pCOS = static_cast<CInstanceCOS*>(DBTable_CreateBoundHelper(pConn));
            localData.m_pRecord = pCOS;
            pCOS->InitData();
            pCOS->SetColumn(&InstanceCOSData::RefCharID, pRef->ID);
            // The HP / MP are read as unsigned and truncated through a 64-bit integer.
            pCOS->SetColumn(&InstanceCOSData::HP,
                            (int)(__int64)((double)(DWORD)pRef->MaxHP * fFactor));
            pCOS->SetColumn(&InstanceCOSData::MP,
                            (int)(__int64)((double)(DWORD)pRef->MaxMP * fFactor));
            pData = &localData;
            bLocalData = 1;
        }
        if (pOwner)
            pData->m_dw4C = pOwner->m_dwGameID;
        WORD wTypeID = pRef->TypeID;
        if (TypeID_Is1_2_1(&wTypeID))
            pData->m_dwSummonerGameID = byKind;
        pObj = CGObjFactory::CreateNPC(dwWorldRegion, pData->m_pRecord, NULL, pData, 1);
    }

    AI::CTactics* pTactics = NULL;
    BOOL bOK = FALSE;
    if (pObj)
    {
        pData = NULL;
        bOK = TRUE;
        if (pNestKey)
        {
            pNest = GetSingleton_CGameAI()->FindNest((WORD)dwWorldRegion, pNestKey[1],
                                                     pNestKey[0]);
            if (!pNest)
            {
                BSAssertFail();
                bOK = FALSE;
            }
        }
        if (bOK)
        {
            if (pObj->IsMonster() == 1 && pNestKey)
                static_cast<CGObjMob*>(pObj)->m_dw1D20 = pNestKey[1];
            GOBJ_PLACE place = *pPlace;                                     // sub_4115D0
            GOBJ_PLACE place2 = *pPlace;
            bOK = pObj->EnterWorld(dwWorldRegion, place2, place, fAngle, 1)
                  && (pTactics = GetSingleton_CGameAI()->AllocTactics()) != NULL;
        }
        if (bOK)
        {
            if (!pTactics->Init(pObj, pTacticsRef, pNest, pPlace, f3)
                || !pObj->SetCmdSource(pTactics))
            {
                pTactics->Destroy();
                bOK = FALSE;
            }
        }
        if (bOK)
        {
            pObj->OnTownGuardCreated();
            if (!pObj->m_pCmdSource)
                BSAssertFail();
            localData.Clear();
            return pObj;
        }
    }

    // The failure paths.
    if (bLocalData == 1)
    {
        if (!pObj)
        {
            localData.Release();
            return NULL;
        }
        if (!pObj->m_pRecord)
        {
            // BUG(GS-2171): pData is NULL here (cleared once the object was made), so the test
            // below reads address 4 and crashes; pTable stays NULL on the COS path, so a
            // record of the local data goes to CDBTable::FreeRecord on a NULL table first.
            if (pData && pData->m_pRecord)
            {
                pTable->FreeRecord(pData->m_pRecord);
                pData->m_pRecord = NULL;
            }
            else if (localData.m_pRecord)
            {
                pTable->FreeRecord(localData.m_pRecord);                    // sub_972210
                localData.m_pRecord = NULL;
            }
            if (pData->m_pRecord || localData.m_pRecord)
                BSAssertFail();
        }
        else
        {
            if (pData)
                pData->m_pRecord = NULL;
            localData.m_pRecord = NULL;
        }
    }
    else
    {
        if (!pObj)
            return NULL;
        pObj->m_pRecord = NULL;
    }
    GetSingleton_CGame()->RemoveObject(pObj);
    return NULL;
}

// CGameWorld::vf07 (retn 0x18; this is not used).
CGObjChar* CGameWorld::CreateSpawnObject(DWORD dwWorldRegion, const RefObjCommon* pRef,
                                         CharData** ppData, CharData* pLocalData,
                                         CDBTable** ppTable, int* pbLocalData)
{
    if (*ppData)
        return CGObjFactory::CreateNPC(dwWorldRegion, (*ppData)->m_pRecord, NULL, *ppData, 1);
    BSAssertFail();
    return NULL;
}

// Slot 8: the same body (0x5EBF30).
CGObjChar* CGameWorld::CreateSpawnObject2(DWORD dwWorldRegion, const RefObjCommon* pRef,
                                          CharData** ppData, CharData* pLocalData,
                                          CDBTable** ppTable, int* pbLocalData)
{
    return CGameWorld::CreateSpawnObject(dwWorldRegion, pRef, ppData, pLocalData, ppTable,
                                         pbLocalData);
}

// CGameWorld::vf09
void CGameWorld::SetWorldMap(CWorldMap* pMap)
{
    m_pWorldMap = pMap;
}

// CGameWorld::vf10. Another kind is asserted; eax is then the assert's leftover (0 here).
int CGameWorld::Slot10(const WORD* pwWorldID, WORD wKind, DWORD a3, DWORD a4)
{
    if (!wKind)
        return Slot11(pwWorldID, a3, a4);
    if (wKind == 1)
        return Slot12(pwWorldID, a3, a4);
    BSAssertFail();
    return 0;
}

// CGameWorld::vf13
CGameWorldLayer* CGameWorld::CreateLayer(DWORD dwInstanceID, WORD wLayerID, const DWORD* pdw14,
                                         const sGameWorldCreateParam* pParam,
                                         BYTE* pbyResult)
{
    *pbyResult = 1;
    if (!wLayerID)
    {
        BSAssertFail();
        *pbyResult = 8;
        return NULL;
    }
    if (!m_listLayer.size())
    {
        if ((WORD)m_pRef->WorldMaxCount)
        {
            for (DWORD i = 1; i < m_vecLayer.size(); ++i)
            {
                if (!m_vecLayer[i])
                {
                    m_listLayer.push_back(PoolObject_Alloc<CGameWorldLayer>());
                    break;
                }
            }
            if (!m_listLayer.size())
            {
                *pbyResult = 7;
                return NULL;
            }
        }
        else
        {
            CGameWorldLayer* pNew = PoolObject_Alloc<CGameWorldLayer>();
            m_listLayer.push_back(pNew);                                    // sub_5ED1F0
        }
    }
    CGameWorldLayer* pLayer = m_listLayer.front();
    m_listLayer.erase(m_listLayer.begin());                                 // sub_5ED490
    if (m_vecLayer.at(wLayerID) || pLayer->GetUsers()->size())
        BSAssertFail();
    pLayer->Init(m_pRef->ID, dwInstanceID, wLayerID, pdw14, pParam);
    m_vecLayer.at(wLayerID) = pLayer;
    return pLayer;
}

// CGameWorld::vf15 (the find: STL_tree_LowerBound_3 with the key test).
BYTE CGameWorld::OnPCLeave(CGObjPC* pPC, WORD wLayerID)
{
    CGameWorldLayer* pLayer = m_vecLayer.at(wLayerID);
    if (!pLayer)
    {
        BSAssertFail();
        return 2;
    }
    if (pPC->IsPC() == 1)
    {
        GObjUserMap* pUsers = pLayer->GetUsers();
        GObjUserMap::iterator it = pUsers->find(pPC->GetJID());
        if (it == pUsers->end())
        {
            BSAssertFail();
            return 11;
        }
        pUsers->erase(it);                                                  // sub_534E00
        if (pLayer->m_dw6C == 1 && !pUsers->size())
        {
            CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
            pMsg->SetOpcode(0x7C14);
            BYTE byKind = 3;
            DWORD dwWorldID = (WORD)pLayer->m_dwWorldID;
            DWORD dwLayerID = pLayer->m_wLayerID;
            pMsg->WriteBytes(&byKind, 1);
            pMsg->WriteBytes(&dwWorldID, 2);
            pMsg->WriteBytes(&dwLayerID, 2);
            CMainProcess::SendToShardManager(pMsg);
        }
    }
    return 1;
}

// CGameWorld::vf16
void CGameWorld::Update()
{
    DWORD dwCount = (DWORD)m_vecLayer.size();
    for (DWORD i = 0; i < dwCount; ++i)
    {
        CGameWorldLayer* pLayer = m_vecLayer.at(i);
        if (pLayer)
            pLayer->Slot06();
    }
}

// CGameWorld::vf17
BYTE CGameWorld::CloseLayer(WORD wLayerID)
{
    CGameWorldLayer* pLayer = m_vecLayer.at(wLayerID);
    if (!pLayer)
    {
        BSAssertFail();
        return 0;
    }
    m_vecLayer.at(wLayerID) = NULL;
    pLayer->m_dw14 = 0;
    if (pLayer->GetUsers()->size())
    {
        BSAssertFail();
        pLayer->GetUsers()->clear();
    }
    m_listLayer.push_back(pLayer);
    int nWorldID = (WORD)m_pRef->ID;
    if (nWorldID == 0xFFFF)
        BSAssertFail();
    DWORD dwWorldLayer = MAKELONG(nWorldID, wLayerID);
    GetSingleton_CGame()->ExpelObjectsOfWorld(&dwWorldLayer);
    return 1;
}

// CGameWorld::vf20
DWORD CGameWorld::CheckEnter(CGObjPC* pPC, WORD wLayerID)
{
    if (!pPC || !m_pRef)
    {
        BSAssertFail();
        return 2;
    }
    if (!(WORD)m_pRef->WorldMaxUserCount || !wLayerID)
        return 1;
    CGameWorldLayer* pLayer = GetLayer(wLayerID);
    if (!pLayer)
        return 2;
    int nGM = pPC->IsGM();
    if (nGM == 1)
        return (WORD)nGM;
    return pLayer->GetUsers()->size() < (WORD)m_pRef->WorldMaxUserCount ? 1 : 14;
}

// CGameWorld::vf22
void* CGameWorld::SetWorldContextController(void* pController)
{
    m_pController = pController;
    return pController;
}

// CGameWorld::vf24
void CGameWorld::SendToAll(CMsg* pMsg)
{
    s_WorldAgentMsg.Reset();
    int nCount = 0;
    for (LayerVector::iterator it = m_vecLayer.begin(); it != m_vecLayer.end(); ++it)
    {
        if (*it)
        {
            nCount += GameWorld_AddLayerClients(*it, SEND_ALL, 0,
                "CGameWorld::SendMsgToAllGameWorldUser() - Cant get client context from PC!!!");
        }
    }
    if (nCount > 0)
        s_WorldAgentMsg.Send(pMsg);
}

// CGameWorld::vf25
int CGameWorld::SendToInstance(WORD wLayerID, CMsg* pMsg)
{
    s_WorldAgentMsg.Reset();
    CGameWorldLayer* pLayer = m_vecLayer.at(wLayerID);
    if (!pLayer)
    {
        BSAssertFail();
        return 2;
    }
    int nCount = GameWorld_AddLayerClients(pLayer, SEND_ALL, 0,
        "CGameWorld::SendMsgToGameWorldUser() - Cant get client context from PC!!!");
    if (nCount > 0)
        s_WorldAgentMsg.Send(pMsg);
    pMsg->SkipRemaining();
    g_pBSNet->ReleaseMsg(pMsg);
    return 1;
}

// CGameWorld::vf26
WORD CGameWorld::CreateEntry(CGObjPC* pPC, DWORD* pdwInstance)
{
    return 1;
}

// CGameWorld::vf27: only the low WORD of *pdwInstance is written.
BYTE CGameWorld::GetEntryKind(CGObjPC* pPC, DWORD* pdwInstance)
{
    *(WORD*)pdwInstance = 1;
    return 1;
}

// CGameWorld::vf28 (fld 6.0)
float CGameWorld::Slot28()
{
    return 6.0f;
}

// CGameWorld::vf29
DWORD CGameWorld::GetSquadMax()
{
    return 6;
}

// CGameWorld::vf33
int CGameWorld::SendToLayerAlliance(WORD wLayerID, DWORD dwAllianceID, CMsg* pMsg)
{
    s_WorldAgentMsg.Reset();
    CGameWorldLayer* pLayer = m_vecLayer.at(wLayerID);
    if (!pLayer)
    {
        BSAssertFail();
        return 2;
    }
    int nCount = GameWorld_AddLayerClients(pLayer, SEND_ALLIANCE, dwAllianceID,
        "CGameWorld::SendMsgToGameWorldAllianceUser() - Cant get client context from PC!!!");
    if (nCount > 0)
        s_WorldAgentMsg.Send(pMsg);
    pMsg->SkipRemaining();
    g_pBSNet->ReleaseMsg(pMsg);
    return 1;
}

// CGameWorld::vf34 (the log text is the alliance one of slot 33).
int CGameWorld::SendToLayerGuild(WORD wLayerID, DWORD dwGuildID, CMsg* pMsg)
{
    s_WorldAgentMsg.Reset();
    CGameWorldLayer* pLayer = m_vecLayer.at(wLayerID);
    if (!pLayer)
    {
        BSAssertFail();
        return 2;
    }
    int nCount = GameWorld_AddLayerClients(pLayer, SEND_GUILD, dwGuildID,
        "CGameWorld::SendMsgToGameWorldAllianceUser() - Cant get client context from PC!!!");
    if (nCount > 0)
        s_WorldAgentMsg.Send(pMsg);
    pMsg->SkipRemaining();
    g_pBSNet->ReleaseMsg(pMsg);
    return 1;
}

// CGameWorld::vf35
void CGameWorld::SendToGuild(DWORD dwGuildID, CMsg* pMsg)
{
    s_WorldAgentMsg.Reset();
    int nCount = 0;
    for (LayerVector::iterator it = m_vecLayer.begin(); it != m_vecLayer.end(); ++it)
    {
        if (*it)
        {
            nCount += GameWorld_AddLayerClients(*it, SEND_GUILD, dwGuildID,
                "CGameWorld::SendMsgToAllGameWorldGuildUser() - Cant get client context from PC!!!");
        }
    }
    if (nCount > 0)
        s_WorldAgentMsg.Send(pMsg);
}

// CGameWorld::vf36 (retn 0x10)
BOOL CGameWorld::GetReturnPoint(CGObjPC* pPC, WORD* pwWorld, WORD* pwRegion, Vector3* pPos)
{
    return FALSE;
}

// CGameWorld::vf43
int CGameWorld::GetFortressGatePos(WORD* pwWorld, WORD* pwRegion, Vector3* pPos)
{
    BSAssertFail();
    return 0;
}

// CGameWorld::vf46
void CGameWorld::SendFortressGuildInfo(WORD wLayerID, DWORD dwGuildID)
{
    CGameWorldLayer* pLayer = m_vecLayer.at(wLayerID);
    if (!pLayer)
    {
        BSAssertFail();
        return;
    }
    GObjUserMap* pUsers = pLayer->GetUsers();
    for (GObjUserMap::iterator it = pUsers->begin(); it != pUsers->end(); ++it)
    {
        CGObj* pObj = it->second;
        if (pObj && pObj->IsPC() && static_cast<CGObjPC*>(pObj)->GetGuildID() == dwGuildID)
            static_cast<CGObjPC*>(pObj)->SendFortressGuildInfo();
    }
}

// CGameWorld::vf51
CGameTriggerVariable* CGameWorld::FindTriggerVariable(WORD wLayerID, const std::string* pName,
                                                      const std::string* pScope,
                                                      DWORD dwTriggerID)
{
    if (TriggerScope_Equals(*pScope, "Gameworld"))
    {
        // BUG(GS-2172): the world's variable is looked up by the scope string ("Gameworld"),
        // not by the name.
        return CGameTriggerVariable::Find(&m_mapVariable, *pScope);
    }
    if (!TriggerScope_Equals(*pScope, "Layer") && !TriggerScope_Equals(*pScope, "Trigger"))
    {
        BSAssertFail();
        return NULL;
    }
    CGameWorldLayer* pLayer = m_vecLayer.at(wLayerID);
    if (!pLayer)
        return NULL;
    return pLayer->FindTriggerVariable(pName, pScope, dwTriggerID);
}

// CGameWorld::vf54: only the low WORD of *pdwInstance is written.
WORD CGameWorld::CreateRelayEntry(CGObjPC* pPC, DWORD* pdwInstance)
{
    *(WORD*)pdwInstance = 1;
    return 1;
}

// ---------------------------------------------------------------------------------------------
// CGameWorld_Chins (chunk 93; the constructor 0x5EEFC0 and destructor 0x5EF040 are inline)

// sub_5EE6B0 (folded with CGameWorld_RocTop::Slot10)
int CGameWorld_Chins::Slot10(const WORD* pwWorldID, WORD /*wKind*/, DWORD /*a3*/,
                             DWORD /*a4*/)
{
    if ((DWORD)*pwWorldID != (DWORD)m_pRef->ID)
        return BSAssertFail();
    return (int)(INT_PTR)m_pRef;
}

// ---------------------------------------------------------------------------------------------
// CGameWorld_BattleArena (chunk 75)

// sub_5EE6B0 (folded with CGameWorld_RocTop::Slot10)
int CGameWorld_BattleArena::Slot10(const WORD* pwWorldID, WORD /*wKind*/, DWORD /*a3*/,
                                   DWORD /*a4*/)
{
    if ((DWORD)*pwWorldID != (DWORD)m_pRef->ID)
        return BSAssertFail();
    return (int)(INT_PTR)m_pRef;
}

// CGameWorld_BattleArena::vf13
CGameWorldLayer* CGameWorld_BattleArena::CreateLayer(DWORD dwInstanceID, WORD wLayerID,
                                                     const DWORD* pdw14,
                                                     const sGameWorldCreateParam* pParam,
                                                     BYTE* pbyResult)
{
    CGameWorldLayer* pLayer =
        CGameWorld::CreateLayer(dwInstanceID, wLayerID, pdw14, pParam, pbyResult);
    if (!pLayer)
    {
        LogPrintf(0x2000000, "failed CGameWorld_BattleArena::CreateWorld()");
        return pLayer;
    }
    WORD wWorldID = *(const WORD*)m_pRef;
    GetSingleton_CBattleArenaManager();
    if (BattleArena_HasGameWorld(wWorldID) == 1)
    {
        pLayer->GetEventHandlers()->AddHandler(
            2, 19, new BATTLE_ARENA_EVENT_HANDLERS::OnUpdate_OnPlayStarted, NULL);
        pLayer->GetEventHandlers()->AddHandler(
            2, 19, new BATTLE_ARENA_EVENT_HANDLERS::OnUpdate_Arena, NULL);
    }
    return pLayer;
}

// CGameWorld_BattleArena::vf14
BYTE CGameWorld_BattleArena::OnObjectEnter(WORD wLayerID, CGObj* pObj)
{
    BYTE byResult = CGameWorld::OnObjectEnter(wLayerID, pObj);
    CEventHandlers* pHandlers = pObj->GetEventHandlers();
    if (!pHandlers)
    {
        BSAssertFail();
        return byResult;
    }
    if (pObj->IsPC())
    {
        pHandlers->AddHandler(0, 28, new BATTLE_ARENA_EVENT_HANDLERS::OnSelectObj, NULL);
        pHandlers->AddHandler(0, 2, new BATTLE_ARENA_EVENT_HANDLERS::OnDead, NULL);
        pHandlers->AddHandler(0, 29, new BATTLE_ARENA_EVENT_HANDLERS::OnResurrectMyChar, NULL);
        if (pObj->IsPC() == 1)
            pObj->SetBodyMode(2, 0, 6.0f, 0);
    }
    return byResult;
}

// CGameWorld_BattleArena::vf15
BYTE CGameWorld_BattleArena::OnPCLeave(CGObjPC* pPC, WORD wLayerID)
{
    BYTE byResult = CGameWorld::OnPCLeave(pPC, wLayerID);
    if (GObj_Cast(pPC)->IsPC())
        GetSingleton_CBattleArenaManager()->OnMemberEvent(GObj_Cast(pPC), 2);
    return byResult;
}

// ---------------------------------------------------------------------------------------------
// CGameWorld_Flag (chunk 86)

// sub_5EE6B0 (folded with CGameWorld_RocTop::Slot10)
int CGameWorld_Flag::Slot10(const WORD* pwWorldID, WORD /*wKind*/, DWORD /*a3*/, DWORD /*a4*/)
{
    if ((DWORD)*pwWorldID != (DWORD)m_pRef->ID)
        return BSAssertFail();
    return (int)(INT_PTR)m_pRef;
}

// CGameWorld_Flag::vf13
CGameWorldLayer* CGameWorld_Flag::CreateLayer(DWORD dwInstanceID, WORD wLayerID,
                                              const DWORD* pdw14,
                                              const sGameWorldCreateParam* pParam,
                                              BYTE* pbyResult)
{
    CGameWorldLayer* pLayer =
        CGameWorld::CreateLayer(dwInstanceID, wLayerID, pdw14, pParam, pbyResult);
    if (!pLayer)
        return pLayer;
    pLayer->GetEventHandlers()->AddHandler(
        2, 19, new FLAG_WORLD_EVENT_HANDLERS::OnUpdate_InitialSpawn, NULL);
    pLayer->GetEventHandlers()->AddHandler(
        2, 19, new FLAG_WORLD_EVENT_HANDLERS::OnUpdate_OnPlayStarted, NULL);
    pLayer->GetEventHandlers()->AddHandler(
        2, 19, new FLAG_WORLD_EVENT_HANDLERS::OnUpdate_FlagChecker, NULL);
    return pLayer;
}

// CGameWorld_Flag::vf14
BYTE CGameWorld_Flag::OnObjectEnter(WORD wLayerID, CGObj* pObj)
{
    BYTE byResult = CGameWorld::OnObjectEnter(wLayerID, pObj);
    CEventHandlers* pHandlers = pObj->GetEventHandlers();
    if (!pHandlers)
    {
        BSAssertFail();
        return byResult;
    }
    pHandlers->AddHandler(1, 25, new FLAG_WORLD_EVENT_HANDLERS::OnEventZoneEntered, NULL);
    if (pObj->IsMonster() == 1)
        pHandlers->AddHandler(0, 30, new FLAG_WORLD_EVENT_HANDLERS::OnDropItems, NULL);
    if (pObj->IsPC())
    {
        pHandlers->AddHandler(0, 28, new FLAG_WORLD_EVENT_HANDLERS::OnSelectObj, NULL);
        pHandlers->AddHandler(0, 2, new FLAG_WORLD_EVENT_HANDLERS::OnDead, NULL);
        pHandlers->AddHandler(0, 29, new FLAG_WORLD_EVENT_HANDLERS::OnResurrectMyChar, NULL);
        if (pObj->IsPC() == 1)
            pObj->SetBodyMode(2, 0, 6.0f, 0);
    }
    return byResult;
}

// CGameWorld_Flag::vf15
BYTE CGameWorld_Flag::OnPCLeave(CGObjPC* pPC, WORD wLayerID)
{
    BYTE byResult = CGameWorld::OnPCLeave(pPC, wLayerID);
    if (GObj_Cast(pPC)->IsPC())
    {
        if (!g_pFlagWorldManager)
            BSAssertFail();
        g_pFlagWorldManager->OnPlayerLeave(GObj_Cast(pPC));
    }
    return byResult;
}

// ---------------------------------------------------------------------------------------------
// BATTLE_ARENA_EVENT_HANDLERS / FLAG_WORLD_EVENT_HANDLERS (chunk 93)

namespace BATTLE_ARENA_EVENT_HANDLERS
{

// BATTLE_ARENA_EVENT_HANDLERS::OnUpdate_OnPlayStarted::vf01 (0x5EE570). The binary reads into
// its argument slot: when nothing is read, the event argument itself is taken as the object.
// The manager is asserted before each use; the play start goes by the arena's +2C DWORD.
int OnUpdate_OnPlayStarted::Handle(CGameEventArg* pArg)
{
    DWORD dwObj = (DWORD)(DWORD_PTR)pArg;
    pArg->Read(&dwObj, 4);
    CGObj* pObj = (CGObj*)dwObj;
    if (!pObj)
        return 2;
    if (!g_pBattleArenaManager)
        BSAssertFail();
    CBattleArenaManager* pManager = g_pBattleArenaManager;
    GOBJ_POSITION pos;
    CBattleArenaInfo* pArena = pManager->FindArena(*(DWORD*)pObj->GetWorldID(&pos));
    if (!pArena)
        return 2;
    if (!g_pBattleArenaManager)
        BSAssertFail();
    BYTE byColumn = pArena->Get32();
    BYTE byRow = pArena->GetKind();
    if (g_pBattleArenaManager->IsSlotTimeOver(byRow, byColumn) != 1)
        return 2;
    if (!g_pBattleArenaManager)
        BSAssertFail();
    g_pBattleArenaManager->NotifyPlayStarted(*(const DWORD*)&pArena->m_w2C);
    Unlink();
    return 1;
}

// BATTLE_ARENA_EVENT_HANDLERS::OnUpdate_Arena::vf01 (0x5EE640): as OnUpdate_OnPlayStarted
// for the argument.
int OnUpdate_Arena::Handle(CGameEventArg* pArg)
{
    DWORD dwObj = (DWORD)(DWORD_PTR)pArg;
    pArg->Read(&dwObj, 4);
    CGObj* pObj = (CGObj*)dwObj;
    if (!pObj)
        return 2;
    if (!g_pBattleArenaManager)
        BSAssertFail();
    CBattleArenaManager* pManager = g_pBattleArenaManager;
    GOBJ_POSITION pos;
    int nResult = pManager->UpdateArena(*(DWORD*)pObj->GetWorldID(&pos));
    if (!nResult)
        Unlink();
    return nResult;
}

// BATTLE_ARENA_EVENT_HANDLERS::OnDead::vf01
int OnDead::Handle(CGameEventArg* pArg)
{
    DWORD dwVictim = 0;
    DWORD dwKiller = 0;
    pArg->Read(&dwVictim, 4);
    pArg->Read(&dwKiller, 4);
    CGObj* pVictim = (CGObj*)dwVictim;
    if (!pVictim || !dwKiller || !pVictim->IsPC())
        return 2;
    if (!g_pBattleArenaManager)
        BSAssertFail();
    CBattleArenaManager* pMgr = g_pBattleArenaManager;
    GOBJ_POSITION pos;
    CBattleArenaInfo* pArena = pMgr->FindArena(*(DWORD*)pVictim->GetWorldID(&pos));
    if (!pArena)
        return 2;
    BYTE by32 = pArena->Get32();
    BYTE byKind = pArena->GetKind();
    if (GetSingleton_CBattleArenaManager()->GetTableValue(byKind, by32))
        return 2;
    pArena->OnPlayerKilled(pVictim, (CGObj*)dwKiller);
    return 1;
}

// BATTLE_ARENA_EVENT_HANDLERS::OnSelectObj::vf01
int OnSelectObj::Handle(CGameEventArg* pArg)
{
    DWORD dwObj = 0;
    DWORD dwTarget = 0;
    pArg->Read(&dwObj, 4);
    pArg->Read(&dwTarget, 4);
    CGObj* pObj = (CGObj*)dwObj;
    if (!pObj)
        return 2;
    CGObj* pTarget = (CGObj*)dwTarget;
    if (!pTarget)
        return 2;
    if (!pObj->IsPC())
        return 2;
    if (!pTarget->IsNPC())
        return 2;
    GOBJ_POSITION pos;
    DWORD dwWorld = *(DWORD*)pObj->GetWorldID(&pos);
    CBattleArenaInfo* pArena = GetSingleton_CBattleArenaManager()->FindArena(dwWorld);
    if (!pArena)
        return 2;
    pArena->Slot06(pObj, pTarget);
    return 0;
}

// BATTLE_ARENA_EVENT_HANDLERS::OnResurrectMyChar::vf01
int OnResurrectMyChar::Handle(CGameEventArg* pArg)
{
    DWORD dwObj = 0;
    pArg->Read(&dwObj, 4);
    CGObj* pObj = (CGObj*)dwObj;
    if (!pObj || !pObj->IsPC())
        return 2;
    if (!g_pBattleArenaManager)
        BSAssertFail();
    g_pBattleArenaManager->OnResurrect(pObj);
    return 3;
}

}  // namespace BATTLE_ARENA_EVENT_HANDLERS

namespace FLAG_WORLD_EVENT_HANDLERS
{

// FLAG_WORLD_EVENT_HANDLERS::OnDropItems::vf01
int OnDropItems::Handle(CGameEventArg* pArg)
{
    // The binary reads into its argument slot: when nothing is read (an unwritten argument
    // asserts), the event argument itself is taken as the object.
    DWORD dwObj = (DWORD)(DWORD_PTR)pArg;
    pArg->Read(&dwObj, 4);
    CGObj* pObj = (CGObj*)dwObj;
    if (!pObj)
        return 2;
    return pObj->IsMonster() ? 3 : 2;
}

// FLAG_WORLD_EVENT_HANDLERS::OnEventZoneEntered::vf01: the move angle is read before the
// slot 300 call (x87).
int OnEventZoneEntered::Handle(CGameEventArg* pArg)
{
    DWORD dwObj = 0;
    DWORD dwZone = 0;
    DWORD dwArg3 = 0;
    pArg->Read(&dwObj, 4);
    pArg->Read(&dwZone, 4);
    pArg->Read(&dwArg3, 4);
    CGObj* pObj = (CGObj*)dwObj;
    if (!pObj)
        return 2;
    const DWORD* pdwZone = (const DWORD*)dwZone;
    if (!pdwZone)
        return 2;
    if (!g_pFlagWorldManager)
        BSAssertFail();
    CFlagWorldManager* pMgr = g_pFlagWorldManager;
    GOBJ_POSITION pos;
    if (pMgr->GetGateTeamScore((const DWORD*)pObj->GetWorldID(&pos), pdwZone))
        return 1;
    if (pObj->IsChar())
    {
        CGObjChar* pChar = (CGObjChar*)pObj;
        pChar->StopMove(pChar->GetMoveAngle(), 1);
    }
    if (pObj->IsPC())
    {
        CMsg* pMsg = pObj->AllocMsgForPeer(0x34B1);
        BYTE byFF = 0xFF;
        BYTE byNotice = 8;
        pMsg->WriteBytes(&byFF, 1);
        pMsg->WriteBytes(&byNotice, 1);
        pObj->SendMsgToPeer(pMsg);
    }
    return 3;
}

// FLAG_WORLD_EVENT_HANDLERS::OnResurrectMyChar::vf01
// FLAG_WORLD_EVENT_HANDLERS::OnDead::vf01 (chunk 95; victim, killer): a dead player drops the
// flag (CFlagWorldManager::OnPlayerDead, ReleaseFlag; the manager asserted before each); a
// killing player whose level is at most 9 from the victim's gets one
// ITEM_ETC_E080723_ICETROPHY, logged (CLogBuilder::LogChar 0xEA with the time of the manager's
// m_dt60 and {3, the killer's level}) when the add result's low WORD is 1. 1; 2 without both or
// for a victim that is no player.
int OnDead::Handle(CGameEventArg* pArg)
{
    DWORD dwVictim = 0;
    DWORD dwKiller = 0;
    pArg->Read(&dwVictim, 4);
    pArg->Read(&dwKiller, 4);
    CGObj* pVictim = (CGObj*)dwVictim;
    if (!pVictim)
        return 2;
    CGObj* pKiller = (CGObj*)dwKiller;
    if (!pKiller || !pVictim->IsPC())
        return 2;
    if (!g_pFlagWorldManager)
        BSAssertFail();
    g_pFlagWorldManager->OnPlayerDead(pVictim);
    if (!g_pFlagWorldManager)
        BSAssertFail();
    g_pFlagWorldManager->ReleaseFlag(pVictim);
    // The lower and the higher level of the two (each level read again from the object).
    CGObj* pLow = pKiller->GetLevel() >= pVictim->GetLevel() ? pVictim : pKiller;
    BYTE byLow = pLow->GetLevel();
    CGObj* pHigh = pKiller->GetLevel() <= pVictim->GetLevel() ? pVictim : pKiller;
    BYTE byHigh = pHigh->GetLevel();
    if (pKiller->IsPC() && (int)byHigh - (int)byLow <= 9)
    {
        DWORD dwResult = 0;
        pKiller->AddItem_EXT(0, "ITEM_ETC_E080723_ICETROPHY", 1, &dwResult, 1, 0, 0, 0, 0, 1, 0,
                             0);
        if ((WORD)dwResult == 1)
        {
            DWORD dwTime = (DWORD)GetSingleton_CFlagWorldManager()->m_dt60.GetTime();
            CLogBuilder* pLog = GetSingleton_CLogBuilder();
            DWORD dwLevel = (DWORD)pKiller->GetLevel() << 8;
            pLog->LogChar(NULL, (CGObjPC*)pKiller, 0xEA, dwTime, dwLevel | 3);
        }
    }
    return 1;
}

// FLAG_WORLD_EVENT_HANDLERS::OnResurrectMyChar::vf01
int OnResurrectMyChar::Handle(CGameEventArg* pArg)
{
    DWORD dwObj = 0;
    pArg->Read(&dwObj, 4);
    CGObj* pObj = (CGObj*)dwObj;
    if (!pObj || !pObj->IsPC())
        return 2;
    if (!g_pFlagWorldManager)
        BSAssertFail();
    g_pFlagWorldManager->OnResurrect(pObj);
    return 3;
}

}  // namespace FLAG_WORLD_EVENT_HANDLERS
