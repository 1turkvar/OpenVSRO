#pragma once

#include <string>

// Token reader for the UTF-16 SMC reference files.
class CRefDataParser
{
public:
    CRefDataParser();
    virtual ~CRefDataParser();
    bool Open(const char* pszPath);
    bool Next(std::string& strToken);
    bool NextLine(std::string& strLine);

private:
    bool NextField(bool bLine, std::string& strValue);
    std::string m_strData;
    std::string::size_type m_nPosition;
};
