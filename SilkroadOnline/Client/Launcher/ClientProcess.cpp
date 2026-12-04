#include "Launcher/ClientProcess.h"

#include <winsock2.h>
#include <windows.h>
#include <mmsystem.h>
#include <stdlib.h>
#include <string.h>

#include "BSLib/BSDebug.h"
#include "BSLib/file/IFile.h"
#include "BSLib/thread/Task.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Launcher/FileTransMgrFM.h"
#include "Launcher/ClientNet.h"
#include "Launcher/ClientNetData.h"
#include "Common/Framework/MassiveMsg.h"

using ServerFramework::CMassiveMsg;

BS_IMPLEMENT_DYNCREATE(CClientProcess, &CServiceObject::classCServiceObject)

#ifdef SRO_CLIENT
BYTE g_byConfirmCodeType = 0;                       // 0x0115E49C
WORD g_wConfirmCodeSize = 0;                        // 0x0115E49E
SConfirmCodeImageView* g_pConfirmCodeImage = NULL;  // 0x0115E4A0
#endif

namespace
{

struct CLIENT_HANDLER_ENTRY
{
    WORD                wOpcode;
    PFN_CLIENT_HANDLER  pfnHandler;
};

const CLIENT_HANDLER_ENTRY s_aHandlers[] =
{
    { CLIENT_MSG_SESSION_CREATED,   &CClientProcess::OnMsg_1001 },
    { CLIENT_MSG_SESSION_CLOSED,    &CClientProcess::OnMsg_1002 },
    { CLIENT_MSG_SESSION_READY,     &CClientProcess::OnMsg_1003 },
    { CLIENT_MSG_IDENTITY,          &CClientProcess::OnMsg_2001 },
    { GATEWAY_MSG_PATCH_ACK,        &CClientProcess::OnMsg_A100 },
    { GATEWAY_MSG_SHARD_LIST_ACK,   &CClientProcess::OnMsg_A101 },
    { GATEWAY_MSG_LOGIN_ACK,        &CClientProcess::OnMsg_A102 },
    { AGENT_MSG_LOGIN_ACK,          &CClientProcess::OnMsg_A103 },
    { CLIENT_MSG_FILE_ACK,          &CClientProcess::OnMsg_A004 },
    { CLIENT_MSG_MASSIVE,           &CClientProcess::OnMsg_600D },
    { GATEWAY_MSG_NOTICE_ACK,       &CClientProcess::OnMsg_A104 },
    { CLIENT_MSG_6902,              &CClientProcess::OnMsg_6902 },
    { CLIENT_MSG_CONNECT_DOWNLOAD,  &CClientProcess::OnMsg_2F01 },
    { CLIENT_MSG_CANCEL_DOWNLOAD,   &CClientProcess::OnMsg_2F02 },
    { CLIENT_MSG_TIMER,             &CClientProcess::OnMsg_2F03 },
#ifdef SRO_CLIENT
    { GATEWAY_MSG_CONFIRM_CODE,     &CClientProcess::OnMsg_2322 },
    { GATEWAY_MSG_CONFIRM_CODE_ACK, &CClientProcess::OnMsg_A323 },
#endif
    { CLIENT_MSG_FILE_PROGRESS,     &CClientProcess::OnMsg_1004 },
    { CLIENT_MSG_FILE_DONE,         &CClientProcess::OnMsg_1005 },
    { CLIENT_MSG_FILE_FAILED,       &CClientProcess::OnMsg_1006 },
    { CLIENT_MSG_PEER_SETUP,        &CClientProcess::OnMsg_2012 },
    { CLIENT_MSG_PEER_JOINED,       &CClientProcess::OnMsg_200E },
    { CLIENT_MSG_PEER_LEFT,         &CClientProcess::OnMsg_200F },
    { CLIENT_MSG_PEER_HELLO,        &CClientProcess::OnMsg_2013 },
};

// Pair value the peer in slot byFrom puts into its datagrams to slot byTo (see
// CClientNet::CreatePeerMsg); 0xFFFF when a slot is out of the table.
WORD GetPeerPairValue(BYTE byFrom, BYTE byTo)
{
    PEER_PAIR_TABLE* pTable = g_pClientNetData->m_pPairTable;
    BYTE nMax = pTable->m_nMax;
    if (nMax < byFrom || nMax < byTo)
        return 0xFFFF;
    return pTable->m_vecValues[byFrom + byTo * (nMax + 1)];
}

// 0x409230: a table for the slots 0..nMax with a random value for every pair of different
// slots, 0xFFFF on the diagonal.
void InitPeerPairTable(PEER_PAIR_TABLE* pTable, BYTE nMax)
{
    pTable->m_nMax = nMax;
    pTable->m_vecValues.resize((nMax + 1) * (nMax + 1));
    for (LVector<WORD>::Type::iterator it = pTable->m_vecValues.begin();
         it != pTable->m_vecValues.end(); ++it)
    {
        *it = 0xFFFF;
    }
    for (int nRow = 0; nRow < pTable->m_nMax + 1; ++nRow)
    {
        for (int nCol = 0; nCol < pTable->m_nMax + 1; ++nCol)
        {
            if (nCol != nRow)
                pTable->m_vecValues[nCol + nRow * (pTable->m_nMax + 1)] = (WORD)(rand() % 0xFFFF);
        }
    }
}

// 0x409310: the values between the own slot and the server (slot 0) and the other peers.
void ReadPeerPairValues(PEER_PAIR_TABLE* pTable, CMsg* pMsg, BYTE bySelf)
{
    WORD wValue;
    *pMsg >> wValue;
    pTable->m_vecValues[bySelf * (pTable->m_nMax + 1)] = wValue;
    *pMsg >> wValue;
    pTable->m_vecValues[bySelf] = wValue;
    for (int i = 1; i <= pTable->m_nMax; ++i)
    {
        if (bySelf != i)
        {
            *pMsg >> wValue;
            pTable->m_vecValues[bySelf + i * (pTable->m_nMax + 1)] = wValue;
        }
    }
    for (int i = 1; i <= pTable->m_nMax; ++i)
    {
        if (i != bySelf)
        {
            *pMsg >> wValue;
            pTable->m_vecValues[i + bySelf * (pTable->m_nMax + 1)] = wValue;
        }
    }
}

// 0x40e150: a peer of 0x200E {WORD, DWORD, string, DWORD, DWORD IP, WORD port}.
void ReadPeerEntry(CMsg* pMsg, PEER_ENTRY* pPeer)
{
    *pMsg >> pPeer->m_w0 >> pPeer->m_dw4 >> pPeer->m_str1C >> pPeer->m_dw18
          >> pPeer->m_Addr.sin_addr.s_addr >> pPeer->m_Addr.sin_port;
}

// 0x40eab0 [0x4D3750]: {WORD length, characters}.
void ReadMassiveString(CMassiveMsg* pMassive, ClientNetString* pstr)
{
    WORD wLen = 0;
    pMassive->Read(&wLen, 2);
    if (!wLen)
    {
        pstr->clear();
        return;
    }
    pstr->resize(wLen);
    pMassive->Read(&(*pstr)[0], wLen);
}

#ifndef SRO_CLIENT
// 0x40df70
LString GetGfxDllPath(LString strDir)
{
    return strDir + "\\GFXFileManager.dll";
}
#endif

} // namespace

