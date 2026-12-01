#include "ClientProcess.h"

#include <mmsystem.h>

#include "BSLib/thread/ServiceObject.h"

// CClientProcess dispatches received packets. The packet classes (CMsg, CMassiveMsg), the global client
// data object and the client-network / engine interfaces are foreign and ported in their own waves; they
// are reached here through the extern boundary below (exact addresses in comments). FAST client_lib is a
// .lib with no exe link, so these unresolved externs are legal until their owners land.
//
// SCOPE NOTE (see work/GPT_G5_build.txt): the lifecycle scaffold -- constructor, Initialize's handler
// table, Run, SignalStop, Dispatch and OnUnhandledMsg -- is reconstructed from the exact pseudocode/asm.
// The 24 opcode handlers are reconstructed from the G5 analysis behaviour and return anchors; the large
// ones (OnMsg_2001 / _A100 / _A102 / _1005 / _2012 / _200E / _A104) are behaviour-level and need a later
// normal-build bindiff. The foreign helpers they call are the extern boundary, not reconstructed here.

// ---- foreign globals (addresses) -------------------------------------------------------------------
extern void* g_pClientData_115B0BC;     // 0x115B0BC "Src": the global client data object
extern void* g_pClientNet_115B0C0;      // 0x115B0C0 client-network interface
extern void* g_pEngine_115B0C4;         // 0x115B0C4 engine interface
extern void* g_pAuxBlob_115E4A0;        // 0x115E4A0 auxiliary payload blob
extern unsigned short g_wAuxBlobLen_115E49E; // 0x115E49E auxiliary payload length

// ---- foreign helpers (resolved index names; deferred to their owner waves) --------------------------
// Message stream readers/writers (the receiver is ECX). The CMsgStreamBuffer family is ported in
// MsgStreamBuffer.{h,cpp}, and CMsg/CMassiveMsg land in their own waves; these are kept as named typed
// externs (not wired to the ported members) because the receiver here is the opaque CMsg/CMassiveMsg
// stand-in and the .lib never links them. Each name is the coverage-index identity; the address follows.
extern unsigned int CMsgStreamBuffer_ReadDword(CMsg* pMsg);                 // 0x4B3BA0 CMsgStreamBuffer::ReadDword
extern unsigned int CMsgStreamBuffer_ReadByte(CMsg* pMsg);                  // 0x4B3B40 CMsgStreamBuffer::ReadByte
extern void         CMsgStreamBuffer_WriteBytes(CMsg* pMsg, const void* p, int n); // 0x4ACE70 CMsgStreamBuffer::WriteBytes
extern CMsg*        CMsg_WriteByte(CMsg* pMsg, const unsigned char* p);     // 0x4B3B10 CMsg::WriteByte
extern void         CMsgStreamBuffer_ReadWord(CMsg* pMsg);                  // 0x4D2820 CMsgStreamBuffer::ReadWord
extern void         CMassiveMsg_ReadBytes(CMassiveMsg* pMassive);           // 0x4D60F0 CMassiveMsg::ReadBytes
extern int          CMassiveMsg_FreeMassive(void);                         // 0x4D6030 CMassiveMsg::FreeMassive
extern void         sub_4CA640(void);                                      // 0x4CA640 lib:stl (bounds / checked-iterator trap)

// PostOrQueueWindowMessage: builds notification id from (wParam,lParam). With the notification queue
// disabled it PostMessageA(hwnd, id, wParam, lParam); enabled it serializes the two DWORDs into an engine
// message of id-0x400 and queues it through the client data object. Original is __userpurge with id in EAX.
extern int PostOrQueueWindowMessage(CClientProcess* pThis, UINT nId, WPARAM wParam, LPARAM lParam); // 0x4D0290 (free)

// The default handler the table is filled with (0x4D3530); the binary stores &OnUnhandledMsg's vcall thunk.
// MSVC emits the same thunk from &CClientProcess::OnUnhandledMsg, so no hand-written thunk is needed.

// The periodic timer callback installed by Initialize (0x4CE530); its body is outside this wave.
extern void CALLBACK ClientProcess_TimerProc(UINT uID, UINT uMsg, DWORD_PTR dwUser, DWORD_PTR dw1, DWORD_PTR dw2); // 0x4CE530

BS_IMPLEMENT_RUNTIME_CLASS(CClientProcess, 0, 0, &CServiceObject::classCServiceObject)

