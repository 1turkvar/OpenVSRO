#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>

#include "BSLib/ChunkAllocator.h"
#include "GameServer/GItem.h"

struct RefObjItemRange;

// The equipment item (RTTI CGItemEquip, vftable 0xAEA9EC, 326 slots, 0x1E8 bytes; TypeID 3-1,
// pool getter sub_4959F0): the durability and the stats rolled from the reference ranges, the
// variance of the record (5 bits per stat), the plus and the magic parameters.
class CGItemEquip : public CGItem
{
public:
    // CGItemEquip::ctor (0x495A90)
    CGItemEquip() {}
    // sub_495AF0 (deleting 0x49A080 through the vector deleting destructor sub_499B10, GS23)
    virtual ~CGItemEquip() {}

    // CGItemEquip::vf00 (0x495B40)
    virtual void Reset();                                                   // 0
    // CGItemEquip::vf54 (0x497340)
    virtual int CanRepair();                                                // 54
    // CGItemEquip::vf212 (0x495C00)
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);                    // 212
    // CGItemEquip::vf213 (0x495A30)
    virtual void vf213(CGObj** ppObj);                                      // 213
    // CGItemEquip::vf214 (0x495BE0)
    virtual void Release();                                                 // 214
    // CGItemEquip::vf300 (0x495910): the item has magic parameters.
    virtual BOOL vf300();                                                   // 300
    // CGItemEquip::vf301 (0x497510)
    virtual BOOL vf301(WORD* pwResult);                                     // 301
    // CGItemEquip::vf302 (0x497630)
    virtual BOOL vf302(WORD* pwResult);                                     // 302
    // CGItemEquip::vf306 (0x497F20, "CGItemEquip::DoJob")
    virtual WORD vf306(DWORD* pdwResult, int nArg2, int nArg3);             // 306
    // ReturnConst_1_3 (0x5ECFD0)
    virtual BOOL vf314() { return TRUE; }                                   // 314
    // ReturnConst_1_4 (0x677A00)
    virtual BOOL vf315() { return TRUE; }                                   // 315
    // CGItemEquip::vf317 (0x497070): the item may go to equipment slot bySlot of the player.
    virtual WORD vf317(CGObjPC* pPC, BYTE bySlot);                          // 317
    // CGItemEquip::vf318 (0x4972C0)
    virtual BOOL vf318(CGItem* pOther);                                     // 318
    // CGItemEquip::vf323 (0x495960): the reference item belongs to a set.
    virtual BOOL vf323();                                                   // 323
    // CGItemEquip::vf325 (0x498060): the use of an avatar item (TypeID3 14, TypeID4 1).
    virtual void vf325(int nArg1, WORD* pwResult, int nArg3);               // 325

    // sub_495980 (item in esi): the broken flag (never for accessories and slots 277 / 284).
    void SetBroken(BOOL bBroken);
    // sub_495CA0 (byExtra in al): the stats from the reference item and the magic parameters;
    // the durability of the record is cut to the new maximum (not for TypeID3 14).
    void UpdateStats(BYTE byExtra);
    // sub_496D90 (item in eax; CGObjPC slot 312): the durability changed by nDelta, clamped to
    // the maximum; returns the new durability.
    int ChangeDurability(int nDelta);
    // sub_496E60 (__stdcall; sub_4C7AF0): the points of a repair for nGold (into *pnRepair) and
    // the price; *pwResult 1 or the error.
    DWORD CalcRepair(__int64 nGold, int* pnRepair, WORD* pwResult);
    // sub_4973F0 (item in edi; CEnchant slot 10, CEnchant_EnchantAttrStone slot 9): the variance
    // of stat nIndex, then the stats and the UPDATE of the record.
    BOOL SetVariance(unsigned int nIndex, int nValue);

private:
    // sub_495D10 (index in esi): the variance of stat nIndex (5 bits) / 31.
    float GetVariance(unsigned int nIndex);
    // One stat of sub_495D60: L + (U - L) * variance + Inc * the plus.
    float CalcStat(const RefObjItemRange& range, float fInc, float fOptLevel,
                   unsigned int nVariance);
    // sub_495D60 (item in ebx, byExtra in al): the stats of the reference ranges.
    void CalcBaseStats(BYTE byExtra);
    // sub_496A70 (item in esi): the magic parameters on the durability, ER and HR.
    void ApplyMagParams();

