#include "GameServer/GameAI.h"

#include <math.h>

#include <list>
#include <stdlib.h>

#include "BSLib/BSDebug.h"
#include "ServerCommon/RefDataObj.h"            // RefObjCommon
#include "ServerCommon/ReferenceData.h"         // RefTacticsRow, RefHiveRow
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "GameServer/GameExtern.h"              // g_pGameAI
#include "GameServer/GameMath.h"                // Region_GetOffset, Vec3_Normalize
#include "GameServer/GameServerExtern.h"        // GetSingleton_CGameWorldMgr
#include "GameServer/GameWorldExtern.h"         // GObj_Place
#include "GameServer/WorldMap.h"                // g_pManager_D6A974

// ---------------------------------------------------------------------------------------------
// AI::CSquad

BYTE AI::CSquad::AddTactics(CTactics* pTactics, BYTE bForce)
{
    DWORD dwMax = pTactics->GetSquadMax();
    if (!bForce && m_mapMember.size() >= dwMax)
        return FALSE;
    if (m_mapMember.find(pTactics->GetID()) != m_mapMember.end())
        return FALSE;
    if (TakePlace(pTactics) == -1)
        return FALSE;
    m_mapMember.insert(std::map<DWORD, CTactics*>::value_type(pTactics->GetID(), pTactics));
    return TRUE;
}

AI::CSquad* AI::CSquad::ReleasePlace(DWORD dwPlace, CTactics* pTactics)
{
    if (dwPlace <= 7 && m_apPlace[dwPlace] == pTactics)
    {
        m_apPlace[dwPlace] = NULL;
        --m_nPlaceCount;
    }
    return this;
}

int AI::CSquad::ChangePlace(CTactics* pTactics)
{
    DWORD dwPlace = pTactics->m_dwSquadSlot;
    if (dwPlace == 0xFFFFFFFF && m_mapMember.size() >= 8)
        return -1;
    if (dwPlace <= 7 && m_apPlace[dwPlace] == pTactics)
    {
        m_apPlace[dwPlace] = NULL;
        --m_nPlaceCount;
    }
    TakePlace(pTactics);
    return 0;
}

// ---------------------------------------------------------------------------------------------
// AI::CSquadManager

AI::CSquad* AI::CSquadManager::JoinSquad(DWORD dwTargetID, CTactics* pTactics, BYTE bForce)
{
    if (!dwTargetID)
    {
        if (pTactics)
            return NULL;
        BSAssertFail();
        return NULL;
    }
    if (!pTactics)
    {
        BSAssertFail();
        return NULL;
    }

    std::map<DWORD, CSquad*>::iterator it = m_mapSquad.find(dwTargetID);
    if (it != m_mapSquad.end())
    {
        CSquad* pSquad = it->second;
        return pSquad->AddTactics(pTactics, bForce) ? pSquad : NULL;
    }

    CSquad* pSquad = m_SquadAlloc.Alloc();
    if (!pSquad)
    {
        BSAssertFail();
        return NULL;
    }
    if (pSquad->Init(dwTargetID, this) == 1 && pSquad->AddTactics(pTactics, bForce))
    {
        m_mapSquad.insert(std::map<DWORD, CSquad*>::value_type(dwTargetID, pSquad));
        return pSquad;
    }
    m_SquadAlloc.Free(pSquad);
    return NULL;
}

// ---------------------------------------------------------------------------------------------
// CGameAI

BYTE CGameAI::ReserveDeleteTactics(DWORD dwTacticsID)
{
    if (m_mapTactics.find(dwTacticsID) == m_mapTactics.end())
    {
        BSAssertFail();
        LogPrintf(0x2000000, "Trying to delete tactics is already deleted!!!");
        return FALSE;
    }
    m_vecDeleteTactics.push_back(dwTacticsID);
    return TRUE;
}

