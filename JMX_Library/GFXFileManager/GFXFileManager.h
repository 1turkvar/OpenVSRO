#pragma once

#include <winsock2.h>
#include <windows.h>

#include "GFXFileManager/FileManager.h"

// GFXFileManager.h: the exports of GFXFileManager.dll. The DLL creates and releases the
// IFileManager objects (FileManager.h); dwType 1 = pack files (CPFileManager), 2 = the plain
// file system (CWFileManager).

typedef void (__stdcall* PFN_GFXDLL_CREATE_OBJECT)(DWORD dwType, IFileManager** ppObject,
                                                   DWORD dwVersion);
typedef void (__stdcall* PFN_GFXDLL_RELEASE_OBJECT)(IFileManager* pObject);

enum
{
    GFXDLL_INTERFACE_VERSION    = 0x1007,   // IFileManager::GetVersion / CheckVersion
};
