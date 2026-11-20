#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/BSDebug.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"

// The out-of-line helpers of the game server around the item records. The class code of
// CInstanceItem (slots 3 / 5 / 8 / 10 / 11 0x42EFE0 / 0x42EE70 / 0x42E890 / 0x42E230 /
// 0x42E060), CDBRecord (ctor 0x42F8B0, dtor 0x42F720, slot 7 0x42EDE0) and CInstanceObj (ctor
// 0x42F850) is the shared one of ServerCommon. The column setters of the item (0x42FD00 ID64,
// 0x42EC60 RefItemID, 0x42FBE0 OptLevel, 0x42FB80 Variance, 0x42FC10 Data, 0x42FC40
// CreaterName, 0x42EC80 MagParamNum) are CDBRecordT<CInstanceItem>::SetColumn; the checks of
// the item type (0x42FDF0 3-1, 0x42FDA0 3-2, 0x42FE80 3-3) are InstanceItem_IsTypeID.

// sub_42F7E0 (object in edi): the TypeID of the reference object (asserts that it is
// resolved; the original returns it through a pointer).
inline WORD InstanceObj_GetTypeID(const CInstanceObj* pObj)
{
    if (!pObj->m_pRefObj)
        BSAssertFail();
    return pObj->m_pRefObj->GetTypeID();
}

// sub_42ECB0 (index in edi, item in esi): magic parameter nIndex (asserts nIndex < 12 and
// stores anyway); update group 5.
inline void InstanceItem_SetMagParam(CInstanceItem* pItem, unsigned int nIndex,
                                     __int64 nValue)
{
    if (nIndex >= 12)
        BSAssertFail();
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->MagParam[nIndex], nValue, 5);
}

// sub_42F770 (record in esi): a new record of the record's table with the columns copied
// (slot 8); NULL when the table description has no table.
CDBRecord* DBRecord_Clone(CDBRecord* pRecord);