int CGameAI::GetDirectionIndex(const float* pvDir)
{
    // The angle between +X and the reversed vector (Y left out), in degrees (the factor is the
    // float 57.29578 as a double, 0xB45C38).
    float afBack[3];
    afBack[0] = (float)(pvDir[0] * -1.0);
    afBack[2] = (float)(-1.0 * pvDir[2]);
    afBack[1] = 0.0f;
    float afAxis[3];
    afAxis[0] = 1.0f;
    afAxis[1] = 0.0f;
    afAxis[2] = 0.0f;
    float fDegree = (float)(Vec3_Angle(afAxis, afBack) * (double)57.29578f);
    int nIndex = (int)(fDegree / 10.0);
    if (nIndex < 0 || nIndex >= 36)
        BSAssertFail();
    if (nIndex < 0)
        return 0;
    return nIndex >= 35 ? 35 : nIndex;
}

// ---------------------------------------------------------------------------------------------

float AI_GetDistance(CGObj* pFrom, CGObj* pTo)
{
    float afTo[3];
    afTo[0] = GObj_Place(pTo).x;
    afTo[1] = GObj_Place(pTo).y;
    afTo[2] = GObj_Place(pTo).z;
    float afFrom[3];
    afFrom[0] = GObj_Place(pFrom).x;
    afFrom[1] = GObj_Place(pFrom).y;
    afFrom[2] = GObj_Place(pFrom).z;
    WORD wToRegion;
    WORD wFromRegion;
    const WORD* pToRegion = pTo->GetRegionID(&wToRegion);
    const WORD* pFromRegion = pFrom->GetRegionID(&wFromRegion);
    float afOffset[3];
    Region_GetOffset(afOffset, afTo, afFrom, pFromRegion, pToRegion);
    float fSquare = afOffset[1] * afOffset[1] + afOffset[0] * afOffset[0]
                  + afOffset[2] * afOffset[2];
    return (float)sqrt((double)fSquare);
}

float Vec3_Angle(const float* pA, const float* pB)
{
    float fDot = pA[0] * pB[0] + pA[1] * pB[1] + pA[2] * pB[2];
    float fSquareB = pB[1] * pB[1] + pB[0] * pB[0] + pB[2] * pB[2];
    float fLengthB = (float)sqrt((double)fSquareB);
    float fSquareA = pA[1] * pA[1] + pA[0] * pA[0] + pA[2] * pA[2];
    float fLengthA = (float)sqrt((double)fSquareA);
    float fLengths = fLengthA * fLengthB;
    float fCos = fDot / fLengths;
    if (fCos < -1.0f)
        return (float)acos(-1.0);
    // Not below 1 (a zero vector's NaN included): 0.
    if (!(fCos < 1.0f))
        return (float)acos(1.0);
    return (float)acos((double)fCos);
}

// ---------------------------------------------------------------------------------------------
// Provided by GS52 / GS53 / GS76: what CGameAI calls.

// sub_5560E0 (manager in ebx): the AINavData*.* files of DATA\navmesh. Provided by GS52.
BYTE AINavData_Load(CManager_D6A974* pMgr);
// sub_55B380 (__stdcall manager): the allocators of the custom states. Provided by GS53.
int AIStateManager_Initialize(CAIStateManager* pMgr);

// The game worlds and their instances. Provided by GS76.
class CGameWorldInstance;
// The worlds of the manager (+04; the size +0C is read as a WORD).
typedef std::map<DWORD, CGameWorld*> GameWorldMap;
const GameWorldMap* GameWorldMgr_GetWorlds(CGameWorldMgr* pMgr);
// The world ID (the first WORD of the reference +04 of the world).
WORD GameWorld_GetID(CGameWorld* pWorld);
// The instances of the world by index (+10; 0 is the first instance).
std::vector<CGameWorldInstance*>* GameWorld_GetInstances(CGameWorld* pWorld);
// The list of the further instances of the world (+1C).
std::list<CGameWorldInstance*>* GameWorld_GetInstanceList(CGameWorld* pWorld);
// The spawn slots of the hives of the instance (+18) and its ID (+74).
std::vector<AI::AI_HIVE_SLOT>* GameWorldInstance_GetHiveSlots(CGameWorldInstance* pInstance);
WORD GameWorldInstance_GetID(CGameWorldInstance* pInstance);

