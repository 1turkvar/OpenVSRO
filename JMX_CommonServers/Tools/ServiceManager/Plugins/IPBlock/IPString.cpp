#include "IPString.h"

#include <stdio.h>

// 0x10002EE0
std::string IP_ToString(DWORD dwIP)
{
    char szIP[255];
    sprintf_s(szIP, sizeof(szIP), "%d.%d.%d.%d", dwIP >> 24, (dwIP >> 16) & 0xFF,
              (dwIP >> 8) & 0xFF, dwIP & 0xFF);
    return std::string(szIP);
}

// 0x10002D40
DWORD IP_FromString(const std::string& strIP)
{
    std::string strRest(strIP);
    BYTE abNumber[4] = { 0, 0, 0, 0 };
    for (int i = 0; i < 4; ++i)
    {
        std::string::size_type nDot = strRest.find(".");
        std::string strNumber = strRest.substr(0, nDot);
        strRest = strRest.substr(nDot + 1);
        StringToNumber(strNumber, &abNumber[i]);
    }
    return ((DWORD)abNumber[0] << 24) | ((DWORD)abNumber[1] << 16) | ((DWORD)abNumber[2] << 8) |
           abNumber[3];
}
