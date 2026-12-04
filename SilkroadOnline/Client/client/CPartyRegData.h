#pragma once

// CPartyRegData.h: CPartyRegData, one party-recruit registration record. Pool-allocated
// (CMemPool<...,CPartyRegData,100,1>, pool vftable 0xDE115C) and managed by CPartyRegDataMgr.
// Holds a map of sub-entries keyed by DWORD. No base class. This file holds only the lifetime
// methods (ctor 0x97E350, dtor 0x97E210, scalar deleting dtor 0x97E390); the inserter/reader that
// pins the entry field names lives on CPartyRegDataMgr (another obj). One class per file.

#include <windows.h>                // C_ASSERT, FIELD_OFFSET, DWORD, BYTE
#include <string.h>                 // memset

#include "BSLib/PoolStl.h"          // LWString, LMap<K,V>::Type

// SPartyRegEntry (0x48): the map value_type's value part. No RTTI; struct name and member names are
// ours and UNPROVEN -- the three lifetime methods only prove sizes and the two string offsets (the
// teardown TreeEraseSubtree 0x97C620 destroys exactly two wide SSO strings at value-rel 0x10 and
// 0x2C, and leaves the first 0x10 bytes untouched). Field names (title/leader) are provisional; pin
// them from the CPartyRegDataMgr inserter site.
struct SPartyRegEntry
{
    // 0x97C3B0: zero the first 14 bytes of raw10 (the last two stay) and clear both strings.
    void Reset()
    {
        memset(raw10, 0, 14);
        strTitle.clear();
        strLeader.clear();
    }

    BYTE     raw10[0x10];       // +00  trivial data, no dtor; field names unknown
    LWString strTitle;          // +10  wide SSO string (node-rel 0x20); name provisional
    LWString strLeader;         // +2C  wide SSO string (node-rel 0x3C); name provisional
};

C_ASSERT(sizeof(SPartyRegEntry) == 0x48);
C_ASSERT(FIELD_OFFSET(SPartyRegEntry, strTitle) == 0x10);
C_ASSERT(FIELD_OFFSET(SPartyRegEntry, strLeader) == 0x2C);
// The RB-tree node is 0x5C: 0x0C control block + value_type pair + _Color/_Isnil at 0x58/0x59. The
// pair is const DWORD key @0 + SPartyRegEntry @4, so the two strings land at node 0x20 and 0x3C.
C_ASSERT(sizeof(std::pair<const DWORD, SPartyRegEntry>) == 0x4C);

// CPartyRegData (vftable 0xDE1168, 1 slot: scalar deleting dtor 0x97E390), size 0x14. No base class.
class CPartyRegData
{
public:
    // Sub-entries of this registration keyed by DWORD. The tree head node and all data nodes are
    // pool-allocated through the container allocator; the map's own ctor/dtor handle them.
    typedef LMap<DWORD, SPartyRegEntry>::Type EntryMap;

    // 0x97E350
    CPartyRegData();
    // 0x97E210 (scalar deleting dtor 0x97E390, vtable slot 0)
    virtual ~CPartyRegData();                                           // slot 0

public:
    // +04: written 0 by the ctor, never read by these methods. Semantic name unknown.
    DWORD    m_dwReserved04;    // +04
    EntryMap m_mapEntries;      // +08 (0x0C)
};

C_ASSERT(FIELD_OFFSET(CPartyRegData, m_dwReserved04) == 0x04);
C_ASSERT(FIELD_OFFSET(CPartyRegData, m_mapEntries) == 0x08);
C_ASSERT(sizeof(CPartyRegData) == 0x14);
