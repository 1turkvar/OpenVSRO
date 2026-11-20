#include "Launcher/StdAfx.h"

#include "Launcher/HTMLDrawer.h"

#include <stdlib.h>

CHTMLAtom::CHTMLAtom()
{
    m_nLine = 0;
    m_n38 = 0;
    m_w3C = 0;
    m_bHover = false;
}

CHTMLAtom::CHTMLAtom(const CHTMLAtom& atom)
    : CObject()
{
    m_strText = atom.m_strText;
    m_Font = atom.m_Font;
    m_rc.left = atom.m_rc.left;
    m_rc.top = atom.m_rc.top;
    m_rc.right = atom.m_rc.right;
    m_rc.bottom = atom.m_rc.bottom;
    m_n38 = atom.m_n38;
    m_w3C = atom.m_w3C;
    m_nLine = atom.m_nLine;
    m_strLink = atom.m_strLink;
    m_bHover = atom.m_bHover;
}

CHTMLDrawer::CHTMLDrawer()
{
}

CHTMLDrawer::~CHTMLDrawer()
{
    DeleteAtoms(&m_arrLines);
}

int CHTMLDrawer::ParseNumber(char* pszText)
{
    char* p = pszText;
    while (*p == ' ' || *p == '\t')
        ++p;
    char chFirst = *p;
    char* pszEnd;
    int nValue = strtol(p, &pszEnd, 10);
    if (nValue == 0 && chFirst != '0')
        return 0;
    p = pszEnd;
    while (*p == ' ' || *p == '\t')
        ++p;
    return *p == 0 ? nValue : 0;
}

void CHTMLDrawer::OffsetAtoms(CObArray* pAtoms, int nY, int nFirst)
{
    for (int i = nFirst; i < pAtoms->GetSize(); ++i)
    {
        CHTMLAtom* pAtom = (CHTMLAtom*)pAtoms->GetAt(i);
        if (pAtom->m_n38 != nY)
            OffsetRect(&pAtom->m_rc, 0, nY - pAtom->m_n38);
    }
}

bool CHTMLDrawer::GetLinkAt(const POINT* ppt, CHTMLAtom** ppAtom)
{
    for (int i = 0; i < m_arrLinks.GetSize(); ++i)
    {
        CHTMLAtom* pAtom = (CHTMLAtom*)m_arrLinks.GetAt(i);
        *ppAtom = pAtom;
        CRect rc(pAtom->m_rc);
        if (PtInRect(&rc, *ppt))
            return true;
    }
    return false;
}

bool CHTMLDrawer::SetHover(CHTMLAtom* pAtom, LPRECT prcDirty)
{
    bool bChanged = false;
    for (int i = 0; i < m_arrLinks.GetSize(); ++i)
    {
        CHTMLAtom* pLink = (CHTMLAtom*)m_arrLinks.GetAt(i);
        if (pLink == pAtom)
        {
            if (pLink->m_bHover)
                continue;
            pLink->m_bHover = true;
        }
        else
        {
            if (!pLink->m_bHover)
                continue;
            pLink->m_bHover = false;
        }
        UnionRect(prcDirty, prcDirty, &pLink->m_rc);
        bChanged = true;
    }
    return bChanged;
}

bool CHTMLDrawer::GetLineRect(int nLine, LPRECT prc)
{
    for (int i = 0; i < m_arrLines.GetSize(); ++i)
    {
        CHTMLAtom* pAtom = (CHTMLAtom*)m_arrLines.GetAt(i);
        if (pAtom->m_nLine == nLine)
        {
            prc->left = pAtom->m_rc.left;
            prc->top = pAtom->m_rc.top;
            prc->right = pAtom->m_rc.right;
            prc->bottom = pAtom->m_rc.bottom;
            return true;
        }
    }
    return false;
}

void CHTMLDrawer::DrawAtoms(CDC* pDC, int nLine, CObArray* pAtoms, COLORREF crHover,
                            bool bUnderline)
{
    CFont* pFont = NULL;
    CFont* pOldFont = NULL;
    // BUG(LD-146): set by the first atom drawn, but restored also when none was.
    COLORREF crOld;
    pDC->SetBkMode(TRANSPARENT);

    RECT rcLine;
    if (!GetLineRect(nLine, &rcLine))
        return;
    int nScroll = rcLine.top - m_rcView.top;
    // The atoms are taken from index nLine on.
    for (int i = nLine; i < pAtoms->GetSize(); ++i)
    {
        CHTMLAtom* pAtom = (CHTMLAtom*)pAtoms->GetAt(i);
        if (pAtom->m_nLine < nLine)
            continue;

        CHTMLFont font(pAtom->m_Font);
        if (pAtom->m_bHover)
        {
            font.m_crColor = crHover;
            font.m_bUnderline = bUnderline;
        }
        CFont* pNewFont = font.CreateFont(pDC);
        if (pFont)
        {
            pDC->SelectObject(pNewFont);
            delete pFont;
            pFont = pNewFont;
            pDC->SetTextColor(font.m_crColor);
        }
        else
        {
            pFont = pNewFont;
            pOldFont = pDC->SelectObject(pNewFont);
            crOld = pDC->SetTextColor(font.m_crColor);
        }

        RECT rc;
        CopyRect(&rc, &pAtom->m_rc);
        rc.top -= nScroll;
        rc.bottom -= nScroll;
        if (m_rcView.bottom > rc.bottom)
            pDC->DrawText(pAtom->m_strText, pAtom->m_strText.GetLength(), &rc,
                          DT_SINGLELINE | DT_NOPREFIX);
    }

    pDC->SelectObject(pOldFont);
    pDC->SetTextColor(crOld);
    if (pFont)
        delete pFont;
}

void CHTMLDrawer::Draw(CDC* pDC, int nLine, COLORREF crHover, bool bUnderline)
{
    DrawAtoms(pDC, nLine, &m_arrLines, crHover, bUnderline);
}
