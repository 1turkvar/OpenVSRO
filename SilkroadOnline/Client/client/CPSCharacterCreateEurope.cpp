#include "CPSCharacterCreateEurope.h"
#include <string.h>   // wcslen / wcsncmp

// 0x854790
int FindWideSubstring(const wchar_t* psz, const wchar_t* pszFind)
{
    const size_t nFind = wcslen(pszFind);
    if ( !*psz )
        return -1;
    const wchar_t* pch = psz;
    while ( wcsncmp(pch, pszFind, nFind) )
    {
        pch = CharNextW(pch);
        if ( !*pch )
            return -1;
    }
    return (int)((const char*)pch - (const char*)psz);
}
