#include "CEFFileSaveArchive.h"

#include "GFXFileManager/FileManager.h"

// 0x01119EA8: the file manager handed to the EasyFx start-up (0xCA0500, unported).
extern IFileManager* g_pEFFileManager;

// 0xCC48A0
CEFFileSaveArchive::CEFFileSaveArchive(const char* path)
    : m_path(path)
{
}

// 0xCC4BB0
void CEFFileSaveArchive::SaveToFile()
{
    SChunk* pWhole = Concatenate();
    if (!pWhole)
        return;

    HANDLE hFile = g_pEFFileManager->Open(m_path.c_str(), GENERIC_WRITE, 0);
    DWORD dwWritten;
    g_pEFFileManager->Write(hFile, pWhole->pData, (DWORD)pWhole->nSize, &dwWritten);
    g_pEFFileManager->Close(hFile);
    FreeChunks();
}
