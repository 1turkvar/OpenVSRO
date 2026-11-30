#include "ClientMsg.h"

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
