#include "CNIFTextBox.h"
#include "CNGFontTexture.h"                     // the window's text layout, the rows' laid-out texts
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // vswprintf_s
#include <stdarg.h>                             // va_list
#include <new>                                  // placement new

// --- runtime-class records ---
// 0x0115E070 (registered at 0xD649B0): "CNIFTextBox", sizeof 0x3B8, base CNIFListCtrl.
SGWndRuntimeClass g_CNIFTextBoxRuntimeClass("CNIFTextBox", CNIFTextBox::CreateObject, CNIFTextBox::DestroyObject,
                                            &g_CNIFListCtrlRuntimeClass, sizeof(CNIFTextBox), 0);

// 0xE15F08: the CNIFTextBox message map: message 5 -> RebuildLines (0x4805C0), filled by the dynamic
// initializer 0xD649C0 and walked by the unported dispatcher.
extern BYTE g_CNIFTextBoxMessageMap_E15F08;

// 0x0115DD73: the sriflib line-break option handed to the text layout (break anywhere, not only after
// a space); the IF box uses SClientSettings::by12C.
extern BYTE g_byNIFBreakAnywhere;

// --- the embedded / rows' CNGFontTexture (unported members) ---
// 0x475D10: colour of state nState (0 normal; 1 hover; 2 pressed; 3 disabled).
extern void (__thiscall* CNGFontTexture_SetStateColor)(CNGFontTexture* pFont, int nState, DWORD dwColor); // 0x475D10
// 0x477430: the state flags of state nState (5: all).
extern void (__thiscall* CNGFontTexture_InitializeFontFlags)(CNGFontTexture* pFont, int nState,
                                                             DWORD dwFlags);                         // 0x477430
// 0x4762A0 (font in EAX): the packed extent of the glyph ' ' in style nStyle: width in the high word.
extern DWORD (__thiscall* CNGFontTexture_MeasureSpace)(CNGFontTexture* pFont, int nStyle);             // 0x4762A0
// 0x476580 (font and the option pushed): lay out pszText up to the wrap width, the first line only;
// returns where the next line starts, NULL when the whole text fitted.
extern const wchar_t* (__thiscall* CNGFontTexture_LayoutText)(CNGFontTexture* pFont, const wchar_t* pszText,
                                                              int bBreakAnywhere);                   // 0x476580
// 0x477800 (font pushed, the string in EBX): the laid-out text as a wide string.
extern void (__thiscall* CNGFontTexture_GetText)(CNGFontTexture* pFont, LWString* pOut);                // 0x477800

namespace
{
    const size_t FORMAT_BUFFER_CHARS   = 0x400;       // SetTextFormatted's stack buffer (wide characters)
    const int    kUnboundedWidth       = 0x7FFFFFFF;  // the wrap width without m_bWrapToWidth
    const int    kIndentPixels         = 20;          // the indent of a wrapped continuation line
    const DWORD  kDisabledTextColor    = 0xFFB4B4B4;  // the rows' colour slot 3
    const DWORD  kSetTextMaskValue     = 1;           // SetText's state slot 5 value

    enum
    {
        COLOR_SLOT_NORMAL   = 0,
        COLOR_SLOT_HOVER    = 1,
        COLOR_SLOT_SELECTED = 2,
        COLOR_SLOT_DISABLED = 3,
        STATE_ALL           = 5,
    };
}

// 0x480360
CNIFTextBox::CNIFTextBox()   // : CNIFListCtrl() (0x483200); m_lines empty
{
    m_byInputOption = 1;
    m_bWrapToWidth = 1;
    m_bTrimWrappedLines = 0;
    m_bIndentWrappedLines = 0;
    m_bySelectionOption = 0;
    m_byTextFlag = 0;
}

// 0x480460 (scalar deleting 0x480400, CNIFTextBoard thunk 0x481E30)
CNIFTextBox::~CNIFTextBox()
{
    // m_lines, then ~CNIFListCtrl (0x483390) - implicit.
}

// 0x4802C0
CNIFTextBox* CNIFTextBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFTextBox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFTextBox();
}

// 0x480330
void CNIFTextBox::DestroyObject(CNIFTextBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFTextBox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x4802A0)
void* CNIFTextBox::GetClassMetadataAddress()
{
    return &g_CNIFTextBoxRuntimeClass;
}

