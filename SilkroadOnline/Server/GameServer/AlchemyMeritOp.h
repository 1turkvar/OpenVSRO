#pragma once

#include <winsock2.h>
#include <windows.h>

class CGItem;
class CGObjPC;
class CGameReferenceData;

// AlchemyMeritOp.cpp: the alchemy merit operations of a player (the vector +0x22B0 of CGObjPC,
// seven 8-byte objects made by GObjPC_CreateAlchemyMeritOps). Each one reads one value of an
// item (slot 0) and looks the merit of that value up in the merit table of its group (slots 1 /
// 2, CGameReferenceData). The classes have no destructor slot: the player frees them with
// operator delete.

// ---------------------------------------------------------------------------------------------
// AlchemyMeritOp (vftable 0xAF60B8, 4 slots): groups 3 .. 5. The derived classes override slot 0
// (ATTRGroupOp also slot 2); slots 1 .. 3 are shared.

class AlchemyMeritOp
{
public:
    explicit AlchemyMeritOp(DWORD dwGroup)
        : m_dwGroup(dwGroup)
    {
    }

    // AlchemyMeritOp::vf00 (0x4DDB80): no value.
    virtual __int64 GetValue(CGItem* pItem) { return 0; }                  // 0
    // AlchemyMeritOp::vf01 (0x4F2610): the merit of the value in the table of the group.
    virtual float GetMerit(int nCategory, BYTE byValue);                    // 1
    // AlchemyMeritOp::vf02 (0x4F25B0): the merit of the item's value, 0 for an item without a
    // category.
    virtual float GetItemMerit(CGItem* pItem);                              // 2
    // AlchemyMeritOp::vf03 (0x4F2530): 0 weapon, 1 armor, 2 accessory, 3 shield; any other item
    // is asserted and 4.
    virtual int GetCategory(CGItem* pItem);                                 // 3

    DWORD   m_dwGroup;      // +04 the index in the vector
};
C_ASSERT(sizeof(AlchemyMeritOp) == 8);

// RarityGroupOp (vftable 0xAF60CC): group 0.
class RarityGroupOp : public AlchemyMeritOp
{
public:
    RarityGroupOp() : AlchemyMeritOp(0) {}

    // RarityGroupOp::vf00 (0x4F24A0): Rarity of the reference item, 0 without one.
    virtual __int64 GetValue(CGItem* pItem);                                // 0
};

// OptLvGroupOp (vftable 0xAF60E0): group 1.
class OptLvGroupOp : public AlchemyMeritOp
{
public:
    OptLvGroupOp() : AlchemyMeritOp(1) {}

    // OptLvGroupOp::vf00 (0x4F24C0): the total OptLevel (GItem_GetOptLevel(pItem, 1, 0)).
    virtual __int64 GetValue(CGItem* pItem);                                // 0
};

// ATTRGroupOp (vftable 0xAF60F4): group 2.
class ATTRGroupOp : public AlchemyMeritOp
{
public:
    ATTRGroupOp() : AlchemyMeritOp(2) {}

    // ATTRGroupOp::vf00 (0x4F24E0): the Variance of the item record.
    virtual __int64 GetValue(CGItem* pItem);                                // 0
    // ATTRGroupOp::vf02 (0x4DDB90): always 0 (the variance is weighed per attribute by
    // GObjPC_CalcAlchemyMerit).
    virtual float GetItemMerit(CGItem* pItem) { return 0.0f; }              // 2
};

// ClassGroupOp (vftable 0xAF6108): group 6.
class ClassGroupOp : public AlchemyMeritOp
{
public:
    ClassGroupOp() : AlchemyMeritOp(6) {}

    // ClassGroupOp::vf00 (0x4F24F0): the class within the degree (ItemClass 1 .. 3, BYTE
    // arithmetic), 0 without a reference item.
    virtual __int64 GetValue(CGItem* pItem);                                // 0
};

// ---------------------------------------------------------------------------------------------
// The operations of a player

// OptLvGroupOp::ctor (0x4F2250, __stdcall; CGObjPC::vf212): the seven operations into
// m_vecAlchemyMeritOp in group order (Rarity, OptLv, ATTR, three AlchemyMeritOp, Class); a
// failed allocation is stored as NULL. 1.
BOOL __stdcall GObjPC_CreateAlchemyMeritOps(CGObjPC* pPC);
// sub_4F23C0 (player in edi; CGObjPC::vf214): every operation freed, the vector emptied.
void GObjPC_DeleteAlchemyMeritOps(CGObjPC* pPC);
// sub_4F2640 (__stdcall; sub_50B4E0): the alchemy merit of an item: the merits of the groups
// (but 2 and 5), the attribute merits weighed by the variance, the magic parameters weighed by
// group 4, the sum looked up in the table of group 5. 0 for an item that cannot be traded or
// has no category.
float __stdcall GObjPC_CalcAlchemyMerit(CGObjPC* pPC, CGItem* pItem);

// ---------------------------------------------------------------------------------------------
// Provided by GS107 (CGameReferenceData)

// sub_6BF560 (reference data in ecx, category in ebx; group, value pushed): the merit of the
// value in the merit table of the group (the float +0x20 of the category, 0 from category 4).
float GameReferenceData_GetAlchemyMerit(CGameReferenceData* pRef, int nCategory, DWORD dwGroup,
                                        BYTE byValue);
