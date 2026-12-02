#include "CObjAddAttach.h"

#include <new>   // ::operator new

typedef CharacterVisualChange::Condition   Condition;
typedef CharacterVisualChange::VisualData  VisualData;

// 0x4E8340: CharacterVisualChange::Condition_AddAttach constructor (Condition_* batch; vftable
// 0xD81BE0, object extent 0x10, m_value = 4). Collapses to `new Condition_AddAttach` once that lands.
extern void (__thiscall* Condition_AddAttach_ctor)(void* pThis);   // 0x4E8340

// 0x4E9C90
CharacterVisualChange::CObjAddAttach::CObjAddAttach()
{
}

// 0x4E9CB0 (vftable slot 5)
Condition* CharacterVisualChange::CObjAddAttach::CreateCondition()
{
    void* pMem = ::operator new(0x10);   // sizeof(Condition_AddAttach)
    if (!pMem)
        return 0;
    Condition_AddAttach_ctor(pMem);
    return reinterpret_cast<Condition*>(pMem);
}

// 0x4EA420 (vftable slot 6)
VisualData* CharacterVisualChange::CObjAddAttach::CreateVisualData()
{
    return new VisualData;
}
