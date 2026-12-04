#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"   // LWString

class CStringProcessW;
// CPMLParser (RTTI .?AVCPMLParser@@, vftable 0x00DE1A64, 1 slot = scalar deleting destructor
// 0x9B38F0). Polymorphic root, no base. Object size 0x20. It owns two intrusive list control
// blocks (+0x04 and +0x10), each a self-linked sentinel plus a count; the sentinels are created by
// list-factory helpers in the constructor and freed (12-byte pool blocks) in the destructor. The
// list element type is not needed here (only the sentinels and the clear helpers are touched), so
// it is not modelled. The dword at +0x1C is zero-initialised.
struct SPMLListCtrl
{
    DWORD  header;     // +0x00 of the block; set by the factory helper
    void*  sentinel;   // +0x04 of the block; the self-linked list sentinel node (12 bytes)
    DWORD  count;      // +0x08 of the block; element count
};

class CPMLParser
{
public:
    // 0x9B3A30: install the vftable, create both list sentinels, zero both counts and +0x1C. The
    // original wraps this in exception-cleanup EH that releases the first sentinel if the second
    // factory throws.
    CPMLParser();
    // 0x9B2D60: reset the vftable, clear both lists and free both sentinels.
    virtual ~CPMLParser();

    // --- markup lexer helpers (free functions of the parser's source file; static here) ---------
    // 0x9B20F0: index of the last '<' of the first run of '<' (the end of the plain text before
    // the next tag), -1 when there is none.
    static int FindTagStart(const LWString& strText);
    // 0x9B2140: index of the first '>', -1 when there is none.
    static int FindTagEnd(const LWString& strText);
    // 0x9B2160: the tag id (2..14) and kind (0 generic, 1 <img>, 2 <layer>) of a tag name. Returns
    // 2 when the name is known, else 0 (both outputs 0).
    static int ClassifyTag(const LWString& strName, BYTE* pbyKind, DWORD* pdwTagId);
    // 0x9B23E0: the attribute id (2..24) of an attribute name on a tag id; 0 when not allowed there.
    static int ClassifyAttribute(DWORD dwTagId, const LWString& strName);
    // 0x9B3090: the font style flags of a '|'-separated style value (shadow 0x01, bold 0x02,
    // blur 0x04, outline 0x08, underline 0x10, glow 0x20, italic 0x40), read up to the closing '"'.
    static DWORD ParseFontStyle(CStringProcessW* pReader);
    // 0x9B3AA0: the text is a markup document (longer than 13 characters, starts with "<sml2>").
    static BOOL IsSml2Text(const LWString& strText);
    // 0x9B3B60: drop every CR, TAB and LF from the text.
    static void NormalizeMarkupWhitespace(LWString* pstrText);
    // 0x9B3E40: cut the next token off the front of the text into *pstrToken: a tag (its text
    // between '<' and '>'; returns TRUE) or the plain text before the next tag (FALSE). Text
    // without a tag is moved whole.
    static BOOL ExtractNextMarkupToken(LWString* pstrText, LWString* pstrToken);

public:
    SPMLListCtrl m_list1;     // +0x04
    SPMLListCtrl m_list2;     // +0x10
    DWORD        m_dword1C;   // +0x1C
};

C_ASSERT(sizeof(CPMLParser) == 0x20);
C_ASSERT(offsetof(CPMLParser, m_list1)   == 0x04);
C_ASSERT(offsetof(CPMLParser, m_list2)   == 0x10);
C_ASSERT(offsetof(CPMLParser, m_dword1C) == 0x1C);
