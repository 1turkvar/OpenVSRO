#include "RefServerEventID.h"
#include "CRefDataParser.h"

// 0x10028040
bool RefServerEventID::Parse(CRefDataParser& parser)
{
    bool bFound = false;
    m_dwID = parser.ReadLong(bFound);
    return bFound;
}
