#include "CTextStringManager.h"
#include "StringConvert.h"                      // WideToLString

// The members of CTextStringManager ported so far (the class is declared in CTextStringManager.h).

// 0x8C9C30
const LWString* CTextStringManager::GetText(const wchar_t* pszKey)
{
    LString strKey = WideToLString(pszKey);
    return GetTextEntry(strKey);
}

// 0x8C9BB0
const LWString* CTextStringManager::GetText(const LWString& strKey)
{
    LString strNarrowKey = WideToLString(strKey);
    return GetTextEntry(strNarrowKey);
}
