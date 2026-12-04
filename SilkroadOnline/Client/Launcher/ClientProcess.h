#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/thread/ServiceObject.h"
#include "BSLib/PoolStl.h"
#include "Launcher/ClientNetData.h"         // ClientNetString
#ifdef SRO_CLIENT
#include "client/SConfirmCodeImageView.h"
#endif

class CPackFileManager;
class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

class __single_inheritance CClientProcess;

// Message handler: packets come as pMsg (pMassive NULL), reassembled 0x600D messages as pMassive.
typedef void (CClientProcess::*PFN_CLIENT_HANDLER)(CMsg* pMsg,
                                                   ServerFramework::CMassiveMsg* pMassive);
C_ASSERT(sizeof(PFN_CLIENT_HANDLER) == 4);

// Opcodes CClientProcess handles or sends (engine events 0x1xxx, launcher-internal 0x2Fxx).
enum
{
    CLIENT_MSG_SESSION_CREATED      = 0x1001,
    CLIENT_MSG_SESSION_CLOSED       = 0x1002,
    CLIENT_MSG_SESSION_READY        = 0x1003,
    CLIENT_MSG_FILE_PROGRESS        = 0x1004,
    CLIENT_MSG_FILE_DONE            = 0x1005,
    CLIENT_MSG_FILE_FAILED          = 0x1006,
    CLIENT_MSG_IDENTITY             = 0x2001,   // both directions
    CLIENT_MSG_KEEP_ALIVE           = 0x2002,
    CLIENT_MSG_PEER_JOINED          = 0x200E,
    CLIENT_MSG_PEER_LEFT            = 0x200F,
    CLIENT_MSG_PEER_SETUP           = 0x2012,
    CLIENT_MSG_PEER_HELLO           = 0x2013,
    CLIENT_MSG_CONNECT_DOWNLOAD     = 0x2F01,   // CClientNet::PostConnectDownload
    CLIENT_MSG_CANCEL_DOWNLOAD      = 0x2F02,   // CClientNet::PostCancelDownload
    CLIENT_MSG_TIMER                = 0x2F03,   // posted by the multimedia timer
    CLIENT_MSG_MASSIVE              = 0x600D,
    CLIENT_MSG_PEER_SETUP_ACK       = 0x6011,   // datagram to the server
    CLIENT_MSG_6902                 = 0x6902,
    GATEWAY_MSG_PATCH_REQ           = 0x6100,
    AGENT_MSG_LOGIN_REQ             = 0x6103,
    GATEWAY_MSG_NOTICE_REQ          = 0x6104,
    CLIENT_MSG_FILE_ACK             = 0xA004,
    GATEWAY_MSG_PATCH_ACK           = 0xA100,   // massive
    GATEWAY_MSG_SHARD_LIST_ACK      = 0xA101,
    GATEWAY_MSG_LOGIN_ACK           = 0xA102,
    AGENT_MSG_LOGIN_ACK             = 0xA103,
    GATEWAY_MSG_NOTICE_ACK          = 0xA104,   // massive
#ifdef SRO_CLIENT
    GATEWAY_MSG_CONFIRM_CODE        = 0x2322,   // sro_client only: the confirmation-code picture
    GATEWAY_MSG_CONFIRM_CODE_ACK    = 0xA323,   // sro_client only: answer to the code of 0x6323
#endif
};

// Notifications to the dialog window (CClientNetData::m_bUseMsgQueue: queued as messages of
// opcode (notification - WM_USER) with the DWORDs wParam and lParam instead).
enum
{
    CLIENT_WM_UNHANDLED             = 0x13F0,   // wParam 0: lParam is the CMsg, 1: the
                                                // CMassiveMsg; the receiver releases it
    CLIENT_WM_PATCH_RESULT          = 0x13F1,   // wParam 1 up to date, 2 patch needed
                                                // (lParam new version), 3..5 errors
    CLIENT_WM_SHARD_LIST            = 0x13F2,
    CLIENT_WM_LOGIN_RESULT          = 0x13F3,   // wParam / lParam result codes
    CLIENT_WM_NOTICES               = 0x13F4,
    CLIENT_WM_DOWNLOAD_START        = 0x13F5,
    CLIENT_WM_DOWNLOAD_PROGRESS     = 0x13F6,   // lParam &g_ClientNetShared
    CLIENT_WM_FILE_RECEIVED         = 0x13F7,   // lParam the CLIENT_PATCH_FILE
    CLIENT_WM_DOWNLOAD_DONE         = 0x13F8,   // lParam new version
    CLIENT_WM_DOWNLOAD_ERROR        = 0x13F9,   // wParam 2 nothing to download, 3 transfer
                                                // failed, 4 session lost, 5 no connection
    CLIENT_WM_DOWNLOAD_CANCELED     = 0x13FA,
    CLIENT_WM_DISCONNECTED          = 0x13FB,
    CLIENT_WM_6902                  = 0x13FC,
    CLIENT_WM_PEER_SETUP            = 0x13FE,
    CLIENT_WM_PEER_CHANGED          = 0x13FF,   // wParam slot, lParam the peer's address
                                                // (joined) or the reason (left)
#ifdef SRO_CLIENT
    CLIENT_WM_CONFIRM_CODE          = 0x1402,   // the picture is in g_pConfirmCodeImage
    CLIENT_WM_CONFIRM_CODE_RESULT   = 0x1403,   // lParam the result, wParam (result 2) two words
#endif
};

