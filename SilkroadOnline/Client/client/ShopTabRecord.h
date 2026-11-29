#pragma once

// ShopTabRecord.h: SShopTabRecord, the data part of CShopTabData (ShopTabData.h). No RTTI;
// name and member names ours (columns of shoptabdata.txt). Implicit constructor 0x95F030 (no
// caller), destructor inline in ~CShopTabData.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LWString

// SShopTabRecord (0x40)
struct SShopTabRecord
{
    int         nID;            // +00
    LWString    strCodeName;    // +04 STORE_CH_SMITH_TAB1
    int         nGroupID;       // +20 8 / 9 ...: a group number of the tab
    LWString    strNameStrID;   // +24 SN_TAB_WEAPON (text table key)
};

C_ASSERT(sizeof(SShopTabRecord) == 0x40);