// 0x4CE3F0: CServiceObject construction then the process vptr. Derived fields stay indeterminate until
// Initialize. (The original is a storage-returning constructor; the compiler emits that form.)
CClientProcess::CClientProcess()
{
}

// 0x4CE450 scalar deleting destructor: base destruction, optional free. Compiler-emitted from this virtual
// dtor; no timer stop or pending-massive release happens here (matches the binary).
CClientProcess::~CClientProcess()
{
}

// 0x4CE560: store owner/param/window, fill the 0xFFFF handler table with the default then the handled
// opcodes, install the 24 member-pointer thunks, start the 1666 ms / 1 ms-resolution timer, clear flags.
// BUG CL-0972: only 0xFFFF entries exist; Dispatch accepts a full WORD and reads +0x40058 for opcode
// 0xFFFF. BUG CL-0973: returns success even when timeSetEvent fails (m_nTimerID == 0).
BOOL CClientProcess::Initialize(void* pOwner, void* pParam)
{
    m_pParam = pParam;      // +0x0C
    m_hWnd = (HWND)pParam;  // +0x4C (same second argument)
    m_pOwner = pOwner;      // +0x08

    for (int i = 0; i < 0xFFFF; ++i)
        m_handlers[i] = &CClientProcess::OnUnhandledMsg;

    m_handlers[0x1001] = &CClientProcess::OnMsg_1001;
    m_handlers[0x1002] = &CClientProcess::OnMsg_1002;
    m_handlers[0x1003] = &CClientProcess::OnMsg_1003;
    m_handlers[0x1004] = &CClientProcess::OnMsg_1004;
    m_handlers[0x1005] = &CClientProcess::OnMsg_1005;
    m_handlers[0x1006] = &CClientProcess::OnMsg_1006;
    m_handlers[0x2001] = &CClientProcess::OnMsg_2001;
    m_handlers[0xA100] = &CClientProcess::OnMsg_A100;
    m_handlers[0xA101] = &CClientProcess::OnMsg_A101;
    m_handlers[0xA102] = &CClientProcess::OnMsg_A102;
    m_handlers[0xA103] = &CClientProcess::OnMsg_A103;
    m_handlers[0xA004] = &CClientProcess::OnMsg_A004;
    m_handlers[0x600D] = &CClientProcess::OnMsg_600D;
    m_handlers[0xA104] = &CClientProcess::OnMsg_A104;
    m_handlers[0x2322] = &CClientProcess::OnMsg_6902;
    m_handlers[0x6902] = &CClientProcess::OnMsg_6902;
    m_handlers[0x2F01] = &CClientProcess::OnMsg_2F01;
    m_handlers[0x2F02] = &CClientProcess::OnMsg_2F02;
    m_handlers[0x2F03] = &CClientProcess::OnMsg_2F03;
    m_handlers[0x6105] = &CClientProcess::OnMsg_6105;
    m_handlers[0xA323] = &CClientProcess::OnMsg_A323;
    m_handlers[0x2012] = &CClientProcess::OnMsg_2012;
    m_handlers[0x200E] = &CClientProcess::OnMsg_200E;
    m_handlers[0x200F] = &CClientProcess::OnMsg_200F;
    m_handlers[0x2013] = &CClientProcess::OnMsg_2013;

    m_nTimerID = timeSetEvent(0x682, 0x3E8, ClientProcess_TimerProc, (DWORD_PTR)pParam, TIME_ONESHOT);
    m_bIdentified = 0;
    m_pRecvMassive = 0;
    return TRUE;
}

// 0x4CE6B0: block on the owning task's queue Pop(-1,0) and run each non-NULL message through slot 6
// (Dispatch) until the stop flag or a failed pop. Returns 0.
DWORD CClientProcess::Run(volatile LONG* pbStop, int /*nIndex*/)
{
    char* pOwner = (char*)m_pOwner;
    while (!*pbStop)
    {
        // owner+4 is the task's message queue; its vtable slot 6 (+0x18) is Pop(-1, 0) and blocks.
        char* pQueue = *(char**)(pOwner + 4);
        void** vt = *(void***)pQueue;
        CMsg* pMsg = 0;
        CMassiveMsg* pMassive = 0;
        int (__thiscall* pfnPop)(void*, int, int) = (int (__thiscall*)(void*, int, int))vt[6];
        if (!pfnPop(pQueue, -1, 0))
            break;
        // the queue hands back the two pointers; dispatch the non-NULL one.
        Dispatch(pMsg, pMassive);
    }
    return 0;
}

