#include "GFXFileManager/AutoFileManager.h"

#include "GFXFileManager/GFXFileManager.h"

bool CAutoFileManager::LoadDll(std::string strPath)
{
    if (m_hDll)
    {
        if (m_nRef)
        {
            MessageBoxA(NULL, "Ref != 0", "FreeDll Fail!", MB_OK);
            return false;
        }
        FreeLibrary(m_hDll);
        m_hDll = NULL;
    }
    m_hDll = LoadLibraryA(strPath.c_str());
    return m_hDll != NULL;
}

IGFXFileManager* CAutoFileManager::CreateObject(DWORD dwOption, std::string strName,
                                                DWORD dwType, int nMode, const char* pszKey)
{
    if (!m_hDll)
        return NULL;

    IGFXFileManager* pObject = NULL;
    PFN_GFXDLL_CREATE_OBJECT pfnCreate =
        (PFN_GFXDLL_CREATE_OBJECT)GetProcAddress(m_hDll, "GFXDllCreateObject");
    pfnCreate(dwType, &pObject, GFXDLL_INTERFACE_VERSION);
    if (dwOption)
        pObject->SetOption(dwOption);
    ++m_nRef;
    if (pObject->OpenContainer(strName.c_str(), pszKey, nMode))
        return pObject;

    if (m_hDll && pObject)
    {
        PFN_GFXDLL_RELEASE_OBJECT pfnRelease =
            (PFN_GFXDLL_RELEASE_OBJECT)GetProcAddress(m_hDll, "GFXDllReleaseObject");
        pfnRelease(pObject);
        --m_nRef;
    }
    return NULL;
}
