#pragma once

#include <string>
#include <vector>

#include "BSLib/DB/Database.h"
#include "ServerCommon/TableKeeper.h"

// The shard database object of SR_ShardManager (ServerCommon\ShardDB.cpp of the original; the
// static object 0x89BCB0, g_pShardDB = dword_8A8948, 0x64 bytes).
//
// CShardManager::vf11 connects it with the shard and the log database connection strings of the
// shard record (from the configuration at run time), registers the reference tables (read once
// into the reference data and dropped again) and the instance and log tables, which stay open:
// the code indexes the instance table vector at +0x18 by slot (GetTable) and the log table vector
// at +0x30 (GetLogTable). The names of the slots are the record classes of RegisterInstanceTables
// in ShardDB.cpp.
class CShardDB
{
public:
    // The dynamic initializer of the static object (CShardDB::StaticInit 0x5261c0): asserts that
    // there is no other object, sets g_pShardDB and fills the SQL keyword list.
    CShardDB();
    // 0x5272c0 (slot 0, 0x5272a0): clears g_pShardDB.
    virtual ~CShardDB();                                                    // 0

    // 0x5275e0: the ODBC environment (default connection: the shard database), then a pool of
    // 8 connections to the shard database and one of 7 to the log database. Empty strings assert
    // (dialog). The mode becomes SHARDDB_CONNECT_MODE (1; 2 in the game server, SR_GameServer
    // 0x731540); TRUE when both pools are open, FALSE without environment.
    BOOL Connect(const char* pszConString, const char* pszLogConString);
    // 0x527690: destroys both pools and every other one.
    void Disconnect();

    // 0x5276d0: registers the _Ref tables in a local keeper (124 slots; the table list depends
    // on the mode, other modes assert), reads them and builds the reference data from the rows.
    // The rows and tables are dropped afterwards. FALSE when the keeper cannot be set up, a
    // table cannot be read or the build fails; a table that cannot be registered is skipped.
    BOOL RegisterRefTables();
    // 0x52ea90: the instance tables (57 slots) and, in mode 1, the log tables (7 slots). FALSE
    // only when a keeper cannot be set up.
    BOOL RegisterInstanceTables();

    // 0x527390: 1 when the lower-cased text contains a quote ("quotation"), a double quote ("dbl
    // quotation") or one of the keywords (the keyword) - written to strFound - otherwise 0.
    // See SM-083.
    int CheckSqlInjection(const std::string& str, std::string& strFound);

    // +0x08 / +0x0C (ShardDB_GetLogSession: the character log of DB_AddLogChar).
    CDBSessionMgr* GetSession()
    {
        return m_pSession;
    }
    CDBSessionMgr* GetLogSession()
    {
        return m_pLogSession;
    }

    // +0x18: the instance tables by slot (the callers check the size themselves).
    std::vector<CDBTable*>& GetInstanceTables()
    {
        return m_InstanceTables.m_vecTables;
    }
    // CDBConnPool_GetConnAt (0x4013d0, often inlined): instance table nIndex; asserts and
    // returns NULL when the vector is shorter.
    CDBTable* GetTable(unsigned int nIndex)
    {
        return m_InstanceTables.GetTable(nIndex);
    }
    // CDBManager_GetSessionByIndex (0x46fd00): log table nIndex, the same way.
    CDBTable* GetLogTable(unsigned int nIndex)
    {
        return m_LogTables.GetTable(nIndex);
    }

public:
    // 0 until Connect sets SHARDDB_CONNECT_MODE (nothing else writes it): 1 in the shard
    // manager, 2 in the game server. RegisterRefTables also knows mode 2 (all _Ref tables),
    // RegisterInstanceTables modes 2 and 3; see ShardDB.cpp.
    int                         m_nMode;            // +04
    CDBSessionMgr*              m_pSession;         // +08 shard database
    CDBSessionMgr*              m_pLogSession;      // +0C log database
    CTableKeeper                m_InstanceTables;   // +10
    CTableKeeper                m_LogTables;        // +28
    std::vector<std::string>    m_vecSqlKeywords;   // +40 CheckSqlInjection
    std::vector<std::string>    m_vec50;            // +50 not used
    DWORD                       m_dw60;             // +60 not used
};

C_ASSERT(sizeof(std::vector<std::string>) == 16);
C_ASSERT(FIELD_OFFSET(CShardDB, m_InstanceTables) == 0x10);
C_ASSERT(FIELD_OFFSET(CShardDB, m_LogTables) == 0x28);
C_ASSERT(FIELD_OFFSET(CShardDB, m_vecSqlKeywords) == 0x40);
C_ASSERT(FIELD_OFFSET(CShardDB, m_dw60) == 0x60);
C_ASSERT(sizeof(CShardDB) == 0x64);

// dword_8A8948.
extern CShardDB* g_pShardDB;

// GetSingleton_CShardDB (0x401c10): asserts when there is no object.
CShardDB* GetSingleton_CShardDB();

// The free-function names the main process, admin and character code use, defined in
// ShardDB.cpp.
BOOL ShardDB_Connect(CShardDB* pDB, const char* pszShardDB, const char* pszLogDB);
BOOL ShardDB_RegisterRefTables(CShardDB* pDB);
BOOL ShardDB_RegisterInstanceTables(CShardDB* pDB);
void ShardDB_Disconnect(CShardDB* pDB);
CDBSessionMgr* ShardDB_GetSession(CShardDB* pDB);
CDBSessionMgr* ShardDB_GetLogSession(CShardDB* pDB);
CDBTable* ShardDB_GetTable(CShardDB* pDB, DWORD nIndex);
int ShardDB_CheckSqlInjection(CShardDB* pDB, const std::string& str, std::string& strFound);

// CDBManager_GetSessionByIndex (0x46fd00, called by AQ_LogSelector and inlined in AQ_ScheduleLog,
// AQ_ServerEventLog and AQ_SiegeLogSelector): g_pShardDB->GetLogTable(nIndex), the log table
// keeper at +0x28 (vector at +0x30). The callers assert g_pShardDB first.
CDBTable* ShardDB_GetLogTable(int nIndex);
