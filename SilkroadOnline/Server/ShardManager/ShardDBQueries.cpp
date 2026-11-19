// Direct statements on the shard DB that belong to no class: the character name of a CharID
// (the shard maintainer) and the fortress status for the web page (the siege schedule job).

#include <winsock2.h>
#include <windows.h>
#include <string.h>
#include <string>

#include "BSLib/DB/DBQuery.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ShardManager/MainProcess.h"
#include "ShardManager/ShardMainExtern.h"

// DB_Select_Char (0x484ee0, CShardMaintainer::DeleteCharPermanently): the name of nCharID, empty
// when the query fails, the name is empty or fills the whole 64-byte buffer.
std::string DB_Select_Char(int nCharID)
{
    std::string strName;
    if (!nCharID)
        return strName;
    char szName[65];
    memset(szName, 0, sizeof(szName));
    CDBQuery Query;
    memset(&Query, 0, sizeof(Query));
    Query.m_pSession = ShardDB_GetSession(GetSingleton_CShardDB());
    Query.m_pTrigger = NULL;
    // The original also sets the DWORD after the query object (+0x2824) to 1.
    Query.m_nSession = 3;
    Query.m_pBuffer = (BYTE*)szName;
    Query.m_nBufferSize = 64;
    Query.m_nRowSize = 64;
    char szFormat[0xC00];
    StringCchPrintfA_wrap(szFormat, 0xC00, "SELECT CharName16 FROM _Char WHERE CharID=%d",
                          nCharID);
    if (Query.ExecuteFormat(szFormat) < 0)
    {
        LogPrintf(0x2000000, "failed to select character name of [CharID: %d]", nCharID);
        return strName;
    }
    size_t nLen = 0;
    while (nLen < 64 && szName[nLen])
        ++nLen;
    if (nLen == 0 || nLen == 64)
        return strName;
    strName.assign(szName, strlen(szName));
    return strName;
}

// DB_SiegeFortressStatusUpdateForWeb (0x668e30, CShardSJ_SiegeFortressStatusUpdate::OnBegin)
void DB_SiegeFortressStatusUpdateForWeb()
{
    int nResult = CDatabase::ExecDirectWithReturnValue(
        ShardDB_GetSession(GetSingleton_CShardDB()), 7,
        "EXEC _SiegeFortressStatusUpdateForWeb", 1, NULL);
    if (nResult & ~1)
        LogPrintf(0x1000000, "SIEGE FORTRESS: Failed to update fortress status for WEB");
}
