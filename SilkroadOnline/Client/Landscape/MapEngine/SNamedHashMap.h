#pragma once

// SNamedHashMap<V>: a hash map with a flag byte and a name (no RTTI, the name is ours). Two
// instances in SWorld: +0x2644 (destructor 0xA17830, map nodes 64 bytes) and +0x67EA (destructor
// 0xA08CA0, map nodes 16 bytes). SWorld's constructor builds the map (0xA12580 / 0xA16C70: the default
// hash_map constructor, inlined there) and empties the flag and the name. Packed like SWorld (69 bytes).

#include <windows.h>

#include "BSLib/PoolStl.h"   // LHashMap / LString

#pragma pack(push, 1)

template <class V>
struct SNamedHashMap
{
    SNamedHashMap() : m_bFlag(0) {}

    typename LHashMap<DWORD, V>::Type   m_map;      // +0x00
    BYTE                                m_bFlag;    // +0x28
    LString                             m_strName;  // +0x29
};

#pragma pack(pop)
