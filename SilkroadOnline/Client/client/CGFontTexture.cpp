#include "CGFontTexture.h"

// The members of CGFontTexture ported so far (the class is declared in CGFontTexture.h; its other
// members are still the original's).

// 0x8B2B70
void CGFontTexture::SetAllColorSlots(DWORD dwColor)
{
    m_adwColorSlot[0] = dwColor;
    m_adwColorSlot[1] = dwColor;
    m_adwColorSlot[2] = dwColor;
    m_adwColorSlot[3] = dwColor;
    m_dwDefaultColor = dwColor;
}
