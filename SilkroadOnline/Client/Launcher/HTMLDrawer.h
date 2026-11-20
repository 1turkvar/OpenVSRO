#pragma once

// The small HTML renderer of the notice window (CArticleWindow): the notice text is laid out
// into atoms (runs of text in one font, with their rectangle and line) and drawn from a line on.
// Atoms that are links also sit in a second array; the window highlights them under the mouse
// and opens their URL on a click.
//
// The layout code (0x44c140 .. 0x44ff00: tag parser, line breaking, CHTMLFont) is in another part
// of the port; the members marked "layout part" are declared here for it.

// Font of an atom (vftable of CHTMLFont, 0x20 bytes). Layout part: all members.
class CHTMLFont
{
public:
    // 0x44fda0: face UIC_STT_FONTNAME, 6 points, DEFAULT_CHARSET.
    CHTMLFont();
    // 0x44fe80
    CHTMLFont(const CHTMLFont& font);
    // 0x44fc40 (deleting 0x44fc70)
    virtual ~CHTMLFont();
    // 0x44ff00 (field copy 0x44fc90)
    CHTMLFont& operator=(const CHTMLFont& font);

    // 0x44fce0: a new CFont of this font for pDC (the caller deletes it).
    CFont* CreateFont(CDC* pDC) const;

    CString     m_strFace;          // +4
    double      m_dSize;            // +8   points
    bool        m_bBold;            // +10
    bool        m_bItalic;          // +11
    bool        m_bUnderline;       // +12
    WORD        m_wCharSet;         // +14
    COLORREF    m_crColor;          // +18
    int         m_n1C;              // +1C
};

C_ASSERT(FIELD_OFFSET(CHTMLFont, m_dSize) == 0x08);
C_ASSERT(FIELD_OFFSET(CHTMLFont, m_wCharSet) == 0x14);
C_ASSERT(FIELD_OFFSET(CHTMLFont, m_crColor) == 0x18);
C_ASSERT(sizeof(CHTMLFont) == 0x20);

// One run of text (vftable 0x4959bc: CObject's GetRuntimeClass and Serialize; members up to
// 0x4C).
class CHTMLAtom : public CObject
{
public:
    // 0x44b750. The rectangle is left uninitialised.
    CHTMLAtom();
    // 0x44b960
    CHTMLAtom(const CHTMLAtom& atom);
    // 0x44b800 (deleting 0x44b8a0): the generated one.

    CString     m_strText;          // +4
    CHTMLFont   m_Font;             // +8
    CRect       m_rc;               // +28  in the layout's coordinates
    int         m_n38;              // +38  y the rectangle was laid out for (OffsetAtoms)
    WORD        m_w3C;              // +3C
    int         m_nLine;            // +40
    CString     m_strLink;          // +44  URL of a link atom
    bool        m_bHover;           // +48  link under the mouse
};

C_ASSERT(FIELD_OFFSET(CHTMLAtom, m_Font) == 0x08);
C_ASSERT(FIELD_OFFSET(CHTMLAtom, m_rc) == 0x28);
C_ASSERT(FIELD_OFFSET(CHTMLAtom, m_nLine) == 0x40);
C_ASSERT(FIELD_OFFSET(CHTMLAtom, m_bHover) == 0x48);

// The renderer (vftable 0x4959cc, 0x3C bytes), a member of CArticleWindow.
class CHTMLDrawer
{
public:
    // 0x44bc30
    CHTMLDrawer();
    // 0x44ba80 (deleting 0x44bc90): deletes the atoms of m_arrLines.
    virtual ~CHTMLDrawer();

    // 0x44fb10 (layout part): lays strText out in prcView with pFont as the base font.
    int SetText(CDC* pDC, const CString& strText, CHTMLFont* pFont, LPCRECT prcView, WORD w);

    // 0x44c120: the atoms of m_arrLines from nLine on, links under the mouse in crHover (and
    // underlined when bUnderline).
    void Draw(CDC* pDC, int nLine, COLORREF crHover, bool bUnderline);
    // 0x44be10: rectangle of the atom of line nLine.
    bool GetLineRect(int nLine, LPRECT prc);
    // 0x44bd10: the link atom under *ppt (*ppAtom is the last one tested).
    bool GetLinkAt(const POINT* ppt, CHTMLAtom** ppAtom);
    // 0x44bda0: marks pAtom (NULL: none) as the hovered link; the rectangles of the links that
    // changed are added to *prcDirty. True when one changed.
    bool SetHover(CHTMLAtom* pAtom, LPRECT prcDirty);

    // 0x44bb00: pszText as a decimal number when it is nothing else (spaces and tabs around
    // allowed), else 0.
    static int ParseNumber(char* pszText);
    // 0x44bcb0: moves the atoms from nFirst on vertically so that they sit at y nY.
    static void OffsetAtoms(CObArray* pAtoms, int nY, int nFirst);
    // 0x44fbf0 (layout part): deletes the atoms of pAtoms and empties it.
    static void DeleteAtoms(CObArray* pAtoms);

protected:
    // 0x44bee0
    void DrawAtoms(CDC* pDC, int nLine, CObArray* pAtoms, COLORREF crHover, bool bUnderline);

public:
    CRect       m_rcView;           // +4   set by SetText
    CObArray    m_arrLines;         // +14  all atoms (owned)
    CObArray    m_arrLinks;         // +28  the link atoms
};

C_ASSERT(FIELD_OFFSET(CHTMLDrawer, m_arrLines) == 0x14);
C_ASSERT(FIELD_OFFSET(CHTMLDrawer, m_arrLinks) == 0x28);
C_ASSERT(sizeof(CHTMLDrawer) == 0x3C);
