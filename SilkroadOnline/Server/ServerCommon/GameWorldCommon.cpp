#include "ServerCommon/GameWorldCommon.h"

#include "BSNet/Msg.h"

// ---------------------------------------------------------------------------------------------
// sGameWorldCreateParam

sGameWorldCreateParam::sGameWorldCreateParam()
{
    m_dw0 = 0;
    m_b4 = 1;
    m_dw8 = 0;
    m_b12 = 0;
    m_b13 = 0;
    m_dwDuration = 0;
    m_dwEmptyRemainTime = 0;
    m_b24 = 0;
    m_vecParam.clear();
}

void sGameWorldCreateParam::CopyTo(sGameWorldCreateParam& dst) const
{
    dst.m_dw0 = m_dw0;
    dst.m_b4 = m_b4;
    dst.m_dw8 = m_dw8;
    dst.m_b12 = m_b12;
    dst.m_b13 = m_b13;
    dst.m_dwDuration = m_dwDuration;
    dst.m_dwEmptyRemainTime = m_dwEmptyRemainTime;
    dst.m_b24 = m_b24;
    // BUG(SM-102): nothing is copied for an empty vector, dst keeps its old values.
    size_t nCount = m_vecParam.size();
    if (nCount)
    {
        dst.m_vecParam.resize(nCount);
        for (size_t i = 0; i < nCount; ++i)
            dst.m_vecParam.at(i) = m_vecParam.at(i);
    }
}

void sGameWorldCreateParam::ReadFromMsg(CMsg* pMsg)
{
    *pMsg >> m_dw0 >> m_b4 >> m_dw8 >> m_b12 >> m_b13 >> m_dwDuration >> m_dwEmptyRemainTime;
    WORD wCount;
    *pMsg >> wCount;
    if (wCount)
    {
        m_vecParam.resize(wCount);
        for (DWORD i = 0; i < wCount; ++i)
            *pMsg >> m_vecParam.at(i);
    }
}

void sGameWorldCreateParam::WriteToMsg(CMsg* pMsg) const
{
    pMsg->WriteBytes(&m_dw0, 4);
    pMsg->WriteBytes(&m_b4, 1);
    pMsg->WriteBytes(&m_dw8, 4);
    pMsg->WriteBytes(&m_b12, 1);
    pMsg->WriteBytes(&m_b13, 1);
    pMsg->WriteBytes(&m_dwDuration, 4);
    pMsg->WriteBytes(&m_dwEmptyRemainTime, 4);
    WORD wCount = (WORD)m_vecParam.size();
    pMsg->WriteBytes(&wCount, 2);
    for (DWORD i = 0; i < wCount; ++i)
        pMsg->WriteBytes(&m_vecParam.at(i), 4);
}
