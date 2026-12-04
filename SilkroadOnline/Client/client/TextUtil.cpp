#include "TextUtil.h"

// 0x8C1350
void InsertThousandsSeparators(LWString* pText, int nGroupDigits)
{
    int nCount = (int)pText->size();
    if ( nCount <= nGroupDigits || !nGroupDigits )
        return;

    LWString::size_type nPos = 0;
    if ( (*pText)[0] == L'-' )
    {
        ++nPos;
        // BUG(CL-2103): the sign is counted as one more digit instead of one less, so a negative
        // number is grouped from the wrong end and the insert loop can step past the end.
        ++nCount;
    }
    if ( nCount <= nGroupDigits )
        return;

    if ( nCount % nGroupDigits )
    {
        nPos += nCount % nGroupDigits;
        pText->insert(nPos, 1, L',');
        ++nPos;
    }
    nPos += nGroupDigits;
    while ( nPos != pText->size() )
    {
        pText->insert(nPos, 1, L',');
        nPos += nGroupDigits + 1;
    }
}

// 0x8C1660
void AssignLowercase(LWString* pstrOut, const wchar_t* psz)
{
    pstrOut->clear();
    for ( ; *psz; ++psz )
    {
        wchar_t ch = *psz;
        if ( ch >= L'A' && ch <= L'Z' )
            ch += L'a' - L'A';
        pstrOut->append(1, ch);
    }
}

// 0x8C16B0
void LowercaseMultibyteString(LString* pstrOut, const char* psz)
{
    pstrOut->clear();
    while ( *psz )
    {
        char ch = *psz++;
        if ( ch >= 0 )
        {
            if ( ch >= 'A' && ch <= 'Z' )
                ch += 'a' - 'A';
            pstrOut->append(1, ch);
        }
        else
        {
            pstrOut->append(1, ch);
            pstrOut->append(1, *psz++);     // the trail byte
        }
    }
}