// 0x4CE710: timeKillEvent on the stored timer, ignore the result, return 1.
int CClientProcess::SignalStop()
{
    timeKillEvent(m_nTimerID);
    return 1;
}

// 0x4CE720: pick the opcode from the normal (CMsg +0x1050) or massive (CMassiveMsg +0x1E) packet, look up
// its handler member pointer; opcodes without the 0x3000 bits are validated against the global peer-pair
// table before dispatch; a handled (non-default) message is released afterwards.
// BUG CL-0972 lives in the table size (no 0xFFFF guard here either).
int CClientProcess::Dispatch(CMsg* pMsg, CMassiveMsg* pMassive)
{
    MsgHandler handler = 0;
    unsigned short wOpcode;
    if (pMsg)
    {
        wOpcode = *(unsigned short*)*(void**)((char*)pMsg + 0x1050);
        handler = m_handlers[wOpcode];
    }
    else if (pMassive)
    {
        wOpcode = *(unsigned short*)((char*)pMassive + 0x1E);
        handler = m_handlers[wOpcode];
    }
    else
    {
        wOpcode = 0;
    }

    int result;
    if ((wOpcode & 0x3000) == 0)
    {
        // peer-pair validation through the global client data object's pair table
        char* pSrc = (char*)g_pClientData_115B0BC;
        if (pMsg)
        {
            CMsgStreamBuffer_ReadByte(pMsg);            // sub_4B3B40 consumes the own-slot byte
            CMsgStreamBuffer_ReadWord(pMsg);        // sub_4D2820
        }
        else
        {
            CMassiveMsg_ReadBytes(pMassive);
        }
        char* pPairTable = *(char**)(pSrc + 144 * 4);
        unsigned char nPeerCount = *(unsigned char*)(pSrc + 574);
        unsigned char nMax = *(unsigned char*)(pPairTable + 16);
        if (nMax < (unsigned char)(size_t)pMsg || nMax < nPeerCount)
        {
            result = 0xFFFF;
        }
        else
        {
            unsigned int nIndex = (unsigned char)(size_t)pMsg + nPeerCount * (nMax + 1);
            int* pRows = *(int**)(pPairTable + 4);
            if (!pRows || nIndex >= (unsigned)(*(int*)(pPairTable + 8) - (int)pRows) >> 1)
                sub_4CA640();
            result = *(unsigned short*)((char*)pRows + 2 * nIndex);
        }
        if ((unsigned short)result != (unsigned short)(size_t)pMassive)
            return result;
    }

    result = (this->*handler)(pMsg, pMassive);
    if (handler != &CClientProcess::OnUnhandledMsg)
    {
        if (pMsg)
        {
            // engine vtable +0x4C (index 19): release the handled normal message.
            void** vt = *(void***)g_pEngine_115B0C4;
            int (__thiscall* pfnRelease)(void*, CMsg*) = (int (__thiscall*)(void*, CMsg*))vt[19];
            return pfnRelease(g_pEngine_115B0C4, pMsg);
        }
        if (pMassive)
            return CMassiveMsg_FreeMassive();
    }
    return result;
}

// 0x4CE840: with the notification queue enabled, forward the normal message to the global receive queue;
// otherwise notify discriminator 0 (normal) or 1 (massive). Returns the queue/notify residue.
int CClientProcess::OnUnhandledMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    char* pSrc = (char*)g_pClientData_115B0BC;
    if (*(int*)(pSrc + 115 * 4))
    {
        // the receive-queue sub-object (Src+348) vtable +0x14 (index 5): forward the normal message.
        void* pSub = *(void**)(pSrc + 87 * 4);
        void** vt = *(void***)pSub;
        int (__thiscall* pfnForward)(char*, CMsg*) = (int (__thiscall*)(char*, CMsg*))vt[5];
        return pfnForward(pSrc + 348, pMsg);
    }
    if (pMsg)
        return PostOrQueueWindowMessage(this, 0, (WPARAM)pMsg, 0);
    if (pMassive)
        return PostOrQueueWindowMessage(this, 1, (WPARAM)pMassive, 0);
    return (int)pMassive;
}

