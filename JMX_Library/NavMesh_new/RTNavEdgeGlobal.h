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
    // Slots 3 .. 6 and 8 are one body for both classes (chunk 58 ports them; the names follow
    // with it): sub_9A7870 (retn 8), sub_9A7810, sub_9A7820 / sub_9A7890 / sub_9C0BD0 (slots 0,
    // 1 and 3 of the NavEdge part +0x10).
    virtual int Slot03(void* pArg, float fArg);                             // 3
    virtual BOOL Slot04();                                                  // 4
    virtual int Slot05();                                                   // 5
    virtual int Slot06();                                                   // 6
    // Slot 7 (CRTNavEdgeInternal 0x9C0A40 chunk 58, CRTNavEdgeGlobal 0x9C0B10 chunk 69): the
    // cells of the edge from their indexes in the owner mesh's cell vector (the owner mesh +04);
    // CRTNavMeshTerrain::LinkEdges calls it for every edge.
    virtual DWORD LinkCells() = 0;                                          // 7
    virtual int Slot08(DWORD dwArg);                                        // 8

public:
    BYTE    m_ab04[0x10];   // +04
    BYTE    m_ab14[0x1C];   // +14 the member slot 1 returns
    BYTE    m_byFlag30;     // +30
};

C_ASSERT(FIELD_OFFSET(CRTNavEdge, m_ab14) == 0x14);
C_ASSERT(FIELD_OFFSET(CRTNavEdge, m_byFlag30) == 0x30);

// The two edge classes add the scalar deleting destructor as slot 9 (the vectors of
// CRTNavMeshTerrain destroy their elements through it, sub_9A2D30 / sub_9A2F30). The
// constructors (chunks 58 / 69) give the rest of the layout.
class CRTNavEdgeInternal : public CRTNavEdge
{
public:
    virtual DWORD LinkCells();                                              // 7 (chunk 58)
    virtual ~CRTNavEdgeInternal() {}                                        // 9 (0x9A78A0)

public:
    WORD    m_wCellA;       // +34 the index of the first cell (LinkCells)
    WORD    m_wCellB;       // +36 the index of the second cell
};

C_ASSERT(sizeof(CRTNavEdgeInternal) == 0x38);

class CRTNavEdgeGlobal : public CRTNavEdge
{
public:
    virtual DWORD LinkCells();                                              // 7 (chunk 69)
    virtual ~CRTNavEdgeGlobal() {}                                          // 9 (0x9A7830)

public:
    BYTE    m_ab34[0x08];   // +34 the cell / region indexes (chunk 69)
};

C_ASSERT(sizeof(CRTNavEdgeGlobal) == 0x3C);
