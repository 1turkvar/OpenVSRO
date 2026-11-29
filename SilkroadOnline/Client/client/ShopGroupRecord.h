#pragma once

// ShopGroupRecord.h: SShopGroupRecord, the data part of CShopGroupData (ShopGroupData.h). No
// RTTI; name and member names ours (columns of shopgroupdata.txt). Implicit constructor 0x95EC50
// (no caller), destructor inline in ~CShopGroupData.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LWString

// SShopGroupRecord (0x3C)
struct SShopGroupRecord
{
    int         nID;            // +00
    LWString    strCodeName;    // +04 MALL_CONSUME_GROUP1
    LWString    strNameStrID;   // +20 UIIT_STT_SILKMALL_CONSUMPTION (text table key)
};

C_ASSERT(sizeof(SShopGroupRecord) == 0x3C);
