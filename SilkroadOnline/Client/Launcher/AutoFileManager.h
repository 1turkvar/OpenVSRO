#pragma once

#include <windows.h>

#include "Launcher/LauncherStl.h"
#include "ServerFramework/FileTransMgr.h"

class IFile;
class IGFXFileManager;

typedef LMap<LString, IGFXFileManager*>::Type GFXFileManagerMap;

// Owner of GFXFileManager.dll and of the file managers created from it, by container name
// (vftable 0x492b44). m_nRef counts the managers that are not released yet; the DLL is not
// unloaded while it is not 0.
class CAutoFileManager
{
public:
    CAutoFileManager();
    virtual ~CAutoFileManager();                                            // 0

    // 0x408560: unloads the current DLL (fails like FreeDll) and loads strPath.
    bool LoadDll(LString strPath);
    // 0x401050: "Ref != 0" message box and false while managers are alive, else unloads the
    // DLL. True when nothing was loaded.
    bool FreeDll();

    // 0x408670: creates a manager of dwType and opens the container strName with it (the key
    // pszKey and nMode go to OpenContainer). NULL without a DLL or when the container does not
    // open (the manager is released again).
    IGFXFileManager* CreateObject(LString strName, DWORD dwType, int nMode, DWORD dwOption,
                                  const char* pszKey);
    // 0x4011f0: releases every manager, empties the map and unloads the DLL.
    void ReleaseAll();
    // 0x401520: the manager stored under strName, NULL when there is none.
    IGFXFileManager* Find(const LString& strName);

public:
    HMODULE             m_hDll;             // +4
    int                 m_nRef;             // +8
    GFXFileManagerMap   m_mapManagers;      // +C
};

C_ASSERT(sizeof(CAutoFileManager) == 0x18);

// Policies of the launcher's file transfer manager. The packer holds the pack file managers.
class CUncompZlib
{
public:
    // 0x4087e0: the received data of pFile is a DWORD with the uncompressed size and the zlib
    // stream; replaces the file's memory with the uncompressed data and stores its size in
    // pEntry. 0, or -16 (memory / buffer error), -17 (data error), -15 (other errors).
    int Uncompress(IFile* pFile, FILE_TRANS_ENTRY* pEntry);
};

class CPackerFM
{
public:
    void Reset() { m_FileManager.ReleaseAll(); }
    // 0x408e50: writes the received file into the pack file its path names (SplitPackPath).
    // TRUE when written; FALSE when the path does not split or the pack file refused it.
    BOOL Import(IFile* pFile);

public:
    CAutoFileManager    m_FileManager;      // +0
};

typedef CFileTransMgr<CUncompZlib, CPackerFM> CFileTransMgrFM;

C_ASSERT(FIELD_OFFSET(CFileTransMgrFM, m_Packer) == 0x20);
C_ASSERT(sizeof(CFileTransMgrFM) == 0x38);

// Members the launcher's instance defines itself (FileTransMgrFM.cpp): the 2007 versions have
// no assertions, and a received file goes through the policies.
template <> int CFileTransMgr<CUncompZlib, CPackerFM>::StartRecv(DWORD dwSessionID,
                                                               const FileTransEntryList* pList);
template <> int CFileTransMgr<CUncompZlib, CPackerFM>::SendFrontQueuedFile();
template <> int CFileTransMgr<CUncompZlib, CPackerFM>::OnFileDone(IFile* pFile,
                                                                DWORD dwSessionID);
template <> int CFileTransMgr<CUncompZlib, CPackerFM>::OnFileFailed(DWORD dwSessionID);
template <> BOOL CFileTransMgr<CUncompZlib, CPackerFM>::CheckQueueFront(IFile* pFile);

// 0x406c20: splits a client file path into the container and the path inside it. A path with a
// drive or a UNC path is a plain file: "WINDOWS_FILE_SYSTEM" and the whole path. Otherwise the
// first directory names the pack file ("<dir>.pk2") and the rest is the path inside it. FALSE
// for an empty path or an empty part.
BOOL SplitPackPath(LString strPath, LString* pstrContainer, LString* pstrInner);

// 0x4012d0: last write time of a file of a container managed by pMgr (creation time is read and
// dropped). Returns the manager's result, 0 when the file cannot be found or opened.
int GetPackFileTime(const char* pszPath, CAutoFileManager* pMgr, FILETIME* pftLastWrite);