// slot 1 (0x4802B0): the dword at record+0x0C (0x115E07C).
int CNIFTextBox::GetClassMetadataValue()
{
    return (int)g_CNIFTextBoxRuntimeClass.pParent;
}

// slot 3 (0x480350)
void* CNIFTextBox::GetSharedDispatchMetadata()
{
    return &g_CNIFTextBoxMessageMap_E15F08;
}

// slot 10 (0x4804F0)
char CNIFTextBox::OnCreate(int /*nParam*/)
{
    Clear();
    return 1;
}

// slot 13 (0x480590)
int CNIFTextBox::DispatchEnabledPhases()
{
    return CNIFListCtrl::DispatchEnabledPhases();
}

// slot 17 (0x4805B0)
char CNIFTextBox::DispatchInputTree(MSG* pMsg)
{
    return CNIFListCtrl::DispatchInputTree(pMsg);
}

// slot 21 (0x480560)
int CNIFTextBox::SetExtentAlias(int cx, int cy)
{
    CGWndBase::SetExtentAlias(cx, cy);
    RebuildGeometry();
    LayoutBorderWindows();
    // The original returns what LayoutBorderWindows left in EAX; no caller reads it.
    return 0;
}

// slot 22 (0x480510)
int CNIFTextBox::SetExtent(int cx, int cy)
{
    SetExtentAlias(cx, cy);
    SyncScrollBarOrTrim();
    return 0;
}

// slot 47 (0x4806A0)
char CNIFTextBox::SetText(const wchar_t* pszText)
{
    if ( !pszText )
        return 0;
    LWString strText(pszText);
    if ( !strText.empty() )
    {
        const DWORD dwColor = (DWORD)m_font.m_config10;   // the window's text colour
        Clear();
        AddTextW(strText, 0, dwColor, dwColor, dwColor, 0, kSetTextMaskValue);
    }
    return 1;
}

// slot 51 (0x4805A0)
void CNIFTextBox::VirtualHook51(int /*nParam1*/, int /*nParam2*/, int /*nParam3*/, int /*nParam4*/)
{
}

// slot 52 (0x480620)
char CNIFTextBox::SetTextFormatted(const wchar_t* pszFormat, ...)
{
    if ( !pszFormat )
        return 0;
    wchar_t szBuffer[FORMAT_BUFFER_CHARS];
    va_list args;
    va_start(args, pszFormat);
    vswprintf_s(szBuffer, FORMAT_BUFFER_CHARS, pszFormat, args);
    va_end(args);
    CNIFTextBox::SetText(szBuffer);
    return 1;
}

// 0x481210
char CNIFTextBox::Clear()
{
    DeleteAllItems();
    m_lines.clear();
    return 1;
}

// 0x4805C0
void CNIFTextBox::RebuildLines(int /*nParam1*/, int /*nParam2*/, int /*nParam3*/)
{
    DeleteAllItems();
    for ( LList<SIFTextBoxLine>::Type::iterator it = m_lines.begin(); it != m_lines.end(); ++it )
        AppendWrappedLine(&*it);
}

// The common tail of AddTextW (0x4810C0) and AddLine (0x480F80).
char CNIFTextBox::StoreAndAppendLine(const SIFTextBoxLine& line)
{
    m_lines.push_back(line);
    if ( m_lines.size() > (size_t)m_nMaxItems )
        m_lines.erase(m_lines.begin());
    return AppendWrappedLine(&line);
}

// 0x4810C0
char CNIFTextBox::AddTextW(const LWString& strText, DWORD dwData, DWORD dwColor, DWORD dwHoverColor,
                           DWORD dwSelectedColor, DWORD dw30, DWORD dwMaskValue)
{
    SIFTextBoxLine line;
    line.strText.assign(strText, 0, LWString::npos);
    line.dwData = dwData;
    line.dwColor = dwColor;
    line.dwMaskValue = dwMaskValue;
    line.dwHoverColor = dwHoverColor;
    line.dwSelectedColor = dwSelectedColor;
    line.dw30 = dw30;
    return StoreAndAppendLine(line);
}

// 0x480F80
char CNIFTextBox::AddLine(const SIFTextBoxLine& source)
{
    // Only the text, value, colour and state value of the source are read (a 0x28-byte record).
    // BUG(CL-2109): the original copies the text bitwise into its local record and frees the copy's
    // heap buffer on return, so a source text of 8 or more characters loses its buffer. Copied here.
    SIFTextBoxLine line;
    line.strText = source.strText;
    line.dwData = source.dwData;
    line.dwColor = source.dwColor;
    line.dwMaskValue = source.dwMaskValue;
    line.dwHoverColor = source.dwColor;
    line.dwSelectedColor = source.dwColor;
    line.dw30 = (DWORD)m_font.m_provider;   // stored, not read
    return StoreAndAppendLine(line);
}

