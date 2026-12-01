#pragma once

#include <windows.h>
#include <stddef.h>

// CDDJFile (RTTI .?AVCDDJFile@@, vftable 0x00E08904). Root class, no base. One virtual slot (the
// scalar deleting destructor). It embeds a narrow small-string-optimized string at +0x04 (the project
// LString convention: char element, inline buffer / heap-pointer union, capacity threshold 0x10) and
// holds two nullable pointers to foreign polymorphic objects at +0x48/+0x4C that it releases through
// their vtable slot 2 (byte offset +8), COM-Release style. The exact whole-object size is not proven
// (the highest write is a DWORD at +0x4C, so the extent is at least 0x50), so sizeof is NOT asserted.

// Narrow SSO string (std::basic_string<char, ..., allocator_nonthread<char>> layout, 0x1C bytes):
// heap-pointer union at +0x04, length at +0x18, capacity at +0x1C; capacity >= 0x10 selects heap.
struct SDDJNarrowString
{
    DWORD field_00;                 // +0x00  leading string bookkeeping
    union
    {
        char  inlineBuf[0x10];      // +0x04  inline buffer (capacity 15), or ...
        char* heap;                 // +0x04  ... heap pointer when capacity >= 0x10
    };
    DWORD length;                   // +0x14
    DWORD capacity;                 // +0x18
};
C_ASSERT(sizeof(SDDJNarrowString) == 0x1C);
C_ASSERT(offsetof(SDDJNarrowString, length)   == 0x14);
C_ASSERT(offsetof(SDDJNarrowString, capacity) == 0x18);

// Foreign polymorphic object released by the destructor through vtable slot 2 (byte offset +8), with
// the object pointer passed as the single argument. Its real interface type is unresolved (G86).
struct SDDJReleasable
{
    void** vtbl;                    // +0x00  slot 2 (vtbl[2]) is Release(this)
};

class CDDJFile
{
public:
    // 0x00B8C8E0: default construct - empty string, config zeros, format 'DXT1', then InitializeResourceState.
    CDDJFile();
    // 0x00B8C990: two-config construct - stores configSecond at +0x20, configFirst at +0x24.
    CDDJFile(int configFirst, int configSecond);
    // 0x00B8EAD0 (scalar deleting destructor 0x00B8C970): release both foreign objects, free the heap
    // string if large, and reset the string to empty.
    virtual ~CDDJFile();

    // 0x00B8D600: zero the two releasable pointers and +0x44; returns 0.
    int InitializeResourceState();

public:
    SDDJNarrowString m_name;        // +0x04  (ends at +0x1F)
    DWORD m_config20;               // +0x20  second ctor argument (default 0)
    DWORD m_config24;               // +0x24  first ctor argument (default 0)
    DWORD m_dw28;                   // +0x28  ctor sets 0
    DWORD m_dw2C;                   // +0x2C  ctor sets 0
    DWORD m_dw30;                   // +0x30  ctor sets 0
    DWORD m_dw34;                   // +0x34  ctor sets 1
    DWORD m_format;                 // +0x38  ctor sets 0x31545844 ('DXT1')
    DWORD m_dw3C;                   // +0x3C  ctor sets 3
    DWORD m_dw40;                   // +0x40  ctor sets 4
    DWORD m_dw44;                   // +0x44  InitializeResourceState sets 0
    SDDJReleasable* m_pResource48;  // +0x48  released via vtbl[2] then nulled
    SDDJReleasable* m_pResource4C;  // +0x4C  released via vtbl[2] then nulled
};

C_ASSERT(offsetof(CDDJFile, m_name)        == 0x04);
C_ASSERT(offsetof(CDDJFile, m_config20)    == 0x20);
C_ASSERT(offsetof(CDDJFile, m_config24)    == 0x24);
C_ASSERT(offsetof(CDDJFile, m_dw34)        == 0x34);
C_ASSERT(offsetof(CDDJFile, m_format)      == 0x38);
C_ASSERT(offsetof(CDDJFile, m_dw40)        == 0x40);
C_ASSERT(offsetof(CDDJFile, m_dw44)        == 0x44);
C_ASSERT(offsetof(CDDJFile, m_pResource48) == 0x48);
C_ASSERT(offsetof(CDDJFile, m_pResource4C) == 0x4C);
