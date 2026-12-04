#include "CPMLParser.h"
#include "BSLib/PoolAlloc.h"   // CPoolAlloc<false>::Deallocate (the unlocked pool, 0x402AE0)
#include "gfx/gfxmainframe/StringProcessW.h"
#include "gfx/gfxmainframe/StringLineReaderW.h"
#include <stdlib.h>   // _countof

// List helpers that live in other batches. VC8 forbids __thiscall on a free function, so each
// __thiscall callee is a function pointer of the exact __thiscall type (first parameter is the ECX
// receiver = the list control block). They are unresolved externs in the FAST client_lib.
extern void* (__thiscall* AllocateListHeadNode)(SPMLListCtrl* pList);     // 0x509AF0: allocate the first list head/sentinel node
extern void  (__thiscall* ClearListNodes12)(SPMLListCtrl* pList);        // 0x47E9C0: clear a list, freeing its 12-byte nodes
extern void  (__thiscall* ClearListNodes12B)(SPMLListCtrl* pList);       // 0x9B2740: sibling clear helper (12-byte nodes)
extern void* CreateSecondListSentinel(void);                             // 0x9B3710: create the second list sentinel (no args)

// 0x9B3A30
CPMLParser::CPMLParser()
{
    // vptr installed by the compiler. Original store order preserved. The first factory receives
    // &m_list1 as its receiver and returns the sentinel into m_list1.sentinel.
    m_list1.sentinel = AllocateListHeadNode(&m_list1);
    m_list1.count = 0;
    m_list2.sentinel = CreateSecondListSentinel();
    m_list2.count = 0;
    m_dword1C = 0;
}

// 0x9B2D60
CPMLParser::~CPMLParser()
{
    // Reset the vftable (compiler), then the original clears list1, clears list2 (helper called
    // twice), frees list2's sentinel, clears list1 a second time, and frees list1's sentinel. The
    // redundant repeat clears are preserved exactly.
    m_dword1C = 0;
    ClearListNodes12(&m_list1);
    ClearListNodes12B(&m_list2);
    ClearListNodes12B(&m_list2);
    CPoolAlloc<false>::Deallocate(m_list2.sentinel, 12);
    m_list2.sentinel = 0;
    ClearListNodes12(&m_list1);
    CPoolAlloc<false>::Deallocate(m_list1.sentinel, 12);
    m_list1.sentinel = 0;
}

// 0x9B20F0
int CPMLParser::FindTagStart(const LWString& strText)
{
    LWString::size_type nFirst = strText.find(L'<');
    if (nFirst == LWString::npos)
        return -1;
    LWString::size_type nAfter = strText.find_first_not_of(L'<', nFirst);
    if (nAfter == LWString::npos)
        return -1;
    return (int)nAfter - 1;
}

// 0x9B2140
int CPMLParser::FindTagEnd(const LWString& strText)
{
    return (int)strText.find(L'>');
}

// 0x9B2160
int CPMLParser::ClassifyTag(const LWString& strName, BYTE* pbyKind, DWORD* pdwTagId)
{
    struct STagName
    {
        const wchar_t* pszName;
        BYTE           byKind;
        DWORD          dwTagId;
    };
    static const STagName s_aTags[] =
    {
        { L"sml2",   0,  2 },
        { L"br",     0,  3 },
        { L"p",      0,  4 },
        { L"left",   0,  6 },
        { L"center", 0,  5 },
        { L"right",  0,  7 },
        { L"font",   0,  8 },
        { L"strong", 0,  9 },
        { L"table",  0, 10 },
        { L"tr",     0, 11 },
        { L"td",     0, 12 },
        { L"img",    1, 13 },
        { L"layer",  2, 14 },
    };
    for (int i = 0; i < _countof(s_aTags); ++i)
    {
        if (strName == s_aTags[i].pszName)
        {
            *pbyKind  = s_aTags[i].byKind;
            *pdwTagId = s_aTags[i].dwTagId;
            return 2;
        }
    }
    *pbyKind  = 0;
    *pdwTagId = 0;
    return 0;
}

