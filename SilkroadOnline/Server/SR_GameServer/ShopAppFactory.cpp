#include "SR_GameServer/ServiceCondition.h"
#include "SR_GameServer/ShopAppFactory.h"

#include "SR_GameServer/GObjNPCNPC.h"           // CGObjNPCNPC (GetRefObjID)
#include "SR_GameServer/GPackageItem.h"         // CGShopAppGroup

// 0xD6A9E4 (GameExtern.h): the CGShopFactory object (former placeholder g_pSilkmall).
CGShopFactory* g_pShopFactory = NULL;

// sub_619AF0 (group in eax). Former placeholder SilkmallShop_GetNPCRefObjID.
DWORD CGShopAppGroup::GetNPCRefObjID() const
{
    if (!m_pNPC)
        return 0;
    return m_pNPC->GetRefObjID();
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
