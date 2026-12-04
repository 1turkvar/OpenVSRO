#pragma once

// TextUtil.h: free string helpers of the client's text code (0x8C1350 .. 0x8C16B0, the functions in
// front of StringCheck.cpp). No owner class in the binary; the file name is ours.

#include <windows.h>
#include "BSLib/PoolStl.h"      // LString / LWString

// 0x8C1350 (cdecl): insert ',' every nGroupDigits digits from the right into a decimal wide string.
void InsertThousandsSeparators(LWString* pText, int nGroupDigits);
// 0x8C1660 (cdecl): *pstrOut = psz with A..Z lower-cased.
void AssignLowercase(LWString* pstrOut, const wchar_t* psz);
// 0x8C16B0 (cdecl): *pstrOut = psz with A..Z lower-cased; the two bytes of a double-byte character
// are copied unchanged.
void LowercaseMultibyteString(LString* pstrOut, const char* psz);
