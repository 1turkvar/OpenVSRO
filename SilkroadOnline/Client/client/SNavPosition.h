#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof
#include "NavMesh_new/RegionID.h"   // NavPlace

// SNavPosition (0x1C, no RTTI; name ours): a place on the navigation mesh plus a heading. The client
// keeps it in four spots with the same layout: CIObject +0x74..+0x8F (cell, mesh object, region,
// local position, yaw), and the three position blocks of SMovementCtl (+0x14 current, +0x30 start,
// +0x4C destination). CICharactor::SetWorldPosition copies a rider's destination block
// (SMovementCtl +0x4C) as one 0x1C-byte record.
struct SNavPosition
{
    NavPlace place;    // +0x00 cell, mesh object, region, position
    float    fAngle;   // +0x18 heading in radians
};

C_ASSERT(sizeof(NavPlace) == 0x18);
C_ASSERT(sizeof(SNavPosition) == 0x1C);
C_ASSERT(offsetof(SNavPosition, fAngle) == 0x18);
