#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <vector>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GObj.h"                    // GOBJ_PLACE
#include "SR_GameServer/WorldLayerObjContainer.h"

class CMsg;

class CGObj;

class CRegion;

// MsgBlock.cpp: the message blocks of the regions. A region (CRgnObject: one block per cell of
// its navigation data, CRgnTerrain: one terrain block) keeps its objects in blocks; a block
// knows the blocks that see it (m_vecLinked) and, for each of them, the blocks it sees that the
// other one does not (m_mapDiff). Objects entering or leaving a block are announced to the
// players of the linked blocks of the same layer (0x3015 / 0x3016), and a player gets the
// objects around it (0x3017 .. 0x3019).

class CMsgBlock;

// ---------------------------------------------------------------------------------------------
// CMsgBlockTerrain (vftable 0xAF7FD8, 0x98 bytes): the block of a terrain region, a square of
// 320 x 320 (the ID: x cell in the high WORD, z cell in the low WORD).

// The plane of the square and its four corners (CMsgBlockTerrain +0x58).
struct TERRAIN_QUAD
{
    // sub_537660 (quad in eax, corners in edx): the corners, then the plane of corners 0, 1
    // and 2.
    void SetCorners(const Vector3* pCorners);

    Plane   plane;              // +00 normal, distance
    Vector3 avCorner[4];        // +10
};

C_ASSERT(sizeof(TERRAIN_QUAD) == 0x40);

class CMsgBlockTerrain : public CMsgBlock
{
public:
    // CMsgBlockTerrain::ctor (0x537720): the plane zeroed, the direction lists (sub_537800).
    CMsgBlockTerrain();
    // sub_5377B0 (CMsgBlockTerrain::scalar_deleting_dtor 0x537790)
    virtual ~CMsgBlockTerrain() {}                                              // 0

    // CMsgBlockTerrain::vf01 (0x537B60): CMsgBlock's, then the square of the region.
    virtual BOOL Initialize(CRegion* pRegion, DWORD dwID, WORD wLayerCount);    // 1
    // CMsgBlockTerrain::vf04 (0x5376C0): x / 320 and z / 320 are the cells of the ID.
    virtual BOOL Contains(GOBJ_PLACE place);                                    // 4
    // CMsgBlockTerrain::vf06 (0x537E00): CMsgBlock's.
    virtual WORD SendToLayer(WORD wLayerID, CMsg* pMsg);                        // 6

    // sub_537CB0 (__stdcall; CRgnObject::vf16): pBlock and this terrain block link to each
    // other and to the blocks linked to this one (the extra links of their object region
    // blocks too); TRUE.
    BOOL LinkObjectBlock(CMsgBlock* pBlock);

public:
    TERRAIN_QUAD    m_Quad;     // +58
};

C_ASSERT(FIELD_OFFSET(CMsgBlockTerrain, m_Quad) == 0x58);

C_ASSERT(sizeof(CMsgBlockTerrain) == 0x98);

// sub_537E10 (plane in ebx; p1 in edi, p2 in ecx, p3 in eax): the normalized normal of
// (p3 - p1) x (p2 - p1) and the distance of p1.
void Plane_FromPoints(Plane* pPlane, const Vector3* p1, const Vector3* p2, const Vector3* p3);

// 0xCE1E20: nine lists of directions (0 .. 7) for the cells of a 3 x 3 square, filled once by
// the first terrain block (sub_537800).
extern std::vector<int> g_avecTerrainBlockDirs[9];

// ---------------------------------------------------------------------------------------------
// Provided by the owner of the navigation data (0xCC387C, see Map.cpp): slot 6 (+0x18) of the
// navigation cell of a place (GOBJ_PLACE::dw00) gives the cell index in its region (< 0: none).

int NavCell_GetCellIndex(void* pCell, const GOBJ_PLACE* pPlace);

// Slot 7 (+0x1C) of the navigation data of a region for a cell: a 12-byte result the caller
// drops; returns what the call leaves in eax.
void* NavRegion_Slot7(void* pNav, BYTE* pabResult, DWORD dwCell);
