#include "client/ClientNet.h"     // g_pClientNet (winsock2.h before windows.h)
#include "ClientMsg.h"

#include "BSNet/Msg.h"
#include "CMsgHooker.h"             // g_pMsgHooker
#include "MsgStreamBuffer.h"

// 0x832C60
void __stdcall ReleaseMessageStream(CMsgStreamBuffer* pStream)
{
    // BUG(CL-0967): the original returns an uninitialized eax when pStream is NULL (its callers ignore it).
    if (pStream)
        delete pStream;             // scalar deleting destructor, flags = 1
}

// 0x8336E0
CClientMsg::CClientMsg()
{
    // The two list members construct their sentinels; +10..+1B stay untouched.
}

// 0x834A40 (scalar deleting destructor 0x834AF0)
CClientMsg::~CClientMsg()
{
    CMsgStreamBuffer* p;
    while ((p = PopFrontStream()) != 0)
    {
        p->m_nRead = p->m_nWritten;     // mark the stream fully read before release
        ReleaseMessageStream(p);
    }
    // m_listSend then m_listRecv are cleared by their destructors here.
    // BUG(CL-0968): the send list is only freed, never drained, so any streams it still holds leak.
}

// 0x834920
CMsgStreamBuffer* CClientMsg::PopFrontStream()
{
    if (m_listRecv.empty())
        return 0;
    CMsgStreamBuffer* p = m_listRecv.front();
    m_listRecv.pop_front();
    return p;
}

namespace
{
    // The camera-frame listener: an object with the callback in its vtable slot 4 (class unknown).
    struct SCameraFrameListenerView
    {
        struct Vtbl
        {
            void* reserved_00_03[4];                                                    // slots 0..3
            // slot 4 (+0x10)
            void (__thiscall* OnCameraFrame)(SCameraFrameListenerView* pListener, const D3DXVECTOR3* pPosition,
                                             const D3DXVECTOR3* pFront, const D3DXVECTOR3* pTop);
        };
        const Vtbl* vfptr;   // +0x00
    };
}

// 0x00EED340: read only by DispatchOptionalClientCallback; never assigned in this client.
static SCameraFrameListenerView* g_pCameraFrameListener = NULL;

// 0x834BC0
void DispatchOptionalClientCallback(const D3DXVECTOR3* pPosition, const D3DXVECTOR3* pFront,
                                    const D3DXVECTOR3* pTop)
{
    if ( g_pCameraFrameListener )
        g_pCameraFrameListener->vfptr->OnCameraFrame(g_pCameraFrameListener, pPosition, pFront, pTop);
}

// 0x834720
char CClientMsg::PollNetworkStreams()
{
    if (!g_pClientNet)
        return 1;

    CQueMT9x<CMsg*>* pQueue = g_pClientNet->GetRecvQueue();
    CMsg* pMsg = NULL;
    while (pQueue->Pop(&pMsg, 0, FALSE) && pMsg)
    {
        // The unread payload becomes a stream of its own (copied).
        CMsgStreamBuffer* pStream = new CMsgStreamBuffer(pMsg->GetOpcode(), pMsg->m_pData + pMsg->m_wReadPos,
                                                         pMsg->GetPayloadSize(), 1);
        if (g_pMsgHooker && g_pMsgHooker->Slot2((DWORD)(DWORD_PTR)pStream) == 1)
        {
            // The hook took the packet: it is dropped unread.
            pStream->m_nRead = pStream->m_nWritten;
            ReleaseMessageStream(pStream);
        }
        else
        {
            m_listRecv.push_back(pStream);
        }
        pMsg->SkipRemaining();
        g_pClientNet->ReleaseMsg(pMsg);
        pMsg = NULL;
    }
    return 1;
}

// 0x8348A0
void CClientMsg::QueueMessage(CMsgStreamBuffer* pStream)
{
    m_listRecv.push_back(pStream);
}