// The launcher's message handler (task g_dwClientTaskID, runtime class 0x49bfc8, vftable
// 0x49c0c4): answers of the gateway, agent and download servers, the engine's session and
// file transfer events and the launcher's own messages. It keeps CClientNetData up to date and
// tells the dialog window (CClientNet::Start's dwTaskParam) about the results.
// The game client has the same class (SRO_CLIENT; runtime class 0xE15344 with CreateObject
// 0x4CE390 / DeleteObject 0x4CE500, vftable 0xE1B454, 32 slots): it also handles the
// confirmation-code picture 0x2322 and its result 0xA323 (slots 26 / 27; the peer handlers move to
// 28..31) and reads the login error 1 of 0xA102 differently. Client addresses below in brackets.
class CClientProcess : public CServiceObject
{
    BS_DECLARE_DYNCREATE(CClientProcess)                                        // 0 [0x4CE520]

public:
    // 0x40a1b0 [0x4CE3F0]
    CClientProcess();
    // 0x40a210 [scalar deleting 0x4CE450]
    virtual ~CClientProcess();                                                  // 1

    // 0x40a2d0 [0x4CE560]: pParam is the dialog window. Fills the handler table and starts the
    // 1.666 s multimedia timer that posts CLIENT_MSG_TIMER to the task.
    virtual BOOL Initialize(void* pOwner, void* pParam);                       // 2
    // 0x40a400 [0x4CE6B0]: dispatches the task's messages until the queue fails or the stop flag
    // is set.
    virtual DWORD Run(volatile LONG* pbStop, int nIndex);                      // 3
    // 0x40a460 [0x4CE710]: kills the timer.
    virtual int SignalStop();                                                   // 4

    // 0x40a470 [0x4CE720]: calls the handler of the opcode; a message whose opcode has neither
    // 0x1000 nor 0x2000 set is a peer datagram and must carry the pair value of (sender slot, own
    // slot). The message is released afterwards unless the unhandled handler took it.
    virtual void Dispatch(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);  // 6
    // 0x40a590 [0x4CE840]: hands the message to the dialog (window message or queue).
    virtual void OnUnhandledMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 7