CClientProcess::CClientProcess()
{
}

CClientProcess::~CClientProcess()
{
}

BOOL CClientProcess::Initialize(void* pOwner, void* pParam)
{
    m_pParam = pParam;
    m_hWnd = (HWND)pParam;
    for (int i = 0; i < 0xFFFF; ++i)
        m_aHandler[i] = &CClientProcess::OnUnhandledMsg;
    for (size_t i = 0; i < sizeof(s_aHandlers) / sizeof(s_aHandlers[0]); ++i)
        m_aHandler[s_aHandlers[i].wOpcode] = s_aHandlers[i].pfnHandler;
    m_pOwner = pOwner;
    // BUG(CL-0973): TRUE even when timeSetEvent fails.
    m_uTimerID = timeSetEvent(1666, 1000, OnTimerEvent, (DWORD_PTR)pOwner, TIME_PERIODIC);
    m_bIdentified = FALSE;
    m_pMassive = NULL;
    return TRUE;
}

DWORD CClientProcess::Run(volatile LONG* pbStop, int)
{
    while (!*pbStop)
    {
        CMsg* pMsg = NULL;
        if (!((CTask*)m_pOwner)->m_pQueue->Pop(&pMsg, INFINITE, FALSE))
            break;
        if (pMsg)
            Dispatch(pMsg, NULL);
    }
    return 0;
}

int CClientProcess::SignalStop()
{
#ifdef SRO_CLIENT
    timeKillEvent(m_uTimerID);
    return 1;
#else
    return (int)timeKillEvent(m_uTimerID);
#endif
}

void CALLBACK CClientProcess::OnTimerEvent(UINT, UINT, DWORD_PTR dwUser, DWORD_PTR, DWORD_PTR)
{
    CMsg* pMsg = g_pClientNet->AllocMsg(CLIENT_MSG_TIMER, FALSE);
    ((CTask*)dwUser)->m_pQueue->Push(pMsg);
}

void CClientProcess::Notify(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    if (!g_pClientNetData->m_bUseMsgQueue)
    {
        PostMessageA(m_hWnd, uMsg, wParam, lParam);
        return;
    }
    CMsg* pMsg = g_pClientNet->AllocMsg((WORD)(uMsg - WM_USER), FALSE);
    pMsg->WriteBytes(&wParam, 4);
    pMsg->WriteBytes(&lParam, 4);
    g_pClientNetData->m_RecvQueue.Push(pMsg);
}

void CClientProcess::SendNoticeRequest()
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(GATEWAY_MSG_NOTICE_REQ);
    pMsg->WriteBytes(&g_pClientNetData->m_byLocale, 1);
    g_pBSNet->SendMsg(g_pClientNetData->m_dwSessionID, pMsg);
    g_pBSNet->ReleaseMsg(pMsg);
}

// BUG(LD-020): a peer datagram with a wrong pair value is dropped without being released.
void CClientProcess::Dispatch(CMsg* pMsg, CMassiveMsg* pMassive)
{
    PFN_CLIENT_HANDLER pfnHandler = NULL;
    WORD wOpcode = 0;
    if (pMsg)
    {
        wOpcode = pMsg->GetOpcode();
        pfnHandler = m_aHandler[wOpcode];
    }
    else if (pMassive)
    {
        wOpcode = pMassive->m_wOpcode;
        pfnHandler = m_aHandler[wOpcode];
    }

    if (!(wOpcode & 0x3000))
    {
        BYTE bySlot;
        WORD wPairValue;
        if (pMsg)
        {
            *pMsg >> bySlot >> wPairValue;
        }
        else
        {
            pMassive->Read(&bySlot, 1);
            pMassive->Read(&wPairValue, 2);
        }
        if (GetPeerPairValue(bySlot, g_pClientNetData->m_bySelfSlot) != wPairValue)
            return;
    }

    (this->*pfnHandler)(pMsg, pMassive);
    if (pfnHandler != &CClientProcess::OnUnhandledMsg)
    {
        if (pMsg)
            g_pBSNet->ReleaseMsg(pMsg);
        else if (pMassive)
            pMassive->Free();
    }
}

// BUG(LD-026): in queue mode a massive message is lost; pMsg (NULL) is queued instead.
void CClientProcess::OnUnhandledMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (g_pClientNetData->m_bUseMsgQueue)
    {
        g_pClientNetData->m_RecvQueue.Push(pMsg);
        return;
    }
    if (pMsg)
        Notify(CLIENT_WM_UNHANDLED, 0, (LPARAM)pMsg);
    else if (pMassive)
        Notify(CLIENT_WM_UNHANDLED, 1, (LPARAM)pMassive);
}

// {DWORD session ID, DWORD}: nothing to do.
void CClientProcess::OnMsg_1001(CMsg* pMsg, CMassiveMsg*)
{
    DWORD dwValue;
    *pMsg >> dwValue >> dwValue;
}

