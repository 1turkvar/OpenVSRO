#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>

#include "SR_GameServer/MsgBlockTerrain.h"
#include "SR_GameServer/Region.h"

// RgnTerrain.cpp: CRgnTerrain, a field region of 1920 x 1920 split into 6 x 6 terrain blocks
// (CMsgBlockTerrain, 320 x 320 each; the block ID keeps the z cell in the low WORD and the x
// cell in the high WORD). The regions around it sit in m_vecLinked by direction (0 .. 7, the
// steps of g_aRegionNeighborStep); the blocks at the edge link to the blocks of those regions.

// 0xC64090: the x / z steps of the eight directions (row by row from -1 / -1, the centre left
// out; the order of Region_GetNeighborIndex).
extern const int g_aRegionNeighborStep[8][2];

// ---------------------------------------------------------------------------------------------
// CRgnTerrain (vftable 0xAF8144, 19 slots, 0x158C bytes; runtime class 0xADE954, base CRegion)

class CRgnTerrain : public CRegion
{
    BS_DECLARE_RUNTIME_CLASS(CRgnTerrain)                                       // 0 (0x53A840)

public:
    // CRgnTerrain::ctor (0x53A850, the WORD +8 in cx): the blocks, enabled, type 0, eight
    // empty direction slots (sub_53B0A0 resize, then cleared).
    explicit CRgnTerrain(WORD wServerIndex);
    // sub_53A930 (deleting CRgnTerrain::vf01 0x53A910): the blocks, then CRegion's.
    virtual ~CRgnTerrain() {}                                                   // 1

    // CRgnTerrain::vf02 (0x53A9A0): CRegion's, then the blocks with the layer count (slot 18);
    // TRUE.
    virtual BOOL Initialize(const void* pRef, DWORD dwLayerCount);              // 2
    // 0x66B100: an empty function.
    virtual void vf05() {}                                                      // 5
    // CRgnTerrain::vf06 (0x53AD30): the block of the place (x / 320, z / 320); a place outside
    // the region is asserted and still gives the computed address.
    virtual CMsgBlock* FindBlock(GOBJ_PLACE place);                             // 6
    // CRgnTerrain::vf07 (0x53ADD0): the message to the players of the layer in every block.
    virtual int SendToLayer(WORD wLayerID, CMsg* pMsg);                         // 7
    // CRgnTerrain::vf08 (0x53AE20): the blocks of the 3 x 3 points around the place (fRadius
    // clamped to 1 .. 310 apart) in this region or the regions next to it, each new row / column
    // once, into *pOut; 3.
    virtual DWORD CollectBlocks(const DWORD* pdwWorldLayer, const GOBJ_PLACE* pPlace,
                                float fRadius, MsgBlockVector* pOut);           // 8
    // sub_538C10 (CRegion::CreateRefNPCs)
    virtual BOOL CreateNPCs(WORD wWorldLayer);                                  // 10
    // 0x5ECFD0: TRUE.
    virtual BOOL IsActive() { return TRUE; }                                    // 11
    // CRgnTerrain::vf12 (0x53A820): the block of the ID (z cell low WORD, x cell high WORD),
    // not checked.
    virtual CMsgBlock* GetBlock(UINT nIndex);                                   // 12
    // CRgnTerrain::vf14 (0x53AAB0): a terrain region (type 0 or 1) next to this one goes into
    // the slot of its direction (a taken slot is asserted); the slot count.
    virtual int LinkRegion(CRegion* pRegion);                                   // 14
    // CRgnTerrain::vf15 (0x53AA20): the regions of the ten linked reference regions in the
    // world / layer ("LINK_REGION ERROR" for a missing one in world 1).
    virtual DWORD LinkNeighbours(const WORD* pwWorldLayer);                     // 15
    // CRgnTerrain::vf16 (0x53AB90): each block links to the blocks of the eight cells around
    // it (in the regions next to this one at the edge).
    virtual void BuildBlocks();                                                 // 16
    // CRgnTerrain::vf17 (0x53ACF0): the difference lists of every block.
    virtual DWORD BuildBlockDiffs();                                            // 17
    // CRgnTerrain::vf18 (0x53A9D0): each block with this region, its ID and the layer count;
    // the last result.
    virtual BOOL InitializeBlocks(DWORD dwLayerCount);                          // 18

protected:
    // sub_53ACB0 (region in edi, direction in esi; 0 .. 8 asserted): the region in the
    // direction, this region for 8.
    CRegion* GetNeighbourRegion(int nDir);
    // sub_53AC20 (z cell in eax, -1 .. 6 each): the block of the cell in this region or the
    // region next to it; NULL without an enabled terrain region there.
    CMsgBlock* GetNeighbourBlock(int nZ, int nX);

public:
    CMsgBlockTerrain        m_aBlock[6][6];     // +2C [z cell][x cell]
};

C_ASSERT(FIELD_OFFSET(CRgnTerrain, m_aBlock) == 0x2C);
C_ASSERT(sizeof(CRgnTerrain) == 0x158C);
