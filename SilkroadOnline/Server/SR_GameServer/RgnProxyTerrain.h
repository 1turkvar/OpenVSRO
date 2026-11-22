#pragma once

#include <winsock2.h>
#include <windows.h>

#include "SR_GameServer/Region.h"

// RgnProxyTerrain.cpp: CRgnProxyTerrain, the stand-in of a terrain region (type 1): no blocks,
// disabled (m_dw0C 0), only objects that allow it (CGObj slot 221) may enter. CWorldMap::
// CreateRegion builds one for type 1; CWorldMap::LoadRegions only asks for types 0 and 2.

// ---------------------------------------------------------------------------------------------
// CRgnProxyTerrain (vftable 0xAF80BC, 20 slots, 0x2C bytes; runtime class 0xADE968, base
// CRegion)

class CRgnProxyTerrain : public CRegion
{
    BS_DECLARE_RUNTIME_CLASS(CRgnProxyTerrain)                                  // 0 (0x53A700)

public:
    // CRgnProxyTerrain::ctor (0x53A710, the WORD +8 in si): disabled, type 1.
    explicit CRgnProxyTerrain(WORD wServerIndex);
    // sub_53A790 (deleting CRgnProxyTerrain::vf01 0x53A770): CRegion's.
    virtual ~CRgnProxyTerrain() {}                                              // 1

    // CRgnProxyTerrain::vf03 (0x53A7E0): CRegion's, then the object's slot 221.
    virtual BOOL CanEnter(CGObj* pObj, CRegion* pOldRegion);                    // 3
    // 0x9BF500 (an empty function, retn 4): eax stays what the caller loaded (0 here).
    virtual int Activate(const WORD* /*pwWorldLayer*/) { return 0; }            // 4
    // 0x66B100: an empty function.
    virtual void vf05() {}                                                      // 5
    // CRgnProxyTerrain::vf06 (0x53A810): no blocks.
    virtual CMsgBlock* FindBlock(GOBJ_PLACE /*place*/) { return NULL; }         // 6
    // 0x9371F0 (an empty function, retn 8): 0 here.
    virtual int SendToLayer(WORD /*wLayerID*/, CMsg* /*pMsg*/) { return 0; }    // 7
    // 0x559C70: 0.
    virtual BOOL IsActive() { return FALSE; }                                   // 11
    // 0x9BF500 (empty, retn 4): 0 here.
    virtual int LinkRegion(CRegion* /*pRegion*/) { return 0; }                  // 14
    // 0x9BF500 (empty, retn 4): 0 here.
    virtual DWORD LinkNeighbours(const WORD* /*pwWorldLayer*/) { return 0; }    // 15
    // 0x66B100: an empty function.
    virtual void BuildBlocks() {}                                               // 16
    // 0x66B100 (empty, retn): 0 here.
    virtual DWORD BuildBlockDiffs() { return 0; }                               // 17
    // 0x9BF500 (empty, retn 4): a slot of the proxy's own (one argument; no caller known).
    virtual void vf18(DWORD /*dwArg*/) {}                                       // 18
    // 0x66B100: a slot of the proxy's own (no argument; no caller known).
    virtual void vf19() {}                                                      // 19
};

C_ASSERT(sizeof(CRgnProxyTerrain) == 0x2C);