// ---------------------------------------------------------------------------------------------
// The direction tables

namespace
{

// Inlined by sub_54A990 / sub_54AB10: +X turned by nDegree around Y ((cos, 0, -sin) as the
// rotation of (1, 0, 0) about the origin), normalised. The factor is the float of pi / 180.
void MakeYawDirection(int nDegree, float* pvOut)
{
    float fOne = 1.0f - 0.0f;
    float fZero = 0.0f - 0.0f;
    float fRadian = (float)((double)nDegree * 0.01745329238474369);
    float fSin = (float)sin((double)fRadian);
    float fCos = (float)cos((double)fRadian);
    float v[3];
    v[0] = fOne * fCos + fZero * fSin + 0.0f;
    v[2] = fCos * fZero - fSin * fOne + 0.0f;
    v[0] = v[0] - 0.0f;
    v[2] = v[2] - 0.0f;
    v[1] = 0.0f;
    Vec3_Normalize(v);
    pvOut[0] = v[0];
    pvOut[1] = v[1];
    pvOut[2] = v[2];
}

} // namespace

DWORD g_dwAITick;
float g_afAIDirection[36][3];

DWORD AI_InitDirections()
{
    DWORD dwResult = 0;
    for (int nDegree = 5; nDegree < 365; nDegree += 10)
    {
        float* pvDir = g_afAIDirection[(nDegree - 5) / 10];
        MakeYawDirection(nDegree, pvDir);
        dwResult = *(DWORD*)&pvDir[0];
    }
    return dwResult;
}

float* Vec3_Cross(float* pOut, const float* pA, const float* pB)
{
    pOut[0] = pB[2] * pA[1] - pB[1] * pA[2];
    pOut[1] = pA[2] * pB[0] - pA[0] * pB[2];
    pOut[2] = pB[1] * pA[0] - pB[0] * pA[1];
    return pOut;
}

// ---------------------------------------------------------------------------------------------
// AI::CSquadManager: construction

// The pool's constructor is sub_54D2A0 (CChunkAllocatorST<CSquad> with every argument folded in:
// no init function, 5000 squads per block, the name).
AI::CSquadManager::CSquadManager()
    : m_SquadAlloc(NULL, 0, 5000, "AI::CSquad")
{
}

AI::CSquadManager::~CSquadManager()
{
    m_mapSquad.clear();
}

DWORD AI::CSquadManager::InitPlaceDirections()
{
    DWORD dwResult = 0;
    for (int nDegree = 22; nDegree < 382; nDegree += 45)
    {
        float* pvDir = m_avPlaceDir[(nDegree - 22) / 45];
        MakeYawDirection(nDegree, pvDir);
        dwResult = *(DWORD*)&pvDir[0];
    }
    return dwResult;
}

// ---------------------------------------------------------------------------------------------
// CGameAI: life time

CGameAI* g_pGameAI = NULL;
CGameAI g_GameAI;

CGameAISingleton::CGameAISingleton()
{
    if (g_pGameAI)
        BSAssertFail();
    g_pGameAI = static_cast<CGameAI*>(this);
}

CGameAISingleton::~CGameAISingleton()
{
    g_pGameAI = NULL;
}

// The pool's constructor is sub_54C950 (CChunkAllocatorST<CMsg>, called with no init function and
// the name; parameter 0 and 500 items per block are folded into that copy).
CGameAI::CGameAI()
    : m_MsgPool(NULL, 0, 500, "AI::CMsg")
{
    m_pSquadManager = NULL;
    m_dwLastUpdate = 0;
}

