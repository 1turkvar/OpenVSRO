#pragma once

#include <winsock2.h>
#include <windows.h>

#include <string>

class IGFXFileManager;

// AutoFileManager.h: the owner of GFXFileManager.dll in the navigation data loader (RTTI
// CAutoFileManager, vftable of 1 slot, 0x0C bytes; the member CMapLoader +0x1C). It loads the
// DLL and creates file managers with it; m_nRef counts the managers that are not released, and
// the DLL is not unloaded while it is not 0. The launcher has the same class
// (Client\Launcher\AutoFileManager.h).

class CAutoFileManager
{
public:
    // Inline in CMapLoader's static constructor (chunk 123).
    CAutoFileManager()
        : m_hDll(NULL), m_nRef(0)
    {
    }
    // CAutoFileManager::scalar_deleting_dtor (0x9B2DC0, chunk 58; inline in ~CMapLoader):
    // "Ref != 0" message box while managers are alive, else the DLL is unloaded.
    virtual ~CAutoFileManager();                                                // 0

    // sub_9B2C90 (owner in esi, retn 0x1C): unloads the current DLL (a "Ref != 0" message box
    // and false while managers are alive) and loads strPath. al: the result; the upper bytes of
    // eax are left from the last call (no caller reads them).
    bool LoadDll(std::string strPath);
    // sub_9B2B40 (owner in ecx, dwOption in edx): a manager of dwType (SetOption(dwOption)
    // unless it is 0) that opens the container strName with pszKey / nMode. NULL without a DLL
    // or when the container does not open (the manager is released again).
    IGFXFileManager* CreateObject(DWORD dwOption, std::string strName, DWORD dwType, int nMode,
                                  const char* pszKey);

public:
    HMODULE m_hDll;     // +04
    int     m_nRef;     // +08
};

C_ASSERT(sizeof(CAutoFileManager) == 0x0C);
