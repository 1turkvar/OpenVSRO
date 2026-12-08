#pragma once

#include <windows.h>
#include <stdlib.h>
#include <string>

#include "Tools/ServiceManager/Framework/SMLog.h"

// IP addresses as the IPBlock plugin shows them: "a.b.c.d" with the first number in the high
// byte (the IPM_GETADDRESS order).

// 0x10002EE0
std::string IP_ToString(DWORD dwIP);
// 0x10002D40: the four numbers between the dots (a number that is not numeric is logged and
// counts as 0).
DWORD IP_FromString(const std::string& strIP);

// 0x100032B0 (DWORD) / 0x10003320 (BYTE): the text as a number. A text with a character other
// than "-0123456789" is logged and fails; "0" gives 0; otherwise atol, which fails when it
// gives 0.
template <typename T>
bool StringToNumber(const std::string& strText, T* pValue)
{
    if (strText.find_first_not_of("-0123456789") != std::string::npos)
    {
        SMLog(SM_LOG_WARNING, "[%s] - Not Numeric!", strText.c_str());
        return false;
    }
    if (strText.compare("0") == 0)
    {
        *pValue = 0;
        return true;
    }
    *pValue = (T)atol(strText.c_str());
    return *pValue != 0;
}
