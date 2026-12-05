#include "CCameraSlid.h"

// 0x004DE880
CCameraSlid::CCameraSlid()
{
    // The compiler installs the vftable; the body zeroes the byte, dword, three x87 floats and the
    // +0x28 byte exactly as the original (which interleaves the vptr store among the float zeroes).
    m_byte04  = 0;
    m_pCamera = NULL;
    m_byte28  = 0;
    m_float18 = 0.0f;
    m_float1C = 0.0f;
    m_float20 = 0.0f;
}

// 0x004DE7C0 (scalar deleting destructor 0x004DE8C0 frees through j__free when flags bit 0 is set)
CCameraSlid::~CCameraSlid()
{
    // Reset the vftable only; no field cleanup and no free in the non-deleting destructor.
}