CGameAI::~CGameAI()
{
    Release();
}

BOOL CGameAI::Initialize()
{
    g_dwAITick = GetTickCount();
    BuildTacticsGroups();
    if (!BuildWorldHives() || !m_AIMsgFactory.Initialize(10000))
        return FALSE;
    m_pSquadManager = new AI::CSquadManager;
    m_pSquadManager->InitPlaceDirections();
    m_TacticsPool.Initialize();
    if (!g_pManager_D6A974)
        BSAssertFail();
    AINavData_Load(g_pManager_D6A974);
    AIStateManager_Initialize(GetSingleton_CAIStateManager());
    m_Scheduler.Add(this, 30.0f, &CGameAI::OnSchedule);
    m_dwLastUpdate = 0;
    AI_InitDirections();
    return StartHives() != 0;
}

int CGameAI::Release()
{
    for (WorldHiveMap::iterator it = m_mapWorldHive.begin(); it != m_mapWorldHive.end(); ++it)
    {
        HiveMap* pHives = it->second;
        for (HiveMap::iterator itHive = pHives->begin(); itHive != pHives->end(); ++itHive)
        {
            if (itHive->second)
                delete itHive->second;
        }
        delete pHives;
    }
    m_mapWorldHive.clear();
    m_AIMsgFactory.Clear();
    m_TacticsPool.Clear();
    if (m_pSquadManager)
    {
        delete m_pSquadManager;
        m_pSquadManager = NULL;
    }
    ReleaseTacticsGroups();
    return 1;
}

// ---------------------------------------------------------------------------------------------
// CGameAI: the pass

BOOL GameAI_Initialize()
{
    return g_pGameAI->Initialize();
}

void GameAI_Update(CGameAI* pAI)
{
    pAI->Update();
}

DWORD CGameAI::Update()
{
    static BYTE s_bNullLogged = 0;                                  // 0xD6A970

    g_dwAITick = GetTickCount();
    float fElapsed = (float)((double)(g_dwAITick - m_dwLastUpdate) / 1000.0);
    if (fElapsed < 0.0f)
        fElapsed = 0.0f;
    else if (fElapsed >= 0.2f)
        fElapsed = (float)0.2;

    for (WorldHiveMap::iterator it = m_mapWorldHive.begin(); it != m_mapWorldHive.end(); ++it)
    {
        WORD wWorldID = it->first;
        HiveMap* pHives = it->second;
        CGameWorld* pWorld = GameWorldMgr_FindWorld(GetSingleton_CGameWorldMgr(), wWorldID);
        if (!pWorld)
        {
            BSAssertFail();
            continue;
        }
        for (HiveMap::iterator itHive = pHives->begin(); itHive != pHives->end(); ++itHive)
        {
            AI::CAIHive* pHive = itHive->second;
            if (pHive->m_pRef->HatchObjType == 2)
                continue;
            DWORD dwIndex = pHive->m_dwIndex;
            std::vector<CGameWorldInstance*>* pInstances = GameWorld_GetInstances(pWorld);
            WORD wCount = (WORD)pInstances->size();
            for (WORD i = 1; i < wCount; ++i)
            {
                CGameWorldInstance* pInstance = pInstances->at(i);
                if (!pInstance)
                    continue;
                std::vector<AI::AI_HIVE_SLOT>* pSlots = GameWorldInstance_GetHiveSlots(pInstance);
                if (dwIndex >= pSlots->size())
                    BSAssertFail();
                pHive->Update(&pSlots->at(dwIndex), wWorldID,
                              GameWorldInstance_GetID(pInstance));
            }
        }
    }

    for (std::vector<DWORD>::iterator it = m_vecDeleteTactics.begin();
         it != m_vecDeleteTactics.end(); ++it)
    {
        std::map<DWORD, AI::CTactics*>::iterator itTactics = m_mapTactics.find(*it);
        if (itTactics == m_mapTactics.end())
        {
            BSAssertFail();
            continue;
        }
        AI::CTactics* pTactics = itTactics->second;
        m_mapTactics.erase(itTactics);
        m_TacticsPool.Free(pTactics);
    }
    m_vecDeleteTactics.erase(m_vecDeleteTactics.begin(), m_vecDeleteTactics.end());

    std::map<DWORD, AI::CTactics*>::iterator it = m_mapTactics.begin();
    while (it != m_mapTactics.end())
    {
        AI::CTactics* pTactics = it->second;
        if (pTactics)
        {
            pTactics->Update();
            ++it;
            continue;
        }
        if (!s_bNullLogged)
        {
            LogPrintf(0x2000001, "update tactics::tactics is null!! active tactics count(%d)",
                      m_mapTactics.size());
            s_bNullLogged = 1;
        }
        m_mapTactics.erase(it++);
    }

    m_Scheduler.Tick(fElapsed);
    m_dwLastUpdate = g_dwAITick;
    return g_dwAITick;
}

