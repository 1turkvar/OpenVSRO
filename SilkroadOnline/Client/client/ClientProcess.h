#pragma once

#include <windows.h>

#include "BSLib/thread/ServiceObject.h"

class CMsg;
class CMassiveMsg;

// CClientProcess (RTTI .?AVCClientProcess@@, vftable 0xE1B454): the client's network service object. It
// runs on the owning task's thread (CServiceObject), owns the opcode -> handler table and turns received
// CMsg / CMassiveMsg packets into window notifications (PostMessageA to the +0x4C HWND, or an engine
// message queued through the global client data object when the notification queue is enabled).
//
// The shared BSLib CServiceObject is reused as the base (its 0x4C layout matches: +4 active count, +8 owner,
// +0xC param, +0x10 critical section). Only the derived fields and the 0xFFFF-entry handler table are new.
// Member names ours; the OnMsg_<opcode> names come from the opcodes Initialize stores, not debug symbols.
class CClientProcess : public CServiceObject
{
    // RTTI record accessor (slot 0). The original returns the runtime record at 0xE15344, whose name is
    // "CClientProcess"; modelled with the shared BS runtime-class macro.
    BS_DECLARE_RUNTIME_CLASS(CClientProcess)            // 0

public:
    // A handler is a (virtual) member function of two packet pointers; the table stores member pointers,
    // so MSVC emits the single-inheritance vcall thunks (0x4D33C0 .. 0x4D3540) the binary installs.
    typedef int (CClientProcess::*MsgHandler)(CMsg* pMsg, CMassiveMsg* pMassive);

    CClientProcess();                                                           // 0x4CE3F0
    virtual ~CClientProcess();                          // 1  0x4CE450 (scalar deleting)

    virtual BOOL Initialize(void* pOwner, void* pParam);        // 2  0x4CE560
    virtual DWORD Run(volatile LONG* pbStop, int nIndex);       // 3  0x4CE6B0
    virtual int SignalStop();                                   // 4  0x4CE710
    // slot 5 GetOwner is inherited from CServiceObject.
    virtual int Dispatch(CMsg* pMsg, CMassiveMsg* pMassive);    // 6  0x4CE720
    virtual int OnUnhandledMsg(CMsg* pMsg, CMassiveMsg* pMassive); // 7  0x4CE840

    // Opcode handlers, in vtable slot order. Each takes the normal CMsg and the massive container; one is
    // NULL depending on the path. Slot/opcode pairs come from Initialize's table stores.
    virtual int OnMsg_1001(CMsg* pMsg, CMassiveMsg* pMassive);  // 8   0x4CE8A0  op 0x1001
    virtual int OnMsg_1002(CMsg* pMsg, CMassiveMsg* pMassive);  // 9   0x4CE950  op 0x1002
    virtual int OnMsg_1003(CMsg* pMsg, CMassiveMsg* pMassive);  // 10  0x4CE8C0  op 0x1003
    virtual int OnMsg_1004(CMsg* pMsg, CMassiveMsg* pMassive);  // 11  0x4CFA20  op 0x1004
    virtual int OnMsg_1005(CMsg* pMsg, CMassiveMsg* pMassive);  // 12  0x4CFA70  op 0x1005
    virtual int OnMsg_1006(CMsg* pMsg, CMassiveMsg* pMassive);  // 13  0x4CFD70  op 0x1006
    virtual int OnMsg_2001(CMsg* pMsg, CMassiveMsg* pMassive);  // 14  0x4CE9D0  op 0x2001
    virtual int OnMsg_A100(CMsg* pMsg, CMassiveMsg* pMassive);  // 15  0x4CF0C0  op 0xA100
    virtual int OnMsg_A101(CMsg* pMsg, CMassiveMsg* pMassive);  // 16  0x4CF320  op 0xA101
    virtual int OnMsg_A102(CMsg* pMsg, CMassiveMsg* pMassive);  // 17  0x4CF500  op 0xA102
    virtual int OnMsg_A103(CMsg* pMsg, CMassiveMsg* pMassive);  // 18  0x4CF7A0  op 0xA103
    virtual int OnMsg_A004(CMsg* pMsg, CMassiveMsg* pMassive);  // 19  0x4CFE00  op 0xA004
    virtual int OnMsg_600D(CMsg* pMsg, CMassiveMsg* pMassive);  // 20  0x4CFE30  op 0x600D
    virtual int OnMsg_A104(CMsg* pMsg, CMassiveMsg* pMassive);  // 21  0x4CFEC0  op 0xA104
    virtual int OnMsg_6902(CMsg* pMsg, CMassiveMsg* pMassive);  // 22  0x4D01A0  op 0x2322 / 0x6902
    virtual int OnMsg_2F01(CMsg* pMsg, CMassiveMsg* pMassive);  // 23  0x4CF890  op 0x2F01
    virtual int OnMsg_2F02(CMsg* pMsg, CMassiveMsg* pMassive);  // 24  0x4CF900  op 0x2F02
    virtual int OnMsg_2F03(CMsg* pMsg, CMassiveMsg* pMassive);  // 25  0x4CF990  op 0x2F03
    virtual int OnMsg_6105(CMsg* pMsg, CMassiveMsg* pMassive);  // 26  0x4D01E0  op 0x6105
    virtual int OnMsg_A323(CMsg* pMsg, CMassiveMsg* pMassive);  // 27  0x4D0230  op 0xA323
    virtual int OnMsg_2012(CMsg* pMsg, CMassiveMsg* pMassive);  // 28  0x4D0310  op 0x2012
    virtual int OnMsg_200E(CMsg* pMsg, CMassiveMsg* pMassive);  // 29  0x4D0590  op 0x200E
    virtual int OnMsg_200F(CMsg* pMsg, CMassiveMsg* pMassive);  // 30  0x4D0770  op 0x200F
    virtual int OnMsg_2013(CMsg* pMsg, CMassiveMsg* pMassive);  // 31  0x4D0830  op 0x2013

public:
    HWND        m_hWnd;                 // +0x4C notification window (second Initialize argument)
    UINT        m_nTimerID;             // +0x50 multimedia timer (timeSetEvent / timeKillEvent)
    int         m_bIdentified;          // +0x54 module-identity / session-ready flag
    CMassiveMsg* m_pRecvMassive;        // +0x58 massive message being assembled, cleared after dispatch
    // +0x5C: 0xFFFF member-pointer slots indexed by opcode (rep stosd count 0xFFFF). Initialize fills it
    // with &OnUnhandledMsg then overrides the handled opcodes; Dispatch has no 0xFFFF bound (BUG CL-0972).
    MsgHandler  m_handlers[0xFFFF];     // +0x5C .. +0x40058
};

C_ASSERT(FIELD_OFFSET(CClientProcess, m_hWnd) == 0x4C);
C_ASSERT(FIELD_OFFSET(CClientProcess, m_nTimerID) == 0x50);
C_ASSERT(FIELD_OFFSET(CClientProcess, m_bIdentified) == 0x54);
C_ASSERT(FIELD_OFFSET(CClientProcess, m_pRecvMassive) == 0x58);
C_ASSERT(FIELD_OFFSET(CClientProcess, m_handlers) == 0x5C);
C_ASSERT(sizeof(CClientProcess) == 0x40058);