// {DWORD session ID, DWORD}: the server session is gone.
void CClientProcess::OnMsg_1002(CMsg* pMsg, CMassiveMsg*)
{
    DWORD dwValue;
    *pMsg >> dwValue >> dwValue;

    g_pClientNetData->m_dwSessionID = 0;
    g_pClientNetData->m_bConnecting = 0;
    m_bIdentified = FALSE;
    if (g_ClientNetShared.dwDownloading)
    {
        g_ClientNetShared.dwDownloading = 0;
        Notify(CLIENT_WM_DOWNLOAD_ERROR, 4, 0);
    }
    else if (!g_pClientNetData->m_bReconnecting)
    {
        Notify(CLIENT_WM_DISCONNECTED, 0, 0);
    }
    g_pClientNetData->m_bReconnecting = 0;
    if (m_pMassive)
    {
        m_pMassive->Free();
        m_pMassive = NULL;
    }
}

// {DWORD session ID, DWORD}: the session is ready; introduces the launcher with 0x2001
// {client name, 0}.
void CClientProcess::OnMsg_1003(CMsg* pMsg, CMassiveMsg*)
{
    DWORD dwSessionID;
    DWORD dwValue;
    *pMsg >> dwSessionID >> dwValue;

    CMsg* pIdentity = g_pBSNet->AllocMsg(TRUE);
    pIdentity->SetOpcode(CLIENT_MSG_IDENTITY);
    BYTE byZero = 0;
    *pIdentity << g_pClientNetData->m_strClientName.c_str();
    pIdentity->WriteBytes(&byZero, 1);
    g_pBSNet->SendMsg(dwSessionID, pIdentity);
    g_pBSNet->ReleaseMsg(pIdentity);
}

// {DWORD session ID, DWORD received}: progress of the current file.
void CClientProcess::OnMsg_1004(CMsg* pMsg, CMassiveMsg*)
{
    DWORD dwValue;
    DWORD dwReceived;
    *pMsg >> dwValue >> dwReceived;
    // BUG(CL-0974): no guard against an empty file.
    g_ClientNetShared.byFilePercent =
        (BYTE)(100 * dwReceived / g_ClientNetShared.pCurrentFile->dwSize);
    Notify(CLIENT_WM_DOWNLOAD_PROGRESS, 0, (LPARAM)&g_ClientNetShared);
}

// {DWORD session ID, IFile*}: the current file is received; requests the next one or ends
// the download.
void CClientProcess::OnMsg_1005(CMsg* pMsg, CMassiveMsg*)
{
    DWORD dwSessionID;
    IFile* pFile;
    *pMsg >> dwSessionID >> pFile;
    if (!g_ClientNetShared.dwDownloading)
        return;

    DWORD dwSize = pFile->m_dwSize;
    CFileTransMgrFM& mgr = g_pClientNetData->m_FileTransMgr;
    int nLeft = mgr.OnFileDone(pFile, dwSessionID);
    ++g_ClientNetShared.dwFilesDone;

    CLIENT_PATCH_FILE* pCurrent = g_ClientNetShared.pCurrentFile;
    if (pCurrent->bPacked == 1)
    {
        g_pClientNet->GetFileTime(pCurrent->szLocalPath, &pCurrent->ftLastWrite);
    }
    else if (_stricmp(pCurrent->szName, "Replacer.exe")
             && _stricmp(pCurrent->szName, "SMCReplacer.exe"))
    {
        ClientNetString strPath(pCurrent->szLocalPath);
        HANDLE hFile = CreateFileA(strPath.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL,
                                   OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hFile == INVALID_HANDLE_VALUE)
        {
            nLeft = -1;
        }
        else
        {
            FILETIME ftCreation;
            FILETIME ftLastAccess;
            FILETIME ftLastWrite;
            GetFileTime(hFile, &ftCreation, &ftLastAccess, &ftLastWrite);
            g_ClientNetShared.pCurrentFile->ftLastWrite = ftLastWrite;
            CloseHandle(hFile);
        }
    }

    Notify(CLIENT_WM_FILE_RECEIVED, 0, (LPARAM)g_ClientNetShared.pCurrentFile);

    if (!nLeft)
    {
        g_ClientNetShared.byTotalPercent = 100;
        g_ClientNetShared.byFilePercent = 100;
        g_ClientNetShared.dwDownloading = 0;
        g_ClientNetShared.pCurrentFile->dwReceivedSize = dwSize;
        g_pBSNet->DisconnectSession(g_pClientNetData->m_dwSessionID, 1);
        g_pClientNetData->m_bReconnecting = 1;
        mgr.Reset();
        g_pBSNet->CloseAllFiles();
        Notify(CLIENT_WM_DOWNLOAD_DONE, 0, g_pClientNetData->m_dwNewVersion);
    }
    else if (nLeft > 0)
    {
        FILE_TRANS_ENTRY* pNext = NULL;
        if (mgr.m_RecvQueue.size())
            pNext = &mgr.m_RecvQueue.front();
        // BUG(CL-0975): no guard against a zero file count.
        g_ClientNetShared.byTotalPercent =
            (BYTE)(100 * g_ClientNetShared.dwFilesDone / g_ClientNetShared.dwFileCount);
        g_ClientNetShared.pCurrentFile->dwReceivedSize = dwSize;
        g_ClientNetShared.pCurrentFile = (CLIENT_PATCH_FILE*)pNext->pSource;
        g_ClientNetShared.byFilePercent = 0;
        Notify(CLIENT_WM_DOWNLOAD_PROGRESS, 0, (LPARAM)&g_ClientNetShared);
    }
    else
    {
        g_ClientNetShared.dwDownloading = 0;
        Notify(CLIENT_WM_DOWNLOAD_ERROR, 3, 0);
        g_pBSNet->DisconnectSession(dwSessionID, 1);
        g_pClientNetData->m_bReconnecting = 1;
    }
}