// 0x9B23E0
int CPMLParser::ClassifyAttribute(DWORD dwTagId, const LWString& strName)
{
    switch (dwTagId)
    {
    case 4:     // p
        if (strName == L"line_margin")  return 12;
        if (strName == L"align")        return 7;
        return strName == L"abs_pos" ? 9 : 0;
    case 8:     // font
        if (strName == L"index")        return 13;
        if (strName == L"color")        return 14;
        if (strName == L"style")        return 15;
        if (strName == L"bgcolor")      return 4;
        return strName == L"abs_pos" ? 9 : 0;
    case 10:    // table
        if (strName == L"width")        return 2;
        if (strName == L"height")       return 3;
        if (strName == L"bgcolor")      return 4;
        if (strName == L"border")       return 16;
        if (strName == L"bordercolor")  return 17;
        if (strName == L"cellpadding")  return 18;
        if (strName == L"align")        return 7;
        return strName == L"valign" ? 8 : 0;
    case 11:    // tr
        if (strName == L"height")       return 3;
        break;
    case 12:    // td
        if (strName == L"width")        return 2;
        if (strName == L"height")       return 3;
        if (strName == L"colspan")      return 19;
        if (strName == L"rowspan")      return 20;
        break;
    case 13:    // img
        if (strName == L"src")          return 21;
        if (strName == L"uv")           return 22;
        if (strName == L"width")        return 2;
        if (strName == L"height")       return 3;
        if (strName == L"set_id")       return 5;
        return strName == L"abs_pos" ? 9 : 0;
    case 14:    // layer
        if (strName == L"area")         return 23;
        if (strName == L"target_id")    return 6;
        return strName == L"like_text" ? 24 : 0;
    default:
        return 0;
    }
    // tr / td: the cell colour and alignment
    if (strName == L"bgcolor")          return 4;
    if (strName == L"align")            return 7;
    return strName == L"valign" ? 8 : 0;
}

// 0x9B3090
DWORD CPMLParser::ParseFontStyle(CStringProcessW* pReader)
{
    STRING_SEPARATORS_W separators;
    separators.AddSeparator(L'|').AddSeparator(L'"');

    LWString strWord;
    DWORD dwStyle = 0;
    for (;;)
    {
        pReader->ReadToken(&strWord, &separators, false, false);
        if (pReader->m_nPos < pReader->m_nLen)
            ++pReader->m_nPos;      // over the separator

        if (strWord == L"shadow")
            dwStyle |= 0x01;
        else if (strWord == L"bold")
            dwStyle |= 0x02;
        else if (strWord == L"blur")
            dwStyle |= 0x04;
        else if (strWord == L"outline")
            dwStyle |= 0x08;
        else if (strWord == L"underline")
            dwStyle |= 0x10;
        else if (strWord == L"glow")
            dwStyle |= 0x20;
        else if (strWord == L"italic")
            dwStyle |= 0x40;
        else
            break;

        if (separators.chLast != L'|')
            break;
    }
    return dwStyle;
}

// 0x9B3AA0
BOOL CPMLParser::IsSml2Text(const LWString& strText)
{
    if (strText.size() <= 13)
        return FALSE;
    // BUG(CL-1900): the closing-tag test is find() != 0, so a text without "</sml2>" passes too.
    return strText.substr(0, 6) == L"<sml2>" && strText.find(L"</sml2>") != 0;
}

// 0x9B3B60
void CPMLParser::NormalizeMarkupWhitespace(LWString* pstrText)
{
    // The line reader works in place on the string's own buffer.
    CStringLineReaderW reader(FALSE, TRUE);
    reader.Attach(const_cast<wchar_t*>(pstrText->c_str()), (int)pstrText->size());

    STRING_SEPARATORS_W separators;
    separators.AddSeparator(L'\r').AddSeparator(L'\t').AddSeparator(L'\n');

    LWString strResult;
    LWString strPiece;
    CStringProcessW* pLine = reader.NextNonEmptyLine();
    while (pLine)
    {
        pLine->ReadToken(&strPiece, &separators, false, false);
        if (pLine->m_nPos < pLine->m_nLen)
            ++pLine->m_nPos;        // over the separator
        strResult.append(strPiece);
        if (separators.chLast != L'\t' && separators.chLast != L'\n' && separators.chLast != L'\r')
            pLine = reader.NextNonEmptyLine();
    }
    *pstrText = strResult;
}

// 0x9B3E40
BOOL CPMLParser::ExtractNextMarkupToken(LWString* pstrText, LWString* pstrToken)
{
    int nStart = FindTagStart(*pstrText);
    if (nStart == 0)
    {
        int nEnd = FindTagEnd(*pstrText);
        if (nEnd != -1)
        {
            *pstrToken = pstrText->substr(1, nEnd - 1);
            pstrText->erase(0, nEnd + 1);
            return TRUE;
        }
    }
    else if (nStart != -1)
    {
        *pstrToken = pstrText->substr(0, nStart);
        pstrText->erase(0, nStart);
        return FALSE;
    }
    *pstrToken = *pstrText;
    pstrText->clear();
    return FALSE;
}
