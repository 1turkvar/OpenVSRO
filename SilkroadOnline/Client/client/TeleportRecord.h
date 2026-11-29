#pragma once

// TeleportRecord.h: STeleportRecord, the data part of CTeleportData (TeleportData.h). No RTTI;
// name ours, member names after the teleportdata.txt columns as the server's _RefTeleport names
// them. Implicit constructor 0x9767C0 (COMDAT, no caller), destructor 0x9767E0 (out of line).

#include <windows.h>

#include "BSLib/PoolStl.h"          // LWString

// STeleportRecord (0x54)
struct STeleportRecord
{
    int         nID;                // +00 1
    LWString    strCodeName;        // +04 GATE_CH
    int         nAssocRefObjID;     // +20 2094 (the gate / NPC object)
    LWString    strZoneName;        // +24 SN_ZONE_22001 (text table key)
    WORD        wGenRegionID;       // +40 25000
    int         nGenPosX;           // +44 969
    int         nGenPosY;           // +48 0
    int         nGenPosZ;           // +4C 1369
    int         nGenAreaRadius;     // +50 150
};

C_ASSERT(FIELD_OFFSET(STeleportRecord, wGenRegionID) == 0x40);
C_ASSERT(sizeof(STeleportRecord) == 0x54);
