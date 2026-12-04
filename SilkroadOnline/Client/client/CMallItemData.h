#pragma once

#include <windows.h>
#include <stddef.h>

class CShopItemData;    // Data/CShopItemData.h
class CSOItem;          // CSOItem.h

// CMallItemData (RTTI .?AVCMallItemData@@, vftable 0x00DE11B0, 1 slot). Polymorphic root, no base.
// A mall shop-item record: a reference to a CShopItemData plus packed mall values and flags. The one
// vtable slot is the scalar deleting destructor; the non-deleting destructor only resets the vptr, so
// the record owns nothing (the +0x0C CShopItemData reference is borrowed, never freed here).
class CMallItemData
{
public:
    // 0x0097F9F0: install the vftable and zero every field.
    CMallItemData();

    // 0x0097FA10 is the non-deleting destructor (vptr reset only); vtable slot 0 (0x0097FAB0) is the
    // compiler-emitted scalar deleting destructor thunk.
    virtual ~CMallItemData();

    // 0x0097FA40: store the six mall values/flags. Returns the +0x10 value (EAX = the a6 argument).
    int SetMallValues(int value04, int value14, char flag08, char flag09, int value10, int value18);

    // 0x0097FA20: DEAD in the original (no callers). Stores four of the fields; kept for fidelity.
    // Returns the stored value04 with its low byte replaced by flag09 (the original EAX shape).
    int SetShopItemData(int value04, char flag08, char flag09, CShopItemData* pShopItem);

    // 0x0097FA80: return the borrowed CShopItemData reference at +0x0C.
    CShopItemData* GetShopItem();

    // 0x0097FAA0: the CSOItem of the +0x0C CShopItemData (CShopItemData::GetItem 0x0095EFF0).
    CSOItem* GetReferencedShopValue();

public:
    int           m_value04;        // +0x04
    unsigned char m_flag08;         // +0x08
    unsigned char m_flag09;         // +0x09
    unsigned char m_pad0A;          // +0x0A: untouched
    unsigned char m_pad0B;          // +0x0B
    CShopItemData* m_shopItemRef;   // +0x0C: borrowed CShopItemData reference (not owned)
    int           m_value10;        // +0x10
    int           m_value14;        // +0x14
    int           m_value18;        // +0x18
};

C_ASSERT(offsetof(CMallItemData, m_value04)     == 0x04);
C_ASSERT(offsetof(CMallItemData, m_flag08)      == 0x08);
C_ASSERT(offsetof(CMallItemData, m_flag09)      == 0x09);
C_ASSERT(offsetof(CMallItemData, m_shopItemRef) == 0x0C);
C_ASSERT(offsetof(CMallItemData, m_value10)     == 0x10);
C_ASSERT(offsetof(CMallItemData, m_value14)     == 0x14);
C_ASSERT(offsetof(CMallItemData, m_value18)     == 0x18);
C_ASSERT(sizeof(CMallItemData) == 0x1C);
