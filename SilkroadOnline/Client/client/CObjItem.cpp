#include "CObjItem.h"

#include <new>   // ::operator new

#include "CharacterVisualChangeForeign.h"   // CCObjCharacter_* / sub_A5BBD0 / g_GlobalDataManager

typedef CharacterVisualChange::Condition   Condition;
typedef CharacterVisualChange::VisualData  VisualData;

// 0x4E81F0: CharacterVisualChange::Condition_Item constructor (Condition_* batch owns the class;
// vftable 0xD81B70, object extent 0x10, m_value = 1). Allocate + run its ctor here; this collapses to
// `new Condition_Item` once that batch lands.
extern void (__thiscall* Condition_Item_ctor)(void* pThis);   // 0x4E81F0

// 0x4E9A50: the base ctor zeroes m_dwID / m_pCondition / m_pVisualData; this installs the CObjItem
// vftable (both compiler-emitted).
CharacterVisualChange::CObjItem::CObjItem()
{
}

// 0x4E9A70 (vftable slot 5)
Condition* CharacterVisualChange::CObjItem::CreateCondition()
{
    void* pMem = ::operator new(0x10);   // sizeof(Condition_Item)
    if (!pMem)
        return 0;
    Condition_Item_ctor(pMem);
    return reinterpret_cast<Condition*>(pMem);   // Condition_Item derives Condition at offset 0
}

// 0x4EA260 (vftable slot 6)
VisualData* CharacterVisualChange::CObjItem::CreateVisualData()
{
    return new VisualData;   // operator new(0x50) + VisualData() (0x4EA1D0), null-guarded
}

// 0x4E8830 (vftable slot 3): refuse (return 0) only for a weapon-slot item while the character's
// alternate appearance is active; otherwise accept (1).
int CharacterVisualChange::CObjItem::AcceptRequest(const Context* pChar)
{
    if (!pChar)
        return 1;
    DWORD dwSlot = CCObjCharacter_FindEquipmentSlot(pChar, m_dwID);
    if (dwSlot >= 9)
        return 1;
    if (dwSlot != 6 && dwSlot != 7)   // only the two weapon slots matter
        return 1;
    return CCObjCharacter_IsAlternateAppearanceActive(pChar) == 1 ? 0 : 1;
}

// 0x4E8870 (vftable slot 4): 1 when this item's visual is currently applied on the character, else 0.
int CharacterVisualChange::CObjItem::RejectSecondaryRequest(const Context* pChar)
{
    if (!pChar)
        return 0;
    return CCObjCharacter_IsEquipmentVisualChanged(pChar, m_dwID) == 1 ? 1 : 0;
}

// 0x4EA960 (vftable slot 2): fill pOut from the item equipped in this object's slot. The zeroing
// prologue leaves pOut cleared on every early-out.
int CharacterVisualChange::CObjItem::BuildVisualOutput(const Context* pChar, VisualOutput* pOut)
{
    pOut->nField10 = 0;
    pOut->byFlag   = 0;
    pOut->nField08 = -1;
    pOut->nField04 = 0;
    pOut->strVisual.erase();   // original assigns an empty range, i.e. clears the string
    pOut->dwID     = 0;

    if (!pChar)
        return 0;

    DWORD dwSlot = CCObjCharacter_FindEquipmentSlot(pChar, m_dwID);
    if (dwSlot >= 9)
        return 0;

    SItemDataView* pItem = sub_A5BBD0(pChar, dwSlot);   // CCObjCharacter::GetEquippedItemData
    if (!pItem || CItemData_HasRequiredReference(pItem) != 1)
        return 0;

    const LString* pName = &pItem->strVisualName;
    if (pItem->strVisualName.empty())
    {
        if (pItem->dwBaseItemRef)
            pName = &g_GlobalDataManager.GetItemData(pItem->dwBaseItemRef)->strVisualName;
        if (pName->empty())
            return 0;
    }

    pOut->nField10 = reinterpret_cast<int>(pItem);                     // header: int (really CItemData*)
    pOut->byFlag   = (BYTE)CCObjCharacter_GetEquipmentVariant(pChar, dwSlot);
    pOut->nField08 = (int)dwSlot;
    pOut->strVisual.assign(*pName, 0, LString::npos);
    pOut->dwID     = m_dwID;
    if (dwSlot == 6 || dwSlot == 7)
        pOut->nField04 = 1;
    return 1;
}