    // 0x40a5f0, 0x40a790, 0x40a680 [0x4CE8A0, 0x4CE950, 0x4CE8C0]: session events of the engine.
    virtual void OnMsg_1001(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 8
    virtual void OnMsg_1002(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 9
    virtual void OnMsg_1003(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 10
    // 0x40b8f0, 0x40b9c0, 0x40bd40 [0x4CFA20, 0x4CFA70, 0x4CFD70]: file transfer events of the
    // engine.
    virtual void OnMsg_1004(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 11
    virtual void OnMsg_1005(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 12
    virtual void OnMsg_1006(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 13
    // 0x40a870 [0x4CE9D0]: the server says which module it is; logs in or starts the download.
    virtual void OnMsg_2001(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 14
    // 0x40af40, 0x40b190, 0x40b370, 0x40b650, 0x40be30, 0x40beb0, 0x40bf80, 0x40c210
    // [0x4CF0C0, 0x4CF320, 0x4CF500, 0x4CF7A0, 0x4CFE00, 0x4CFE30, 0x4CFEC0, 0x4D01A0]
    virtual void OnMsg_A100(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 15
    virtual void OnMsg_A101(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 16
    virtual void OnMsg_A102(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 17
    virtual void OnMsg_A103(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 18
    virtual void OnMsg_A004(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 19
    virtual void OnMsg_600D(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 20
    virtual void OnMsg_A104(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 21
    virtual void OnMsg_6902(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 22
    // 0x40b780, 0x40b7f0, 0x40b860 [0x4CF890, 0x4CF900, 0x4CF990]: launcher messages.
    virtual void OnMsg_2F01(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 23
    virtual void OnMsg_2F02(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 24
    virtual void OnMsg_2F03(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 25
#ifdef SRO_CLIENT
    // [0x4D01E0]: the confirmation-code picture (ReadConfirmCodeImage), then
    // CLIENT_WM_CONFIRM_CODE.
    virtual void OnMsg_2322(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 26
    // [0x4D0230]: {BYTE result; result 2: DWORD, DWORD} -> CLIENT_WM_CONFIRM_CODE_RESULT.
    virtual void OnMsg_A323(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 27
#endif
    // 0x40c2c0, 0x40c540, 0x40c680, 0x40c740 [0x4D0310, 0x4D0590, 0x4D0770, 0x4D0830]: peers
    // (client slots 28..31).
    virtual void OnMsg_2012(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 26
    virtual void OnMsg_200E(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 27
    virtual void OnMsg_200F(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 28
    virtual void OnMsg_2013(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);   // 29

    // 0x40a2a0 [0x4CE530]: multimedia timer callback; dwUser is the task.
    static void CALLBACK OnTimerEvent(UINT uTimerID, UINT uMsg, DWORD_PTR dwUser,
                                      DWORD_PTR dw1, DWORD_PTR dw2);

protected:
    // 0x40c240 [0x4D0290]
    void Notify(UINT uMsg, WPARAM wParam, LPARAM lParam);
    // 0x6104 {locale} to the gateway (asks for the notices).
    void SendNoticeRequest();

public:
    HWND                    m_hWnd;                 // +4C  the dialog window (pParam)
    UINT                    m_uTimerID;             // +50
    BOOL                    m_bIdentified;          // +54  0x2001 received on this session
    ServerFramework::CMassiveMsg* m_pMassive;       // +58  0x600D being reassembled
    // BUG(LD-025) / BUG(CL-0972): room for 0xFFFF opcodes only; opcode 0xFFFF reads behind the
    // object.
    PFN_CLIENT_HANDLER      m_aHandler[0xFFFF];     // +5C
};

C_ASSERT(FIELD_OFFSET(CClientProcess, m_hWnd) == 0x4C);
C_ASSERT(FIELD_OFFSET(CClientProcess, m_pMassive) == 0x58);
C_ASSERT(FIELD_OFFSET(CClientProcess, m_aHandler) == 0x5C);
C_ASSERT(sizeof(CClientProcess) == 0x40058);

// 0x4095b0 [0x4CD780]: the patch information of 0xA100 (download server, new version, files).
void ReadPatchFileList(ServerFramework::CMassiveMsg* pMassive);
// 0x409840 [0x4CDA30]: the farms and shards of 0xA101. The shards carry their farm in the formats
// 1 and 4 (CClientNet::m_dwShardListFormat).
void ReadShardList(CMsg* pMsg, DWORD dwFormat);
// 0x4088a0 [0x4CCAD0]: loads GFXFileManager.dll from pszDir, opens the directory and every *.pk2
// file in it and registers them in pManager (pack files by their lower-case file name). Also
// makes pszDir the current directory.
BOOL LoadPackFiles(const char* pszDir, CPackFileManager* pManager);
// 0x40b1c0 [0x4CF350]: "<date> <time>" in the user's long date and time formats.
ClientNetString FormatDateTime(const SYSTEMTIME* pDate);

#ifdef SRO_CLIENT
// [0x4CD3C0]: {BYTE type, WORD size, size bytes} of 0x2322 into the confirmation-code globals
// (the old picture is freed first).
void ReadConfirmCodeImage(CMsg* pMsg);

// The confirmation-code picture of 0x2322 (CPSTitle shows it on CLIENT_WM_CONFIRM_CODE). Plain
// globals, zeroed by the static initialiser 0x4C76A0; the picture is freed at exit (0x4CD390).
// g_pConfirmCodeImage (0x0115E4A0, operator new of g_wConfirmCodeSize bytes) is declared in
// client/SConfirmCodeImageView.h.
extern BYTE g_byConfirmCodeType;                        // 0x0115E49C
extern WORD g_wConfirmCodeSize;                         // 0x0115E49E
#endif
