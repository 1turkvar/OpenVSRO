#include "CTextBoard.h"

// CTextBoard wave 1 — only the self-contained leaf members are defined here. The destructor, the x87
// fade chain (UpdateFade and the non-virtual SetFadeElapsed/AdvanceFadeElapsed), Render, the two
// layout-value setters, the texture setters (slots 12-16) and the constructor are declared but left
// for later waves, because their bodies cross the embedded CGFontTexture, the texture-cache manager,
// by-value 0x1C string arguments, x87 rounding-control manipulation or EH unwind funclets.

// slot 3: 0x4F4CC0 — raw body is a single `ret`; an empty hook that preserves EAX.
void CTextBoard::OnLayoutChanged()
{
}

// slot 4: 0x4F4CD0 — empty hook.
void CTextBoard::DrawText()
{
}

// slot 7: 0x655AD0 — empty hook.
void CTextBoard::OnFadeComplete()
{
}

// slot 10: 0x4F4D20 — empty hook.
void CTextBoard::OnTextBoardEvent()
{
}

// slot 11: 0x655AF0 — empty hook.
void CTextBoard::DrawPrimaryTexture()
{
}

// slot 8: 0x655AE0 — return the current-alpha byte at +0xA9.
unsigned char CTextBoard::GetAlpha()
{
    return m_currentAlpha;
}

// slot 9: 0x655460 — store the current-alpha byte at +0xA9 and return it.
unsigned char CTextBoard::SetAlpha(unsigned char alpha)
{
    m_currentAlpha = alpha;
    return alpha;
}

// 0x6553D0 — OR the mask into the flags and return the updated DWORD.
int CTextBoard::AddFlags(int mask)
{
    m_flags |= mask;
    return m_flags;
}

// 0x655410 — zero the flags and return 0.
int CTextBoard::ClearFlags()
{
    m_flags = 0;
    return 0;
}

// 0x655420 — return whether any requested flag bit is set (the original defines AL only).
bool CTextBoard::HasAnyFlags(int mask)
{
    return (mask & m_flags) != 0;
}
