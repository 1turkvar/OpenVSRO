#pragma once

#include <winsock2.h>
#include <windows.h>

// RTNavCell.h: the cells of the server's navigation mesh. CRTNavCell (vftable 0xB43750, 9 slots)
// is the base of CRTNavCellTri (vftable 0xB43ED8) and CRTNavCellQuad (vftable 0xB4365C, slots 5
// and 6 inherited). Layout from the CRTNavCellTri ctors (0x9BDD20 copies +04 / +08 of the
// base). Most slots are bodies shared with unrelated classes (identical-code folding); their
// signatures follow the bodies; the real names come with the chunk of the derived classes.

class CRTNavCell
{
public:
    // Obj::GetField_0x2 (0x404050): DWORD +08.
    virtual DWORD GetMember08();                                            // 0
    // sub_9A7330: fld1 (1.0f).
    virtual float Slot01();                                                 // 1
    // ReturnConst_1 (0x455EB0): mov al, 1.
    virtual bool Slot02();                                                  // 2
    // ReturnConst_0_4 (0x537ED0, retn 4): 0.
    virtual int Slot03(int nArg);                                           // 3
    virtual int Slot04(int nArg);                                           // 4
    // CRTNavCell::vf05 (0x9C1450, retn 4): -1. One body for slots 5 and 6.
    virtual int Slot05(int nArg);                                           // 5
    virtual int Slot06(int nArg);                                           // 6
    // ReturnConst_0_2 (0x4C5D50): xor al, al.
    virtual bool Slot07();                                                  // 7
    // CRTNavCell::scalar_deleting_dtor (0x9A73C0, the body of CTrigger's).
    virtual ~CRTNavCell() {}                                                // 8

public:
    DWORD   m_dw04;     // +04
    DWORD   m_dw08;     // +08
};

C_ASSERT(sizeof(CRTNavCell) == 0x0C);

// CRTNavCellQuad (vftable 0xB4365C, 11 slots, 0x78 bytes): a cell of the terrain mesh (the
// cell vector of CRTNavMeshTerrain +0x48; sub_9A3130 destroys the elements through slot 8).
// Slots 3, 4, 8 .. 10 and the members come with the chunk of the class.
class CRTNavCellQuad : public CRTNavCell
{
public:
    virtual ~CRTNavCellQuad() {}                                            // 8 (0x9A2730)

public:
    BYTE    m_ab0C[0x6C];   // +0C the corners, edges and links (chunk of the class)
};

C_ASSERT(sizeof(CRTNavCellQuad) == 0x78);
