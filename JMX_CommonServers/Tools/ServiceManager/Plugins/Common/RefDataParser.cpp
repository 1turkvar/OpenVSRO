#include "RefDataParser.h"

#include <windows.h>
#include <limits.h>
#include <vector>

// UserLog 0x1002E250/0x1002E290, Statistics 0x10021E30/0x10021E70.
CRefDataParser::CRefDataParser() : m_nPosition(0)
{
}

CRefDataParser::~CRefDataParser()
{
}

// UserLog 0x1002E2C0, file conversion at 0x10048F60. Skip the initial WCHAR.
bool CRefDataParser::Open(const char* pszPath)
{
    m_strData.clear();
    m_nPosition = 0;
    HANDLE hFile = CreateFileA(pszPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                               FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return false;

    const DWORD dwSize = GetFileSize(hFile, NULL);
    if (dwSize == INVALID_FILE_SIZE || dwSize > INT_MAX || dwSize < 2 * sizeof(WCHAR))
    {
        CloseHandle(hFile);
        return false;
    }

    std::vector<WCHAR> text((dwSize + sizeof(WCHAR) - 1) / sizeof(WCHAR));
    DWORD dwRead = 0;
    const BOOL bRead = ReadFile(hFile, &text[0], dwSize, &dwRead, NULL);
    CloseHandle(hFile);
    if (!bRead || dwRead != dwSize)
        return false;

    const int nWide = (int)(dwRead / sizeof(WCHAR)) - 1;
    const int nBytes = WideCharToMultiByte(CP_ACP, 0, &text[1], nWide, NULL, 0, NULL, NULL);
    if (!nBytes)
        return false;
    m_strData.resize(nBytes);
    if (WideCharToMultiByte(CP_ACP, 0, &text[1], nWide, &m_strData[0], nBytes, NULL, NULL) != nBytes)
    {
        m_strData.clear();
        return false;
    }
    return true;
}

// UserLog 0x1002E2F0/0x10049170. Tabs and CRLF both separate tokens.
bool CRefDataParser::Next(std::string& strToken)
{
    return NextField(false, strToken);
}

bool CRefDataParser::NextLine(std::string& strLine)
{
    return NextField(true, strLine);
}

bool CRefDataParser::NextField(bool bLine, std::string& strValue)
{
    if (m_nPosition == m_strData.size())
        return false;
    const std::string::size_type nCRLF = m_strData.find("\r\n", m_nPosition);
    const std::string::size_type nTab = bLine ? std::string::npos : m_strData.find('\t', m_nPosition);
    const std::string::size_type nEnd = nTab < nCRLF ? nTab : nCRLF;
    strValue.assign(m_strData, m_nPosition, nEnd - m_nPosition);
    if (nEnd == std::string::npos)
        m_nPosition = m_strData.size();
    else
        m_nPosition = nEnd + (nTab < nCRLF ? 1 : 2);
    return true;
}
