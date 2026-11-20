#pragma once

#include <windows.h>

// File manager object of GFXFileManager.dll (pack files and the plain file system), created and
// released through the DLL's exports. Only the slots the launcher calls are named; the others
// keep their slot number. The methods are __thiscall.
class IGFXFileManager
{
public:
    virtual int vf00() = 0;
    virtual int vf01() = 0;
    virtual int vf02() = 0;
    virtual int vf03() = 0;
    // Opens the container (pack file name, or "WINDOWS_FILE_SYSTEM"); 0 on failure.
    virtual int OpenContainer(const char* pszName, const char* pszKey, int nMode) = 0;  // 4
    virtual int vf05() = 0;
    virtual int vf06() = 0;
    virtual int vf07() = 0;
    virtual int vf08() = 0;
    virtual int vf09() = 0;
    virtual int vf10() = 0;
    // Opens a file of the container; -1 on failure.
    virtual int Open(const char* pszPath, DWORD dwAccess, DWORD dwFlags) = 0;      // 11
    virtual int vf12() = 0;
    virtual int vf13() = 0;
    virtual int vf14() = 0;
    // Opens pszPath of the container for writing dwSize bytes; -1 on failure.
    virtual int Create(const char* pszPath, DWORD dwSize) = 0;                       // 15
    virtual int vf16() = 0;
    virtual int Close(int hFile) = 0;                                               // 17
    // Reads up to dwSize bytes; the count read goes to *pdwRead.
    virtual int Read(int hFile, void* pBuffer, DWORD dwSize, DWORD* pdwRead) = 0;     // 18
    // 1 on success.
    virtual int Write(int hFile, const void* pData, DWORD dwSize, DWORD* pdwWritten) = 0;  // 19
    virtual int vf20() = 0;
    virtual int vf21() = 0;
    virtual int vf22() = 0;
    virtual int vf23() = 0;
    virtual int vf24() = 0;
    virtual int vf25() = 0;
    virtual int vf26() = 0;
    virtual int vf27() = 0;
    virtual int vf28() = 0;
    virtual int vf29() = 0;
    virtual int vf30() = 0;
    virtual int vf31() = 0;
    virtual int vf32() = 0;
    virtual int vf33() = 0;
    virtual int vf34() = 0;
    // Size of the file (the launcher passes NULL for pdwHigh).
    virtual DWORD GetFileSize(int hFile, DWORD* pdwHigh) = 0;                       // 35
    virtual int GetFileTime(int hFile, FILETIME* pftCreation, FILETIME* pftLastWrite) = 0;  // 36
    virtual int vf37() = 0;
    virtual int vf38() = 0;
    virtual int vf39() = 0;
    virtual int vf40() = 0;
    // Called with the creator's option right after creation when it is not 0.
    virtual int vf41(DWORD dwOption) = 0;                                          // 41
};

// Exports of GFXFileManager.dll.
typedef void (__stdcall* PFN_GFXDLL_CREATE_OBJECT)(DWORD dwType, IGFXFileManager** ppObject,
                                                   DWORD dwVersion);
typedef void (__stdcall* PFN_GFXDLL_RELEASE_OBJECT)(IGFXFileManager* pObject);

enum
{
    GFXDLL_INTERFACE_VERSION    = 0x1007,
};
