#include "GameServer/GObjStruct.h"

#include <string.h>

// The slots 300 .. 304 of CGObjStruct (GS45); the rest of the class is of GS46.

void CGObjStruct::SetStructInfo(BYTE by15E, BYTE by15F, DWORD dw160, DWORD dw164,
                                const char* pszName)
{
    m_by15E = by15E;
    m_by15F = by15F;
    m_dw160 = dw160;
    m_dw164 = dw164;
    m_strName.assign(pszName, strlen(pszName));
}

BYTE CGObjStruct::GetByte15E()
{
    return m_by15E;
}

BYTE CGObjStruct::GetByte15F()
{
    return m_by15F;
}

DWORD CGObjStruct::GetDword160()
{
    return m_dw160;
}

DWORD CGObjStruct::GetDword164()
{
    return m_dw164;
}
