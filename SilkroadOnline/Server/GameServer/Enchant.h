#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>
#include <vector>

// Enchant.cpp: the enchant operations of a player (CEnchant, RTTI, vftable 0xAF6854, 13 slots)
// and the stone / avatar enchantments of this file (CEnchant_EnchantAttrStone,
// CEnchant_EnchantMagicStone, CEnchant_EnchantAvatarItem). The factory of the make-stuff
// request (sub_506740, by the kind at CGObjPC +0x2211) creates one per request with operator
// new and frees it with operator delete: there is no virtual destructor and none is run.
//
// The items of an operation are the five make-stuff entries of the player (CGObjPC +0x2242,
// PC_MAKESTUFF_STATE::aEntry): entry 0 the target item, entry 1 the stone, 2 .. 4 the other
// materials. The five entries the object itself carries (+08) are set to {0xFF, 0, 0} by the
// constructor and never used.

class CGItem;
class CGObjPC;
struct PC_MAKESTUFF_ENTRY;

// The results of the enchant operations (1 is success, 2 a generic failure).
enum
{
    ENCHANT_ERR_NO_TARGET           = 0x5406,   // entry 0 has no item
    ENCHANT_ERR_NO_STONE            = 0x5407,   // entry 1 has no item
    ENCHANT_ERR_NOT_EQUIP           = 0x5408,   // the target is no equipment
    ENCHANT_ERR_MAGOPT_UNAVAILABLE  = 0x5409,   // the magic option does not apply to the target
    ENCHANT_ERR_MAGIC_DEGREE        = 0x540F,   // the magic stone has another degree
    ENCHANT_ERR_WRONG_ITEM          = 0x5410,   // a rent item, or no item of the stone's type
    ENCHANT_ERR_ENTRY_USED          = 0x5412,   // the entry of the item is taken
    ENCHANT_ERR_ATTR_MISMATCH       = 0x5421,   // the attribute stone has another degree / type
    ENCHANT_ERR_MAX_VALUE           = 0x5422,   // the parameter is at its maximum
    ENCHANT_ERR_FAILED              = 0x5423,   // the success roll failed
    ENCHANT_ERR_ASTR_ABOVE_ATHA     = 0x5424,   // 'astr' may not reach the 'atha' value
    ENCHANT_ERR_NO_REP              = 0x5425,   // 'rep' needs the parameter on the item
};

// ---------------------------------------------------------------------------------------------
// CEnchant (vftable 0xAF6854; slots 0, 1, 5, 6, 7 and 9 are pure)

class CEnchant
{
public:
    // The inlined constructor of the derived constructors.
    explicit CEnchant(CGObjPC* pPC);

    // Slot 0: the item goes into its make-stuff entry; 1 or the error.
    virtual WORD SetItem(DWORD dwSlot, CGItem* pItem) = 0;                  // 0
    // Slot 1: the operation; *pdwFlags 1 on success (the factory also reads 0x10 / 0x40).
    virtual WORD Execute(DWORD* pdwFlags) = 0;                              // 1
    // CEnchant::vf02 (0x501C00): the items of the entries are deleted from the inventory
    // (DelItem_EXT kind 6 for an item 3-2-3-1, 0 for any other), the target (entry 0) only
    // with bWithTarget.
    virtual void ConsumeItems(BOOL bWithTarget);                            // 2
    // CEnchant::vf03 (0x501D10, ecx unused): the plus (OptLevel) of the item, 0 for NULL.
    virtual BYTE GetOptLevel(CGItem* pItem);                                // 3
    // CEnchant::vf04 (0x501CD0): the target and the stone are there and the target is an
    // equipment.
    virtual WORD CheckItems();                                              // 4
    virtual WORD Slot05() = 0;                                              // 5
    // Slot 6: the success ratio of the stone.
    virtual int GetSuccessRatio() = 0;                                      // 6
    // Slot 7 (_SumSuccessRatio): the ratio of the roll.
    virtual int SumSuccessRatio() = 0;                                      // 7
    // CEnchant::vf08 (0x501D30, ecx unused): the attribute count of an equipment (weapon 7,
    // armor / shield 6, accessory 2); 0 for no equipment, asserted 0 for an equipment of no
    // known kind.
    virtual BYTE GetAttrCount(CGItem* pItem);                               // 8
    // Slot 9 (_BlessItem): the change of the target.
    virtual WORD BlessItem(DWORD* pdwFlags) = 0;                            // 9
    // CEnchant::vf10 (0x501DC0): a new variance for the attribute byAttr; logged (0x87).
    virtual WORD SetEnchantAttrToAttrAssim(CGItem* pItem, BYTE byAttr);     // 10
    // CEnchant::vf11 (0x502040): a new value for the magic parameter byOptSlot; logged (0x84).
    virtual WORD SetEnchantMagicToAttrAssim(CGItem* pItem, BYTE byOptSlot); // 11
    // CEnchant::vf12 (0x502350): the value of the attribute byAttr of the target (by the
    // equipment kind; two WORDs for a weapon's ranges), 0 without a target.
    virtual int GetAttrValue(BYTE byAttr);                                  // 12

