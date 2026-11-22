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
typedef std::vector<CMsgBlock*>                     MsgBlockVector;
typedef std::map<CMsgBlock*, MsgBlockVector>        MsgBlockDiffMap;

// ---------------------------------------------------------------------------------------------
// CMsgBlock (vftable 0xAF7F90, 0x58 bytes)

class CMsgBlock
{
public:
    // sub_533520 (__stdcall); sub_539970 is the implicit copy.
    CMsgBlock();
    // CMsgBlock::dtor (0x533610, deleting CMsgBlock::vf00 0x5335A0): the members.
    virtual ~CMsgBlock() {}                                                     // 0

    // CMsgBlock::vf01 (0x5336A0): the region (asserted when NULL), the ID and the layers from 1;
    // TRUE.
    virtual BOOL Initialize(CRegion* pRegion, DWORD dwID, WORD wLayerCount);    // 1
    // CMsgBlock::vf02 (0x534340): the object enters the block, coming from pFrom (NULL: from
    // nowhere). The blocks it sees new (all linked blocks and this one without pFrom or when
    // pFrom is no linked block) send their objects to it and tell their players about it;
    // then it joins the block. The result of the insert.
    virtual BOOL AddObject(CGObj* pObj, CMsgBlock* pFrom, BYTE byReason);       // 2
    // CMsgBlock::vf03 (0x5344B0): the object leaves the block towards pTo (NULL: leaves the
    // world); the blocks it no longer sees remove their objects at its client and tell their
    // players that it left.
    virtual int RemoveObject(CGObj* pObj, CMsgBlock* pTo);                      // 3
    // TRUE when the place is in the block.
    virtual BOOL Contains(GOBJ_PLACE place) = 0;                                // 4
    // CMsgBlock::vf05 (0x5336E0): pBlock sees this block (no duplicates; an empty difference
    // list for it). NULL or this block is asserted (0).
    virtual int Link(CMsgBlock* pBlock);                                        // 5
    // CMsgBlock::vf06 (0x534150): the message to the players of the layer (0xFFFF: the layers
    // from 1) in this block and in the linked blocks of enabled regions; the message is marked
    // read.
    virtual WORD SendToLayer(WORD wLayerID, CMsg* pMsg);                        // 6

    // sub_534610 (block in edi; CRgnObject::vf17): the difference lists of the linked blocks.
    void BuildDiffs();
    // sub_534740 (object in eax, block in ecx, iterator in esi): the first player and the player
    // count of the object's layer.
    void GetObjLayerPCs(CGObj* pObj, LayerPCMap::iterator* pItFirst, DWORD* pdwCount);
    // sub_534770 (object in eax, block in ecx, iterator in esi): the same for the other objects.
    void GetObjLayerObjs(CGObj* pObj, LayerObjMap::iterator* pItFirst, DWORD* pdwCount);
    // 0x5347A0 (IDA's NoOp_5; object in eax, block in ecx): the player count of the object's
    // layer.
    WORD GetObjLayerPCCount(CGObj* pObj);
    // 0x5347C0 (IDA's NoOp_6; world / layer in eax, block in ecx): the player count of the
    // layer (the WORD +2).
    WORD GetLayerPCCount(const WORD* pwWorldLayer);
    // sub_533900 (block in eax): the DWORD +0xC of the block's region (0 without a region).
    DWORD IsRegionEnabled();
    // sub_537700 (block in eax): the linked blocks beyond the first eight (-8 without any).
    int GetExtraLinkCount();

