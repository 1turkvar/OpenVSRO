#include "RefLevelExpOffset.h"
#include "RefDataRead.h"

// 0x10027DD0
bool RefLevelExpOffset::Parse(CRefDataParser& parser)
{
    bool bFound = false;
    REFDATA_READ_LONG(m_byLvl, BYTE);
    REFDATA_READ_LONG(m_nExp_C, __int64);
    REFDATA_SKIP_LONG();    // Exp_M
    REFDATA_SKIP_LONG();    // Cost_M
    REFDATA_SKIP_LONG();    // Cost_ST
    REFDATA_SKIP_LONG();    // GUST_Mob_Exp
    REFDATA_READ_LONG(m_dwJobExp_Trader, DWORD);
    REFDATA_READ_LONG(m_dwJobExp_Robber, DWORD);
    m_dwJobExp_Hunter = parser.ReadLong(bFound);
    return bFound;
}