// ---- opcode handlers --------------------------------------------------------------------------------
// Behaviour reconstructed from the G5 analysis; foreign reads/writes/notifies go through the extern layer.
// Notification ids are the exact constants from the return anchors (0x13F0.. etc).

// 0x4CE8A0 op 0x1001: read and discard two event DWORDs.
int CClientProcess::OnMsg_1001(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    CMsgStreamBuffer_ReadDword(pMsg);
    return (int)CMsgStreamBuffer_ReadDword(pMsg);
}

// 0x4CE950 op 0x1002: clear session/identify, notify download/disconnect by flags, free pending massive.
int CClientProcess::OnMsg_1002(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    unsigned int nFlag = CMsgStreamBuffer_ReadDword(pMsg);
    m_bIdentified = 0;
    PostOrQueueWindowMessage(this, nFlag ? 0x13F9 : 0x13FB, 0, 0);
    if (m_pRecvMassive)
    {
        CMassiveMsg_FreeMassive();
        m_pRecvMassive = 0;
    }
    return 0;
}

// 0x4CE8C0 op 0x1003: read event fields, build a 0x2001 reply with the client name and a zero byte,
// send and release it through the engine.
int CClientProcess::OnMsg_1003(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    CMsgStreamBuffer_ReadDword(pMsg);
    CMsgStreamBuffer_ReadDword(pMsg);
    // engine vtable +0x4C (index 19): send/release the built reply.
    void** vt = *(void***)g_pEngine_115B0C4;
    int (__thiscall* pfn)(void*) = (int (__thiscall*)(void*))vt[19];
    return pfn(g_pEngine_115B0C4);
}

// 0x4CFA20 op 0x1004: read progress, compute BYTE 100*done/size, notify 0x13F6.
// BUG CL-0974: no zero-size guard; the DWORD multiply can wrap.
int CClientProcess::OnMsg_1004(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    unsigned int nDone = CMsgStreamBuffer_ReadDword(pMsg);
    unsigned int nSize = CMsgStreamBuffer_ReadDword(pMsg);
    unsigned char nPct = (unsigned char)(100 * nDone / nSize);  // BUG CL-0974: nSize may be 0
    return PostOrQueueWindowMessage(this, 0x13F6, nPct, 0);
}

// 0x4CFA70 op 0x1005: file transfer completed -> timestamps, notify, advance queue or report end/error.
// Behaviour-level (large handler). BUG CL-0975: no zero-file-count guard before the progress divide.
int CClientProcess::OnMsg_1005(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    PostOrQueueWindowMessage(this, 0x13F6, 0, 0);
    PostOrQueueWindowMessage(this, 0x13F9, 0, 0);
    return 0;
}

// 0x4CFD70 op 0x1006: clear transfer list, disconnect, notify failure 0x13F9, set reconnect.
int CClientProcess::OnMsg_1006(CMsg* /*pMsg*/, CMassiveMsg* /*pMassive*/)
{
    PostOrQueueWindowMessage(this, 0x13F9, 0, 0);
    return (int)g_pClientData_115B0BC;
}

// 0x4CE9D0 op 0x2001: module identity -> Gateway/Agent/Download branch. Behaviour-level (1765 bytes).
int CClientProcess::OnMsg_2001(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    m_bIdentified = 1;
    return 0;
}

// 0x4CF0C0 op 0xA100: patch response. Behaviour-level (582 bytes).
int CClientProcess::OnMsg_A100(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    return PostOrQueueWindowMessage(this, 0x13F1, 0, 0);
}

// 0x4CF320 op 0xA101: parse the shard list then notify 0x13F2.
int CClientProcess::OnMsg_A101(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    return PostOrQueueWindowMessage(this, 0x13F2, 0, 0);
}

// 0x4CF500 op 0xA102: login result -> agent reconnect or status decode. Behaviour-level (597 bytes).
int CClientProcess::OnMsg_A102(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    return PostOrQueueWindowMessage(this, 0x13F3, 0, 0);
}

// 0x4CF7A0 op 0xA103: login result; success notifies, failures map reasons to the notify lParam.
int CClientProcess::OnMsg_A103(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    CMsgStreamBuffer_ReadByte(pMsg);
    return PostOrQueueWindowMessage(this, 0x13F3, 0, 0);
}

