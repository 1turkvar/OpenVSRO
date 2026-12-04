#pragma once

// SRefCacheEx<K, V>: SRefCache with one more callback (no RTTI, the name is ours): the two 44-byte
// caches of SWorld at +0x23DF / +0x240B (constructors 0xA28F60 / 0xA29080, destructors 0xA28FF0 /
// 0xA29110). SWorld's constructor leaves m_pfnLoad NULL for them and sets m_pfnCreate (+0x28):
// these caches make their values from a template object instead of loading them.

#include "SRefCache.h"

template <class K, class V>
struct SRefCacheEx : public SRefCache<K, V>
{
    // The owner's maker of the value of key (CreateObjectFromTemplate 0xA33530 / 0xA335B0). The
    // argument list is the loader's until those two are ported (F2).
    typedef BOOL (*PFN_CREATE)(void* pOwner, const K& key, V* pValue);

    explicit SRefCacheEx(DWORD nMaxRetained)
        : SRefCache<K, V>(nMaxRetained), m_pfnCreate(NULL)
    {
    }

    PFN_CREATE  m_pfnCreate;    // +0x28
};
