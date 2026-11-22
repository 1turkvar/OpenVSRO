#include "SR_GameServer/ServiceCondition.h"

// 0xD6A9E8
CServiceConditionMgr* g_pServiceConditionMgr = NULL;

// SCNothing::vf01
WORD SCNothing::Check(const SC_CONDITION_HEAD* /*pCond*/, CGObjPC** /*ppPC*/)
{
    return 2;
}

// sub_61BE20
WORD CServiceConditionMgr::Check(const SC_CONDITION_HEAD* pCond, CGObjPC** ppPC)
{
    ConditionMap::iterator it = m_mapCondition.find(pCond->dwCode);
    if (it == m_mapCondition.end() || !it->second->IsValid(pCond))
    {
        BSAssertFail();
        return 2;
    }
    return it->second->Check(pCond, ppPC);
}

// sub_61A8E0
WORD SC_CheckConditions(CGObjPC* pPC,
                        const std::vector<RefConditionToSellPackageItem*>* pvecCond)
{
    return SC_CheckAll(*pvecCond, &pPC);
}
