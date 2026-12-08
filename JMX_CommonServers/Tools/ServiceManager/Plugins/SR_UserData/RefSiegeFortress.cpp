#include "RefSiegeFortress.h"
#include "RefDataRead.h"

// 0x1002AA10
RefSiegeFortress::RefSiegeFortress()
{
}

// 0x10027E90
bool RefSiegeFortress::Parse(CRefDataParser& parser)
{
    bool bFound = false;
    REFDATA_READ_LONG(m_byService, BYTE);
    REFDATA_READ_LONG(m_dwFortressID, DWORD);
    REFDATA_READ_STRING(m_strCodeName128);
    REFDATA_READ_STRING(m_strName);
    REFDATA_READ_STRING(m_strNameID128);
    REFDATA_READ_STRING(m_strLinkedTeleportCodeName);
    REFDATA_READ_LONG(m_byScale, BYTE);
    REFDATA_READ_LONG(m_wMaxAdmission, WORD);
    REFDATA_READ_LONG(m_byMaxGuard, BYTE);
    REFDATA_READ_LONG(m_byMaxBarricade, BYTE);
    REFDATA_READ_LONG(m_wTaxTargets, WORD);
    REFDATA_READ_LONG(m_dwRequestFee, DWORD);
    REFDATA_READ_STRING(m_strCrestPath128);
    m_strRequestNPCName128 = parser.ReadString(bFound);
    return bFound;
}
