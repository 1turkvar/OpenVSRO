#pragma once

#include <winsock2.h>
#include <windows.h>

class CJArchiveFm;

// GFXFileManager.h: the file manager interface of GFXFileManager.dll (the pack files and the
// plain file system) as the game server's engine code calls it. Only the slots the ported code
// uses are named; the others keep their slot numbers. The DLL implements it.

class IGFXFileManager
{
public:
    virtual void Slot00() = 0;                                                  // 0
    virtual void Slot01() = 0;                                                  // 1
    virtual void Slot02() = 0;                                                  // 2
    virtual void Slot03() = 0;                                                  // 3
    // Opens the container (pack file) pszName with the key pszKey; nonzero on success.
    virtual int OpenContainer(const char* pszName, const char* pszKey, int nMode) = 0; // 4
    virtual void Slot05() = 0;                                                  // 5
    virtual void Slot06() = 0;                                                  // 6
    virtual void Slot07() = 0;                                                  // 7
    virtual void Slot08() = 0;                                                  // 8
    virtual void Slot09() = 0;                                                  // 9
    // Opens the file for the archive (its handle and buffer); FALSE on a failure.
    virtual BOOL OpenArchive(CJArchiveFm* pArchive, const char* pszName, DWORD dwAccess,
                             DWORD dwShare) = 0;                                // 10
    // INVALID_HANDLE_VALUE on a failure.
    virtual HANDLE Open(const char* pszName, DWORD dwAccess, DWORD dwShare) = 0; // 11
    virtual void Slot12() = 0;                                                  // 12
    virtual void Slot13() = 0;                                                  // 13
    virtual void Slot14() = 0;                                                  // 14
    virtual void Slot15() = 0;                                                  // 15
    virtual void Slot16() = 0;                                                  // 16
    virtual BOOL Close(HANDLE hFile) = 0;                                       // 17
    virtual BOOL Read(HANDLE hFile, void* pBuffer, DWORD dwSize, DWORD* pdwRead) = 0; // 18
    virtual BOOL Write(HANDLE hFile, const void* pBuffer, DWORD dwSize,
                       DWORD* pdwWritten) = 0;                                  // 19
    virtual void Slot20() = 0;                                                  // 20
    virtual void Slot21() = 0;                                                  // 21
    virtual void Slot22() = 0;                                                  // 22
    virtual void Slot23() = 0;                                                  // 23
    virtual void Slot24() = 0;                                                  // 24
    virtual void Slot25() = 0;                                                  // 25
    virtual void Slot26() = 0;                                                  // 26
    virtual void Slot27() = 0;                                                  // 27
    // The root directory of the manager into pszOut (cchOut characters; CMapLoader::
    // LoadResourceMesh).
    virtual BOOL GetRootDirectory(DWORD cchOut, char* pszOut) = 0;              // 28
    // The base directory of the plain files (CMapLoader::Initialize: the data path + "data\\"
    // on its own file system manager); eax is not read. Name ours.
    virtual BOOL SetRootDirectory(const char* pszPath) = 0;                     // 29
    virtual void Slot30() = 0;                                                  // 30
    virtual void Slot31() = 0;                                                  // 31
    virtual void Slot32() = 0;                                                  // 32
    virtual void Slot33() = 0;                                                  // 33
    // The name of the open file into pszOut (cchOut characters; CRTNavMeshDungeon::
    // CheckHeader).
    virtual BOOL GetFileName(HANDLE hFile, char* pszOut, DWORD cchOut) = 0;     // 34
    virtual DWORD GetFileSize(HANDLE hFile, DWORD* pdwSizeHigh) = 0;            // 35
    virtual void Slot36() = 0;                                                  // 36
    virtual void Slot37() = 0;                                                  // 37
    virtual DWORD Seek(HANDLE hFile, LONG lDistance, DWORD dwMoveMethod) = 0;   // 38
    virtual void Slot39() = 0;                                                  // 39
    virtual void Slot40() = 0;                                                  // 40
    // Called with the creator's option right after creation when it is not 0.
    virtual int SetOption(DWORD dwOption) = 0;                                  // 41
};

// Exports of GFXFileManager.dll.
typedef void (__stdcall* PFN_GFXDLL_CREATE_OBJECT)(DWORD dwType, IGFXFileManager** ppObject,
                                                   DWORD dwVersion);
typedef void (__stdcall* PFN_GFXDLL_RELEASE_OBJECT)(IGFXFileManager* pObject);

enum
{
    GFXDLL_INTERFACE_VERSION    = 0x1007,
};
