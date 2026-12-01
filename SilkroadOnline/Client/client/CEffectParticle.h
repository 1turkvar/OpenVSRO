#pragma once

#include <windows.h>
#include <stddef.h>

// CEffectParticle (RTTI .?AVCEffectParticle@@, primary vftable 0xE0E6F0 with one slot - the scalar
// deleting destructor). Root class, no base. It carries a 4x4 transform, an inline VC8 narrow-string
// name, a referenced foreign object at +0x54, and several scalar state words. Proven extent 0xD0; the
// exact allocation size is unproven. Field names for unestablished words are offset-based.

// Inline VC8 std::string<char> representation (small-string buffer union + length + capacity).
struct SEffectString
{
    union
    {
        char  buf[16];           // +0x00 small-string buffer
        char* ptr;               // +0x00 heap pointer when capacity >= 16
    };
    unsigned int len;            // +0x10
    unsigned int cap;            // +0x14
};
C_ASSERT(sizeof(SEffectString) == 0x18);

class CEffectParticle
{
public:
    CEffectParticle();                           // 0x0C815B0
    virtual ~CEffectParticle();                  // 0x0C81530 (scalar deleting dtor 0x0C81650 = vftable slot 0)

    // vptr occupies +0x00.
    int            m_field04;        // +0x04
    unsigned char  m_flag08;         // +0x08
    unsigned char  gap_09[3];        // +0x09
    float          m_transform[16];  // +0x0C - 4x4 matrix, constructed to identity
    unsigned char  m_flag4C;         // +0x4C
    unsigned char  gap_4D[3];        // +0x4D
    int            m_field50;        // +0x50
    void*          m_field54;        // +0x54 - referenced foreign object (released in the destructor)
    int            gap_58;           // +0x58
    int            m_field5C;        // +0x5C
    int            gap_60;           // +0x60
    SEffectString  m_name;           // +0x64 - inline narrow-string name (ends +0x7C)
    unsigned char  gap_7C[0x30];     // +0x7C
    int            m_fieldAC;        // +0xAC
    int            m_fieldB0;        // +0xB0
    int            m_fieldB4;        // +0xB4
    int            m_fieldB8;        // +0xB8
    int            m_fieldBC;        // +0xBC
    int            gap_C0;           // +0xC0
    int            m_fieldC4;        // +0xC4
    int            m_fieldC8;        // +0xC8
    int            m_fieldCC;        // +0xCC
};

C_ASSERT(offsetof(CEffectParticle, m_transform) == 0x0C);
C_ASSERT(offsetof(CEffectParticle, m_field54)   == 0x54);
C_ASSERT(offsetof(CEffectParticle, m_field5C)   == 0x5C);
C_ASSERT(offsetof(CEffectParticle, m_name)      == 0x64);
C_ASSERT(offsetof(CEffectParticle, m_name.len)  == 0x74);
C_ASSERT(offsetof(CEffectParticle, m_name.cap)  == 0x78);
C_ASSERT(offsetof(CEffectParticle, m_fieldAC)   == 0xAC);
C_ASSERT(offsetof(CEffectParticle, m_fieldCC)   == 0xCC);
C_ASSERT(sizeof(CEffectParticle) == 0xD0);