// {DWORD session ID, DWORD}: the transfer failed.
void CClientProcess::OnMsg_1006(CMsg* pMsg, CMassiveMsg*)
{
    DWORD dwSessionID;
    DWORD dwValue;
    *pMsg >> dwSessionID >> dwValue;
    g_pClientNetData->m_FileTransMgr.OnFileFailed(dwSessionID);
    g_ClientNetShared.dwDownloading = 0;
    Notify(CLIENT_WM_DOWNLOAD_ERROR, 3, 0);
    g_pBSNet->DisconnectSession(dwSessionID, 1);
    g_pClientNetData->m_bReconnecting = 1;
}

// {string module name, BYTE}: the gateway gets 0x6100 {locale, client name, version}, the agent
// server 0x6103 {login token, ID, password, locale, MAC address}; the download server starts
// receiving the patch files. Any other module is disconnected.
void CClientProcess::OnMsg_2001(CMsg* pMsg, CMassiveMsg*)
{
    ClientNetString strName;
    BYTE byValue;
    *pMsg >> strName >> byValue;

    CClientNetData* pData = g_pClientNetData;
    pData->m_dwSessionID = pMsg->m_dwSessionID;
    m_bIdentified = TRUE;

    if (!strcmp(strName.c_str(), "GatewayServer"))
    {
        pData->m_dwServerType = CLIENT_SERVER_GATEWAY;
        CMsg* pReq = g_pBSNet->AllocMsg(TRUE);
        pReq->SetOpcode(GATEWAY_MSG_PATCH_REQ);
        pReq->WriteBytes(&g_pClientNetData->m_byLocale, 1);
        *pReq << g_pClientNetData->m_strClientName.c_str();
        pReq->WriteBytes(&g_pClientNetData->m_dwVersion, 4);
        g_pBSNet->SendMsg(pMsg->m_dwSessionID, pReq);
        g_pBSNet->ReleaseMsg(pReq);
        g_pClientNetData->m_dwLastSendTick = GetTickCount();
    }
    else if (!strcmp(strName.c_str(), "AgentServer"))
    {
        pData->m_dwServerType = CLIENT_SERVER_AGENT;
        BYTE abMac[6] = { 0 };
        g_pBSNet->GetSessionLocalMacAddress(pData->m_dwSessionID, abMac);
        CMsg* pReq = g_pBSNet->AllocMsg(TRUE);
        pReq->SetOpcode(AGENT_MSG_LOGIN_REQ);
        pReq->WriteBytes(&g_pClientNetData->m_dwLoginToken, 4);
        *pReq << g_pClientNetData->m_strUserID.c_str();
        *pReq << g_pClientNetData->m_strPassword.c_str();
        pReq->WriteBytes(&g_pClientNetData->m_byLocale, 1);
        pReq->WriteBytes(abMac, 6);
        g_pBSNet->SendMsg(pMsg->m_dwSessionID, pReq);
        g_pBSNet->ReleaseMsg(pReq);
        g_pClientNetData->m_dwLastSendTick = GetTickCount();
    }
    else if (!strcmp(strName.c_str(), "DownloadServer"))
    {
        g_ClientNetShared.dwDownloading = 1;
        g_ClientNetShared.dwFileCount = 0;
        g_ClientNetShared.byTotalPercent = 0;
        g_ClientNetShared.pCurrentFile = NULL;
        g_ClientNetShared.byFilePercent = 0;
        g_ClientNetShared.strClientPath.assign(pData->m_strClientPath, 0, ClientNetString::npos);

        // Where each file is received: the pack file directory for packed files, else the
        // client directory, the file's directory (or "TempPath", except for the replacers)
        // and the name.
        FileTransEntryList listFiles;
        ClientPatchFileList& listPatch = g_pClientNetData->m_listPatchFiles;
        for (ClientPatchFileList::iterator it = listPatch.begin(); it != listPatch.end(); ++it)
        {
            CLIENT_PATCH_FILE* pFile = *it;
            char* pszLocal = pFile->szLocalPath;
            memset(pszLocal, 0, MAX_PATH);
            if (pFile->bPacked)
            {
                strcat_s(pszLocal, MAX_PATH, pFile->szPath);
                if (strlen(pszLocal))
                    strcat_s(pszLocal, MAX_PATH, "\\");
            }
            else
            {
                if (g_ClientNetShared.strClientPath.size() > 0)
                    strcat_s(pszLocal, MAX_PATH, g_ClientNetShared.strClientPath.c_str());
                if (strlen(pFile->szPath))
                {
                    if (strlen(pszLocal))
                        strcat_s(pszLocal, MAX_PATH, "\\");
                    strcat_s(pszLocal, MAX_PATH, pFile->szPath);
                }
                else if (_stricmp(pFile->szName, "Replacer.exe")
                         && _stricmp(pFile->szName, "SMCReplacer.exe"))
                {
                    if (strlen(pszLocal))
                        strcat_s(pszLocal, MAX_PATH, "\\");
                    strcat_s(pszLocal, MAX_PATH, "TempPath");
                }
                if (strlen(pszLocal))
                    strcat_s(pszLocal, MAX_PATH, "\\");
            }
            strcat_s(pszLocal, MAX_PATH, pFile->szName);

            FILE_TRANS_ENTRY entry;
            entry.dwFileID = pFile->dwID;
            entry.pszPath = pszLocal;
            entry.dwSize = pFile->dwSize;
            entry.bC = (BYTE)(FILETRANS_ENTRY_COMPRESSED
                              | (pFile->bPacked ? FILETRANS_ENTRY_PACKED : 0));
            entry.dwOffset = 0;
            entry.pSource = (const MODULE_VERSION_FILE*)pFile;
            listFiles.push_back(entry);
        }

        if (!listFiles.size())
        {
            g_pClientNetData->m_FileTransMgr.Reset();
            Notify(CLIENT_WM_DOWNLOAD_ERROR, 2, 0);
            return;
        }

        g_pClientNetData->m_FileTransMgr.StartRecv(g_pClientNetData->m_dwSessionID, &listFiles);
        CFileTransMgrFM& mgr = g_pClientNetData->m_FileTransMgr;
        FILE_TRANS_ENTRY* pFirst = NULL;
        if (mgr.m_RecvQueue.size())
            pFirst = &mgr.m_RecvQueue.front();
        if (pFirst)
        {
            DWORD dwCount = (DWORD)g_pClientNetData->m_listPatchFiles.size();
            g_ClientNetShared.byTotalPercent = (BYTE)(100 / dwCount);
            g_ClientNetShared.dwFileCount = dwCount;
            g_ClientNetShared.dwFilesDone = 0;
            g_ClientNetShared.pCurrentFile = (CLIENT_PATCH_FILE*)pFirst->pSource;
            g_ClientNetShared.byFilePercent = 0;
        }
        else
        {
            mgr.Reset();
            Notify(CLIENT_WM_DOWNLOAD_ERROR, 2, 0);
        }
        Notify(CLIENT_WM_DOWNLOAD_START, 0, 0);
    }
    else
    {
        g_pBSNet->DisconnectSession(pMsg->m_dwSessionID, 1);
        g_pClientNetData->m_bReconnecting = 1;
    }
}

