#pragma once

#include <winsock2.h>
#include <windows.h>
#include <sqltypes.h>
#include <string>

class CInstanceItem;
class CInstancePC;
class CGameReferenceData;

// GObjPCRecord.cpp: helpers of the player part (0x4F8E90 .. 0x4F9980) on the records of a
// player and on the item records it handles. The plain column setters of CInstancePC there
// (sub_4F92F0 RemainStatPoint, sub_4F95A0 PKPenaltyPoint, sub_4F95D0 DailyPK, sub_4F9600
// ExpOffset, sub_4F9640 / sub_4F9690 / sub_4F96E0 DiedPosZ / Y / X, sub_4F9730 / sub_4F9780 /
// sub_4F97D0 TelPosZ / Y / X, sub_4F9920 LatestRegion, sub_4F9950 WorldID) are
// CDBRecordT<CInstancePC>::SetColumn.

// The magic option block of an item operation (0x78 bytes, a local of sub_4ED910): a mask of
// the set fields (GS36: bit 0 the variance, 1 the magic parameters, 2 the plus, 3 the data),
// then the values and the 12 magic parameters.
struct ITEM_OPTION_BLOCK
{
    DWORD       dwFlags;            // +00
    BYTE        byOptLevel;         // +04
    __int64     nVariance;          // +08
    DWORD       dwData;             // +10
    BYTE        byMagParamNum;      // +14
    __int64     anMagParam[12];     // +18
};

C_ASSERT(FIELD_OFFSET(ITEM_OPTION_BLOCK, nVariance) == 0x08);
C_ASSERT(FIELD_OFFSET(ITEM_OPTION_BLOCK, dwData) == 0x10);
C_ASSERT(FIELD_OFFSET(ITEM_OPTION_BLOCK, byMagParamNum) == 0x14);
C_ASSERT(FIELD_OFFSET(ITEM_OPTION_BLOCK, anMagParam) == 0x18);
C_ASSERT(sizeof(ITEM_OPTION_BLOCK) == 0x78);

// sub_4F8E90 (block in eax; sub_4ED910): every field 0 (the mask is set field by field and
// cleared at the end).
void ItemOptionBlock_Reset(ITEM_OPTION_BLOCK* pBlock);

// sub_4F8FF0 (destination in esi, source pushed; sub_4E73D0): the reference object, then the
// columns of the source through the setters of the destination (ID64, RefItemID and Serial64
// without dirty bits; the magic parameters up to the source's count).
void InstanceItem_CopyColumns(CInstanceItem* pDest, const CInstanceItem* pSrc);

// sub_4F9380 (__fastcall, reference data in edx; sub_4E13B0): the ID of the quest with the
// code name, 0 when there is none.
DWORD GameRefData_FindQuestID(CGameReferenceData* pRef, const std::string* pstrCodeName);

// sub_4F9820 (unit in ebx, stamp pushed; CGObjPC::vf391, sub_4E4410, sub_4EB860, sub_519D40,
// sub_5E1B10): Timestamp_GetSpan from the stamp to the local time now.
LONG Timestamp_GetSpanToNow(int nUnit, const TIMESTAMP_STRUCT* pFrom);

// sub_4F9850 (position in edi, record in esi; CGObjPC::vf222, vf235, vf299, sub_4DF050,
// sub_4E0410): the PosX / PosY / PosZ columns (group 5). The original leaves Z in st0.
void InstancePC_SetPosition(CInstancePC* pRecord, const float* pPos);
