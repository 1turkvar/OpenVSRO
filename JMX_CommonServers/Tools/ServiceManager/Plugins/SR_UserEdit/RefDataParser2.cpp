#include "RefDataParser2.h"

#include "RefDataParser.h"

// 0x10038ED0
CRefDataParser2::CRefDataParser2()
{
    m_pCursor = NULL;
    m_pBuffer = NULL;
    m_pReserved = new char[REFDATA_PARSER_BUFFER_SIZE];
}

// 0x10038F40
CRefDataParser2::~CRefDataParser2()
{
    Close();
    if (m_pReserved)
    {
        delete[] m_pReserved;
        m_pReserved = NULL;
    }
}

// 0x100392E0
bool CRefDataParser2::Open(const char* pszFile)
{
    char* pszText = RefData_LoadTextFile(pszFile);
    m_pBuffer = pszText;
    if (!pszText)
        return false;
    m_pCursor = pszText;
    return true;
}

// 0x10039300
void CRefDataParser2::Close()
{
    if (m_pBuffer)
        delete[] m_pBuffer;
}

// 0x10039310
CLineParser::ColumnMap* CRefDataParser2::ReadLine()
{
    m_line.Clear();
    int nSize = (int)m_line.SetLine(m_pCursor);
    if (nSize <= 0)
        return NULL;
    m_line.Parse();
    m_pCursor += nSize;
    return &m_line.m_mapColumn;
}

// 0x10039340
void CRefDataParser2::ClearLine()
{
    m_line.Clear();
}
