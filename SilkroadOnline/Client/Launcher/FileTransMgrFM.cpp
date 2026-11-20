#include "Launcher/AutoFileManager.h"

#include <zlib.h>

#include "BSLib/file/IFile.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Launcher/GFXFileManager.h"

int CUncompZlib::Uncompress(IFile* pFile, FILE_TRANS_ENTRY* pEntry)
{
    DWORD* pSrc = (DWORD*)pFile->GetMemory();
    uLongf dwLen = *pSrc;
    Bytef* pDst = (Bytef*)operator new(dwLen);
    int nResult = -15;
    switch (uncompress(pDst, &dwLen, (const Bytef*)(pSrc + 1), pFile->m_dwSize - 4))
    {
    case Z_OK:
        operator delete(pSrc);
        pEntry->dwSize = dwLen;
        pFile->AttachMemory(pDst, dwLen);
        return 0;
    case Z_BUF_ERROR:
    case Z_MEM_ERROR:
        operator delete(pDst);
        return -16;
    case Z_DATA_ERROR:
        nResult = -17;
        break;
    }
    operator delete(pDst);
    return nResult;
}

// BUG(LD-022): a failed write leaves the file of the pack file open.
// BUG(LD-023): a container that is not loaded dereferences the end of the manager map.
BOOL CPackerFM::Import(IFile* pFile)
{
    LString strContainer;
    LString strInner;
    if (!SplitPackPath(LString(pFile->m_strPath.c_str()), &strContainer, &strInner))
        return FALSE;

    IGFXFileManager* pManager = m_FileManager.m_mapManagers.find(strContainer)->second;
    if (!pManager)
        return FALSE;

    int hFile = pManager->Create(strInner.c_str(), pFile->m_dwSize);
    if (hFile == -1)
        return FALSE;
    DWORD dwWritten = 0;
    if (pManager->Write(hFile, pFile->GetMemory(), pFile->m_dwSize, &dwWritten) != 1)
        return FALSE;
    pManager->Close(hFile);
    return TRUE;
}

template <>
int CFileTransMgr<CUncompZlib, CPackerFM>::StartRecv(DWORD dwSessionID,
                                                     const FileTransEntryList* pList)
{
    m_dwServerSession = 0;
    if (m_RecvQueue.size())
        m_RecvQueue.clear();
    if (!(m_dwFlags & FILETRANS_FLAG_RECV) || !dwSessionID || !pList->size())
        return -1;
    m_dwServerSession = dwSessionID;
    if (&m_RecvQueue != pList)
        m_RecvQueue.assign(pList->begin(), pList->end());
    return SendFrontQueuedFile();
}

// 0x40ce20: as the servers' version.
template <>
int CFileTransMgr<CUncompZlib, CPackerFM>::SendFrontQueuedFile()
{
    int nCount = (int)m_RecvQueue.size();
    if (!nCount)
        return 0;

    FILE_TRANS_ENTRY& entry = m_RecvQueue.front();
    if (m_pEngine->BeginSessionFileTransfer(m_dwServerSession, std::string(entry.pszPath),
                                            entry.dwSize, entry.dwOffset, -1) != 1)
    {
        return -1;
    }

    CMsg* pMsg = m_pEngine->AllocMsg(FALSE);
    pMsg->SetOpcode(FILETRANS_OPCODE_REQ);
    pMsg->WriteBytes(&entry.dwFileID, 4);
    pMsg->WriteBytes(&entry.dwOffset, 4);
    m_pEngine->SendMsg(m_dwServerSession, pMsg);
    m_pEngine->ReleaseMsg(pMsg);
    return nCount;
}

// 0x40c9b0
template <>
int CFileTransMgr<CUncompZlib, CPackerFM>::OnFileDone(IFile* pFile, DWORD dwSessionID)
{
    int nResult = -1;
    DWORD dwFileHandle = pFile ? pFile->GetFileHandle() : 0;

    switch (pFile->GetMode())
    {
    case 0:
        if (m_dwFlags & FILETRANS_FLAG_SEND)
        {
            if (m_pEngine->GetSessionSocketState(dwSessionID) != -1)
            {
                CMsg* pMsg = m_pEngine->AllocMsg(FALSE);
                pMsg->SetOpcode(FILETRANS_OPCODE_ACK);
                BYTE bDone = 1;
                pMsg->WriteBytes(&bDone, 1);
                m_pEngine->SendMsg(dwSessionID, pMsg);
                m_pEngine->ReleaseMsg(pMsg);
            }
            nResult = 0;
        }
        break;
    case 1:
        if ((m_dwFlags & FILETRANS_FLAG_RECV) && CheckQueueFront(pFile))
        {
            m_RecvQueue.pop_front();
            nResult = (int)m_RecvQueue.size();
        }
        break;
    }

    m_pEngine->CloseSessionTransferFile(0, dwFileHandle);
    return nResult;
}

// 0x40caa0: as the servers' version.
template <>
int CFileTransMgr<CUncompZlib, CPackerFM>::OnFileFailed(DWORD dwSessionID)
{
    m_RecvQueue.clear();
    return m_pEngine->DisconnectSession(dwSessionID, 1);
}

// 0x40cf70: a received file is uncompressed (FILETRANS_ENTRY_COMPRESSED) and then always handed
// to the packer, which also writes the plain files (through the "WINDOWS_FILE_SYSTEM"
// manager). FALSE only when the uncompression failed; the packer's result is not used.
template <>
BOOL CFileTransMgr<CUncompZlib, CPackerFM>::CheckQueueFront(IFile* pFile)
{
    if (pFile->GetMode() != 1)
        return TRUE;

    FILE_TRANS_ENTRY& entry = m_RecvQueue.front();
    if ((entry.bC & FILETRANS_ENTRY_COMPRESSED) && m_Uncomp.Uncompress(pFile, &entry))
        return FALSE;
    m_Packer.Import(pFile);
    return TRUE;
}
