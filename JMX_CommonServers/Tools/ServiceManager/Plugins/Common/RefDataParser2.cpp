#include "RefDataParser2.h"

// UserLog 0x1002DEC0, Statistics 0x10021A90.
CRefDataParser2::~CRefDataParser2()
{
}

// UserLog 0x1002E1E0, Statistics 0x10021DC0.
bool CRefDataParser2::Open(const char* pszPath)
{
    return m_Parser.Open(pszPath);
}

// UserLog 0x1002E210, Statistics 0x10021DF0.
bool CRefDataParser2::Next(CLineParser& line)
{
    std::string strLine;
    if (!m_Parser.NextLine(strLine))
        return false;
    line.Parse(strLine);
    return true;
}

// UserLog 0x100306C0, Statistics 0x100242A0. The selected language column is 8.
bool SMC_LoadReferenceText(const char* pszPath, SMCReferenceText& text)
{
    CRefDataParser2 parser;
    if (!parser.Open(pszPath))
        return false;
    CLineParser line;
    const size_t nTextKey = 1;
    const size_t nTextValue = 8;
    while (parser.Next(line))
        text.insert(std::make_pair(line.Field(nTextKey), line.Field(nTextValue)));
    return true;
}

// UserLog 0x10030E60, Statistics 0x10024A10.
const char* SMC_FindReferenceText(const SMCReferenceText& text, const std::string& strKey)
{
    SMCReferenceText::const_iterator it = text.find(strKey);
    return it == text.end() ? "" : it->second.c_str();
}
