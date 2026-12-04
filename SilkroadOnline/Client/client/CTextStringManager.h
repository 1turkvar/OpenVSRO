#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"    // LString / LWString

// CTextStringManager (RTTI .?AVCTextStringManager@@): the UI text table (the text / define string
// tables of the media pack; a hash map of key -> text entry at +0x2C whose texts are read from the
// pack on first use). NOT PORTED YET: only the members the ported windows call are declared here; the
// constructor (0x8CA6A0), the destructor body (0x8CA720) and the loaders are the original's. The one
// instance is the static object at 0x00EEDE90 (constructed by 0xD75C80, destroyed at exit by
// 0xD7CC70). No sizeof claim (used only by address).
class CTextStringManager
{
public:
    // 0x8C9B20 (index name GetTextEntry): the text of strKey (read on first use); the shared empty
    // text when the key is missing.
    const LWString* GetTextEntry(const LString& strKey);
    // 0x8C9C30: GetTextEntry of the wide key pszKey (converted to the narrow key).
    const LWString* GetText(const wchar_t* pszKey);

private:
    CTextStringManager();                                       // not constructed by the port
    CTextStringManager(const CTextStringManager&);              // not defined
    CTextStringManager& operator=(const CTextStringManager&);   // not defined
};

// 0x00EEDE90: the UI text table (older ports reach it as `extern char g_nameTextTable`).
extern CTextStringManager g_TextStringManager;
