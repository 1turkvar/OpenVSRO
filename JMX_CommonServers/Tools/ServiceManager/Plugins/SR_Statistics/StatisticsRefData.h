#pragma once

#include <windows.h>
#include <map>
#include <string>
#include "Tools/ServiceManager/Plugins/Common/RefDataParser2.h"

class CStatisticsRefData
{
public:
    CStatisticsRefData();
    void Load();
    void Clear();
    std::string ItemName(DWORD dwID);
    bool Character(DWORD dwID, std::string& strCode, std::string& strType, bool& bMale);

private:
    struct Item
    {
        std::string strNameKey;
        bool bRare;
    };
    struct CharacterRecord
    {
        std::string strCode;
        bool bMale;
    };

    bool LoadObjects(const char* pszList, bool bCharacters);
    bool LoadObjectFile(const char* pszPath, bool bCharacters);
    bool LoadText(const char* pszPath);

    bool m_bLoaded;
    std::map<DWORD, Item> m_Items;
    std::map<DWORD, CharacterRecord> m_Characters;
    SMCReferenceText m_Text;
};
