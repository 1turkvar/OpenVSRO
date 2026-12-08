#include "StatisticsRefData.h"

#include <stdlib.h>
#include "Tools/ServiceManager/Framework/SMLog.h"
#include "Tools/ServiceManager/Plugins/Common/RefDataParser2.h"

namespace
{
// Ordered fields read at 0x10021F70 and 0x10022590.
enum RefObjectColumn
{
    RefID = 1,
    RefCode = 2,
    RefNameKey = 5,
    RefType1 = 8,
    RefType2 = 9,
    RefType3 = 10,
    RefRarity = 16,
    RefCharacterSex = 58,
};

}

CStatisticsRefData::CStatisticsRefData() : m_bLoaded(false)
{
}

// 0x10001350/0x10023E50. This window uses the object and text tables.
void CStatisticsRefData::Load()
{
    if (m_bLoaded)
        return;
    const bool bItems = LoadObjects("SR_GameRefData\\ItemData.txt", false);
    const bool bCharacters = LoadObjects("SR_GameRefData\\CharacterData.txt", true);
    const bool bNames = LoadText("SR_GameRefData\\TextDataName.txt");
    const bool bSystem = LoadText("SR_GameRefData\\TextUISystem.txt");
    const bool bQuests = LoadText("SR_GameRefData\\TextQuest.txt");
    m_bLoaded = bItems && bCharacters && bNames && bSystem && bQuests;
    if (!m_bLoaded)
    {
        Clear();
        SMLog(SM_LOG_FATAL, "failed to initialize reference data !!!");
    }
}

// 0x10001BE0/0x10024500
void CStatisticsRefData::Clear()
{
    m_Text.clear();
    m_Characters.clear();
    m_Items.clear();
    m_bLoaded = false;
}

// 0x1002CF50/0x1002D220: resolve the table list relative to the list file.
bool CStatisticsRefData::LoadObjects(const char* pszList, bool bCharacters)
{
    CRefDataParser list;
    if (!list.Open(pszList))
    {
        SMLog(SM_LOG_FATAL, "^2failed to load %s", pszList);
        return false;
    }
    const std::string strPath(pszList);
    const std::string strDirectory = strPath.substr(0, strPath.find_last_of('\\') + 1);
    std::string strFile;
    while (list.Next(strFile))
    {
        const std::string strTable = strDirectory + strFile;
        if (!LoadObjectFile(strTable.c_str(), bCharacters))
            return false;
    }
    return true;
}

// 0x1002E090 (item list entry), base fields at 0x10021F70.
bool CStatisticsRefData::LoadObjectFile(const char* pszPath, bool bCharacters)
{
    CRefDataParser2 parser;
    if (!parser.Open(pszPath))
    {
        SMLog(SM_LOG_WARNING, "RefData file : %s missing!", pszPath);
        return false;
    }
    CLineParser line;
    while (parser.Next(line))
    {
        const DWORD dwID = (DWORD)atol(line.Field(RefID));
        if (bCharacters)
        {
            CharacterRecord character;
            character.strCode = line.Field(RefCode);
            character.bMale = atol(line.Field(RefCharacterSex)) != 0;
            m_Characters.insert(std::make_pair(dwID, character));
        }
        else
        {
            Item item;
            item.strNameKey = line.Field(RefNameKey);
            // 0x10001250
            item.bRare = atol(line.Field(RefType1)) == 0 && atol(line.Field(RefType2)) == 3
                      && atol(line.Field(RefType3)) == 1 && atol(line.Field(RefRarity)) == 2;
            m_Items.insert(std::make_pair(dwID, item));
        }
    }
    return true;
}

// 0x100242A0
bool CStatisticsRefData::LoadText(const char* pszPath)
{
    if (SMC_LoadReferenceText(pszPath, m_Text))
        return true;
    SMLog(SM_LOG_WARNING, "Text RefData file %s missing!", pszPath);
    return false;
}

// 0x100021B0, target 8.
std::string CStatisticsRefData::ItemName(DWORD dwID)
{
    Load();
    const std::map<DWORD, Item>::const_iterator it = m_Items.find(dwID);
    if (it == m_Items.end())
    {
        SMLog(SM_LOG_FATAL, "^2Cannot find Item !!! (Item ID : %d)^0", (int)dwID);
        return "";
    }
    const Item& item = it->second;
    if (item.strNameKey.empty())
    {
        SMLog(SM_LOG_FATAL, "^2Cannot find item code name !!! (Item ID : %d)^0", (int)dwID);
        return "";
    }
    std::string strName = SMC_FindReferenceText(m_Text, item.strNameKey);
    if (strName.empty())
        SMLog(SM_LOG_FATAL, "^2Cannot find item name !!! (Item Code Name : %s)^0", item.strNameKey.c_str());
    if (item.bRare)
        strName += "^2(RARE)^0";
    return strName;
}

// 0x100021B0, target 9.
bool CStatisticsRefData::Character(DWORD dwID, std::string& strCode, std::string& strType, bool& bMale)
{
    Load();
    const std::map<DWORD, CharacterRecord>::const_iterator it = m_Characters.find(dwID);
    if (it == m_Characters.end())
        return false;

    const CharacterRecord& character = it->second;
    strCode = character.strCode;
    bMale = character.bMale;
    std::string strKey;
    if (bMale)
        strKey = "UIO_NEWCHAR_MAN" + std::string(strCode).erase(0, 11);
    else if (strCode == "CHAR_CH_WOMAN_NECROMENCERB")
        strKey = "UIO_NEWCHAR_FEMALE_NECROMANCERB";
    else if (strCode == "CHAR_CH_WOMAN_NECROMENCERW")
        strKey = "UIO_NEWCHAR_FEMALE_NECROMANCERW";
    else
        strKey = "UIO_NEWCHAR_FEMALE" + std::string(strCode).erase(0, 13);
    strType = SMC_FindReferenceText(m_Text, strKey);
    return true;
}
