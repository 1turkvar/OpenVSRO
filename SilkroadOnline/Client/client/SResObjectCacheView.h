#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

#include "BSLib/PoolStl.h"   // LString

// SResObjectCacheView: the CResObject fields CResourceMgr uses (CResObject is unported; its pools hold
// CResChar 0x330, CResObjSimple 0x314 and CResAttachable 0x330 elements). Retire this view when
// CResObject ports: the three fields become its members.
//   +0x010 the object kind word (CreateCompoundFromResource builds the compound type 0x30000 | it)
//   +0x254 the cache reference count (AcquireResObject 0xBE7C50 adds one, ReleaseResObjectRef drops one)
//   +0x258 the cache key: the resource file name the object was loaded from
struct SResObjectCacheView
{
    BYTE    abCResObject00[0x10]; // +0x000 CResObject (IResObject vptr and its own fields)
    WORD    wObjectKind;          // +0x010
    BYTE    abCResObject12[0x242];// +0x012
    int     nCacheRefCount;       // +0x254
    LString strCacheKey;          // +0x258
};
C_ASSERT(offsetof(SResObjectCacheView, wObjectKind)    == 0x010);
C_ASSERT(offsetof(SResObjectCacheView, nCacheRefCount) == 0x254);
C_ASSERT(offsetof(SResObjectCacheView, strCacheKey)    == 0x258);
