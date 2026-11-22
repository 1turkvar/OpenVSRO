#include "SR_GameServer/AITactics_ExtRoutine.h"

// ---------------------------------------------------------------------------------------------
// CLineUpper_MK

void CLineUpper_MK::Reset()
{
    m_nCount = 0;
    m_vecHeap.erase(m_vecHeap.begin(), m_vecHeap.end());
    ENTRY entry;
    entry.fKey = 0.0f;
    entry.dwValue = 0;
    m_vecHeap.push_back(entry);
}

BOOL CLineUpper_MK::Push(DWORD dwValue, float fKey)
{
    DWORD dwIndex = (DWORD)m_nCount + 1;
    if (m_vecHeap.size() > dwIndex)
    {
        ENTRY& entry = m_vecHeap.at(dwIndex);
        entry.fKey = fKey;
        entry.dwValue = dwValue;
        ++m_nCount;
        return TRUE;
    }
    ENTRY entry;
    entry.fKey = fKey;
    entry.dwValue = dwValue;
    m_vecHeap.push_back(entry);
    ++m_nCount;
    return TRUE;
}

void CLineUpper_MK::SiftUp(DWORD dwIndex)
{
    while (dwIndex != 1)
    {
        DWORD dwParent = dwIndex >> 1;
        if (m_vecHeap.at(dwParent).fKey < m_vecHeap.at(dwIndex).fKey)
            return;
        ENTRY entry = m_vecHeap.at(dwParent);
        m_vecHeap.at(dwParent) = m_vecHeap.at(dwIndex);
        m_vecHeap.at(dwIndex) = entry;
        dwIndex = dwParent;
    }
}

DWORD CLineUpper_MK::Pop()
{
    DWORD dwCount = (DWORD)m_nCount;
    if (!dwCount)
        return 0;
    DWORD dwResult = m_vecHeap.at(1).dwValue;
    m_nCount = (int)(dwCount - 1);
    ENTRY last = m_vecHeap.at(dwCount);
    m_vecHeap.at(1) = last;

    DWORD i = 1;
    for (;;)
    {
        DWORD dwOld = i;
        DWORD dwLeft = 2 * i;
        if (dwLeft + 1 > (DWORD)m_nCount)
        {
            if (dwLeft > (DWORD)m_nCount)
                return dwResult;
            if (m_vecHeap.at(dwLeft).fKey > m_vecHeap.at(i).fKey)
                return dwResult;
            i = dwLeft;
        }
        else
        {
            // Ties go to the children: left first, then right.
            if (m_vecHeap.at(dwLeft).fKey <= m_vecHeap.at(i).fKey)
                i = dwLeft;
            if (m_vecHeap.at(dwLeft + 1).fKey <= m_vecHeap.at(i).fKey)
                i = dwLeft + 1;
        }
        if (dwOld == i)
            break;
        ENTRY entry = m_vecHeap.at(dwOld);
        m_vecHeap.at(dwOld) = m_vecHeap.at(i);
        m_vecHeap.at(i) = entry;
    }
    return dwResult;
}
