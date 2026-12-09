#include "SR_GameServer/TJ_CompositeItemKeeperForPet.h"

#include "SR_GameServer/BuffCharacterStatusForPet.h"

// The pet's composite item keeper and its pool (chunk 87). TJ_CompositeItemKeeperForPet.cpp of
// the binary (0x65FF70 .. 0x661D40) also holds the timed job manager of a pet
// (TimedJobManagerForPet.cpp), its character status buff (BuffCharacterStatusForPet.cpp) and the
// skill keeper's pool (TJ_SkillKeeperForPet.cpp).

// sub_660980
CChunkAllocatorST<CTJ_CompositeItemKeeperForPet> g_TJCompositeItemKeeperForPetPool(
    NULL, 0, 500, "CTJ_CompositeItemKeeperForPet");

// CTJ_CompositeItemKeeperForPet::vf10
void CTJ_CompositeItemKeeperForPet::ReturnToPool()
{
    Slot09();
    g_TJCompositeItemKeeperForPetPool.Free(this);
}

// CTJ_CompositeItemKeeperForPet::vf15
CCompositeItemWork* CTJ_CompositeItemKeeperForPet::CreateWork(DWORD dwKind)
{
    if (dwKind != COMPOSITE_WORK_BUFF_CHAR_STATUS)
    {
        BSAssertFail();
        return NULL;
    }
    return new CBuffCharacterStatusForPet;          // 0x14
}

// sub_6600F0
BOOL CTJ_CompositeItemKeeperForPet::BuildInsertQuery(std::string* pstrQuery)
{
    return BuildPetInsertQuery(this, pstrQuery);
}

// DB_Delete_TIMEDJOBFORPET_wrap (0x660100)
BOOL CTJ_CompositeItemKeeperForPet::BuildDeleteQuery(std::string* pstrQuery)
{
    return BuildPetDeleteQuery(this, pstrQuery);
}
