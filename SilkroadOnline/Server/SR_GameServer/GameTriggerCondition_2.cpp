#include "SR_GameServer/GameTriggerCommon.h"
#include "SR_GameServer/GameTriggerAction.h"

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
