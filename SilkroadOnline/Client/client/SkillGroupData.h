#pragma once

// SkillGroupData.h: CSkillGroupData, one row of skillgroup.txt (the skill groups of a mastery).
// Obj SkillData.cpp (0x960920..0x96F0C0; one class per file here). Created and read by the data
// loader 0x952890 (data type 23), which files it under the mastery (Read's high word).

#include <windows.h>

#include "client/SkillGroupRecord.h"

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CSkillGroupData (vftable 0xDE0F9C, 1 slot), size 0x40.
class CSkillGroupData
{
public:
    // 0x96F060
    CSkillGroupData();
    // 0x96EEB0 (scalar deleting dtor 0x96F090, no IDA function there)
    virtual ~CSkillGroupData();                                                // 0

    // 0x96EEC0: the columns after the Service column (the group name and MasteryTempName
    // columns are skipped). Returns MAKELONG(wRow, wMasteryID).
    DWORD Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SSkillGroupRecord m_Data;   // +04
};

C_ASSERT(sizeof(CSkillGroupData) == 0x40);
