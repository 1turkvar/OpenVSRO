#include "CObjOptimizeCloth.h"

#include <new>   // ::operator new

typedef CharacterVisualChange::Condition   Condition;
typedef CharacterVisualChange::VisualData  VisualData;

// 0x4E83F0: CharacterVisualChange::Condition_OptimizeCloth constructor (Condition_* batch; vftable
// 0xD81C18, object extent 0x10, m_value = 5). Collapses to `new Condition_OptimizeCloth` once lands.
extern void (__thiscall* Condition_OptimizeCloth_ctor)(void* pThis);   // 0x4E83F0

// 0x4E9DC0
CharacterVisualChange::CObjOptimizeCloth::CObjOptimizeCloth()
{
}

// 0x4E9DE0 (vftable slot 5)
Condition* CharacterVisualChange::CObjOptimizeCloth::CreateCondition()
{
    void* pMem = ::operator new(0x10);   // sizeof(Condition_OptimizeCloth)
    if (!pMem)
        return 0;
    Condition_OptimizeCloth_ctor(pMem);
    return reinterpret_cast<Condition*>(pMem);
}

// 0x4EA500 (vftable slot 6)
VisualData* CharacterVisualChange::CObjOptimizeCloth::CreateVisualData()
{
    return new VisualData;
}
