#pragma once

#include <winsock2.h>
#include <windows.h>

// RTNavEdge.h: the navigation mesh edges of the server's navmesh (CRTNavEdgeGlobal vftable
// 0xB43724 and CRTNavEdgeInternal, 10 slots each). Slots 0 .. 2 are one body for both classes
// (identical-code folding) and are declared here on a common base; slots 3 .. 9 (the scalar
// deleting destructor is slot 9) come with a later chunk, which completes the class in vtable
// order.

class CRTNavEdge
{
public:
    // Obj::GetField_0x30 (0x9A76C0): BYTE +0x30 (mov al; the upper bits of eax are not set).
    virtual BYTE GetFlag30();                                               // 0
    // Obj::FieldPtr_0x14 (0x9A7850): the address of the member +0x14.
    virtual void* GetMember14();                                            // 1
    // Obj::SetField_0x30 (0x9A7860): BYTE +0x30; returns the value (mov al; upper bits not set).
    virtual BYTE SetFlag30(BYTE byValue);                                   // 2

public:
    BYTE    m_ab04[0x10];   // +04
    BYTE    m_ab14[0x1C];   // +14 the member slot 1 returns
    BYTE    m_byFlag30;     // +30
};

C_ASSERT(FIELD_OFFSET(CRTNavEdge, m_ab14) == 0x14);
C_ASSERT(FIELD_OFFSET(CRTNavEdge, m_byFlag30) == 0x30);