// ---------------------------------------------------------------------------------------------
// CGameAI: the hives

int CGameAI::BuildWorldHives()
{
    HiveMap mapFirst;
    const GameWorldMap* pWorlds = GameWorldMgr_GetWorlds(GetSingleton_CGameWorldMgr());
    WORD wCount = (WORD)pWorlds->size();
    GameWorldMap::const_iterator it = pWorlds->begin();
    if (wCount)
    {
        WORD i = 0;
        do
        {
            CGameWorld* pWorld = it->second;
            if (pWorld)
            {
                WORD wWorldID = GameWorld_GetID(pWorld);
                mapFirst.clear();
                HiveMap* pAll = new HiveMap;
                CreateHives(wWorldID, &mapFirst, pAll);
                CreateHiveSlots(wWorldID, &mapFirst, pAll);
                if (m_mapWorldHive.find(wWorldID) != m_mapWorldHive.end())
                    BSAssertFail();
                m_mapWorldHive.insert(WorldHiveMap::value_type(wWorldID, pAll));
            }
            ++i;
            ++it;
        }
        while (i < wCount);
    }
    return 1;
}

int CGameAI::CreateHives(WORD wWorldID, HiveMap* pFirstMap, HiveMap* pAllMap)
{
    CReferenceData::RefHiveMap& mapHive =
        reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData())->m_mapHive;
    CReferenceData::RefHiveMap::iterator itEnd =
        reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData())->m_mapHive.end();

    for (CReferenceData::RefHiveMap::iterator it = mapHive.begin(); it != itEnd; ++it)
    {
        RefHiveRow* pRef = it->second;
        if (pRef->GameWorldID != wWorldID || pRef->HatchObjType != 2)
            continue;
        AI::CAIHive* pHive = new AI::CAIHive;
        pHive->Init(pRef, wWorldID, (DWORD)pFirstMap->size());
        if (!pHive->m_dwNestCount)
        {
            delete pHive;
            continue;
        }
        pFirstMap->insert(HiveMap::value_type(pHive->m_pRef->HiveID, pHive));
        pAllMap->insert(HiveMap::value_type(pHive->m_pRef->HiveID, pHive));
    }

    for (CReferenceData::RefHiveMap::iterator it =
             reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData())
                 ->m_mapHive.begin();
         it != itEnd; ++it)
    {
        RefHiveRow* pRef = it->second;
        if (pRef->GameWorldID != wWorldID || pRef->HatchObjType != 1)
            continue;
        AI::CAIHive* pHive = new AI::CAIHive;
        pHive->Init(pRef, wWorldID, (DWORD)pAllMap->size());
        if (!pHive->m_dwNestCount)
        {
            delete pHive;
            continue;
        }
        pAllMap->insert(HiveMap::value_type(pHive->m_pRef->HiveID, pHive));
    }
    return 1;
}