// Massive {BYTE result, ...}: 1 the client is up to date; else an error code, 2 with the patch
// information (ReadPatchFileList). The start modes 1 and 3 then ask for the notices.
void CClientProcess::OnMsg_A100(CMsg*, CMassiveMsg* pMassive)
{
    BYTE byResult;
    pMassive->Read(&byResult, 1);
    if (byResult == 1)
    {
        DWORD dwMode = g_pClientNetData->m_dwStartMode;
        if (dwMode == 2)
            Notify(CLIENT_WM_PATCH_RESULT, 1, 0);
        else if (dwMode == 1 || dwMode == 3)
            SendNoticeRequest();
        return;
    }

    BYTE byError;
    pMassive->Read(&byError, 1);
    switch (byError)
    {
    case 1:
    case 3:
        g_pBSNet->DisconnectSession(pMassive->m_dw36, 1);
        g_pClientNetData->m_bReconnecting = 1;
        Notify(CLIENT_WM_PATCH_RESULT, 4, 0);
        break;
    case 2:
    {
        CFileTransMgrFM& mgr = g_pClientNetData->m_FileTransMgr;
        mgr.m_pEngine = g_pBSNet;
        mgr.m_dwFlags = FILETRANS_FLAG_RECV;
        if (!LoadPackFiles(g_ClientNetShared.strClientPath.c_str(),
                           &mgr.m_Packer.m_FileManager))
        {
            BSMessageBoxPrintf("can't create file transfer manager!\nMaybe pack file corrupted or "
                               "someone is already accessing it now... try a few minutes later");
            Notify(WM_CLOSE, 0, 0);
            return;
        }
        ReadPatchFileList(pMassive);
        g_pClientNetData->m_bPatchNeeded = 1;
        if (g_pClientNetData->m_dwStartMode == 2)
            Notify(CLIENT_WM_PATCH_RESULT, 2, 0);
        else
            SendNoticeRequest();
        break;
    }
    case 4:
        g_pBSNet->DisconnectSession(pMassive->m_dw36, 1);
        g_pClientNetData->m_bReconnecting = 1;
        Notify(CLIENT_WM_PATCH_RESULT, 3, 0);
        break;
    case 5:
        g_pBSNet->DisconnectSession(pMassive->m_dw36, 1);
        g_pClientNetData->m_bReconnecting = 1;
        Notify(CLIENT_WM_PATCH_RESULT, 5, 0);
        break;
    }
}

void CClientProcess::OnMsg_A101(CMsg* pMsg, CMassiveMsg*)
{
    ReadShardList(pMsg, g_pClientNet->m_dwShardListFormat);
    Notify(CLIENT_WM_SHARD_LIST, 0, 0);
}

// {BYTE 1, DWORD token, string host, WORD port, BYTE}: moves on to the agent server. Else
// {BYTE result, BYTE error, ...}, reported as (wParam, lParam).
void CClientProcess::OnMsg_A102(CMsg* pMsg, CMassiveMsg*)
{
    BYTE byResult;
    *pMsg >> byResult;
    if (byResult == 1)
    {
        CClientNetData* pData = g_pClientNetData;
        *pMsg >> pData->m_dwLoginToken >> pData->m_strAgentHost >> pData->m_wAgentPort;
#ifndef SRO_CLIENT
        *pMsg >> g_pClientNetData->m_byLoginFlag;
#endif
        g_pBSNet->DisconnectSession(pMsg->m_dwSessionID, 1);
        g_pClientNetData->m_bReconnecting = 1;
        if (!g_pBSNet->Connect(g_pClientNetData->m_strAgentHost.c_str(),
                               g_pClientNetData->m_wAgentPort, NULL, g_dwClientTaskID, 0))
        {
            Notify(CLIENT_WM_LOGIN_RESULT, 0, 9);
        }
        return;
    }

    BYTE byError;
    *pMsg >> byError;
    WPARAM wParam = 0;
    LPARAM lParam;
    switch (byError)
    {
    case 1:
    {
#ifdef SRO_CLIENT
        // The client reads two DWORDs and reports their low words as wParam.
        DWORD dwLow;
        DWORD dwHigh;
        *pMsg >> dwLow >> dwHigh;
        wParam = MAKELONG(LOWORD(dwLow), LOWORD(dwHigh));
#endif
        lParam = 2;
        break;
    }
    case 2:
    {
        // Blocked: 1 with the reason and the end of the block.
        BYTE byKind;
        *pMsg >> byKind;
        switch (byKind)
        {
        case 1:
        {
            *pMsg >> g_pClientNetData->m_strBlockReason;
            PACKET_DATETIME dt;
            *pMsg >> dt;
            SYSTEMTIME st;    // day of week and milliseconds stay uninitialised
            st.wYear = dt.wYear;
            st.wMonth = dt.wMonth;
            st.wDay = dt.wDay;
            st.wHour = dt.wHour;
            st.wMinute = dt.wMinute;
            st.wSecond = dt.wSecond;
            g_pClientNetData->m_strBlockEndTime.assign(FormatDateTime(&st), 0, ClientNetString::npos);
            wParam = 1;
            break;
        }
        case 2:     wParam = 2;     break;
        case 3:     wParam = 3;     break;
        case 4:     wParam = 4;     break;
        default:
            return;
        }
        lParam = 3;
        break;
    }
    case 3:     lParam = 4;     break;
    case 4:     lParam = 5;     break;
    case 5:     lParam = 6;     break;
    case 6:     lParam = 7;     break;
    case 7:     lParam = 8;     break;
    case 8:     lParam = 11;    break;
    case 9:     lParam = 13;    break;
    case 10:    lParam = 14;    break;
    case 11:    lParam = 15;    break;
    case 12:    lParam = 16;    break;
    default:
        wParam = byError;
        lParam = 0;
        break;
    }
    Notify(CLIENT_WM_LOGIN_RESULT, wParam, lParam);
}

