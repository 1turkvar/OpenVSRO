#pragma once

// SRefCache<K, V>: the reference-counted resource cache of SWorld (Landscape\MapEngine\Map.cpp; no
// RTTI, the name is ours). Five instances sit in SWorld at +0x238F .. +0x2437 (constructors
// 0xA28990 / 0xA28AB0 / 0xA28BD0, destructors 0xA28A20 / 0xA28B40 / 0xA28C60); the two 44-byte
// ones (SRefCacheEx) add one callback.
//
// A key maps to {reference count, value, position in the retired list}. Acquire (0xA1A3B0 for the
// string-keyed cache) loads a missing value through m_pfnLoad(m_pOwner, key, &value) and counts the
// reference; Release (0xA15040 ...) drops it: with m_nMaxRetained 0 the value is released at once
// (m_pfnRelease(m_pOwner, value)), else the key goes to the back of m_listRetired and the oldest
// retired keys are released while the list holds m_nMaxRetained or more. Evict (0xA151B0 ...)
// releases every retired key, Clear (0xA19ED0 ...) every key.
//
// Layout from the constructors (the list head 12-byte node, the tree head with its nil flag) and
// the users: the map value is 16 bytes {count, value, list iterator} (tree node 36 bytes for a
// 4-byte key, 60 for an LString key).

#include <windows.h>

#include "BSLib/PoolStl.h"   // LList / LMap

template <class K, class V>
struct SRefCache
{
    // The owner's loader: TRUE and *pValue set when the value of key could be made.
    typedef BOOL (*PFN_LOAD)(void* pOwner, const K& key, V* pValue);
    // The owner's release of a value the cache drops.
    typedef void (*PFN_RELEASE)(void* pOwner, V value);

    typedef typename LList<K>::Type RetiredList;

    // The map value: the reference count, the value and (while the count is 0) the key's place in
    // m_listRetired.
    struct SEntry
    {
        int                             nRefCount;      // +0x00
        V                               value;          // +0x04
        typename RetiredList::iterator  itRetired;      // +0x08
    };

    // 0xA28990 / 0xA28AB0 / 0xA28BD0 (one per instantiation): empty containers, no owner or
    // callbacks; nMaxRetained 0 keeps nothing retired.
    explicit SRefCache(DWORD nMaxRetained)
        : m_pOwner(NULL), m_pfnLoad(NULL), m_pfnRelease(NULL), m_nMaxRetained(nMaxRetained)
    {
    }

    // 0xA14FE0 (the region cache's copy; FindActiveCachedValue): the value of key while it is
    // referenced, else none. No reference is taken.
    V FindActive(const K& key)
    {
        typename LMap<K, SEntry>::Type::iterator it = m_map.find(key);
        if ( it == m_map.end() || it->second.nRefCount == 0 )
            return V();
        return it->second.value;
    }

    RetiredList                     m_listRetired;      // +0x00 released keys, oldest first
    typename LMap<K, SEntry>::Type  m_map;              // +0x0C key -> entry
    void*                           m_pOwner;           // +0x18 the first argument of the callbacks
    PFN_LOAD                        m_pfnLoad;          // +0x1C
    PFN_RELEASE                     m_pfnRelease;       // +0x20
    DWORD                           m_nMaxRetained;     // +0x24
};
