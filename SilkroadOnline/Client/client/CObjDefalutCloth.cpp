#include "CObjDefalutCloth.h"

#include <new>   // ::operator new

typedef CharacterVisualChange::Condition   Condition;
typedef CharacterVisualChange::VisualData  VisualData;

// 0x4E8290: CharacterVisualChange::Condition_DefaultCloth constructor (Condition_* batch; vftable
// 0xD81BA8, object extent 0x10, m_value = 2 -- same value as Condition_Avartar, while the loader type
// id is 6). Collapses to `new Condition_DefaultCloth` once that batch lands.
extern void (__thiscall* Condition_DefaultCloth_ctor)(void* pThis);   // 0x4E8290

// 0x4E9B70
CharacterVisualChange::CObjDefalutCloth::CObjDefalutCloth()
{
}

// 0x4E9B90 (vftable slot 5)
Condition* CharacterVisualChange::CObjDefalutCloth::CreateCondition()
{
    void* pMem = ::operator new(0x10);   // sizeof(Condition_DefaultCloth)
    if (!pMem)
        return 0;
    Condition_DefaultCloth_ctor(pMem);
    return reinterpret_cast<Condition*>(pMem);
}

// 0x4EA340 (vftable slot 6)
VisualData* CharacterVisualChange::CObjDefalutCloth::CreateVisualData()
{
    return new VisualData;
}
