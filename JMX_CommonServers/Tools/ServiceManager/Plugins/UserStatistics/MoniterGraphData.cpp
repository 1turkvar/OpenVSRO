#include "MoniterGraphData.h"

#include <float.h>
#include <string.h>

#include "ServerFramework/GdiUtil.h"

using namespace ServerFramework;

// 0x100010C0
CMoniterGraphData::CMoniterGraphData()
{
    m_fMin = FLT_MAX;
    m_fMax = -FLT_MAX;
    m_fCurrent = 0.0f;
    m_bVisible = true;
    memset(m_szName, 0, sizeof(m_szName));
}

// 0x10001170
CMoniterGraphData::~CMoniterGraphData()
{
}

// 0x10001200
void CMoniterGraphData::Init(const char* pszName, COLORREF clr, USER_COUNTER* pCounter)
{
    strcpy_s(m_szName, sizeof(m_szName), pszName);
    m_pCounter = pCounter;
    pCounter->nSampleCount = 0;
    m_clrLine = clr;
}

// 0x10001230
void CMoniterGraphData::ClearSamples()
{
    m_listSample.clear();
}

// 0x10001270
void CMoniterGraphData::AddSample()
{
    m_pCounter->pfnUpdate(m_pCounter);
    m_fCurrent = m_pCounter->fValue;
    ++m_pCounter->nSampleCount;
    m_listSample.push_back(m_fCurrent);
    if (m_pCounter->nSampleCount > m_pCounter->nMaxSamples)
        m_listSample.erase(m_listSample.begin());
    if (m_fMin > m_fCurrent)
        m_fMin = m_fCurrent;
    if (m_fMax < m_fCurrent)
        m_fMax = m_fCurrent;
}

// 0x10001340
void CMoniterGraphData::DrawSeries(HDC hDC, float fMin, float fMax, int nLeft, int nTop,
                                   int nRight, int nBottom)
{
    int nHeight = nBottom - nTop - 16;
    int x = nRight - 4;
    std::list<float>::iterator itEnd = m_listSample.end();
    std::list<float>::iterator it = itEnd;
    while (it != m_listSample.begin() && x > nLeft + 31)
    {
        std::list<float>::iterator itSample = it;
        --itSample;
        int y = (int)((double)nHeight - *itSample * (double)nHeight / (fMax - fMin));
        if (y < 0)
            y = 0;
        if (it == itEnd)
        {
            SetPixel(hDC, x, y, m_clrLine);
            MoveToEx(hDC, x, y, NULL);
        }
        else
        {
            CGdiScopedPen pen(hDC, PS_SOLID, 1, m_clrLine);
            LineTo(hDC, x, y);
        }
        x -= 4;
        it = itSample;
    }
}

// 0x10001000
bool CMoniterGraphData::IsVisible() const
{
    return m_bVisible;
}

// 0x10001010
COLORREF CMoniterGraphData::GetLineColor() const
{
    return m_clrLine;
}

// 0x10001020
char* CMoniterGraphData::GetName()
{
    return m_szName;
}

// 0x10001030
USER_COUNTER* CMoniterGraphData::GetCounter() const
{
    return m_pCounter;
}

// 0x10001320
void CMoniterGraphData::SetVisible(bool bVisible)
{
    m_bVisible = bVisible;
}

// 0x10001330
CMoniterGraphData* CMoniterGraphData::SetLineColor(COLORREF clr)
{
    m_clrLine = clr;
    return this;
}