// 0x4807A0
char CNIFTextBox::SetTextColored(const LWString& strText, DWORD dwColor, DWORD dwMaskValue)
{
    Clear();
    AddTextW(strText, 0, dwColor, dwColor, dwColor, 0, dwMaskValue);
    return 1;
}

// 0x480820
char CNIFTextBox::AppendWrappedLine(const SIFTextBoxLine* pLine)
{
    CNGFontTexture& font = m_font;
    font.RecoverFontContents();
    CNGFontTexture_InitializeFontFlags(&font, STATE_ALL, pLine->dwMaskValue);

    int nWidth = kUnboundedWidth;
    if ( m_bWrapToWidth )
    {
        SIZE size;
        GetSize(&size);
        nWidth = size.cx;
    }
    font.m_wrapWidth = (unsigned)nWidth;
    // The indent: as many spaces as make up 20 pixels (at least one).
    const int nSpaceWidth = (int)(CNGFontTexture_MeasureSpace(&font, font.m_flagMask4) >> 16);
    int nIndentSpaces = kIndentPixels / nSpaceWidth;
    if ( nIndentSpaces < 1 )
        nIndentSpaces = 1;

    const wchar_t* pszSource = pLine->strText.c_str();
    LWString strSourceLine;
    while ( pszSource )
    {
        // One source line: up to a line break or the end of the text.
        strSourceLine.clear();
        for ( ;; )
        {
            wchar_t ch = *pszSource++;
            if ( ch == L'\0' )
            {
                pszSource = NULL;
                break;
            }
            if ( ch == L'\n' )
                break;
            if ( ch == L'\r' )
                continue;
            if ( ch == L'\\' )
            {
                if ( *pszSource == L'n' )
                {
                    ++pszSource;
                    break;
                }
                if ( *pszSource == L'\n' )
                    ++pszSource;
                continue;
            }
            strSourceLine.append(1, ch);
        }

        // Its rows: the first starts a row group; the next ones are its wrapped continuation.
        bool bFirstRow = true;
        const wchar_t* pszRow = strSourceLine.c_str();
        for ( ;; )
        {
            LWString strRow;
            if ( m_bTrimWrappedLines && !bFirstRow )
            {
                while ( *pszRow == L' ' )
                    ++pszRow;
            }

            const wchar_t* pszRest;
            if ( m_bIndentWrappedLines && !bFirstRow )
            {
                font.m_wrapWidth = (unsigned)(nWidth - nSpaceWidth * nIndentSpaces);
                pszRest = CNGFontTexture_LayoutText(&font, pszRow, g_byNIFBreakAnywhere);
                CNGFontTexture_GetText(&font, &strRow);
                for ( int i = 0; i < nIndentSpaces; ++i )
                    strRow.insert(strRow.begin(), L' ');
            }
            else
            {
                font.m_wrapWidth = (unsigned)nWidth;
                pszRest = CNGFontTexture_LayoutText(&font, pszRow, g_byNIFBreakAnywhere);
                CNGFontTexture_GetText(&font, &strRow);
            }

            SNIFListItem item;
            item.CreateText(reinterpret_cast<void*>(m_fontContextHandle), pLine->dwColor, strRow,
                            pLine->dwMaskValue);
            item.dwData = pLine->dwData;
            item.byId = bFirstRow ? (BYTE)SNIFListItem::ID_GROUP_START : 0;
            CNGFontTexture_SetStateColor(item.pFont, COLOR_SLOT_NORMAL, pLine->dwColor);
            CNGFontTexture_SetStateColor(item.pFont, COLOR_SLOT_HOVER, pLine->dwHoverColor);
            CNGFontTexture_SetStateColor(item.pFont, COLOR_SLOT_SELECTED, pLine->dwSelectedColor);
            CNGFontTexture_SetStateColor(item.pFont, COLOR_SLOT_DISABLED, kDisabledTextColor);
            InsertItem(-1, &item);

            bFirstRow = false;
            if ( !pszRest )
                break;
            pszRow = pszRest;
        }
    }
    return 1;
}
