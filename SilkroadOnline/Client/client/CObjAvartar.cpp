#include "CObjAvartar.h"

#include <new>   // ::operator new

#include "CharacterVisualChangeForeign.h"   // CCObjCharacter_FindVisualKey / g_GlobalDataManager

typedef CharacterVisualChange::Condition   Condition;
typedef CharacterVisualChange::VisualData  VisualData;

// 0x4E8240: CharacterVisualChange::Condition_Avartar constructor (Condition_* batch; vftable 0xD81B8C,
// object extent 0x14, m_value = 2). Collapses to `new Condition_Avartar` once that batch lands.
extern void (__thiscall* Condition_Avartar_ctor)(void* pThis);   // 0x4E8240

// 0x4E9AE0
CharacterVisualChange::CObjAvartar::CObjAvartar()
{
}

// 0x4E9B00 (vftable slot 5)
Condition* CharacterVisualChange::CObjAvartar::CreateCondition()
{
    void* pMem = ::operator new(0x14);   // sizeof(Condition_Avartar)
    if (!pMem)
        return 0;
    Condition_Avartar_ctor(pMem);
    return reinterpret_cast<Condition*>(pMem);
}

// 0x4EA2D0 (vftable slot 6)
VisualData* CharacterVisualChange::CObjAvartar::CreateVisualData()
{
    return new VisualData;
}

// 0x4EAA60 (vftable slot 2): resolve the avatar visual by reverse-lookup of a visual key on the
// character, then read that item's visual name. BUG: the base-item fallback lookup is dereferenced
// without a null check (a release crash if the base item is gone) and there is no HasRequiredReference
// gate as CObjItem has.
int CharacterVisualChange::CObjAvartar::BuildVisualOutput(const Context* pChar, VisualOutput* pOut)
{
    pOut->nField10 = 0;
    pOut->byFlag   = 0;
    pOut->nField08 = -1;
    pOut->nField04 = 0;
    pOut->strVisual.erase();
    pOut->dwID     = 0;

    if (!pChar)
        return 0;

    int nKey = CCObjCharacter_FindVisualKey(pChar, m_dwID);
    if (nKey == -1)
        return 0;

    SItemDataView* pItem = g_GlobalDataManager.GetItemData((DWORD)nKey);
    if (!pItem)
        return 0;

    const LString* pName = &pItem->strVisualName;
    if (pItem->strVisualName.empty())
    {
        pName = &g_GlobalDataManager.GetItemData(pItem->dwBaseItemRef)->strVisualName;
        if (pName->empty())
            return 0;
    }

    pOut->nField10 = reinterpret_cast<int>(pItem);
    pOut->strVisual.assign(*pName, 0, LString::npos);
    pOut->dwID     = m_dwID;   // byFlag stays 0, nField08 stays -1, nField04 stays 0
    return 1;
}
