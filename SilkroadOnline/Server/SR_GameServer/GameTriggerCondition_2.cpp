#include "SR_GameServer/GameTriggerCommon.h"
#include "SR_GameServer/GameTriggerAction.h"
#include "SR_GameServer/GameTriggerCondition_2.h"

#include <stdlib.h>

#include "ServerCommon/RefRecords.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/PoolObject.h"
#include "SR_GameServer/GameServerExtern.h"    // GetSingleton_CGameReferenceData

namespace
{

// The string test of the triggers: CompareStringA(LOCALE_SYSTEM_DEFAULT, 0, ...) == CSTR_EQUAL
// with both lengths from lstrlenA (the second one is measured first).
BOOL TriggerString_Equals(const char* pszA, const char* pszB)
{
    int nLenB = lstrlenA(pszB);
    int nLenA = lstrlenA(pszA);
    return CompareStringA(LOCALE_SYSTEM_DEFAULT, 0, pszA, nLenA, pszB, nLenB) == CSTR_EQUAL;
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// CReferenceData (game server only)

// sub_68FD20
RefTriggerCommon* CReferenceData::FindTriggerCommon(int nID)
{
    RefTriggerCommonMap::iterator it = m_mapTriggerCommon.find(nID);
    if (it == m_mapTriggerCommon.end())
        return NULL;
    return it->second;
}

// sub_68FE60: the rows of the trigger ID (equal_range) in order.
RefTriggerVariable* CReferenceData::FindTriggerVariable(int nTriggerID, const std::string& strName)
{
    std::pair<RefTriggerVariableMap::iterator, RefTriggerVariableMap::iterator> range =
        m_mmapTriggerVariable.equal_range(nTriggerID);
    for (RefTriggerVariableMap::iterator it = range.first; it != range.second; ++it)
    {
        RefTriggerVariable* pVariable = it->second;
        if (TriggerString_Equals(pVariable->CodeName128.c_str(), strName.c_str()))
            return pVariable;
    }
    return NULL;
}

// ---------------------------------------------------------------------------------------------
// The conditions (chunk 44)

// sub_6919E0 .. sub_691C10 (CGameTriggerCondition_*::Create)
#define GAME_TRIGGER_DEFINE_CREATE(Class)                                                   \
    Class* Class::Create()                                                                  \
    {                                                                                       \
        return PoolObject_Alloc<Class>();                                                   \
    }

GAME_TRIGGER_DEFINE_CREATE(CGameTriggerCondition_POSITION_EVENTZONE_IN)     // sub_6919E0
GAME_TRIGGER_DEFINE_CREATE(CGameTriggerCondition_POSITION_EVENTZONE_OUT)    // sub_691A30
GAME_TRIGGER_DEFINE_CREATE(CGameTriggerCondition_MONSTER_KILL)              // sub_691A80
GAME_TRIGGER_DEFINE_CREATE(CGameTriggerCondition_MONSTER_HIVE_KILL)         // sub_691AD0
GAME_TRIGGER_DEFINE_CREATE(CGameTriggerCondition_MONSTER_RARITY_KILL)       // sub_691B20
GAME_TRIGGER_DEFINE_CREATE(CGameTriggerCondition_MONSTER_LEVEL_KILL)        // sub_691B70
GAME_TRIGGER_DEFINE_CREATE(CGameTriggerCondition_VARIABLE_SINGLE)           // sub_691BC0
GAME_TRIGGER_DEFINE_CREATE(CGameTriggerCondition_USER_LEVEL)                // sub_691C10

// sub_691F30
BOOL CGameTriggerCondition::CompareSequence(const CGameTriggerCondition* pLeft,
                                            const CGameTriggerCondition* pRight)
{
    return pLeft->m_wSequence < pRight->m_wSequence;
}

// sub_691ED0: list::sort with the predicate (sub_699080 / sub_699350 are the STL sort / merge).
int CGameTriggerConditionComposite::AddCondition(CGameTriggerCondition* pCondition)
{
    if (!pCondition)
        return 0;
    m_listCondition.push_back(pCondition);
    m_listCondition.sort(CGameTriggerCondition::CompareSequence);
    return 1;
}

// sub_691C60: the switch over TID2 / TID3 of the common row (asm; the low bytes of the
// shorts). The common row is not checked for NULL.
CGameTriggerCondition* CGameTriggerCondition::Create(const RefTriggerCondition* pRef,
                                                     CGameTrigger* pTrigger)
{
    if (!pRef || !pTrigger)
        return NULL;
    const RefTriggerCommon* pCommon = reinterpret_cast<CReferenceData*>(
        GetSingleton_CGameReferenceData())->FindTriggerCommon(pRef->RefTriggerCommonID);
    BYTE byTID1 = (BYTE)pCommon->TID1;
    BYTE byTID2 = (BYTE)pCommon->TID2;
    BYTE byTID3 = (BYTE)pCommon->TID3;
    CGameTriggerCondition* pCondition = NULL;
    BOOL bKnown = FALSE;
    if (byTID1 == 2)
    {
        bKnown = TRUE;
        if (byTID2 == 1 && byTID3 == 1)
            pCondition = CGameTriggerCondition_POSITION_EVENTZONE_IN::Create();
        else if (byTID2 == 1 && byTID3 == 2)
            pCondition = CGameTriggerCondition_POSITION_EVENTZONE_OUT::Create();
        else if (byTID2 == 2 && byTID3 == 1)
            pCondition = CGameTriggerCondition_MONSTER_KILL::Create();
        else if (byTID2 == 2 && byTID3 == 2)
            pCondition = CGameTriggerCondition_MONSTER_HIVE_KILL::Create();
        else if (byTID2 == 2 && byTID3 == 3)
            pCondition = CGameTriggerCondition_MONSTER_RARITY_KILL::Create();
        else if (byTID2 == 2 && byTID3 == 4)
            pCondition = CGameTriggerCondition_MONSTER_LEVEL_KILL::Create();
        else if (byTID2 == 3 && byTID3 == 1)
            pCondition = CGameTriggerCondition_VARIABLE_SINGLE::Create();
        else if (byTID2 == 4 && byTID3 == 1)
            pCondition = CGameTriggerCondition_USER_LEVEL::Create();
        else
            bKnown = FALSE;
    }
    if (!bKnown)
    {
        BSAssertFail();
        return NULL;
    }
    if (!pCondition || pCondition->Init(pRef, pTrigger) != 1)
        return NULL;
    return pCondition;
}
