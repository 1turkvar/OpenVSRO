#pragma once

#include <windows.h>
#include <stddef.h>

// CRTMod (RTTI .?AVCRTMod@@, vftable 0x00E0DA84, 15 slots). Root class, no base. A render/animation
// modifier base: it holds five configuration words, a -1 sentinel, an embedded VC8 narrow-string name,
// a float threshold, and a context back-pointer; its only live behaviour is construction/destruction,
// the virtual Initialize (slot 1) that stores five parameters, and the non-virtual MeetsContextThreshold
// float test. Slots 2..14 are empty reserved virtuals (each a bare `retn 4`). Object ends at +0x3C
// (the float), so 0x40 is the layout size.

// VC8 narrow std::string representation (small-string optimized): an inline 16-byte buffer that becomes
// a heap pointer once capacity reaches 16, followed by length and capacity. Same shape the CRT uses.
struct SVc8NarrowString
{
    union
    {
        char inlineBuf[16];   // +0x00 inline storage while capacity < 16
        char* heapPtr;        // +0x00 heap buffer once capacity >= 16
    };
    unsigned length;          // +0x10
    unsigned capacity;        // +0x14
};
C_ASSERT(sizeof(SVc8NarrowString) == 0x18);
C_ASSERT(offsetof(SVc8NarrowString, length)   == 0x10);
C_ASSERT(offsetof(SVc8NarrowString, capacity) == 0x14);

// The context object CRTMod points to (via m_context08) is a foreign, unported class; only its float at
// +0x7C is read, by MeetsContextThreshold. Model just that field so the access is named, not raw offset.
struct SRTModContext
{
    BYTE  _reserved[0x7C];   // +0x00 unknown foreign state
    float compareValue;      // +0x7C the float compared against m_threshold
};
C_ASSERT(offsetof(SRTModContext, compareValue) == 0x7C);

class CRTMod
{
public:
    CRTMod();                                   // 0xC455B0
    // 0xC456C0 (real dtor; vslot 0 is the scalar deleting destructor 0xC45850 that calls this then frees).
    virtual ~CRTMod();
    // 0xC43750 (vslot 1): store five configuration parameters and return 1. `retn 14h`.
    virtual int Initialize(int param0C, int context08, int param10, int param04, int param14);

    // slots 2..14: thirteen empty reserved virtuals, each a bare `retn 4` (one argument discarded).
    virtual void Reserved02(int); virtual void Reserved03(int); virtual void Reserved04(int);
    virtual void Reserved05(int); virtual void Reserved06(int); virtual void Reserved07(int);
    virtual void Reserved08(int); virtual void Reserved09(int); virtual void Reserved10(int);
    virtual void Reserved11(int); virtual void Reserved12(int); virtual void Reserved13(int);
    virtual void Reserved14(int);

    // 0xC43780 (non-virtual): true when m_threshold >= the float at context+0x7C.
    BOOL MeetsContextThreshold();

public:
    DWORD            m_field04;      // +0x04  ctor 0, Initialize param04
    DWORD            m_context08;    // +0x08  ctor 0, Initialize context08; read by MeetsContextThreshold
    DWORD            m_field0C;      // +0x0C  ctor 0, Initialize param0C
    DWORD            m_field10;      // +0x10  ctor 0, Initialize param10
    DWORD            m_field14;      // +0x14  ctor 0, Initialize param14
    DWORD            m_field18;      // +0x18  ctor 0xFFFFFFFF
    DWORD            m_gap1C;        // +0x1C  untouched by the shown bodies
    SVc8NarrowString m_name;         // +0x20  name string (buf/len/cap); ctor sets empty, cap 15
    DWORD            m_field38;      // +0x38  ctor 0
    float            m_threshold;    // +0x3C  ctor 0.5
};

C_ASSERT(offsetof(CRTMod, m_field04)   == 0x04);
C_ASSERT(offsetof(CRTMod, m_context08) == 0x08);
C_ASSERT(offsetof(CRTMod, m_field0C)   == 0x0C);
C_ASSERT(offsetof(CRTMod, m_field10)   == 0x10);
C_ASSERT(offsetof(CRTMod, m_field14)   == 0x14);
C_ASSERT(offsetof(CRTMod, m_field18)   == 0x18);
C_ASSERT(offsetof(CRTMod, m_name)      == 0x20);
C_ASSERT(offsetof(CRTMod, m_field38)   == 0x38);
C_ASSERT(offsetof(CRTMod, m_threshold) == 0x3C);
C_ASSERT(sizeof(CRTMod) == 0x40);
