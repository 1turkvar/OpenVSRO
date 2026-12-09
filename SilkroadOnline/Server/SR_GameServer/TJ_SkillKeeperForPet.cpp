#include "SR_GameServer/TJ_SkillKeeperForPet.h"

// TJ_SkillKeeperForPet.cpp (0x65F300 .. 0x65FF70): the pet's timed skill job and its pool.

// sub_660740
CChunkAllocatorST<CTJ_SkillKeeperForPet> g_TJSkillKeeperForPetPool(NULL, 0, 500,
                                                                  "CTJ_SkillKeeperForPet");

// CTJ_SkillKeeperForPet::vf10
void CTJ_SkillKeeperForPet::ReturnToPool()
{
    Slot09();
    g_TJSkillKeeperForPetPool.Free(this);
}

// sub_6600F0 (slot 6 of both pet keepers)
BOOL CTJ_SkillKeeperForPet::BuildInsertQuery(std::string* pstrQuery)
{
    return BuildPetInsertQuery(this, pstrQuery);
}

// DB_Delete_TIMEDJOBFORPET_wrap (0x660100, slot 7 of both pet keepers; chunk 110): the
// _TIMEDJOBFORPET delete statement (CTimedJob::BuildPetDeleteQuery, job in esi).
BOOL CTJ_SkillKeeperForPet::BuildDeleteQuery(std::string* pstrQuery)
{
    return BuildPetDeleteQuery(this, pstrQuery);
}
