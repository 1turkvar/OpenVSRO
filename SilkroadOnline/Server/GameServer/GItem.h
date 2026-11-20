#pragma once

#include <winsock2.h>
#include <windows.h>

#include "ServerCommon/InstanceRecords.h"

class CGItem;

// Out-of-line helpers of the game item (CGItem) around its record (CInstanceItem at +0x34).
// The callers are the enchant / socket code, the COS pets and the storage jobs.

// The record of the item.
inline CInstanceItem* GItem_GetRecord(CGItem* pItem)
{
    return *(CInstanceItem**)((BYTE*)pItem + 0x34);
}

// sub_459C50 (item in eax): the name of the creator.
const char* GItem_GetCreaterName(CGItem* pItem);
// sub_459C70 (item in esi, __stdcall): the OptLevel; with bTotal the binding option sum
// (type 2), byExtra and the value of the magic parameter 'nier' are added (BYTE arithmetic).
BYTE GItem_GetOptLevel(CGItem* pItem, BOOL bTotal, BYTE byExtra);
// sub_459CF0 (item in ecx): the BYTE sum of nOptValue of the binding options of type 2.
BYTE GItem_SumBindingOptionValues2(CGItem* pItem);
// sub_459D30 (item in eax): MagParamNum; above 12 it is logged and asserted (and returned).
BYTE GItem_GetMagParamNum(CGItem* pItem);
// sub_459D60 (item in eax): the item has a database ID (ID64 != 0).
BOOL GItem_HasID64(CGItem* pItem);
// sub_459D80 (item in eax): MaxStack of the reference item (asserts that it is resolved).
int GItem_GetMaxStack(CGItem* pItem);
// sub_471880 (item in eax; CGItemEquip::vf302): ReqLevel i (asserted below 4) of the reference
// item, 0 when its ReqLevelType is negative.
BYTE GItem_GetReqLevel(CGItem* pItem, BYTE byIndex);
// sub_4775A0 (item in ecx; the enchant / bless operations, CGItemExpendable::vf309, the open
// market): the degree of the reference item. ItemClass 0 is 0; an equipment (slot 33) has
// three classes per degree ((ItemClass - 1) / 3 + 1), any other item returns ItemClass.
int GItem_GetDegree(CGItem* pItem);

// Provided by GS21 (item / enchant code).
// sub_4925B0 (type in al, item in ecx): the binding options of the type (sub_8461A0 on the
// record), NULL without one.
CInstanceItem::BindingOptionList* GItem_FindBindingOptions(CGItem* pItem, BYTE byType);
// sub_490550 (out pointer in edi; item, code, three out pointers pushed): the magic parameter
// with the code; *ppParam is the entry (its BYTE at +0x10 is the value). -1 without one.
int GItem_FindMagParam(CGItem* pItem, DWORD dwCode, BYTE* pbyOut, DWORD* pdwOut,
                       const BYTE** ppParam, DWORD* pdwOutEdi);

// sub_47ED60 (TypeID in eax; sub_510980): an item (TypeID1 3, not bionic) with the cash bit
// (bit 0) set.
inline BOOL TypeID_IsCashItem(const WORD* pwTypeID)
{
    WORD wTypeID = *pwTypeID;
    return !(wTypeID & 2) && (wTypeID & 0x1C) == 0xC && (wTypeID & 1);
}
