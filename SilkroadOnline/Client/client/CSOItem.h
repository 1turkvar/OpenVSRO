#pragma once

#include <windows.h>    // BYTE, DWORD, C_ASSERT
#include <stddef.h>     // offsetof

// CSOItem (RTTI .?AVCSOItem@@, base CSObject 0x8BA310 -> CObj; 0x1D0 bytes): one item instance of the
// client (an equipment / inventory / avatar / COS slot). The class itself is unported: its ctor
// (0x8BEF90), dtor (0x8BEDD0), scalar deleting dtor (0x5D2CB0, vtable slot 2) and packet reader
// (0x8BE4F0) are reached through typed externs by the users (CCOSDataMgr, CICPlayer). Here it is a
// sized record so the layouts that embed it (SCOSInfo, CICPlayer's equipment array) are exact; only
// the fields the inlined getters of the ported users read are named.
struct CSOItem
{
    BYTE  reserved_000[0x28];   // +0x000 vptr (CObj) and the unrecovered head
    BYTE  byShopItem;           // +0x028 1: built for a shop window (CShopItemData::InitializeItem)
    BYTE  reserved_029[0x0B];   // +0x029
    DWORD dwRefItemId;          // +0x034 ref object id of the item (inlined getter 0x8BA470,
                                //        setter 0x8BA4C0)
    BYTE  reserved_038[0x54];   // +0x038
    BYTE  byOptLevel;           // +0x08C plus value of the item (inlined getter 0x8BA570, setter
                                //        0x8BA4E0)
    BYTE  reserved_08D[0x0F];   // +0x08D
    DWORD dwMaxStack;           // +0x09C the item record's +0x1C0 column (inlined setter 0x8BA490)
    BYTE  reserved_0A0[0x130];  // +0x0A0 .. +0x1CF
};
C_ASSERT(offsetof(CSOItem, byShopItem)  == 0x028);
C_ASSERT(offsetof(CSOItem, dwRefItemId) == 0x034);
C_ASSERT(offsetof(CSOItem, byOptLevel)  == 0x08C);
C_ASSERT(offsetof(CSOItem, dwMaxStack)  == 0x09C);
C_ASSERT(sizeof(CSOItem) == 0x1D0);
