#include "RefMagicOptAssign.h"
#include "RefDataRead.h"

// 0x10027D10
bool RefMagicOptAssign::Parse(CRefDataParser& parser)
{
    bool bFound = false;
    REFDATA_SKIP_LONG();    // Service
    REFDATA_READ_LONG(m_byRace, BYTE);
    REFDATA_READ_LONG(m_byTID3, BYTE);
    REFDATA_READ_LONG(m_byTID4, BYTE);
    for (int i = 0; i < 25; ++i)
    {
        REFDATA_READ_STRING(m_astrAvailMOpt[i]);
    }
    return true;
}
