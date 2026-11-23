#pragma once

#include <winsock2.h>
#include <windows.h>

#include "EngineCommon/EngineMath.h"
#include "NavMesh_new/RTNavEdge.h"              // CRTNavCell

struct NavPlace;            // NavMesh_new/RegionID.h

// RTNavCellTri.h: the triangle cell of the object and dungeon meshes (CRTNavCellTri, vftable
// 0xB43ED8 of 10 slots, 0x8C bytes; JMX_Library\NavMesh_new\RTNavCellTri.cpp). The corners are
// pointers into the vertex array of the mesh; the triangle (normal and plane), the plane of the
// corners and the slope are computed on first use and cached (the flags +88 .. +8A).
// Constructors: 0x9BF6F0 (default), 0x9BDD20 (the compiler's copy constructor, source in edi;
// the triangle is copied by NavTriangle's implicit copy 0x9BDE30). Destructor 0x9C0180 (empty;
// slot 8 is the scalar deleting destructor 0x9BF510).

class CRTNavCellTri : public CRTNavCell
{
public:
    // 0x9BF6F0 (__stdcall): the corners, +18 / +1C, +24 .. +30, the slope and the flags cleared
    // (+20 and the triangle / plane stay as they are).
    CRTNavCellTri();
    virtual ~CRTNavCellTri();                                               // 8 (0x9C0180)

    // CRTNavCellTri::vf01 (0x9C03E0): 1 - acos(the y of the plane normal) / 1.57, clamped to
    // 0 .. 1 (once; flag +8A).
    virtual float GetSlope();                                               // 1
    // ReturnConst_0_2 (0x4C5D50, shared body): al 0.
    virtual bool Slot02() { return false; }                                 // 2
    // CRTNavCellTri::vf04 (0x9C04C0, retn 4): the triangle normal rotated by the matrix of the
    // mesh object of the place (the dungeon block's m_matWorld when the region of the place is
    // a dungeon, else the object instance's m_matWorld); the result is a function static
    // (0xD6CB38).
    virtual Vector3* GetWorldNormal(const NavPlace* pPlace);                // 4
    // CRTNavCellTri::vf05 (0x9C05F0, retn 4; this unused): the cell of the place (+00).
    virtual DWORD GetPlaceCell(const NavPlace* pPlace);                     // 5
    // CRTNavCellTri::vf06 (0x9C0600, retn 4; this unused): the cell index of the place in the
    // dungeon mesh of its block (_SDunBlock +0xEC; CRTNavMeshDungeon::FindCellIndex).
    virtual DWORD GetDungeonCellIndex(const NavPlace* pPlace);              // 6
    // ReturnConst_1 (0x455EB0, shared body): al 1.
    virtual bool Slot07() { return true; }                                  // 7
    // CRTNavCellTri::vf09 (0x9BF530, retn 4; this unused): a WORD returned through the hidden
    // pointer (a value type with a constructor, likely a RegionID): 0xFFFF. eax: pOut.
    virtual WORD* Slot09(WORD* pOut);                                       // 9

    // sub_9C0380 (cell in esi): the triangle of the three corners (NavTriangle::SetCorners),
    // once (flag +88); eax: the triangle.
    NavTriangle* GetTriangle();
    // sub_9C03B0 (cell in esi): the plane of the three corners (Plane::FromPoints), once (flag
    // +89); eax: the plane.
    Plane* GetPlane();
    // sub_9C0320 (cell in eax, index in ecx): the corner of the index (no range check).
    Vector3* GetVertex(int nIndex) const
    {
        return m_apVertex[nIndex];
    }
    // sub_9C04A0 (cell in eax, index in ecx): the side value of the index (the mesh builder
    // keeps the address of the side's edge there; no range check).
    DWORD GetSideValue(int nIndex) const
    {
        return m_adw28[nIndex];
    }
    // sub_9B58D0 (point in eax, cell in esi; RTNavMeshObj.cpp range): the side of the X-Z
    // point against the three edges of the triangle (2D cross products; the binary's 0 * 0
    // terms are kept): -1 outside, 1 strictly inside, 0 on an edge.
    int ClassifyPointXZ(const Point2D* pPoint);                            // 0x9B58D0
    // sub_9C0270 (cell in eax, point in edi): the point moves towards the centre (+18 / +1C),
    // at most 0.2 units. 1.
    int StepToCenter(Point2D* pPoint) const;                                // 0x9C0270
    // sub_9C0350 (position in edi, cell in esi): the y of the position on the plane of the
    // corners (0 for a horizontal plane normal, b == 0).
    void CalcHeight(Vector3* pPos);                                         // 0x9C0350

public:
    Vector3*    m_apVertex[3];      // +0C the corners (the vertex array of the mesh)
    float       m_f18;              // +18 the centre x (StepToCenter)
    float       m_f1C;              // +1C the centre z
    WORD        m_w20;              // +20 (copied, not cleared by the default constructor)
    DWORD       m_dw24;             // +24
    DWORD       m_adw28[3];         // +28 one per side (sub_9C04A0 reads it by index)
    NavTriangle m_Triangle;         // +34 GetTriangle
    Plane       m_Plane;            // +74 GetPlane
    float       m_fSlope;           // +84 GetSlope
    BYTE        m_bTriangleValid;   // +88
    BYTE        m_bPlaneValid;      // +89
    BYTE        m_bSlopeValid;      // +8A
    BYTE        m_by8B;             // +8B cleared by the default constructor; bits 6 / 7 an
                                    //     event kind, bits 0 .. 5 its index (FindEdgeCross)
};

C_ASSERT(FIELD_OFFSET(CRTNavCellTri, m_apVertex) == 0x0C);
C_ASSERT(FIELD_OFFSET(CRTNavCellTri, m_w20) == 0x20);
C_ASSERT(FIELD_OFFSET(CRTNavCellTri, m_adw28) == 0x28);
C_ASSERT(FIELD_OFFSET(CRTNavCellTri, m_Triangle) == 0x34);
C_ASSERT(FIELD_OFFSET(CRTNavCellTri, m_Plane) == 0x74);
C_ASSERT(FIELD_OFFSET(CRTNavCellTri, m_fSlope) == 0x84);
C_ASSERT(FIELD_OFFSET(CRTNavCellTri, m_bTriangleValid) == 0x88);
C_ASSERT(sizeof(CRTNavCellTri) == 0x8C);
