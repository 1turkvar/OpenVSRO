#include "GameServer/MsgStream.h"

#include "BSNet/Msg.h"

CMsgStream::CMsgStream(CMsg* pMsg)
{
    m_pSource = pMsg;
    m_nWritePos = pMsg->m_wWritePos;
    m_nReadPos = pMsg->m_wReadPos;
    m_dw08 = 0;
    m_nCapacity = pMsg->m_nCapacity;
    if (pMsg->m_nCapacity <= 0)
        BSAssertFail();
    m_pBuffer = pMsg->m_pData;
}

void CMsgStream::Detach(CMsg* pMsg)
{
    if (m_nReadPos != pMsg->m_wReadPos)
    {
        WORD wReadPos = (WORD)m_nReadPos;
        if (wReadPos >= 6 && (int)wReadPos <= pMsg->m_nCapacity)
            pMsg->m_wReadPos = wReadPos;
    }
    if (m_nWritePos != pMsg->m_wWritePos)
    {
        WORD wWritePos = (WORD)m_nWritePos;
        if (wWritePos >= 6 && (int)wWritePos <= pMsg->m_nCapacity)
            pMsg->m_wWritePos = wWritePos;
        // The header size follows the stream even when the position was out of range.
        WORD wSize = (WORD)((WORD)m_nWritePos - 6);
        if (wSize > 0x7FFF)
            BSAssertFail();
        *pMsg->m_pSize = (WORD)((*pMsg->m_pSize & 0x8000) | wSize);
    }
    m_pSource = NULL;
    m_nWritePos = 0;
    m_nReadPos = 0;
    m_dw08 = 0;
    m_nCapacity = 0;
    m_pBuffer = NULL;
}
