#include "DDJTexture.h"
#include "GFXFileManager/FileManager.h"   // IFileManager
#include <string.h>                        // memcmp

BYTE* g_pDDJScratchBuffer    = NULL;   // 0x0110F5F4
int   g_nDDJScratchBufferSize = 0;     // 0x0110F5F8

// 0xB8BCB0
BYTE* SetScratchBuffer(BYTE* pBuffer, int nSize)
{
    g_pDDJScratchBuffer = pBuffer;
    g_nDDJScratchBufferSize = nSize;
    return pBuffer;
}

// 0xB8C740
// BUG(CL-1500): the header buffer starts as "JMXV" and the result of the header read is not checked,
// so a file shorter than its magic (or a failed read) still passes the magic test.
IDirect3DTexture9* LoadJmxDdjTextureFromFileSystem(IDirect3DDevice9* pDevice, IFileManager* pFM,
                                                   const LString& strPath, BOOL bFlag)
{
    HANDLE hFile = pFM->Open(strPath.c_str(), GENERIC_READ, 0);
    if ( hFile == INVALID_HANDLE_VALUE )
        return NULL;

    static const char kMagic[4] = { 'J', 'M', 'X', 'V' };
    BYTE abyHeader[12] = { 'J', 'M', 'X', 'V' };   // "JMXVDDJ 1000"
    DWORD dwRead;
    pFM->Read(hFile, abyHeader, sizeof(abyHeader), &dwRead);
    if ( memcmp(abyHeader, kMagic, sizeof(kMagic)) != 0 )
    {
        pFM->Close(hFile);
        return NULL;
    }
    IDirect3DTexture9* pTexture = CreateTextureFromDDJStream(pDevice, pFM, hFile, bFlag);
    pFM->Close(hFile);
    return pTexture;
}
