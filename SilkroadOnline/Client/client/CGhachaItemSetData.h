#pragma once

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"   // LVector / LWString over the pooled allocator

// CGhachaItemSetData (RTTI .?AVCGhachaItemSetData@@, vftable 0x00DB479C, 1 slot = scalar deleting
// destructor 0x744090). Polymorphic root, no base. Object size 0x40 (the loader allocates 0x40
// before the constructor). The 0x10-byte sub-object at +0x30 is a pooled std::vector of wide strings:
// its element stride is 0x1C and the per-element teardown (0x4E9FC0) is exactly the VC8 std::wstring
// destructor (8-wchar SSO), so the element is LWString. The destroy helper 0x4EAB10 and the reader's
// erase helper 0x54D9C0 collapse into the real ~LVector / clear(); the constructor only sets the
// vector's first/last/end words (it does NOT touch the proxy word at +0x30), which is exactly what the
// VC8 vector default ctor does.
class CStringProcessW;
struct STRING_SEPARATORS_W;

class CGhachaItemSetData
{
public:
    // 0x7444B0: install the vftable, default-construct the string vector, zero the scalar fields.
    CGhachaItemSetData();
    // 0x743930: reset the vftable, then the vector member dtor (was the 0x4EAB10 destroy helper).
    virtual ~CGhachaItemSetData();

    // 0x744BD0 (unported): one gachaitemset.txt row; returns the gacha ID (0: the row is not filed).
    BYTE ReadItemCategoryRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    BYTE   m_state04;    // +0x04  byte state, zeroed by ctor
    BYTE   m_result05;   // +0x05  byte result/category, zeroed by ctor
    // +0x06..+0x07 padding
    DWORD  m_token08;    // +0x08  integer-token value, zeroed by ctor
    WORD   m_word0C;     // +0x0C  zeroed by ctor
    // +0x0E..+0x0F padding
    DWORD  m_dword10;    // +0x10  zeroed by ctor
    DWORD  m_dword14;    // +0x14  zeroed by ctor
    // +0x18..+0x2F  not initialized by the constructor
    BYTE   m_gap18[0x18];
    LVector<LWString>::Type m_vecStrings;  // +0x30  pooled vector of wide strings (stride 0x1C)
};

C_ASSERT(sizeof(LVector<LWString>::Type) == 0x10);
C_ASSERT(sizeof(CGhachaItemSetData) == 0x40);
C_ASSERT(offsetof(CGhachaItemSetData, m_state04)   == 0x04);
C_ASSERT(offsetof(CGhachaItemSetData, m_result05)  == 0x05);
C_ASSERT(offsetof(CGhachaItemSetData, m_token08)   == 0x08);
C_ASSERT(offsetof(CGhachaItemSetData, m_word0C)    == 0x0C);
C_ASSERT(offsetof(CGhachaItemSetData, m_dword10)   == 0x10);
C_ASSERT(offsetof(CGhachaItemSetData, m_dword14)   == 0x14);
C_ASSERT(offsetof(CGhachaItemSetData, m_vecStrings) == 0x30);