    // sub_5341E0 (layer ID in ax, block in ecx, message in edi): the message to the players of
    // the layer in this block (0xFFFF: the layers from 1, up to the first layer without
    // players).
    void SendToLayerPCs(WORD wLayerID, CMsg* pMsg);

protected:
    // sub_533E70 (block in eax, object in esi): the objects of the blocks around the player in
    // packets 0x3017 (mode, count), the data (0x3019, in pieces) and 0x3018. Mode 1: spawn data
    // of the objects (sub_533910), 2: their game IDs (sub_533B90, only for a player in the
    // state of byte 11 with a command source).
    int SendObjectsTo(CGObj* pObj, BYTE byMode);
    // sub_533F70 (__stdcall): the object entered (0x3015: its data, the reason, for 5 / 6 the
    // DWORD +0x154 of the item) to the players of its layer.
    LONG NotifyEnter(CGObj* pObj, BYTE byReason);
    // sub_534050 (object in esi): the object left (0x3016: its game ID) to the players of its
    // layer.
    LONG NotifyLeave(CGObj* pObj);
    // sub_5340E0 (block in eax, object in edi): the object into the map of its layer (a game ID
    // that is there already is asserted).
    BOOL InsertObject(CGObj* pObj);
    // sub_533910 (block in eax): the players and objects of the object's layer and the objects
    // of layer 0 into the buffer 0xC66A00 (slot 294, mode 2); NPCs get event 10 for a player.
    // The count, 0 when there is nothing.
    int WriteSpawnData(CGObj* pObj);
    // sub_533B90 (object in eax): the game IDs of the same objects.
    int WriteGameIDs(CGObj* pObj);
    // sub_534680 (__stdcall): the linked blocks of this block that pKey does not see (and that
    // are not pKey) into *pOut (asserted when not empty).
    void CollectDiff(CMsgBlock* pKey, MsgBlockVector* pOut);
    // sub_5342A0 (layer in eax): every player of the layer as a target of the agent message
    // 0xCD7E18, then the message is sent.
    static void SendToPCs(WORLD_LAYER_OBJS* pLayer, CMsg* pMsg);

public:
    CRegion*                    m_pRegion;      // +04
    DWORD                       m_dwID;         // +08 the cell index (terrain: the region)
    MsgBlockVector              m_vecLinked;    // +0C the blocks that see this one
    MsgBlockDiffMap             m_mapDiff;      // +1C linked block -> blocks only this one sees
    CWorldLayerObjContainer     m_Layers;       // +28
};

C_ASSERT(FIELD_OFFSET(CMsgBlock, m_vecLinked) == 0x0C);
C_ASSERT(FIELD_OFFSET(CMsgBlock, m_mapDiff) == 0x1C);
C_ASSERT(FIELD_OFFSET(CMsgBlock, m_Layers) == 0x28);
C_ASSERT(sizeof(CMsgBlock) == 0x58);

// ---------------------------------------------------------------------------------------------
// CMsgBlockObject (vftable 0xAF7FB8, 0x58 bytes): a cell of the navigation data of an object
// region.

class CMsgBlockObject : public CMsgBlock
{
public:
    // CMsgBlockObject::ctor (0x5374E0); CMsgBlockObject::ctor_2 (0x539910) is the implicit
    // copy.
    CMsgBlockObject() {}
    // sub_537560 (deleting CMsgBlockObject::vf00 0x537540)
    virtual ~CMsgBlockObject() {}                                               // 0

    // CMsgBlockObject::vf01 (0x5375B0)
    virtual BOOL Initialize(CRegion* pRegion, DWORD dwID, WORD wLayerCount);    // 1
    // CMsgBlockObject::vf04 (0x5374A0): a dungeon region and the cell of the place (slot 6 of
    // the place's navigation cell) is this block.
    virtual BOOL Contains(GOBJ_PLACE place);                                    // 4

    // sub_5375D0 (block in ebx; CRgnObject::vf08): the linked blocks of regions of type 2 or
    // more into *pOut (after the navigation data's slot 7 for the block).
    DWORD CollectObjectRegionBlocks(MsgBlockVector* pOut);
};

C_ASSERT(sizeof(CMsgBlockObject) == 0x58);

// ---------------------------------------------------------------------------------------------
// CMsgBlockTerrain (vftable 0xAF7FD8, 0x98 bytes): the block of a terrain region, a square of
// 320 x 320 (the ID: x cell in the high WORD, z cell in the low WORD).

// The plane of the square and its four corners (CMsgBlockTerrain +0x58).
struct TERRAIN_QUAD
{
    // sub_537660 (quad in eax, corners in edx): the corners, then the plane of corners 0, 1
    // and 2.
    void SetCorners(const float* pafCorner);

    float   afPlane[4];         // +00 normal, distance
    float   afCorner[4][3];     // +10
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
void Plane_FromPoints(float* pafPlane, const float* p1, const float* p2, const float* p3);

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
