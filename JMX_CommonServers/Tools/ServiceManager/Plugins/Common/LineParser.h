#pragma once

#include <string>
#include <vector>

// UserLog 0x1002DD60, Statistics 0x10021930.
class CLineParser
{
public:
    virtual ~CLineParser();
    void Parse(const std::string& strLine);
    const char* Field(size_t nColumn) const;

private:
    std::vector<std::string> m_Fields;
};
