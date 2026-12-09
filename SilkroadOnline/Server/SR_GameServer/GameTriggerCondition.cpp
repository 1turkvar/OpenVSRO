#include "SR_GameServer/GameTriggerCondition_2.h"

// GameTriggerCondition.cpp: the constructor, destructor and slot 1 of CGameTriggerCondition
// (0x67D4E0 .. 0x67D6E0 of SR_GameServer). Slot 5 and the parameters: GameTriggerCondition_2.cpp.

// CGameTriggerCondition::ctor
CGameTriggerCondition::CGameTriggerCondition()
{
    CGameTriggerCondition::Clear();
}

// CGameTriggerCondition::dtor
CGameTriggerCondition::~CGameTriggerCondition()
{
    CGameTriggerCondition::Clear();
}

// CGameTriggerCondition::vf01: the map nodes are freed (_Erase), the values stay allocated.
void CGameTriggerCondition::Clear()
{
    CGameTriggerCommon::Clear();
    m_wSequence = 0;
    m_dwOnTrue = 0;
    m_dwOnFalse = 0;
    m_strParamGroup.clear();
    // The parameters of the map (operator new in LoadParams) are deleted first.
    for (GameTriggerParamMap::iterator it = m_mapParam.begin(); it != m_mapParam.end(); ++it)
        delete it->second;
    m_mapParam.clear();
    m_pTrigger = NULL;
}
