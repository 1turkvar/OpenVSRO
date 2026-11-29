#pragma once

// MagicOptionRecord.h: SMagicOptionRecord, the data part of CMagicOptionData (MagicOptionData.h).
// No RTTI; name ours, member names after the server's _RefMagicOpt columns (magicoption.txt has
// no header line; 49 columns = the server's: Service, ID, MOptName128, AttrType, MLevel, Prob,
// Weight, Param1..16, ExcFunc1..6, AvailItemGroup1 / ReqClass1 .. 10). Unlike the server row
// (RefMagicOpt: Service first, group / class pairs, narrow strings) the client keeps no Service,
// wide strings, and the ten groups before the ten classes. Implicit constructor 0x97AF70 and
// destructor 0x97AFF0 (out of line, called by CMagicOptionData's).

#include <windows.h>

#include "BSLib/PoolStl.h"          // LWString

// SMagicOptionRecord (0x1E0)
struct SMagicOptionRecord
{
    int         nID;                        // +000 ID
    LWString    strMOptName128;             // +004 MOptName128 (MATTR_... code name)
    LWString    strAttrType;                // +020 AttrType
    int         nMLevel;                    // +03C MLevel
    float       fProb;                      // +040 Prob
    int         nWeight;                    // +044 Weight
    int         anParam[16];                // +048 Param1..Param16
    int         anExcFunc[6];               // +088 ExcFunc1..ExcFunc6
    LWString    astrAvailItemGroup[10];     // +0A0 AvailItemGroup1..10
    int         anReqClass[10];             // +1B8 ReqClass1..10
};

C_ASSERT(FIELD_OFFSET(SMagicOptionRecord, astrAvailItemGroup) == 0xA0);
C_ASSERT(FIELD_OFFSET(SMagicOptionRecord, anReqClass) == 0x1B8);
C_ASSERT(sizeof(SMagicOptionRecord) == 0x1E0);