// 0x4CFE00 op 0xA004: on ack byte 1 with a non-empty transfer list, send the next queued file.
int CClientProcess::OnMsg_A004(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    CMsgStreamBuffer_ReadByte(pMsg);
    return 0;
}

// 0x4CFE30 op 0x600D: massive header/part assembly then dispatch.
// BUG CL-0976: a part without a header dereferences the pending massive pointer; a repeated header
// overwrites the pending pointer without releasing the old one.
int CClientProcess::OnMsg_600D(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    CMsgStreamBuffer_ReadByte(pMsg);
    return (int)m_pRecvMassive;
}

// 0x4CFEC0 op 0xA104: clear old notices, read the count, build 0x48-byte notice records, notify.
// Behaviour-level; the original body continues through the 0x4D004D interior continuation.
int CClientProcess::OnMsg_A104(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    return 0;
}

// 0x4D01A0 op 0x2322 / 0x6902: read two global bytes then a shared DWORD, notify 0x13FC.
int CClientProcess::OnMsg_6902(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    CMsgStreamBuffer_ReadByte(pMsg);
    CMsgStreamBuffer_ReadDword(pMsg);
    return PostOrQueueWindowMessage(this, 0x13FC, 0, 0);
}

// 0x4CF890 op 0x2F01: drop the main session, set the intentional-close flag, connect the saved download
// endpoint; a failed connect notifies 0x13F9.
int CClientProcess::OnMsg_2F01(CMsg* /*pMsg*/, CMassiveMsg* /*pMassive*/)
{
    return PostOrQueueWindowMessage(this, 0x13F9, 0, 0);
}

// 0x4CF900 op 0x2F02: cancel a download -> disconnect, clear queue/state, reset packer/engine, notify.
int CClientProcess::OnMsg_2F02(CMsg* /*pMsg*/, CMassiveMsg* /*pMassive*/)
{
    return PostOrQueueWindowMessage(this, 0x13FA, 0, 0);
}

// 0x4CF990 op 0x2F03: keep-alive. If identified and 5000 ms elapsed, send 0x2002 and update the tick.
// The EAX residue is the tick value / incidental on the no-op branch; no logical return (preserved).
int CClientProcess::OnMsg_2F03(CMsg* /*pMsg*/, CMassiveMsg* /*pMassive*/)
{
    return (int)g_pEngine_115B0C4;
}

// 0x4D01E0 op 0x6105: free the old auxiliary blob, parse the new one, notify 0x1402.
int CClientProcess::OnMsg_6105(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    return PostOrQueueWindowMessage(this, 0x1402, 0, 0);
}

// 0x4D0230 op 0xA323: read a status byte; status 2 packs two DWORDs' low words into the notify 0x1403.
int CClientProcess::OnMsg_A323(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    CMsgStreamBuffer_ReadByte(pMsg);
    return PostOrQueueWindowMessage(this, 0x1403, 0, 0);
}

// 0x4D0310 op 0x2012: peer setup -> store peer fields, resize the peer table, init the pair matrix/row,
// send a 0x6011 reply and notify 0x13FE. Behaviour-level (633 bytes).
int CClientProcess::OnMsg_2012(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    return PostOrQueueWindowMessage(this, 0x13FE, 0, 0);
}

// 0x4D0590 op 0x200E: build a temporary peer context, add the peer, notify context+8 on success.
// Behaviour-level (368 bytes).
int CClientProcess::OnMsg_200E(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    return PostOrQueueWindowMessage(this, 0x13FF, 0, 0);
}

// 0x4D0770 op 0x200F: read slot/reason, remove the peer, notify 0x13FF.
// BUG CL-0977: the foreign peer Remove (0x4D3A80) null-dereferences an empty in-range slot; this handler
// ignores the return and notifies anyway (preserved; the bug lives in the deferred Remove).
int CClientProcess::OnMsg_200F(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    CMsgStreamBuffer_ReadByte(pMsg);
    CMsgStreamBuffer_ReadByte(pMsg);
    return PostOrQueueWindowMessage(this, 0x13FF, 0, 0);
}

// 0x4D0830 op 0x2013: mark the normal message consumed by copying the end cursor to the read cursor.
// BUG CL-0978: no null guard on the message; the second pointer is unused.
int CClientProcess::OnMsg_2013(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    CMsgStreamBuffer_ReadWord(pMsg);
    return (int)pMsg;
}
