#pragma once

#include <windows.h>
#include <stddef.h>

struct SGFXCamera;

// CCameraSlid (RTTI .?AVCCameraSlid@@, vftable 0x00D8193C). Root class, no base. One virtual slot
// (the scalar deleting destructor). Only the lifecycle members are in this batch (G85); the complete
// object size is not proven (the highest write is one byte at +0x28, so the extent is at least 0x29),
// so sizeof is NOT asserted and the fields past +0x20 are left as a trailing reserved region.
class CCameraSlid
{
public:
    // 0x004DE880: install the vftable and zero the lifecycle fields (three floats via x87 fldz).
    CCameraSlid();
    // 0x004DE7C0: reset the vftable only (no field cleanup, no free).
    virtual ~CCameraSlid();

public:
    BYTE  m_byte04;             // +0x04  byte state, ctor sets 0
    BYTE  m_pad05[3];           // +0x05  untouched by the lifecycle bodies
    SGFXCamera* m_pCamera;      // +0x08  the camera it moves (CGInterface::OnCreate: the game camera); ctor sets 0
    BYTE  m_pad0C[0x0C];        // +0x0C  untouched by the lifecycle bodies
    float m_float18;            // +0x18  ctor sets 0.0
    float m_float1C;            // +0x1C  ctor sets 0.0
    float m_float20;            // +0x20  ctor sets 0.0
    BYTE  m_pad24[4];           // +0x24  untouched by the lifecycle bodies
    BYTE  m_byte28;             // +0x28  byte state, ctor sets 0 (proves the object reaches +0x29)
};

C_ASSERT(offsetof(CCameraSlid, m_byte04)  == 0x04);
C_ASSERT(offsetof(CCameraSlid, m_pCamera) == 0x08);
C_ASSERT(offsetof(CCameraSlid, m_float18) == 0x18);
C_ASSERT(offsetof(CCameraSlid, m_float1C) == 0x1C);
C_ASSERT(offsetof(CCameraSlid, m_float20) == 0x20);
C_ASSERT(offsetof(CCameraSlid, m_byte28)  == 0x28);