// {BYTE 1}: logged in at the agent server. Else {BYTE result, BYTE error}.
void CClientProcess::OnMsg_A103(CMsg* pMsg, CMassiveMsg*)
{
    BYTE byResult;
    *pMsg >> byResult;
    if (byResult == 1)
    {
        // The original hands the time since the connect to an empty trace function.
        GetTickCount();
        Notify(CLIENT_WM_LOGIN_RESULT, 0, 1);
        return;
    }

    BYTE byError;
    *pMsg >> byError;
    switch (byError)
    {
    case 1:     Notify(CLIENT_WM_LOGIN_RESULT, 0, 9);     break;
    case 2:
    case 3:     Notify(CLIENT_WM_LOGIN_RESULT, 0, 10);    break;
    case 4:     Notify(CLIENT_WM_LOGIN_RESULT, 0, 6);     break;
    case 5:     Notify(CLIENT_WM_LOGIN_RESULT, 0, 11);    break;
    case 6:     Notify(CLIENT_WM_LOGIN_RESULT, 0, 12);    break;
    }
}

// {BYTE 1}: the download server confirmed a file; requests the next one.
void CClientProcess::OnMsg_A004(CMsg* pMsg, CMassiveMsg*)
{
    BYTE byResult;
    *pMsg >> byResult;
    if (byResult == 1)
    {
        CFileTransMgrFM& mgr = g_pClientNetData->m_FileTransMgr;
        if (mgr.m_RecvQueue.size())
            mgr.SendFrontQueuedFile();
    }
}

// Header {BYTE 1, WORD part count, WORD opcode} or part {BYTE 0, data}; the complete message
// is dispatched as a massive message of the inner opcode.
/// BUG(LD-024) / BUG(CL-0976): a header drops an unfinished message without freeing it, and a part without a
// header uses the NULL m_pMassive.
void CClientProcess::OnMsg_600D(CMsg* pMsg, CMassiveMsg*)
{
    BYTE byHeader;
    *pMsg >> byHeader;
    if (byHeader)
    {
        WORD wCount;
        WORD wOpcode;
        *pMsg >> wCount >> wOpcode;
        m_pMassive = CMassiveMsg::Alloc(ServerFramework::MASSIVE_MODE_READ);
        m_pMassive->SetRecvHeader(wOpcode, wCount);
        return;
    }
    if (m_pMassive->AddRecvPart(pMsg))
    {
        m_pMassive->m_dw36 = pMsg->m_dwSessionID;
        Dispatch(NULL, m_pMassive);
        m_pMassive = NULL;
    }
}

// Massive {BYTE count, count x {string subject, string article, 16 bytes date}}.
void CClientProcess::OnMsg_A104(CMsg*, CMassiveMsg* pMassive)
{
    BYTE byCount;
    pMassive->Read(&byCount, 1);

    ClientNoticeVector& vecNotices = g_pClientNetData->m_vecNotices;
    for (ClientNoticeVector::iterator it = vecNotices.begin(); it != vecNotices.end(); ++it)
    {
        if (*it)
            delete *it;
    }
    vecNotices.erase(vecNotices.begin(), vecNotices.end());

    for (int i = 0; i < byCount; ++i)
    {
        CLIENT_NOTICE* pNotice = new CLIENT_NOTICE;
        ReadMassiveString(pMassive, &pNotice->strSubject);
        ReadMassiveString(pMassive, &pNotice->strArticle);
        pMassive->Read(&pNotice->Date, 16);
        g_pClientNetData->m_vecNotices.push_back(pNotice);
    }

    Notify(CLIENT_WM_NOTICES, 0, 0);
    DWORD dwMode = g_pClientNetData->m_dwStartMode;
    if (dwMode == 1 || dwMode == 3)
    {
        if (g_pClientNetData->m_bPatchNeeded)
            Notify(CLIENT_WM_PATCH_RESULT, 2, g_pClientNetData->m_dwNewVersion);
        else
            Notify(CLIENT_WM_PATCH_RESULT, 1, 0);
    }
}

// 0x409130 inlined: {BYTE, BYTE, DWORD} into g_ClientNetShared.
void CClientProcess::OnMsg_6902(CMsg* pMsg, CMassiveMsg*)
{
    *pMsg >> g_ClientNetShared.b34 >> g_ClientNetShared.b35 >> g_ClientNetShared.dw38;
    Notify(CLIENT_WM_6902, 0, 0);
}

// Leaves the gateway for the download server of 0xA100.
void CClientProcess::OnMsg_2F01(CMsg*, CMassiveMsg*)
{
    g_pBSNet->DisconnectSession(g_pClientNetData->m_dwSessionID, 1);
    g_pClientNetData->m_bReconnecting = 1;
    if (!g_pBSNet->Connect(g_pClientNetData->m_strDownloadHost.c_str(),
                           g_pClientNetData->m_wDownloadPort, NULL, g_dwClientTaskID, 0))
    {
        Notify(CLIENT_WM_DOWNLOAD_ERROR, 5, 0);
    }
}

void CClientProcess::OnMsg_2F02(CMsg*, CMassiveMsg*)
{
    if (g_ClientNetShared.dwDownloading == 1)
    {
        g_pBSNet->DisconnectSession(g_pClientNetData->m_dwSessionID, 1);
        g_pClientNetData->m_bReconnecting = 1;
        g_pClientNetData->m_FileTransMgr.Reset();
        g_pBSNet->CloseAllFiles();
    }
    g_ClientNetShared.dwDownloading = 0;
    Notify(CLIENT_WM_DOWNLOAD_CANCELED, 0, 0);
}

