#include "SR_GameServer/TimedJob.h"


#include "SR_GameServer/TJ_CompositeItemKeeperForPet.h"   // CTJ_SkillKeeperForPet

// TJ_SkillKeeperForPet.cpp (0x65F300 .. 0x65FF70): the pet's timed skill job (the class is
// declared in TJ_CompositeItemKeeperForPet.h, its pool defined in TJ_CompositeItemKeeperForPet.cpp).

// CTJ_SkillKeeperForPet::vf10
void CTJ_SkillKeeperForPet::ReturnToPool()
{
    Slot09();
    g_TJSkillKeeperForPetPool.Free(this);
}
