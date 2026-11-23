#include "SR_GameServer/ServiceCondition.h"
#include "SR_GameServer/ShopAppFactory.h"

#include "SR_GameServer/Silkmall.h"

// sub_619AF0
DWORD SilkmallShop_GetNPCRefObjID(void* pShop)
{
    void** pObj = *(void***)((BYTE*)pShop + 0x30);
    if (!pObj)
        return 0;
    typedef DWORD (__thiscall* PFN_SLOT1)(void*);
    return ((PFN_SLOT1)(*(void***)pObj)[1])(pObj);
}

// 0xD6A9E8
CServiceConditionMgr* g_pServiceConditionMgr = NULL;

// SCNothing::vf01
WORD SCNothing::Check(const SC_CONDITION_HEAD* /*pCond*/, CGObjPC** /*ppPC*/)
{
    return 2;
}

// sub_61A8E0
WORD SC_CheckConditions(CGObjPC* pPC,
                        const std::vector<RefConditionToSellPackageItem*>* pvecCond)
{
    return SC_CheckAll(*pvecCond, &pPC);
}

// sub_61B9F0
BOOL SpecialItemSet_Contains(const stdext::hash_set<int>& setID, int nID)
{
    return setID.find(nID) != setID.end();
}