// Keep-alive: 0x2002 when nothing was sent for 5 s.
void CClientProcess::OnMsg_2F03(CMsg*, CMassiveMsg*)
{
    if (m_bIdentified && g_pClientNetData->m_dwSessionID
        && GetTickCount() - g_pClientNetData->m_dwLastSendTick >= 5000)
    {
        CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
        pMsg->SetOpcode(CLIENT_MSG_KEEP_ALIVE);
        g_pBSNet->SendMsg(g_pClientNetData->m_dwSessionID, pMsg);
        g_pBSNet->ReleaseMsg(pMsg);
        g_pClientNetData->m_dwLastSendTick = GetTickCount();
    }
}

/#ifdef SRO_CLIENT
// The confirmation-code picture: the old one is dropped first.
void CClientProcess::OnMsg_2322(CMsg* pMsg, CMassiveMsg*)
{
    if (g_pConfirmCodeImage)
        free(g_pConfirmCodeImage);  // operator new is malloc in this CRT
    g_byConfirmCodeType = 0;
    g_wConfirmCodeSize = 0;
    g_pConfirmCodeImage = NULL;
    ReadConfirmCodeImage(pMsg);
    Notify(CLIENT_WM_CONFIRM_CODE, 0, 0);
}

// {BYTE result}, result 2 with two DWORDs whose low words go to wParam.
void CClientProcess::OnMsg_A323(CMsg* pMsg, CMassiveMsg*)
{
    BYTE byResult;
    *pMsg >> byResult;
    WPARAM wParam = 0;
    if (byResult == 2)
    {
        DWORD dwLow;
        DWORD dwHigh;
        *pMsg >> dwLow >> dwHigh;
        wParam = MAKELONG(LOWORD(dwLow), LOWORD(dwHigh));
    }
    Notify(CLIENT_WM_CONFIRM_CODE_RESULT, wParam, byResult);
}
#endif

// {DWORD server IP, WORD port, WORD, BYTE slot count, BYTE own slot, DWORD, DWORD, pair
// values}: sets up the peer table and answers the server with the datagram 0x6011.
void CClientProcess::OnMsg_2012(CMsg* pMsg, CMassiveMsg*)
{
    DWORD dwServerIP;
    WORD wServerPort;
    WORD wPeerParam;
    BYTE nSlots;
    BYTE bySelf;
    DWORD dwValue1;
    DWORD dwValue2;
    *pMsg >> dwServerIP >> wServerPort >> wPeerParam >> nSlots >> bySelf >> dwValue1
          >> dwValue2;

    CClientNetData* pData = g_pClientNetData;
    pData->m_ServerAddr.sin_addr.s_addr = dwServerIP;
    pData->m_wPeerParam = wPeerParam;
    pData->m_bySelfSlot = bySelf;
    pData->m_ServerAddr.sin_port = htons(wServerPort);
    pData->m_PeerTable.Resize(nSlots, wPeerParam);
    InitPeerPairTable(g_pClientNetData->m_pPairTable, nSlots);
    ReadPeerPairValues(g_pClientNetData->m_pPairTable, pMsg, g_pClientNetData->m_bySelfSlot);

    CMsg* pAck = g_pClientNet->CreatePeerMsg(CLIENT_MSG_PEER_SETUP_ACK, 0);
    pAck->WriteBytes(&dwValue1, 4);
    pAck->WriteBytes(&dwValue2, 4);
    g_pClientNet->SendToPeer(0, pAck);
    Notify(CLIENT_WM_PEER_SETUP, 0, 0);
}

// {BYTE slot, DWORD, peer}: only the address, the first WORD of the peer and the DWORD are
// kept.
void CClientProcess::OnMsg_200E(CMsg* pMsg, CMassiveMsg*)
{
    BYTE bySlot;
    DWORD dwValue;
    *pMsg >> bySlot >> dwValue;

    PEER_ENTRY peer;
    ReadPeerEntry(pMsg, &peer);
    peer.m_Addr.sin_family = AF_INET;
    PEER_ENTRY* pEntry = g_pClientNetData->m_PeerTable.Add(bySlot, &peer.m_Addr, peer.m_w0,
                                                           dwValue);
    if (pEntry)
        Notify(CLIENT_WM_PEER_CHANGED, bySlot, (LPARAM)&pEntry->m_Addr);
}

// {BYTE slot, BYTE reason}
void CClientProcess::OnMsg_200F(CMsg* pMsg, CMassiveMsg*)
{
    BYTE bySlot;
    BYTE byReason;
    *pMsg >> bySlot >> byReason;
    // BUG(CL-0977): the result of the removal is not checked; the notification goes out anyway.
    g_pClientNetData->m_PeerTable.Remove(bySlot);
    Notify(CLIENT_WM_PEER_CHANGED, bySlot, byReason);
}

void CClientProcess::OnMsg_2013(CMsg* pMsg, CMassiveMsg*)
{
    // BUG(CL-0978): no null check of the message.
    pMsg->SkipRemaining();
}

void ReadPatchFileList(CMassiveMsg* pMassive)
{
    CClientNetData* pData = g_pClientNetData;
    ClientPatchFileList& listFiles = pData->m_listPatchFiles;
    if (listFiles.size())
    {
        for (ClientPatchFileList::iterator it = listFiles.begin(); it != listFiles.end(); ++it)
            delete *it;
        listFiles.clear();
    }

    ReadMassiveString(pMassive, &pData->m_strDownloadHost);
    pMassive->Read(&pData->m_wDownloadPort, 2);
    pMassive->Read(&pData->m_dwNewVersion, 4);

    BYTE byMore;
    pMassive->Read(&byMore, 1);
    while (byMore == 1)
    {
        CLIENT_PATCH_FILE* pFile = new CLIENT_PATCH_FILE;
        pFile->dwReceivedSize = 0;
        ClientNetString str;
        pMassive->Read(&pFile->dwID, 4);
        ReadMassiveString(pMassive, &str);
        strcpy_s(pFile->szName, MAX_PATH, str.c_str());
        ReadMassiveString(pMassive, &str);
        strcpy_s(pFile->szPath, MAX_PATH, str.c_str());
        pMassive->Read(&pFile->dwSize, 4);
        pMassive->Read(&pFile->bPacked, 1);
        memset(pFile->szLocalPath, 0, MAX_PATH);
        listFiles.push_back(pFile);
        pMassive->Read(&byMore, 1);
    }
}

