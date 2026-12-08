#include "PunishmentTemplateList.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ServerFramework/GdiUtil.h"
#include "PunishmentUtil.h"

using namespace ServerFramework;

// The buffers of Load.
enum
{
    UP_TEMPLATE_LINE_SIZE   = 4096,
    UP_TEMPLATE_FIELD_SIZE  = 512,
};

// 0x10001310
UP_PUNISH_TEMPLATE::UP_PUNISH_TEMPLATE()
{
    dwCount = 0;
    dwUnit = 0;
}

// 0x10001560
UP_PUNISH_TEMPLATE::~UP_PUNISH_TEMPLATE()
{
}

// 0x100013B0
CPunishmentTemplateList::CPunishmentTemplateList()
{
    m_pBuffer = NULL;
    m_dwPos = 0;
    m_dwField = 0;
}

// 0x10001420
CPunishmentTemplateList::~CPunishmentTemplateList()
{
    if (m_pBuffer)
    {
        operator delete(m_pBuffer);
        m_pBuffer = NULL;
    }
    int nCount = (int)m_vecTemplate.size();
    for (int i = 0; i < nCount; ++i)
    {
        if (m_vecTemplate[i])
        {
            delete m_vecTemplate[i];
            m_vecTemplate[i] = NULL;
        }
    }
    m_vecTemplate.clear();
}

// 0x10001C70
BOOL CPunishmentTemplateList::ReadLine(const char* pBuffer, DWORD dwSize, char* pszLine)
{
    if (!dwSize)
        return FALSE;
    DWORD dwPos = m_dwPos;
    const char* pLine = pBuffer + dwPos;
    size_t nLen = 0;
    if (*pLine != '\r')
    {
        const char* pNext = pLine + 1;
        do
        {
            if (*pNext == '\n' || dwSize <= dwPos)
                break;
            ++nLen;
            ++dwPos;
            ++pNext;
        } while (pBuffer[m_dwPos + nLen] != '\r');
    }
    m_dwField = 0;
    memcpy(pszLine, pLine, nLen);
    m_dwPos += (DWORD)nLen + 2;
    return TRUE;
}

// 0x10001CE0
BOOL CPunishmentTemplateList::ReadField(const char* pszLine, DWORD dwLen, char* pszField)
{
    if (!dwLen)
        return FALSE;
    DWORD dwRead = 0;
    int nOut = 0;
    if (pszLine[m_dwField] != ',')
    {
        do
        {
            DWORD dwStart = m_dwField;
            if (dwLen <= dwStart + dwRead)
                break;
            char c = pszLine[dwStart + dwRead];
            if (c == '"')
            {
                ++dwRead;
                if (pszLine[dwRead + dwStart] != '"')
                {
                    do
                    {
                        pszField[nOut] = pszLine[dwRead + m_dwField];
                        ++dwRead;
                        ++nOut;
                    } while (pszLine[dwRead + m_dwField] != '"');
                }
            }
            else if (c != ' ')
            {
                pszField[nOut] = c;
                ++nOut;
            }
            ++dwRead;
        } while (pszLine[dwRead + m_dwField] != ',');
    }
    m_dwField += dwRead + 1;
    return TRUE;
}

// 0x10001610
BOOL CPunishmentTemplateList::Load(const char* pszFileName)
{
    DWORD dwSize = 0;
    char szDir[MAX_PATH];
    char szPath[MAX_PATH];
    memset(szDir, 0, sizeof(szDir));
    memset(szPath, 0, sizeof(szPath));
    GetCurrentDirectoryA(MAX_PATH, szDir);
    sprintf_s(szPath, MAX_PATH, "%s\\%s", szDir, pszFileName);
    if (!File_ReadAll(szPath, &m_pBuffer, &dwSize))
        return FALSE;
    while (m_dwPos <= dwSize)
    {
        // BUG(SMCUP-006): the template of a line that cannot be read is not freed.
        UP_PUNISH_TEMPLATE* pTemplate = new UP_PUNISH_TEMPLATE;
        char szLine[UP_TEMPLATE_LINE_SIZE];
        memset(szLine, 0, sizeof(szLine));
        if (!ReadLine(m_pBuffer, dwSize, szLine))
            break;

        char szField[UP_TEMPLATE_FIELD_SIZE];
        memset(szField, 0, sizeof(szField));
        if (!ReadField(szLine, lstrlenA(szLine), szField))
            break;
        pTemplate->strName.assign(szField, strlen(szField));

        memset(szField, 0, sizeof(szField));
        if (!ReadField(szLine, lstrlenA(szLine), szField))
            break;
        pTemplate->strType.assign(szField, strlen(szField));

        memset(szField, 0, sizeof(szField));
        if (!ReadField(szLine, lstrlenA(szLine), szField))
            break;
        pTemplate->dwCount = atol(szField);

        memset(szField, 0, sizeof(szField));
        if (!ReadField(szLine, lstrlenA(szLine), szField))
            break;
        if (!lstrcmpiA("MM", szField))
            pTemplate->dwUnit = UP_DURATION_MINUTE;
        else if (!lstrcmpiA("HH", szField))
            pTemplate->dwUnit = UP_DURATION_HOUR;
        else if (!lstrcmpiA("DD", szField))
            pTemplate->dwUnit = UP_DURATION_DAY;
        else if (!lstrcmpiA("MO", szField))
            pTemplate->dwUnit = UP_DURATION_MONTH;
        else if (!lstrcmpiA("YY", szField))
            pTemplate->dwUnit = UP_DURATION_YEAR;

        memset(szField, 0, sizeof(szField));
        if (!ReadField(szLine, lstrlenA(szLine), szField))
            break;
        pTemplate->strGuide.assign(szField, strlen(szField));
        m_vecTemplate.push_back(pTemplate);
    }
    return TRUE;
}

// 0x10001A10: the units are Korean (code page 949): minutes, hours, days, months, years. An
// unknown unit keeps the one of the template before.
void CPunishmentTemplateList::FillComboBox(HWND hCombo)
{
    int nCount = (int)m_vecTemplate.size();
    std::string strUnit;
    for (int i = 0; i < nCount; ++i)
    {
        UP_PUNISH_TEMPLATE* pTemplate = m_vecTemplate[i];
        switch (pTemplate->dwUnit)
        {
        case UP_DURATION_MINUTE:
            strUnit.assign("\xba\xd0", 2);
            break;
        case UP_DURATION_HOUR:
            strUnit.assign("\xbd\xc3\xb0\xa3", 4);
            break;
        case UP_DURATION_DAY:
            strUnit.assign("\xc0\xcf", 2);
            break;
        case UP_DURATION_MONTH:
            strUnit.assign("\xb4\xde", 2);
            break;
        case UP_DURATION_YEAR:
            strUnit.assign("\xb3\xe2", 2);
            break;
        }
        ComboBox_AddStringFmtWithData(hCombo, (LPARAM)pTemplate, "%s ( %s, %d%s, %s )",
                                      pTemplate->strName.c_str(), pTemplate->strType.c_str(),
                                      pTemplate->dwCount, strUnit.c_str(),
                                      pTemplate->strGuide.c_str());
    }
}