namespace
{

// sub_54BBF0 (instance in eax; hives pushed): one spawn slot per hive (the vector is resized to
// the hive count), each with one nest slot per nest of the hive. Returns 1.
int GameWorldInstance_BuildHiveSlots(CGameWorldInstance* pInstance, CGameAI::HiveMap* pHives)
{
    std::vector<AI::AI_HIVE_SLOT>* pSlots = GameWorldInstance_GetHiveSlots(pInstance);
    pSlots->resize(pHives->size());
    for (CGameAI::HiveMap::iterator it = pHives->begin(); it != pHives->end(); ++it)
    {
        AI::CAIHive* pHive = it->second;
        AI::AI_HIVE_SLOT& slot = pSlots->at(pHive->m_dwIndex);
        AI::AI_NEST_SLOT init;
        init.af04[0] = 0.0f;
        init.af04[1] = 0.0f;
        init.af04[2] = 0.0f;
        init.dw00 = 0;
        init.dw10 = 0;
        init.bNoRespawnType = 1;
        init.dwRespawn = 1;
        init.dwMaxTotalCount = 0;
        slot.dw34 = 0;
        slot.vecNest.assign(pHive->m_dwNestCount, init);

        std::vector<AI::CNest*>::iterator itNest = pHive->m_vecNest.begin();
        DWORD dwCount = pHive->m_dwNestCount;
        for (DWORD i = 0; i < dwCount; ++i, ++itNest)
        {
            AI::CNest* pNest = *itNest;
            AI::AI_NEST_SLOT& nest = slot.vecNest.at(i);
            nest.dw00 = 0;
            const RefNestRow* pRef = pNest->m_pRef;
            nest.bNoRespawnType = pRef->Type == 0;
            nest.dwRespawn = pRef->Respawn;
            nest.dwMaxTotalCount = pRef->MaxTotalCount;
            AI::Nest_BindSlot(pNest, &nest);
        }
        slot.dw3C = pHive->GetSlotValue();
    }
    return 1;
}

} // namespace

int CGameAI::CreateHiveSlots(WORD wWorldID, HiveMap* pFirstMap, HiveMap* pAllMap)
{
    CGameWorld* pWorld = GameWorldMgr_FindWorld(GetSingleton_CGameWorldMgr(), wWorldID);
    if (!pWorld)
        return 0;
    CGameWorldInstance* pFirst = GameWorld_GetInstances(pWorld)->at(0);
    if (!pFirst)
        return 0;
    GameWorldInstance_BuildHiveSlots(pFirst, pFirstMap);
    std::list<CGameWorldInstance*>* pList = GameWorld_GetInstanceList(pWorld);
    for (std::list<CGameWorldInstance*>::iterator it = pList->begin(); it != pList->end(); ++it)
        GameWorldInstance_BuildHiveSlots(*it, pAllMap);
    return 1;
}

BYTE CGameAI::StartHives()
{
    for (WorldHiveMap::iterator it = m_mapWorldHive.begin(); it != m_mapWorldHive.end(); ++it)
    {
        HiveMap* pHives = it->second;
        for (HiveMap::iterator itHive = pHives->begin(); itHive != pHives->end(); ++itHive)
        {
            if (!itHive->second->Start())
                return 0;
        }
    }
    return 1;
}

AI::CNest* CGameAI::FindNest(WORD wWorldID, DWORD dwHiveID, DWORD dwNestID)
{
    WorldHiveMap::iterator it = m_mapWorldHive.find(wWorldID);
    if (it == m_mapWorldHive.end())
        return NULL;
    HiveMap* pHives = it->second;
    HiveMap::iterator itHive = pHives->find(dwHiveID);
    if (itHive == pHives->end())
        return NULL;
    return itHive->second->FindNest(dwNestID);
}

