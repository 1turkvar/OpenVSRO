#include "client/StringConvert.h"

// 0x4FC870. The second call converts into the string's buffer with room for nLen bytes, so the
// terminator does not fit (the string keeps its own).
int WideToMulti(LPCWSTR psz, LString* pstrOut)
{
    unsigned int nLen = WideCharToMultiByte(CP_ACP, 0, psz, -1, NULL, 0, NULL, NULL) - 1;
    unsigned int nSize = pstrOut->size();
    if (nLen > nSize)
        pstrOut->append(nLen - nSize, 0);
    else
        pstrOut->erase(nLen);
    WideCharToMultiByte(CP_ACP, 0, psz, -1, const_cast<char*>(pstrOut->c_str()), nLen, NULL, NULL);
    return nLen;
}

// 0x4FC8E0
LString WideToLString(LPCWSTR psz)
{
    LString str;
    WideToMulti(psz, &str);
    return str;
}

// 0x4FC950
LString WideToLString(const LWString& str)
{
    LString strOut;
    WideToMulti(str.c_str(), &strOut);
    return strOut;
}
