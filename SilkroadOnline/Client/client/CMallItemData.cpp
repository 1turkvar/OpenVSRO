#include "CMallItemData.h"

// 0x0095EFF0: a CShopItemData accessor reached through the borrowed reference (ECX = the reference); it
// returns the member at offset 4 of the shop-item record. Owner is unresolved in the index ('?'), so it
// stays an opaque typed __thiscall extern that resolves when its owner is ported.
extern int (__thiscall* GetMemberAtOffset4)(void* shopItemData);

// 0x0097F9F0
CMallItemData::CMallItemData()
{
    m_value04     = 0;
    m_flag08      = 0;
    m_flag09      = 0;
    m_shopItemRef = 0;
    m_value10     = 0;
    m_value14     = 0;
    m_value18     = 0;
}

// 0x0097FA10
CMallItemData::~CMallItemData()
{
    // Non-deleting destructor: reset the vptr only; nothing is owned.
}

// 0x0097FA40
int CMallItemData::SetMallValues(int value04, int value14, char flag08, char flag09, int value10, int value18)
{
    m_value04 = value04;
    m_value14 = value14;
    m_flag08  = flag08;
    m_flag09  = flag09;
    m_value10 = value10;
    m_value18 = value18;
    return value10;    // EAX = the a6 (value10) argument
}

// 0x0097FA20 (dead, unreferenced in the original)
int CMallItemData::SetShopItemData(int value04, char flag08, char flag09, int shopItemRef)
{
    int packedResult = value04;
    m_value04     = value04;
    *((char*)&packedResult) = flag09;    // LOBYTE = flag09, matching the original EAX shape
    m_flag08      = flag08;
    m_flag09      = flag09;
    m_shopItemRef = shopItemRef;
    return packedResult;
}

// 0x0097FA80
int CMallItemData::GetShopItem()
{
    return m_shopItemRef;
}

// 0x0097FAA0
int CMallItemData::GetReferencedShopValue()
{
    return GetMemberAtOffset4((void*)GetShopItem());
}
