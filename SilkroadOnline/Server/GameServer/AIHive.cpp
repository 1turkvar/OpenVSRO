#include "GameServer/AIHive.h"

#include <utility>

#include "BSLib/BSDebug.h"
#include "ServerCommon/ReferenceData.h"         // RefHiveRow, RefNestRow
#include "GameServer/AITactics.h"               // AI::CNest
#include "GameServer/GameServerExtern.h"        // GetSingleton_CGameReferenceData, GetSingleton_CMap
#include "GameServer/GameWorldExtern.h"         // GameWorld_FindRegion
#include "GameServer/Map.h"

// AIHive.cpp: the construction of AI::CAIHive (0x55E440 .. 0x55E7C0): the nests of a _RefHive row
// in a game world.

AI::CAIHive::CAIHive()
{
    m_dwMaxCount = 0;
    m_bOverwriteMax = 0;
    m_dwIndex = 0;
    m_pRef = NULL;
}

AI::CAIHive::~CAIHive()
{
    Release();
}

int AI::CAIHive::Init(const RefHiveRow* pRef, WORD wWorldID, DWORD dwIndex)
{
    if (!pRef)
    {
        BSAssertFail();
        Release();
        return 0;
    }
    if (!SetRef(pRef))
        return 0;
    m_dwIndex = dwIndex;
    m_dwMaxCount = 0;
    // The entries of the row's nest vector are read as NestIDs (the keys of the reference
    // nest map +244).
    DWORD dwNestIndex = 0;
    for (std::vector<RefNestRow*>::const_iterator it = pRef->vecNest.begin();
         it != pRef->vecNest.end(); ++it)
    {
        DWORD dwNestID = (DWORD)(DWORD_PTR)*it;
        CReferenceData::RefNestMap& mapNest =
            reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData())->m_mapNest;
        CReferenceData::RefNestMap::iterator itNest = mapNest.find(dwNestID);
        const RefNestRow* pNestRef = itNest == mapNest.end() ? NULL : itNest->second;
        if (!pNestRef || pNestRef->HiveID != m_pRef->HiveID)
            BSAssertFail();
        if (!CreateNest(pNestRef, wWorldID, dwNestIndex))
        {
            m_dwMaxCount += pNestRef->MaxTotalCount;
            ++dwNestIndex;
        }
    }
    if (m_pRef->KeepMonsterCountType == 1)
    {
        m_dwMaxCount = (DWORD)(__int64)((double)m_dwMaxCount / m_pRef->MonsterCountPerPC);
    }
    if (!m_mapNest.size())
        return 0;
    m_vecNest.reserve(m_mapNest.size());
    for (std::map<DWORD, CNest*>::iterator it = m_mapNest.begin(); it != m_mapNest.end(); ++it)
        m_vecNest.push_back(it->second);
    m_pfnStep08 = &CAIHive::Step_55EA90;
    m_pfnStep0C = &CAIHive::Step_55EC10;
    if (m_pRef->OverwriteMaxTotalCount)
        m_bOverwriteMax = 1;
    return 1;
}

BYTE AI::CAIHive::SetRef(const RefHiveRow* pRef)
{
    m_pRef = pRef;
    BYTE byType = pRef->KeepMonsterCountType;
    if (byType == 1 && 0.0 == pRef->MonsterCountPerPC)
        return FALSE;
    if (byType >= 2)
        BSAssertFail();
    if (m_pRef->KeepMonsterCountType >= 2)
        return FALSE;
    if (m_pRef->SpawnSpeed > m_pRef->MaxIncrease)
        BSAssertFail();
    // The shared reference row is changed.
    RefHiveRow* pRow = const_cast<RefHiveRow*>(m_pRef);
    if (pRow->SpawnSpeed > pRow->MaxIncrease)
        pRow->SpawnSpeed = pRow->MaxIncrease;
    return TRUE;
}

int AI::CAIHive::CreateNest(const RefNestRow* pNestRef, WORD wWorldID, DWORD dwIndex)
{
    if (!pNestRef)
    {
        BSAssertFail();
        return 1;
    }
    CNest* pNest = new CNest;
    CWorldMap* pWorldMap = GetSingleton_CMap()->FindWorldMap(wWorldID);
    const BYTE* pRegion = GameWorld_FindRegion(pWorldMap, pNestRef->RegionDBID);
    if (!pRegion || !*(const DWORD*)(pRegion + 0x0C))
    {
        if (pNest)
            delete pNest;
        return 2;
    }
    if (pNest->Slot01((DWORD)(DWORD_PTR)this, (DWORD)(DWORD_PTR)pNestRef, dwIndex) != 1)
    {
        delete pNest;
        return 3;
    }
    if (!pNest->m_pRef)
        BSAssertFail();
    m_mapNest.insert(std::make_pair(pNest->m_pRef->NestID, pNest));
    return 0;
}
