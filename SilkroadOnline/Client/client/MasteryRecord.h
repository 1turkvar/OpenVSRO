#pragma once

// MasteryRecord.h: SMasteryRecord, the data part of CMasteryData (MasteryData.h). No RTTI;
// name ours, member names from the header line of SkillMasteryData.txt. Its destructor is the
// out-of-line 0x8BFB70 (one body with a same-layout struct of CSOPackageItem: ICF fold); no
// constructor body (inline in CMasteryData's).

#include <windows.h>

#include "BSLib/PoolStl.h"          // LWString, LString

// SMasteryRecord (0x9C)
struct SMasteryRecord
{
    int         nID;                    // +00 Mastery ID
    LWString    strNameCode;            // +04 MasteryNameCode ("Mastery Name - Do Not Use" before it is skipped)
    int         nGroupNum;              // +20 GroupNum
    LWString    strDescriptionID;       // +24 Mastery Description ID
    LWString    strTabNameCode;         // +40 Tab Name Code
    int         nTabID;                 // +5C Type (TabID)
    BYTE        bySkillToolTipType;     // +60 SkillToolTipType
    BYTE        byWeaponType[3];        // +61 Weapon Type 1..3
    LString     strIcon;                // +64 Mastery Icon (converted to ANSI)
    LString     strFocusIcon;           // +80 Mastery Focus Icon
};

C_ASSERT(FIELD_OFFSET(SMasteryRecord, strIcon) == 0x64);
C_ASSERT(sizeof(SMasteryRecord) == 0x9C);
