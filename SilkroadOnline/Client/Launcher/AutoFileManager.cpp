#include "Launcher/AutoFileManager.h"

#include <stdlib.h>
#include <string.h>

#include "Launcher/GFXFileManager.h"

// 0x4010e0
CAutoFileManager::CAutoFileManager()
{
    m_hDll = NULL;
    m_nRef = 0;
}

// 0x401140. The original unloads the DLL a second time after the map is destroyed, so a
// "Ref != 0" box can come up twice.
CAutoFileManager::~CAutoFileManager()
{
    ReleaseAll();
    FreeDll();
}

bool CAutoFileManager::LoadDll(std::string strPath)
{
    if (!FreeDll())
        return false;
    m_hDll = LoadLibraryA(strPath.c_str());
    return m_hDll != NULL;
}

bool CAutoFileManager::FreeDll()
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
    return true;
}

IGFXFileManager* CAutoFileManager::CreateObject(std::string strName, DWORD dwType, int nMode,
                                                DWORD dwOption, const char* pszKey)
{
    if (!m_hDll)
        return NULL;

    IGFXFileManager* pObject = NULL;
    PFN_GFXDLL_CREATE_OBJECT pfnCreate =
        (PFN_GFXDLL_CREATE_OBJECT)GetProcAddress(m_hDll, "GFXDllCreateObject");
    pfnCreate(dwType, &pObject, GFXDLL_INTERFACE_VERSION);
    if (dwOption)
        pObject->vf41(dwOption);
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

void CAutoFileManager::ReleaseAll()
{
    for (GFXFileManagerMap::iterator it = m_mapManagers.begin(); it != m_mapManagers.end(); ++it)
    {
        IGFXFileManager* pObject = it->second;
        if (m_hDll && pObject)
        {
            PFN_GFXDLL_RELEASE_OBJECT pfnRelease =
                (PFN_GFXDLL_RELEASE_OBJECT)GetProcAddress(m_hDll, "GFXDllReleaseObject");
            pfnRelease(pObject);
            --m_nRef;
        }
    }
    m_mapManagers.clear();
    FreeDll();
}

IGFXFileManager* CAutoFileManager::Find(const std::string& strName)
{
    GFXFileManagerMap::iterator it = m_mapManagers.find(strName);
    if (it == m_mapManagers.end())
        return NULL;
    return it->second;
}

BOOL SplitPackPath(std::string strPath, std::string* pstrContainer, std::string* pstrInner)
{
    if (strPath.size() == 0)
        return FALSE;

    char szDrive[8] = { 0 };
    char szDir[MAX_PATH] = { 0 };
    char szFileName[MAX_PATH] = { 0 };
    char szExt[16] = { 0 };
    _splitpath_s(strPath.c_str(), szDrive, sizeof(szDrive), szDir, sizeof(szDir), szFileName,
                 sizeof(szFileName), szExt, sizeof(szExt));

    BOOL bUNC = FALSE;
    if (strPath[0] == '\\' && strPath[1] == '\\')
        bUNC = TRUE;

    if (lstrlenA(szDrive) > 0 || bUNC)
    {
        pstrContainer->assign("WINDOWS_FILE_SYSTEM", 19);
        pstrInner->assign(strPath, 0, std::string::npos);
        return TRUE;
    }

    char szBuf[MAX_PATH] = { 0 };
    char* pContext = NULL;
    strcpy_s(szBuf, sizeof(szBuf), strPath.c_str());

    // BUG(LD-001): strtok_s returns NULL for a path without a part after the first directory
    // (or for "\"), and the assignment takes the length of the NULL string.
    const char* pszToken = strtok_s(szBuf, "\\", &pContext);
    pstrContainer->assign(pszToken, strlen(pszToken));
    if (pstrContainer->size() == 0)
        return FALSE;
    pstrContainer->append(".pk2");

    pszToken = strtok_s(NULL, "", &pContext);
    pstrInner->assign(pszToken, strlen(pszToken));
    if (pstrInner->size() == 0)
        return FALSE;
    return TRUE;
}

int GetPackFileTime(const char* pszPath, CAutoFileManager* pMgr, FILETIME* pftLastWrite)
{
    if (!pftLastWrite)
        return 0;

    std::string strContainer;
    std::string strInner;
    if (!SplitPackPath(std::string(pszPath, strlen(pszPath)), &strContainer, &strInner))
        return 0;

    IGFXFileManager* pObject = pMgr->Find(strContainer);
    if (!pObject)
        return 0;

    int hFile = pObject->Open(strInner.c_str(), GENERIC_READ, 0);
    if (hFile == -1)
        return 0;

    FILETIME ftCreation;
    int nResult = pObject->GetFileTime(hFile, &ftCreation, pftLastWrite);
    pObject->Close(hFile);
    return nResult;
}
