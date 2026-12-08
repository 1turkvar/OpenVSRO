#include "RefSkillMastery.h"
#include "RefDataRead.h"

// 0x1002A770
RefSkillMastery::RefSkillMastery()
{
}

// 0x10027820
bool RefSkillMastery::Parse(CRefDataParser& parser)
{
    bool bFound = false;
    REFDATA_READ_LONG(m_dwID, DWORD);
    REFDATA_SKIP_STRING();  // the Korean name
    REFDATA_READ_STRING(m_strNameCode);
    REFDATA_READ_LONG(m_dwGroupNum, DWORD);
    REFDATA_READ_STRING(m_strDescCode);
    REFDATA_READ_STRING(m_strTabNameCode);
    REFDATA_READ_LONG(m_dwTabID, DWORD);
    REFDATA_READ_LONG(m_bySkillToolTipType, BYTE);
    REFDATA_READ_LONG(m_abyWeaponType[0], BYTE);
    REFDATA_READ_LONG(m_abyWeaponType[1], BYTE);
    REFDATA_READ_LONG(m_abyWeaponType[2], BYTE);
    REFDATA_READ_STRING(m_strIcon);
    m_strFocusIcon = parser.ReadString(bFound);
    return bFound;
}
