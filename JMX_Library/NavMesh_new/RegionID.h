#pragma once

#include <windows.h>

#include "EngineCommon/EngineMath.h"

// RegionID.h: the region of a position, a position in a region and the place of an object on
// the navigation mesh. Shared code: no server headers. The names are ours (the binary has none).

// A region (0x02): the X index in the low byte, the Z index in the high byte; bit 15 marks a
// dungeon region (its positions are not split into 1920-unit cells, see REGION_SIZE).
struct RegionID
{
    WORD    wID;            // +0

    BYTE X() const          { return (BYTE)wID; }
    BYTE Z() const          { return (BYTE)(wID >> 8); }
    bool IsDungeon() const  { return (short)wID < 0; }
};

C_ASSERT(sizeof(RegionID) == 0x02);

// A position in a region (0x10): the town points (0xADEC00), teleport and spot points.
struct RegionPos
{
    RegionID    region;     // +0
    WORD        w02;        // +2
    Vector3     pos;        // +4
};

C_ASSERT(sizeof(RegionPos) == 0x10);

// The place of an object on the navigation mesh (0x18): the cell, the mesh object and the
// position in its region. CRegionManagerBody / CRTNavMesh resolve and move it; SR_GameServer
// keeps it in every object (GOBJ_PLACE, +0x7C of CGObj).
//
// region / wRegionID and pos / x, y, z name the same memory: the older code reads the WORD and
// the three floats directly, the newer code takes the typed members.
struct NavPlace
{
    DWORD   dw00;           // +00 the navigation cell (0 when none)
    DWORD   dw04;           // +04 the mesh object of a field place (its +0xB0 the mesh)
    union
    {
        RegionID    region; // +08
        WORD        wRegionID;
    };
    WORD    w0A;            // +0A
    union
    {
        Vector3     pos;    // +0C
        struct
        {
            float   x;      // +0C
            float   y;      // +10
            float   z;      // +14
        };
    };
};

C_ASSERT(sizeof(NavPlace) == 0x18);
