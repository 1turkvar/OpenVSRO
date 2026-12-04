#pragma once

// CPSCharacterCreateEurope.h: the free helper of the original PSCharacterCreateEurope.cpp obj
// (sro_client 0x854790) that other screens use; the CPSCharacterCreateEurope class itself is not
// ported yet.

#include <windows.h>

// 0x854790: the BYTE offset (not the character index) of the first pszFind in psz (stepping with
// CharNextW), -1 when there is none or psz is empty.
int FindWideSubstring(const wchar_t* psz, const wchar_t* pszFind);