    // sub_502900 (enchant in eax; the factory): the make-stuff entries of the player.
    PC_MAKESTUFF_ENTRY* GetEntries();
    // sub_502910 (enchant in edi, item in esi, slot pushed): a rent item must have rent state 1;
    // then slot 0. 2 for NULL.
    WORD InsertItem(DWORD dwSlot, CGItem* pItem);

protected:
    PC_MAKESTUFF_ENTRY* GetEntry(int nIndex);
    CGItem* GetTarget();
    CGItem* GetStone();
    // The body of slot 1 of the three stone / avatar classes (0x5032A0, 0x503680, 0x503FC0):
    // the roll against SumSuccessRatio (5 .. 100), then BlessItem, the stats and the UPDATE of
    // the target; a failed roll logs byFailOp and consumes the materials (0x5423).
    WORD ExecuteStoneEnchant(DWORD* pdwFlags, BYTE byFailOp, BOOL bAvatar);

public:
    CGObjPC*    m_pPC;              // +04
    struct Entry
    {
        DWORD   dwSlot;
        DWORD   dw4;
        DWORD   dw8;
    };
    Entry       m_aEntry[5];        // +08 {0xFF, 0, 0}, unused
};

C_ASSERT(sizeof(CEnchant) == 0x44);

// ---------------------------------------------------------------------------------------------
// CEnchant_EnchantAttrStone (vftable 0xAF688C, 0x44; ctor sub_502950): the attribute stone.
// Its Params[0] is the degree (Param) and the attribute code name ("NATTR_*", Desc), Params[3]
// the success ratio (Param) and the equipment kind (Desc).

class CEnchant_EnchantAttrStone : public CEnchant
{
public:
    // sub_502950 (object in eax, player pushed).
    explicit CEnchant_EnchantAttrStone(CGObjPC* pPC);

    // CEnchant_EnchantAttrStone::vf00 (0x5029A0): equipment to entry 0, 3-3-11-2 to entry 1.
    virtual WORD SetItem(DWORD dwSlot, CGItem* pItem);                      // 0
    // CEnchant_EnchantAttrStone::vf01 (0x5032A0).
    virtual WORD Execute(DWORD* pdwFlags);                                  // 1
    // CEnchant_EnchantAttrStone::vf04 (0x502A40): the degree and the equipment kind of the
    // stone match the target.
    virtual WORD CheckItems();                                              // 4
    // 0x506380 (identical code folded, also CAIState_IDLE slot 1): 1.
    virtual WORD Slot05();                                                  // 5
    // CEnchant_EnchantAttrStone::vf06 (0x503270): Params[3].Param of the stone, 0 without one.
    virtual int GetSuccessRatio();                                          // 6
    // sub_503D30 (identical code folded with the magic stone and the avatar item): slot 6 plus
    // the player's parameter 172.
    virtual int SumSuccessRatio();                                          // 7
    // CEnchant_EnchantAttrStone::vf09 (0x503430): the attribute of the stone gets a new
    // variance; then, by the stone's plus, one assimilation ('ape' parameter count first).
    virtual WORD BlessItem(DWORD* pdwFlags);                                // 9

private:
    // sub_502C80 (__stdcall): the index of the stone's attribute code in the attribute list of
    // the target's kind; -1 when it is not there.
    int GetStoneAttrIndex();
};

C_ASSERT(sizeof(CEnchant_EnchantAttrStone) == 0x44);

// ---------------------------------------------------------------------------------------------
// CEnchant_EnchantMagicStone (vftable 0xAF68C4, 0x44; ctor sub_503600): the magic stone.
// Params[0] of the stone: the degree and the magic option code name.

