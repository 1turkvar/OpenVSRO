#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>

#include "GameServer/MsgBlock.h"
#include "GameServer/Region.h"

class CGameObjIDAllocator;

// RgnObject.cpp: CRgnObject, the region of a dungeon (a region ID with bit 15). Its navigation
// data (from the object 0xCC387C) has cells; each cell is a message block (CMsgBlockObject), the
// blocks of neighbour cells see each other and the cells at the border link to the terrain
// blocks of world 1.

// The cell table +0x30 of an object region (set by a later part): rows of 12-byte items.
struct RGN_CELL_ROW
{
    DWORD   dwCount;        // +00
    BYTE*   pItems;         // +04 12 bytes each
};

struct RGN_CELL_TABLE
{
    DWORD                       dw00;       // +00
    std::vector<RGN_CELL_ROW*>  vecRow;     // +04
};

// ---------------------------------------------------------------------------------------------
// CRgnObject (vftable 0xAF805C, 18 slots, 0x44 bytes; runtime class 0xADE97C, base CRegion)

class CRgnObject : public CRegion
{
    BS_DECLARE_RUNTIME_CLASS(CRgnObject)                                        // 0 (0x5383C0)

public:
    // CRgnObject::ctor (0x5383D0, region ID in si): type 2, enabled.
    explicit CRgnObject(WORD wRegionID);
    // sub_538470 (deleting CRgnObject::vf01 0x538450): +0x30 cleared, then the members.
    virtual ~CRgnObject();                                                      // 1

    // CRgnObject::vf02 (0x5384E0): CRegion's, the navigation data of the region ID (bit 15
    // asserted) and a block for each of its cells with the layer count; FALSE on a failure.
    virtual BOOL Initialize(const void* pRef, DWORD dwLayerCount);              // 2
    // 0x66B100: an empty function.
    virtual void vf05() {}                                                      // 5
    // CRgnObject::vf06 (0x538A00): the block of the place's navigation cell, NULL without one.
    virtual CMsgBlock* FindBlock(GOBJ_PLACE place);                             // 6
    // CRgnObject::vf07 (0x538A90): the message to the players of the layer in every block.
    virtual int SendToLayer(WORD wLayerID, CMsg* pMsg);                         // 7
    // CRgnObject::vf08 (0x538B30): the block of the place and the linked blocks of object
    // regions into *pOut.
    virtual DWORD CollectBlocks(const DWORD* pdwWorldLayer, const GOBJ_PLACE* pPlace,
                                float fRadius, MsgBlockVector* pOut);           // 8
    // sub_538C10 (CRegion::CreateRefNPCs)
    virtual BOOL CreateNPCs(WORD wWorldLayer);                                  // 10
    // 0x5ECFD0: TRUE.
    virtual BOOL IsActive() { return TRUE; }                                    // 11
    // CRgnObject::vf12 (0x5382D0): the block of the index, NULL out of range.
    virtual CMsgBlock* GetBlock(UINT nIndex);                                   // 12
    // CRgnObject::vf13 (0x538BE0, sub_5381C0): item nColumn of row nRow of the cell table; a
    // missing table, row or item is asserted (NULL).
    virtual void* GetCellData(UINT nRow, UINT nColumn);                         // 13
    // CRgnObject::vf14 (0x538330): a new region joins the list; for a known one its type (2 or
    // more is asserted).
    virtual int LinkRegion(CRegion* pRegion);                                   // 14
    // CRgnObject::vf15 (0x5385C0): the regions of the linked cells of the world / layer (a
    // missing one is asserted in world 1).
    virtual DWORD LinkNeighbours(const WORD* pwWorldLayer);                     // 15
    // CRgnObject::vf16 (0x538670): the blocks of neighbour cells link; the linked cells link to
    // the terrain block of their place in world 1, layer 1.
    virtual void BuildBlocks();                                                 // 16
    // CRgnObject::vf17 (0x538990): the difference lists of every block.
    virtual DWORD BuildBlockDiffs();                                            // 17

public:
    void*                           m_pNav;         // +2C the navigation data of the region
    RGN_CELL_TABLE*                 m_pCellTable;   // +30
    std::vector<CMsgBlockObject>    m_vecBlock;     // +34 one per cell (sub_538EE0 resize)
};

C_ASSERT(FIELD_OFFSET(CRgnObject, m_pNav) == 0x2C);
C_ASSERT(FIELD_OFFSET(CRgnObject, m_vecBlock) == 0x34);
C_ASSERT(sizeof(CRgnObject) == 0x44);

// ---------------------------------------------------------------------------------------------
// Provided by the owner of the navigation data (0xCC387C, see Map.cpp)

// Slot 18 (+0x48): the navigation data of the region ID, NULL without.
void* GameObjIDAllocator_GetRegionNav(CGameObjIDAllocator* pAlloc, WORD wRegionID);
// The navigation data of a region: slot 1 (+4) the cell count, slot 5 (+0x14) the neighbour
// cells, slot 8 (+0x20) the cell links to another region, slot 9 (+0x24) that link (+0 the
// region ID, +8 / +C / +10 the position; NULL without).
UINT NavRegion_GetCellCount(void* pNav);
void NavRegion_GetNeighbourCells(void* pNav, UINT nCell, std::vector<int>* pVec);
int NavRegion_IsCellLinked(void* pNav, UINT nCell);
const BYTE* NavRegion_GetCellLink(void* pNav, UINT nCell);
