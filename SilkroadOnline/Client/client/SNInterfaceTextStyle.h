#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SNInterfaceTextStyle: the four text-style bytes of a sriflib interface layout entry (layout file
// record +0x398, copied as one dword into SNInterfaceRecord +0xB0). CNInterfaceManager::
// CreateInterfaceWindow applies them to the new window's text board font (CNGFontTexture state flags
// via selector 5 = all four states, m_state68, the font provider) and, for a CNIFTextBox, packs them
// into the line flags (byStyle2 -> 0x02, bState68 -> 0x10, byStyle1 -> 0x01).
struct SNInterfaceTextStyle
{
    BYTE byStyle1;     // +0x00 font state flag 0x1 on / off
    BYTE bState68;     // +0x01 m_font.m_state68 = 1 / 0
    BYTE byStyle2;     // +0x02 font state flag 0x2 on / off
    BYTE byFontIndex;  // +0x03 index into g_NGFontCharManager.m_fonts (the font provider)
};

C_ASSERT(sizeof(SNInterfaceTextStyle) == 4);
C_ASSERT(offsetof(SNInterfaceTextStyle, byFontIndex) == 3);
