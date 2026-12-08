#include "LineParser.h"

CLineParser::~CLineParser()
{
}

// UserLog 0x1002DFE0, Statistics 0x10021BC0.
void CLineParser::Parse(const std::string& strLine)
{
    m_Fields.clear();
    size_t nStart = 0;
    for (;;)
    {
        const size_t nEnd = strLine.find('\t', nStart);
        m_Fields.push_back(strLine.substr(nStart, nEnd - nStart));
        if (nEnd == std::string::npos)
            break;
        nStart = nEnd + 1;
    }
}

const char* CLineParser::Field(size_t nColumn) const
{
    return nColumn < m_Fields.size() ? m_Fields[nColumn].c_str() : "";
}