AI::CNest* CGameAI::FindNestInWorld(WORD wWorldID, DWORD dwNestID)
{
    WorldHiveMap::iterator it = m_mapWorldHive.find(wWorldID);
    if (it == m_mapWorldHive.end())
        return NULL;
    HiveMap* pHives = it->second;
    if (!pHives)
    {
        BSAssertFail();
        return NULL;
    }
    for (HiveMap::iterator itHive = pHives->begin(); itHive != pHives->end(); ++itHive)
    {
        AI::CAIHive* pHive = itHive->second;
        if (!pHive)
        {
            BSAssertFail();
            continue;
        }
        AI::CNest* pNest = pHive->FindNest(dwNestID);
        if (pNest)
            return pNest;
    }
    return NULL;
}

AI::CAIHive* CGameAI::FindHive(WORD wWorldID, DWORD dwHiveID)
{
    WorldHiveMap::iterator it = m_mapWorldHive.find(wWorldID);
    if (it == m_mapWorldHive.end())
        return NULL;
    HiveMap* pHives = it->second;
    HiveMap::iterator itHive = pHives->find(dwHiveID);
    if (itHive == pHives->end())
        return NULL;
    return itHive->second;
}

int CGameAI::CreateInstanceHiveSlots(CGameWorldInstance* pInstance, WORD wWorldID)
{
    WorldHiveMap::iterator it = m_mapWorldHive.find(wWorldID);
    if (it == m_mapWorldHive.end())
        return 0;
    int nResult = GameWorldInstance_BuildHiveSlots(pInstance, it->second);
    if (nResult != 1)
        return 0;
    return nResult;
}

void CGameAI::OnSchedule()
{
    // The world ID and the instance ID, passed to the hives by address.
    WORD awID[2];
    awID[0] = 1;
    awID[1] = 1;
    for (WorldHiveMap::iterator it = m_mapWorldHive.begin(); it != m_mapWorldHive.end(); ++it)
    {
        WORD wWorldID = it->first;
        HiveMap* pHives = it->second;
        awID[0] = wWorldID;
        CGameWorld* pWorld = GameWorldMgr_FindWorld(GetSingleton_CGameWorldMgr(), wWorldID);
        if (!pWorld)
        {
            BSAssertFail();
            continue;
        }
        std::vector<CGameWorldInstance*>* pInstances = GameWorld_GetInstances(pWorld);
        WORD wCount = (WORD)pInstances->size();
        for (WORD i = 1; i < wCount; ++i)
        {
            CGameWorldInstance* pInstance = pInstances->at(i);
            if (!pInstance)
                continue;
            awID[1] = GameWorldInstance_GetID(pInstance);
            for (HiveMap::iterator itHive = pHives->begin(); itHive != pHives->end(); ++itHive)
            {
                AI::CAIHive* pHive = itHive->second;
                if (pHive->m_pRef->HatchObjType == 2)
                    continue;
                std::vector<AI::AI_HIVE_SLOT>* pSlots = GameWorldInstance_GetHiveSlots(pInstance);
                pHive->OnSchedule(awID, &pSlots->at(pHive->m_dwIndex));
            }
        }
    }
}

// ---------------------------------------------------------------------------------------------
// CGameAI: the tactics groups

BYTE CGameAI::BuildTacticsGroups()
{
    CReferenceData::RefTacticsMap& mapTactics =
        reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData())->m_mapTactics;
    CReferenceData::RefTacticsMap::iterator itEnd =
        reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData())->m_mapTactics.end();

    for (CReferenceData::RefTacticsMap::iterator it = mapTactics.begin(); it != itEnd; ++it)
    {
        RefTacticsRow* pRef = it->second;
        if (!pRef->dw04 && pRef->TacticsID != 3000)
            continue;
        AI_TACTICS_GROUP* pGroup;
        TacticsGroupMap::iterator itGroup = m_mapTacticsGroup.find(pRef->dw04);
        if (itGroup == m_mapTacticsGroup.end())
        {
            pGroup = new AI_TACTICS_GROUP;
            m_mapTacticsGroup.insert(TacticsGroupMap::value_type(pRef->dw04, pGroup));
        }
        else
        {
            pGroup = itGroup->second;
        }
        if (pRef->dw8C)
            pGroup->vecWithFlag.push_back(pRef);
        else
            pGroup->vecWithoutFlag.push_back(pRef);
    }
    return 1;
}

