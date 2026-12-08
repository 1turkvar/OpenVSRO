#include "CRefDataParser2.h"
#include "CRefDataParser.h"

// 0x10025BC0
CRefDataParser2::CRefDataParser2()
{
    m_pCursor = NULL;
    m_pBuffer = NULL;
    m_pWork = new char[0x100000];
}

// 0x10025C30 (deleting destructor 0x10025CB0)
CRefDataParser2::~CRefDataParser2()
{
    Close();
    if (m_pWork)
    {
        delete[] m_pWork;
        m_pWork = NULL;
    }
}

// 0x10025FE0
bool CRefDataParser2::Open(const char* pszFile)
{
    Close();
    m_pBuffer = RefText_LoadFile(pszFile);
    if (!m_pBuffer)
        return false;
    m_pCursor = m_pBuffer;
    return true;
}

// 0x10026000
void CRefDataParser2::Close()
{
    delete[] m_pBuffer;
    m_pBuffer = NULL;
    m_pCursor = NULL;
}

// 0x10026010
CLineParser::FieldMap* CRefDataParser2::ReadLine()
{
    m_LineParser.Clear();
    int nLen = m_LineParser.ReadLine(m_pCursor);
    if (nLen <= 0)
        return NULL;
    m_LineParser.ParseFields();
    m_pCursor += nLen;
    return m_LineParser.GetFields();
}

// 0x10026040
void CRefDataParser2::ClearFields()
{
    m_LineParser.Clear();
}
