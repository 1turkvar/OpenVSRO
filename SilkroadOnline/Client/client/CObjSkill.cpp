#include "CObjSkill.h"

#include <new>   // ::operator new

typedef CharacterVisualChange::Condition   Condition;
typedef CharacterVisualChange::VisualData  VisualData;

// 0x4E82E0: CharacterVisualChange::Condition_Skill constructor (Condition_* batch; vftable 0xD81BC4,
// object extent 0x1C, m_value = 3). Collapses to `new Condition_Skill` once that batch lands.
extern void (__thiscall* Condition_Skill_ctor)(void* pThis);   // 0x4E82E0

// 0x4E9C00
CharacterVisualChange::CObjSkill::CObjSkill()
{
}

// 0x4E9C20 (vftable slot 5)
Condition* CharacterVisualChange::CObjSkill::CreateCondition()
{
    void* pMem = ::operator new(0x1C);   // sizeof(Condition_Skill)
    if (!pMem)
        return 0;
    Condition_Skill_ctor(pMem);
    return reinterpret_cast<Condition*>(pMem);
}

// 0x4EA3B0 (vftable slot 6)
VisualData* CharacterVisualChange::CObjSkill::CreateVisualData()
{
    return new VisualData;
}