void ReadShardList(CMsg* pMsg, DWORD dwFormat)
{
    CClientNetData* pData = g_pClientNetData;
    if (pData->m_listFarms.size())
    {
        for (ClientFarmList::iterator it = pData->m_listFarms.begin();
             it != pData->m_listFarms.end(); ++it)
        {
            if (*it)
                delete *it;
        }
        pData->m_listFarms.clear();
    }
    if (pData->m_listShards.size())
    {
        for (ClientShardList::iterator it = pData->m_listShards.begin();
             it != pData->m_listShards.end(); ++it)
        {
            if (*it)
                delete *it;
        }
        pData->m_listShards.clear();
    }

    BYTE byMore;
    *pMsg >> byMore;
    while (byMore == 1)
    {
        CLIENT_FARM* pFarm = new CLIENT_FARM;
        *pMsg >> pFarm->byID >> pFarm->strName;
        pData->m_listFarms.push_back(pFarm);
        *pMsg >> byMore;
    }

    *pMsg >> byMore;
    while (byMore == 1)
    {
        CLIENT_SHARD* pShard = new CLIENT_SHARD;
#ifdef SRO_CLIENT
        // SShardInfo (client/SShardInfo.h): the same fields under the client's names.
        *pMsg >> pShard->wShardId >> pShard->strName >> pShard->wCurrentUsers >> pShard->wMaxUsers
              >> pShard->bOperating;
        if (dwFormat == 1 || dwFormat == 4)
            *pMsg >> pShard->byFarmId;
#else
        *pMsg >> pShard->wID >> pShard->strName >> pShard->wCurUsers >> pShard->wMaxUsers
              >> pShard->byStatus;
        if (dwFormat == 1 || dwFormat == 4)
            *pMsg >> pShard->byFarmID;
#endif
        pData->m_listShards.push_back(pShard);
        *pMsg >> byMore;
    }
}

// The client's copy (0x4CCAD0) goes with its file transfer manager (Launcher/FileTransMgrFM.cpp,
// not in the client build yet: its CAutoFileManager is the server form there), so it is only
// declared for SRO_CLIENT.
#ifndef SRO_CLIENT
// BUG(LD-021): the FindFirstFileA handle is never closed.
BOOL LoadPackFiles(const char* pszDir, CPackFileManager* pManager)
{
    SetCurrentDirectoryA(pszDir);
    LString strDll = GetGfxDllPath(LString(pszDir));
    if (!pManager->m_Dll.LoadDll(strDll))
        return FALSE;

    IFileManager* pDirManager = pManager->m_Dll.CreateObject(LString(pszDir), 2, 1,
                                                                (DWORD)(DWORD_PTR)&PackCallback,
                                                                LAUNCHER_PACK_KEY);
    if (!pDirManager)
        return FALSE;
    pManager->m_mapManagers.insert(
        GFXFileManagerMap::value_type(LString("WINDOWS_FILE_SYSTEM"), pDirManager));

    WIN32_FIND_DATAA fd;
    HANDLE hFind = FindFirstFileA("*.pk2", &fd);
    if (hFind == INVALID_HANDLE_VALUE)
        return TRUE;

    LString strLower;
    LString strPath;
    for (;;)
    {
        strPath.assign(pszDir, strlen(pszDir));
        strPath.append("\\", 1);
        strPath.append(fd.cFileName, strlen(fd.cFileName));
        IFileManager* pPack = pManager->m_Dll.CreateObject(LString(strPath.c_str()), 1, 1,
                                                              (DWORD)(DWORD_PTR)&PackCallback,
                                                              LAUNCHER_PACK_KEY);
        if (!pPack)
            return FALSE;
        StringToLowerMbcs(fd.cFileName, strLower);
        strcpy_s(fd.cFileName, MAX_PATH, strLower.c_str());
        pManager->m_mapManagers.insert(
            GFXFileManagerMap::value_type(LString(fd.cFileName), pPack));

        if (!FindNextFileA(hFind, &fd))
            return GetLastError() == ERROR_NO_MORE_FILES;
    }
}
#endif

#ifdef SRO_CLIENT
void ReadConfirmCodeImage(CMsg* pMsg)
{
    *pMsg >> g_byConfirmCodeType >> g_wConfirmCodeSize;
    if (g_pConfirmCodeImage)
        free(g_pConfirmCodeImage);  // operator new is malloc in this CRT
    g_pConfirmCodeImage = static_cast<SConfirmCodeImageView*>(operator new(g_wConfirmCodeSize));
    pMsg->ReadBytes(g_pConfirmCodeImage, g_wConfirmCodeSize);
}
#endif

ClientNetString FormatDateTime(const SYSTEMTIME* pDate)
{
    char szDateFormat[MAX_PATH];
    char szTimeFormat[MAX_PATH];
    memset(szTimeFormat, 0, sizeof(szTimeFormat));
    memset(szDateFormat, 0, sizeof(szDateFormat));
    GetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_USE_CP_ACP | LOCALE_SLONGDATE, szDateFormat,
                   MAX_PATH);
    GetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_USE_CP_ACP | LOCALE_STIMEFORMAT, szTimeFormat,
                   MAX_PATH);

    char szTime[MAX_PATH];
    char szDate[MAX_PATH];
    memset(szTime, 0, sizeof(szTime));
    memset(szDate, 0, sizeof(szDate));
    GetTimeFormatA(LOCALE_USER_DEFAULT, LOCALE_USE_CP_ACP, pDate, szTimeFormat, szTime,
                   MAX_PATH);
    GetDateFormatA(LOCALE_USER_DEFAULT, LOCALE_USE_CP_ACP, pDate, szDateFormat, szDate,
                   MAX_PATH);
    strcat_s(szDate, MAX_PATH, " ");
    strcat_s(szDate, MAX_PATH, szTime);
    return ClientNetString(szDate, strlen(szDate));
}
