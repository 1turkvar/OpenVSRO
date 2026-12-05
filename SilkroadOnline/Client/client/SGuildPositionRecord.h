#pragma once

#include <windows.h>

// SGuildPositionRecord: the value of CCharacterDependentData::m_mapGuildPositions (operator new 0x24,
// keyed by the member name; built by SetGuildPositionValue 0x998340, dead in the original). Only the
// record pointer is read by ported code (FindLocalGuildPosition 0x998480); the fields are not decoded.
struct SGuildPositionRecord
{
    DWORD dwField00;
    DWORD dwField04;
    DWORD dwField08;
    DWORD dwField0C;
    DWORD dwField10;
    DWORD dwField14;
    DWORD dwField18;
    DWORD dwField1C;
    DWORD dwField20;
};
C_ASSERT(sizeof(SGuildPositionRecord) == 0x24);