int CGameAI::ReleaseTacticsGroups()
{
    for (TacticsGroupMap::iterator it = m_mapTacticsGroup.begin();
         it != m_mapTacticsGroup.end(); ++it)
    {
        if (it->second)
            delete it->second;
    }
    m_mapTacticsGroup.clear();
    return 1;
}

AI_TACTICS_GROUP* CGameAI::FindTacticsGroup(DWORD dwKey)
{
    TacticsGroupMap::iterator it = m_mapTacticsGroup.find(dwKey);
    if (it == m_mapTacticsGroup.end())
        return NULL;
    return it->second;
}

RefTacticsRow* TacticsGroup_Pick(const AI_TACTICS_GROUP* pGroup, BYTE bWithoutFlag)
{
    int nWithFlag = (int)pGroup->vecWithFlag.size();
    int nWithoutFlag = (int)pGroup->vecWithoutFlag.size();
    if (!bWithoutFlag)
    {
        if (!nWithFlag)
            return NULL;
        if (nWithFlag == 1)
            return pGroup->vecWithFlag.at(0);
        return pGroup->vecWithFlag.at((unsigned)(abs(rand()) % nWithFlag));
    }
    if (!nWithoutFlag)
        return NULL;
    if (nWithoutFlag != 1)
        return pGroup->vecWithoutFlag.at((unsigned)(abs(rand()) % nWithoutFlag));
    return pGroup->vecWithoutFlag.at(0);
}

// sub_54C0E0 (reference in eax, CGameAI in ecx, bWithoutFlag pushed): the tactics of the group
// of the reference's ID, else of its OrgObjID (from the other vector when the first is empty);
// without a reference the first row of the group 0 without the flag. NULL without one.
void* GameAI_FindForRef(const RefObjCommon* pRef, CGameAI* pAI, int nZero)
{
    BYTE bWithoutFlag = (BYTE)nZero;
    if (!pRef)
    {
        AI_TACTICS_GROUP* pGroup = pAI->FindTacticsGroup(0);
        if (!pGroup)
            return NULL;
        return pGroup->vecWithoutFlag.at(0);
    }
    AI_TACTICS_GROUP* pGroup = pAI->FindTacticsGroup((DWORD)pRef->ID);
    if (!pGroup)
    {
        pGroup = pAI->FindTacticsGroup((DWORD)pRef->OrgObjID);
        if (!pGroup)
            return NULL;
    }
    RefTacticsRow* pTactics = TacticsGroup_Pick(pGroup, bWithoutFlag);
    if (!pTactics)
        return TacticsGroup_Pick(pGroup, bWithoutFlag == 0);
    return pTactics;
}

// ---------------------------------------------------------------------------------------------
// CGameAI: the message pools

CMsg* GameAI_AllocCmdMsg(CGameAI* pAI)
{
    CMsg* pMsg = pAI->m_MsgPool.Alloc();
    pMsg->Reset(0);
    return pMsg;
}

LONG GameAI_ReleaseCmdMsg(CGameAI* pAI, CMsg* pMsg)
{
    // BUG(GS-990): the message is reset before the NULL check.
    pMsg->Reset(0);
    pAI->m_MsgPool.Free(pMsg);
    return 0;
}

AI::CAIMsg* GameAI_AllocAIMsg(CGameAI* pAI, WORD wType)
{
    AI::CAIMsg* pMsg = pAI->m_AIMsgFactory.Alloc();
    if (!pMsg)
    {
        BSAssertFail();
        return NULL;
    }
    pMsg->m_wType = wType;
    pMsg->Reset();
    return pMsg;
}