public:
    BOOL            m_bBroken;          // +190 durability 0 (stats count as 0)
    int             m_nMaxDurability;   // +194
    float           m_fPD;              // +198
    float           m_fER;              // +19C
    float           m_fPAR;             // +1A0
    float           m_fBR;              // +1A4
    float           m_fMD;              // +1A8
    float           m_fMAR;             // +1AC
    float           m_fPDStr;           // +1B0
    float           m_fMDInt;           // +1B4
    float           m_fPAttackMin;      // +1B8
    float           m_fPAttackMax;      // +1BC
    float           m_fMAttackMin;      // +1C0
    float           m_fMAttackMax;      // +1C4
    float           m_fPAStrMin;        // +1C8
    float           m_fPAStrMax;        // +1CC
    float           m_fMAIntMin;        // +1D0
    float           m_fMAIntMax;        // +1D4
    float           m_fHR;              // +1D8
    float           m_fCHR;             // +1DC
    DWORD           m_dw1E0;            // +1E0 3 after slots 0 / 214, sub_492680 after 212
    DWORD           m_dw1E4;            // +1E4

    // 0xCCEF90 (CChunkAllocatorST ctor sub_499390, exit function sub_499460).
    static CChunkAllocatorST<CGItemEquip> s_Pool;
};

C_ASSERT(FIELD_OFFSET(CGItemEquip, m_bBroken) == 0x190);
C_ASSERT(FIELD_OFFSET(CGItemEquip, m_fPAttackMin) == 0x1B8);
C_ASSERT(FIELD_OFFSET(CGItemEquip, m_fCHR) == 0x1DC);
C_ASSERT(sizeof(CGItemEquip) == 0x1E8);
C_ASSERT(FIELD_OFFSET(CChunkAllocatorST<CGItemEquip>, m_FreeQue) == 0x10);

// sub_496C20 (item in eax; CGItemEquip slot 317, sub_490390): the equipment slot of the item's
// TypeID (-1 asserted for an unknown one).
int GItem_GetEquipSlot(CGItem* pItem);
// sub_4959D0 (player in eax): the player is in a free battle team (+0x21EC 1 .. 5).
BOOL GObjPC_IsInFreeBattleTeam(CGObjPC* pPC);

// ---------------------------------------------------------------------------------------------
// Provided by GS21 (CGItem helpers)

// sub_492680 (item in eax): sub_845BA0 on the record.
int GItem_492680(CGItem* pItem);
// sub_4919E0 (__stdcall): the mastery requirement of the item for the player; FALSE with the
// error in *pwResult.
BOOL GItem_CheckMastery(CGItem* pItem, CGObjPC* pPC, WORD* pwResult);
// sub_4904B0 (index in eax, item in ecx): the magic parameter nIndex of the record (the
// RefMagicOpt row: +4 the code, +0x10 the value) with its ID and value; NULL without one.
const BYTE* GItem_GetMagParamAt(int nIndex, CGItem* pItem, WORD* pwID, int* pnValue,
                                DWORD dwArg);

// ---------------------------------------------------------------------------------------------
// Provided by the player parts (CGObjPC)

// sub_4EB2D0 (player in eax): the trijob requirement (1 .. 3 by slots 262 / 263) of an
// equipment item; 1 or the error.
WORD GObjPC_CheckTrijobEquip(CGObjPC* pPC, BYTE byKind);
// slot 336 (+0x540)
int GObjPC_Slot336(CGObjPC* pPC);

// ---------------------------------------------------------------------------------------------
// The abilities and magic options by the plus of the item (RefAbilityByItemOptLevel /
// RefMagicOptByItemOptLevel) and the item abilities (GItemEquip.cpp).

class CGameReferenceData;
class CGObjChar;

// sub_498020 (result in esi, item in edi; sub_4E3760): the abilities of the plus, then the magic
// options of the plus (only when the first part gives 1).
void GItemEquip_AttachOptLevelBonus(CGItemEquip* pItem, WORD* pwResult);
// NoOp_2 (0x498050, item in ecx; CGAvatarInventoryOP slot 37): the magic options of the plus are
// taken off again.
void GItemEquip_DetachOptLevelBonus(CGItemEquip* pItem, WORD* pwResult);
// sub_498160 (__stdcall): every ability row of the item's RefItemID / OptLevel through sub_498690
// (its magic option code, value and level); 0x1811 on a missing row or option, otherwise 1.
WORD GItemEquip_AttachAbilityByItemOptLevel(CGItemEquip* pItem);
// sub_498370 (item in ecx): the magic options of the RefItemID / OptLevel onto the owner's
// parameter block (+0xA30); 2 for an unknown key, 0x1811 without a record.
WORD GItemEquip_AttachMagicOptByItemOptLevel(CGItemEquip* pItem);
// sub_4984C0 (item in ecx): the same options taken off the owner's parameter block.
WORD GItemEquip_DetachMagicOptByItemOptLevel(CGItemEquip* pItem);
// sub_498610 (item in eax; the inventory, the open market, CGItemExpendable slot 309 ...): an
// avatar item (TypeID 3-1-14) is usable until the end time in its Data; other items always.
BOOL GItem_498610(CGItem* pItem);
// sub_4991B0 (ID out in edi; CBless_AvatarItemWithNPC / CEnchant_EnchantAvatarItem slot 9): the
// index of the magic parameter with the option code dwCode and the ID wID; its ID, high WORD and
// value go out (0 and -1 without one).
int GItem_FindMagParamByCode(WORD* pwID, CGItem* pItem, DWORD dwCode, WORD wID, WORD* pwHigh,
                             DWORD* pdwValue);
