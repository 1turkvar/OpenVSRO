#pragma once
#include <windows.h>
#include <stddef.h>

// ObjGeneralInfo (RTTI .?AUObjGeneralInfo@@ — a struct; vftable 0x00E0B430, 2 slots: slot 0 Write,
// slot 1 Read). Polymorphic, no base, object extent 0x2C. It carries a packed type word, an embedded
// VC8 narrow string, and two trailing dwords, and serializes through a memory archive.

// The serialization target: a memory archive exposing a write/read cursor pair. Only +0x20/+0x24 are
// used here; the rest of the archive object is its own class (a later batch).
struct SMemArchive
{
    char           reserved_00[0x20];  // +0x00  archive state owned by the archive class
    unsigned char* cursor;             // +0x20  current read/write position
    unsigned char* end;                // +0x24  one past the buffer end
};
C_ASSERT(offsetof(SMemArchive, cursor) == 0x20);
C_ASSERT(offsetof(SMemArchive, end)    == 0x24);

// Embedded VC8 narrow string (std::basic_string<char, ..., allocator_nonthread<char>>), 0x1C bytes.
struct SObjNameString
{
    void* proxy;                       // +0x00
    union
    {
        char  inlineBuf[0x10];         // +0x04  small-string storage (capacity < 0x10)
        char* heapPtr;                 // +0x04  heap buffer pointer    (capacity >= 0x10)
    };
    unsigned size;                     // +0x14
    unsigned capacity;                 // +0x18
};
C_ASSERT(sizeof(SObjNameString)         == 0x1C);
C_ASSERT(offsetof(SObjNameString, size)     == 0x14);
C_ASSERT(offsetof(SObjNameString, capacity) == 0x18);

struct ObjGeneralInfo
{
    // 0xBD47C0: install the vptr, empty the name, set packedType=0x0002FFFF and both trailing dwords to
    // -1. (IDA marks the body dead because callers inline it, but it is the real constructor.)
    ObjGeneralInfo();

    // 0xBD48E0: non-virtual destructor; free the name's heap buffer when large, then reset the string.
    ~ObjGeneralInfo();

    // 0xBD47F0 (vftable slot 0): serialize packedType, the name, and the two dwords into the archive.
    virtual int Write(SMemArchive* archive);

    // 0xBD8B80 (vftable slot 1): deserialize the same fields from the archive.
    virtual int Read(SMemArchive* archive);

    unsigned       packedType;  // +0x04  resource type OR 0x30000 (exact enum unknown)
    SObjNameString name;        // +0x08  embedded name string (0x1C)
    int            fieldA;      // +0x24  trailing dword (ctor = -1)
    int            fieldB;      // +0x28  trailing dword (ctor = -1)
};

C_ASSERT(sizeof(ObjGeneralInfo)              == 0x2C);
C_ASSERT(offsetof(ObjGeneralInfo, packedType) == 0x04);
C_ASSERT(offsetof(ObjGeneralInfo, name)       == 0x08);
C_ASSERT(offsetof(ObjGeneralInfo, fieldA)     == 0x24);
C_ASSERT(offsetof(ObjGeneralInfo, fieldB)     == 0x28);
