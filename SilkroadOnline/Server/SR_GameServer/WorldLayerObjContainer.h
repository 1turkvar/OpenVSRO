#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <vector>

#include "BSLib/BSDebug.h"

class CGObj;
class CGObjPC;

// WorldLayerObjContainer.cpp: the objects of a message block (CMsgBlock +0x28) by game world
// layer. Layer 0 is a member, the layers from 1 are a vector (layer n at index n - 1, sized by
// the layer count the block is initialized with).

// ---------------------------------------------------------------------------------------------
// The objects of one layer (0x1C bytes): the players, by game ID, and every other object.

typedef std::map<DWORD, CGObjPC*>   LayerPCMap;
typedef std::map<DWORD, CGObj*>     LayerObjMap;

struct WORLD_LAYER_OBJS
{
    // sub_533190 (__stdcall): the maps, then the count.
    WORLD_LAYER_OBJS()
    {
        wPCCount = 0;
    }
    // sub_533200 (__stdcall) is the implicit destructor, sub_535AA0 the implicit copy.

    WORD            wPCCount;       // +00 the players the blocks count (CMsgBlock::AddObject)
    LayerPCMap      mapPC;          // +04 the players in the block
    LayerObjMap     mapObj;         // +10 the other objects in the block
};

C_ASSERT(FIELD_OFFSET(WORLD_LAYER_OBJS, mapPC) == 0x04);
C_ASSERT(FIELD_OFFSET(WORLD_LAYER_OBJS, mapObj) == 0x10);
C_ASSERT(sizeof(WORLD_LAYER_OBJS) == 0x1C);

// ---------------------------------------------------------------------------------------------
// CWorldLayerObjContainer (vftable 0xAF7FB0, 0x30 bytes)

class CWorldLayerObjContainer
{
public:
    // sub_533260 (__stdcall)
    CWorldLayerObjContainer() {}
    // sub_5332D0 (deleting CWorldLayerObjContainer::vf00 0x533500): the layers are erased, then
    // the members. sub_539A50 is the implicit copy.
    virtual ~CWorldLayerObjContainer();

    // sub_533340 (layer ID in ax, container in ebx): layer 0 or the layer of the vector; an ID
    // above the layer count is asserted (the vector's checked index then throws).
    WORLD_LAYER_OBJS* GetLayer(WORD wLayerID);
    // sub_5333C0 (layer ID in ax, container in ebx): the first player of the layer and the
    // player count.
    void GetPCs(WORD wLayerID, LayerPCMap::iterator* pItFirst, DWORD* pdwCount);
    // sub_533460 (layer ID in ax, container in esi): the first other object of the layer and
    // their count.
    void GetObjs(WORD wLayerID, LayerObjMap::iterator* pItFirst, DWORD* pdwCount);

public:
    std::vector<WORLD_LAYER_OBJS>   m_vecLayer;     // +04 the layers from 1 (sub_534980 resize)
    WORLD_LAYER_OBJS                m_Layer0;       // +14
};

C_ASSERT(sizeof(std::vector<WORLD_LAYER_OBJS>) == 0x10);
C_ASSERT(FIELD_OFFSET(CWorldLayerObjContainer, m_Layer0) == 0x14);
C_ASSERT(sizeof(CWorldLayerObjContainer) == 0x30);
