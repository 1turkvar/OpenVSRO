#include "ServerCommon/ShardDB.h"

#include <string.h>

#include "BSLib/BSDebug.h"
#include "BSLib/Util/StringCheck.h"

static const char s_szShardDBFile[] =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\ServerCommon\\ShardDB.cpp";

// The substrings CheckSqlInjection rejects, in the order of the original list (the quote and
// double quote entries are found by the character scan first).
static const char* const s_apszSqlKeyword[] =
{
    "--", "'", "\"", "/*", "*/", "%%", ";",
    "_accountjid", "_alliedclans", "_char", "_charcos", "_charnamelist", "_charnicknamelist",
    "_charquest", "_charskill", "_charskillmastery", "_chartrijob", "_chest", "_clientconfig",
    "_deletedchar", "_friend", "_guild", "_guildmember", "_guildwar", "_invcos", "_inventory",
    "_itempool", "_itemquotation", "_items", "_latestitemserial", "_memo", "_staticavatar",
    "_exploitlog", "_timedjob", "_trijobrewards", "_user", "_ref", "tab_ref", "sysobjects",
    "xp_cmdshell", "xp_", "_gacha", "_siege",
    // BUG(SM-083): the input is lower-cased, these mixed-case entries never match.
    "_BindingOptionWithItem", "_OpenMarket", "_ShopItemStockQuantity", "_TempChest",
    "_ChestInfo", "_InventoryForMagicCube", "_RentItemInfo", "_KeepDelCharName",
    "_TradeBagInventory", "_EquipInvCos", "_SupportGoldConfig",
};

CShardDB* g_pShardDB = NULL;

// The static object 0x89BCB0 (destroyed at exit).
static CShardDB s_ShardDB;

CShardDB::CShardDB()
    : m_nMode(0),
      m_pSession(NULL),
      m_pLogSession(NULL),
      m_dw60(0)
{
    if (g_pShardDB)
        BSAssertFail();
    g_pShardDB = this;

    for (unsigned int i = 0; i < sizeof(s_apszSqlKeyword) / sizeof(s_apszSqlKeyword[0]); ++i)
    {
        std::string strKeyword(s_apszSqlKeyword[i], strlen(s_apszSqlKeyword[i]));
        m_vecSqlKeywords.push_back(strKeyword);
    }
}

CShardDB::~CShardDB()
{
    g_pShardDB = NULL;
}

CShardDB* GetSingleton_CShardDB()
{
    if (!g_pShardDB)
        BSAssertFail();
    return g_pShardDB;
}

int CShardDB::CheckSqlInjection(const std::string& str, std::string& strFound)
{
    std::string strLower(str, 0, std::string::npos);
    String_ToLowerMbcs(str.c_str(), &strLower);

    const char* psz = strLower.c_str();
    if (!psz)
        return 1;

    while (*psz)
    {
        if (*psz >= 0)
        {
            if (*psz == '\'')
            {
                strFound.assign("quotation", 9);
                return 1;
            }
            if (*psz == '"')
            {
                strFound.assign("dbl quotation", 13);
                return 1;
            }
        }
        psz = CharNextA(psz);
    }

    for (std::vector<std::string>::iterator it = m_vecSqlKeywords.begin();
         it != m_vecSqlKeywords.end(); ++it)
    {
        if (strLower.find(it->c_str(), 0, it->size()) != std::string::npos)
        {
            strFound.assign(*it, 0, std::string::npos);
            return 1;
        }
    }
    return 0;
}

BOOL CShardDB::Connect(const char* pszConString, const char* pszLogConString)
{
    if (!CDatabase::InitEnvironment(pszConString))
        return FALSE;

    if ((!pszConString || lstrlenA(pszConString) <= 0)
        && !BSAssertDialog(299, s_szShardDBFile,
                           "lpszConString != NULL && ::lstrlen(lpszConString) > 0"))
    {
        DebugBreak();
    }
    if ((!pszLogConString || lstrlenA(pszLogConString) <= 0)
        && !BSAssertDialog(300, s_szShardDBFile,
                           "lpszLogConString != NULL && ::lstrlen(lpszLogConString) > 0"))
    {
        DebugBreak();
    }

    m_pSession = CDatabase::CreateSession(8, pszConString);
    m_pLogSession = CDatabase::CreateSession(7, pszLogConString);
    m_nMode = 1;
    return m_pSession && m_pLogSession;
}

void CShardDB::Disconnect()
{
    if (m_pSession)
    {
        CDatabase::DestroySession(m_pSession);
        m_pSession = NULL;
    }
    if (m_pLogSession)
    {
        CDatabase::DestroySession(m_pLogSession);
        m_pLogSession = NULL;
    }
    CDatabase::DestroyAllSessions();
}

BOOL ShardDB_Connect(CShardDB* pDB, const char* pszShardDB, const char* pszLogDB)
{
    return pDB->Connect(pszShardDB, pszLogDB);
}

BOOL ShardDB_RegisterRefTables(CShardDB* pDB)
{
    return pDB->RegisterRefTables();
}

BOOL ShardDB_RegisterInstanceTables(CShardDB* pDB)
{
    return pDB->RegisterInstanceTables();
}

void ShardDB_Disconnect(CShardDB* pDB)
{
    pDB->Disconnect();
}

CDBSessionMgr* ShardDB_GetSession(CShardDB* pDB)
{
    return pDB->GetSession();
}

CDBSessionMgr* ShardDB_GetLogSession(CShardDB* pDB)
{
    return pDB->GetLogSession();
}

CDBTable* ShardDB_GetTable(CShardDB* pDB, DWORD nIndex)
{
    return pDB->GetTable(nIndex);
}

int ShardDB_CheckSqlInjection(CShardDB* pDB, const std::string& str, std::string& strFound)
{
    return pDB->CheckSqlInjection(str, strFound);
}
