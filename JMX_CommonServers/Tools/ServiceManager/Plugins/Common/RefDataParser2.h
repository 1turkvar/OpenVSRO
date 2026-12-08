#pragma once

#include "LineParser.h"
#include "RefDataParser.h"
#include <map>

// Line-based variant of the reference reader used for localized text.
class CRefDataParser2
{
public:
    virtual ~CRefDataParser2();
    bool Open(const char* pszPath);
    bool Next(CLineParser& line);

private:
    CRefDataParser m_Parser;
};

typedef std::map<std::string, std::string> SMCReferenceText;
bool SMC_LoadReferenceText(const char* pszPath, SMCReferenceText& text);
const char* SMC_FindReferenceText(const SMCReferenceText& text, const std::string& strKey);
