#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LList / LMap
#include "SPMLTableInfo.h"

struct __PML_TAG_BASIC;

// SPMLDocument: a parsed PML markup text (0x18 bytes, no vptr, no RTTI, name ours): the tags in
// text order and the layout counters of its tables. CIFPML builds one (0x64C0B0) and hands it to
// CPMLParser (parser +0x1C) to fill and to CPMLLayer to lay out.
struct SPMLDocument
{
    // 0x9B6B70: give every tag back to its pool (by its type and command kind), then empty the tag
    // list and the table map.
    void ClearTags();
    // 0x9B65A0: the counters of a table, NULL when there is none under the key.
    SPMLTableInfo* FindTable(char chKey);
    // 0x9B6540 (the const instance of the same lookup).
    const SPMLTableInfo* FindTable(char chKey) const;

    LList<__PML_TAG_BASIC*>::Type       m_listTags;    // +0x00 the tags in text order (owned, pooled)
    LMap<char, SPMLTableInfo>::Type     m_mapTables;   // +0x0C the tables by key
};

C_ASSERT(offsetof(SPMLDocument, m_mapTables) == 0x0C);
C_ASSERT(sizeof(SPMLDocument) == 0x18);
