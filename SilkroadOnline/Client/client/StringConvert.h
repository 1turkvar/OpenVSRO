#pragma once

// StringConvert.h: wide to ANSI (code page 0) conversion helpers of the client (free functions,
// sro_client 0x4FC870..0x4FC9C9, obj range of FTPRuntimeTexture.cpp in files.tsv; no names in
// the binary, function names ours). Used by the data loaders and many interface windows.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LString, LWString

// 0x4FC870: converts psz into *pstrOut (resized to the converted length first). Returns the
// length. BUG(CL-006): when the conversion fails (WideCharToMultiByte returns 0) the length is
// -1 and the resize asks for 0xFFFFFFFF characters (length_error).
int WideToMulti(LPCWSTR psz, LString* pstrOut);
// 0x4FC8E0
LString WideToLString(LPCWSTR psz);
// 0x4FC950
LString WideToLString(const LWString& str);
