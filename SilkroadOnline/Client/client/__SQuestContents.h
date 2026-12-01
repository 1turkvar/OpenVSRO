#pragma once

#include <windows.h>
#include <stddef.h>

// __SQuestContents (RTTI .?AU__SQuestContents@@, a global-scope struct; the leading double underscore
// is part of its name). vftable 0x00DDF1CC, one virtual slot (the scalar deleting destructor). No base.
// sizeof==0x48. It embeds two wide small-string-optimized strings (LWString: wchar_t element, inline
// 8-unit buffer / heap-pointer union, capacity threshold 8) at +0x08 and +0x24, a byte flag, a byte
// entry count, and a raw ordinary-new allocation at +0x44 that is freed through CRT free (not the pool).

// Wide SSO string (std::basic_string<wchar_t, ..., allocator_nonthread<wchar_t>> layout, 0x1C bytes):
// heap-pointer union at +0x04, length at +0x18, capacity at +0x1C; capacity >= 8 selects heap, whose
// deallocation size is (2 * capacity + 2) bytes.
struct SQuestWString
{
    DWORD field_00;                 // +0x00  leading string bookkeeping
    union
    {
        wchar_t inlineBuf[8];       // +0x04  inline buffer (capacity 7), or ...
        wchar_t* heap;              // +0x04  ... heap pointer when capacity >= 8
    };
    DWORD length;                   // +0x14
    DWORD capacity;                 // +0x18
};
C_ASSERT(sizeof(SQuestWString) == 0x1C);
C_ASSERT(offsetof(SQuestWString, length)   == 0x14);
C_ASSERT(offsetof(SQuestWString, capacity) == 0x18);

struct __SQuestContents
{
public:
    // 0x008B7550: install the vftable, set both strings to empty inline state, null the buffer, call
    // Clear, then set the flag to 1.
    __SQuestContents();
    // 0x008B75D0 (scalar deleting destructor 0x008B7760): Clear, then free each large string's heap
    // (second string first), resetting each to empty inline state.
    virtual ~__SQuestContents();

    // 0x008B6E90: flag=0, assign empty to the first string, entry count=0, CRT-free the buffer if set.
    // The second string is deliberately left untouched (a proven reset asymmetry, preserved).
    void Clear();

public:
    BYTE          m_flag04;         // +0x04  byte state: Clear sets 0, ctor sets 1 afterwards
    BYTE          m_pad05[3];       // +0x05  alignment padding
    SQuestWString m_text1;          // +0x08  first wide string  (ends at +0x23)
    SQuestWString m_text2;          // +0x24  second wide string (ends at +0x3F)
    BYTE          m_entryCount40;   // +0x40  unsigned buffer entry count
    BYTE          m_pad41[3];       // +0x41  alignment padding
    void*         m_buffer44;       // +0x44  raw ordinary-new allocation, freed through CRT free
};

C_ASSERT(sizeof(__SQuestContents) == 0x48);
C_ASSERT(offsetof(__SQuestContents, m_flag04)       == 0x04);
C_ASSERT(offsetof(__SQuestContents, m_text1)        == 0x08);
C_ASSERT(offsetof(__SQuestContents, m_text2)        == 0x24);
C_ASSERT(offsetof(__SQuestContents, m_entryCount40) == 0x40);
C_ASSERT(offsetof(__SQuestContents, m_buffer44)     == 0x44);
