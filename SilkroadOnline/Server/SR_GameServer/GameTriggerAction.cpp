#include "SR_GameServer/GameTriggerAction_CREATEOBJECT_TELEPORT.h"

#include <stdlib.h>

#include "ServerCommon/RefRecords.h"
#include "ServerCommon/ReferenceData.h"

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

} // namespace

// ---------------------------------------------------------------------------------------------
// CGameTriggerCommon

// sub_67D100
CGameTriggerCommon::CGameTriggerCommon()
    : m_dw3C(0)
{
    CGameTriggerCommon::Clear();
}

// ---------------------------------------------------------------------------------------------
// The actions

// sub_683110
CGameTriggerAction_CREATEOBJECT_STRUCT::~CGameTriggerAction_CREATEOBJECT_STRUCT()
{
    CGameTriggerAction::Clear();
}

// sub_6842D0
CGameTriggerAction_SWITCH_TELEPORT::~CGameTriggerAction_SWITCH_TELEPORT()
{
    CGameTriggerAction::Clear();
}

// ---------------------------------------------------------------------------------------------
// CGameTriggerParam

// sub_6826E0
int CGameTriggerParam::GetFloat(float* pfOut) const
{
    if (!TriggerString_Equals(m_strType.c_str(), "FLOAT32"))
        return 0;
    *pfOut = (float)atof(m_strValue.c_str());
    return 1;
}

// sub_682750
int CGameTriggerParam::GetString(std::string* pstrOut) const
{
    if (!TriggerString_Equals(m_strType.c_str(), "STRING"))
        return 0;
    pstrOut->assign(m_strValue, 0, std::string::npos);
    return 1;
}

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