class CEnchant_EnchantMagicStone : public CEnchant
{
public:
    // sub_503600 (object in eax, player pushed).
    explicit CEnchant_EnchantMagicStone(CGObjPC* pPC);

    // sub_503EE0 (identical code folded with the avatar item): equipment to entry 0, 3-3-11-1
    // or 3-3-11-7 to entry 1.
    virtual WORD SetItem(DWORD dwSlot, CGItem* pItem);                      // 0
    // CEnchant_EnchantMagicStone::vf01 (0x503680).
    virtual WORD Execute(DWORD* pdwFlags);                                  // 1
    // CEnchant::vf04_wrap (0x504DB0, folded with CEnchant_SocketStoneInserter slot 4):
    // CEnchant::CheckItems.
    virtual WORD CheckItems();                                              // 4
    virtual WORD Slot05();                                                  // 5 0x506380
    // CEnchant_EnchantMagicStone::vf06 (0x503650): Params[3].Param of the stone.
    virtual int GetSuccessRatio();                                          // 6
    virtual int SumSuccessRatio();                                          // 7 sub_503D30
    // CEnchant_EnchantMagicStone::vf09 (0x503810): adds or raises the magic option of the
    // stone; logged (0x82). Then, by the stone's plus, one assimilation.
    virtual WORD BlessItem(DWORD* pdwFlags);                                // 9
};

C_ASSERT(sizeof(CEnchant_EnchantMagicStone) == 0x44);

// ---------------------------------------------------------------------------------------------
// CEnchant_EnchantAvatarItem (vftable 0xAF68FC, 15 slots, 0x60): the avatar enchantment.

class CEnchant_EnchantAvatarItem : public CEnchant
{
public:
    // CEnchant_EnchantAvatarItem::ctor (0x503D60, __stdcall).
    explicit CEnchant_EnchantAvatarItem(CGObjPC* pPC);

    virtual WORD SetItem(DWORD dwSlot, CGItem* pItem);                      // 0 sub_503EE0
    // CEnchant_EnchantAvatarItem::vf01 (0x503FC0).
    virtual WORD Execute(DWORD* pdwFlags);                                  // 1
    // CEnchant_EnchantAvatarItem::vf04 (0x503F90): a missing stone is no error.
    virtual WORD CheckItems();                                              // 4
    virtual WORD Slot05();                                                  // 5 0x506380
    // CEnchant_EnchantAvatarItem::vf06 (0x503FB0): asserted, 100.
    virtual int GetSuccessRatio();                                          // 6
    virtual int SumSuccessRatio();                                          // 7 sub_503D30
    // CEnchant_EnchantAvatarItem::vf09 (0x504170): adds or raises the magic option named by
    // m_strText on an avatar item or equipment (no degree test, no log).
    virtual WORD BlessItem(DWORD* pdwFlags);                                // 9
    // CEnchant_EnchantAvatarItem::vf13 (0x503DF0): m_strText = str.
    virtual void SetText(std::string str);                                  // 13
    // CEnchant_EnchantAvatarItem::vf14 (0x503E70): a copy of m_strText.
    virtual std::string GetText();                                          // 14

public:
    std::string m_strText;          // +44
};

C_ASSERT(sizeof(CEnchant_EnchantAvatarItem) == 0x60);

// ---------------------------------------------------------------------------------------------
// Magic parameter codes

class RefMagicOptTables;
class RefObjCommon;

// The magic parameter codes the enchant logs write by their index (sub_5082F0 __stdcall:
// the vector, then sub_508350 fills it with 32 codes). The vector's destructor is sub_5022E0.
struct MagParamCodeList
{
    MagParamCodeList();
    // sub_5082B0 (code in edi, list in esi): the index of the code; asserted and 0 when it is
    // not there.
    BYTE IndexOf(DWORD dwCode);

    std::vector<DWORD> m_vecCode;   // +00
};

// ---------------------------------------------------------------------------------------------
// Provided by later parts

// Provided by GS123: sub_727EF0 (name in eax, tables in ecx, object pushed): level 1 of the
// magic option of the code name applies to the object (RefMagicOpt_CountApplicableParams);
// FALSE for an unknown option.
BOOL MagicOpt_IsApplicableByName(const std::string& strName, RefMagicOptTables* pTables,
                                 const RefObjCommon* pObj);
