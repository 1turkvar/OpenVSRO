#pragma once

#include <winsock2.h>
#include <windows.h>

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