// sub_4992E0 (item in ebx, manager in eax; CGPCInventoryOP slot 42, sub_4E3760): the item ability
// handler of nType (1: slot 3; 2: slot 3 for a set item, else nothing; 3: slot 6 for nOp 1, slot
// 7 for nOp 2) with the owner and the item. 2 without a handler.
WORD GItemEquip_ApplyItemAbility(CGItemEquip* pItem, void* pAbilityMgr, int nType, int nOp);

// RemoveParamKeeperItemEntry (0x497830, __stdcall; CGPCInventoryOP slot 42, sub_4E3760): the
// stats of an equipped item into the parameter keeper of the player (+0x1EC); a broken item gives
// 0 (the physical defence excepted). FALSE for an item that is not equipment, has no owner or is
// broken.
BOOL RemoveParamKeeperItemEntry(CGItemEquip* pItem, CGObjPC* pPC);

// sub_498690 (option code in eax, value in edx; CAlchemyMagicOptionOP slot 3, CSetMagicOptionOP
// slot 3, sub_498160): one magic option of the item on the owner's parameter keeper (+0x1EC) and
// parameter block (+0xA30); dwMLevel stands in for a 0 value of "str" / "int", pTarget is the
// source of "rals" and the target of "reis". An unknown code asserts.
void GItemEquip_ApplyMagicOptParam(DWORD dwCode, int nValue, CGItemEquip* pItem, DWORD dwMLevel,
                                   void* pTarget);

// ---------------------------------------------------------------------------------------------
// Provided by the reference data / parameter / ability parts

// sub_6BEDB0 (OptLevel in al, RefItemID in ecx, reference data in edx): the
// RefAbilityByItemOptLevel rows of the key; FALSE for an unknown key.
BOOL GameReferenceData_GetAbilityByItemOptLevel(BYTE byOptLevel, int nRefItemID,
                                                CGameReferenceData* pRef,
                                                std::vector<const BYTE*>* pvecRow);
// sub_6BED10 (OptLevel in al, RefItemID in ecx): the RefMagicOptByItemOptLevel rows (+0x10 the
// magic option ID, +0x14 the value).
BOOL GameReferenceData_GetMagicOptByItemOptLevel(BYTE byOptLevel, int nRefItemID,
                                                 CGameReferenceData* pRef,
                                                 std::vector<const BYTE*>* pvecRow);
// sub_59EA40 (ID in edi) / sub_59EAC0 (block in eax): a magic option on / off the parameter block
// of a character (+0xA30).
void ParamBlock_AttachMagicOpt(BYTE* pBlockA30, WORD wID);
void ParamBlock_DetachMagicOpt(BYTE* pBlockA30, WORD wID);
// sub_4B3510 (ID in edi, keeper in esi): an entry of the parameter keeper (nMode 0, 1 or 2;
// pSource the item or NULL).
void ParamKeeper_SetEntry(int nID, BYTE* pKeeper, int nMode, void* pSource, float fValue);
// sub_4B3830 (ID in ax, keeper in ecx; provided by GS27 as CGParamKeeper::GetBaseModifier): the
// base modifier of the key, 0 without the parameter.
float ParamKeeper_GetBaseModifier(WORD wID, BYTE* pKeeper, void* pKey);
// sub_59DE70 (index in eax, value in edx, source in ecx): the (source, value) pair into the list
// nIndex (24 bytes each, from +0x20) of the parameter block of a character (+0xA30).
void ParamBlock_AddSourceValue(int nIndex, DWORD dwValue, void* pSource, BYTE* pBlockA30);
// sub_4AB370 (character in edx, slot in eax, ecx; provided by GS25): CGStorage slot 42
// (ApplySetItemOptLevel2ThisGroup, sub_4B90D0) on the inventory (+0x1C10) with (pArg, nSlot).
void* GObjChar_GetStorage1Item(CGObjChar* pChar, int nSlot, void* pArg);
// sub_4EF3B0 (player in eax, type out in ecx): the type of the equipment set the player wears;
// FALSE without one.
BOOL GObjPC_GetEquipSetType(CGObjPC* pPC, BYTE* pbyType);
// sub_4AB390 (manager in eax, type in esi): the item ability handler of the type, NULL without
// one; its slots 3 (+0xC, WORD), 6 (+0x18) and 7 (+0x1C) take the owner and the item.
void* ItemAbilityMgr_FindHandler(void* pAbilityMgr, int nType);
WORD ItemAbilityHandler_Slot3(void* pHandler, CGObjPC* pOwner, CGItem* pItem);
void ItemAbilityHandler_Slot6(void* pHandler, CGObjPC* pOwner, CGItem* pItem);
void ItemAbilityHandler_Slot7(void* pHandler, CGObjPC* pOwner, CGItem* pItem);
