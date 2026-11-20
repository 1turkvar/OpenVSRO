#include "GameServer/AQLogWriter.h"

#include "BSLib/DB/Database.h"
#include "ServerCommon/ShardDB.h"
#include "GameServer/GameExtern.h"

AQ_JOB_POOL(AQ_LogWriter);

// ---------------------------------------------------------------------------------------------
// The log records

void _LogChar::Reset()
{
    m_nKind = 0;
    m_dwCharID = 0;
    m_by0C = 0;
    m_dw10 = 0;
    m_dw14 = 0;
    m_str18.clear();
    m_str34.clear();
}

void _LogChar::Assign(const _LogChar& src)
{
    m_nKind = src.m_nKind;
    m_dwCharID = src.m_dwCharID;
    m_by0C = src.m_by0C;
    m_dw10 = src.m_dw10;
    m_dw14 = src.m_dw14;
    m_str18.assign(src.m_str18, 0, std::string::npos);
    m_str34.assign(src.m_str34, 0, std::string::npos);
}

void _LogItem::Reset()
{
    m_nKind = 1;
    m_dwCharID = 0;
    m_dw0C = 0;
    m_ab1C[0] = 0;
    m_ab1C[1] = 0;
    m_ab1C[2] = 0;
    m_ab1C[3] = 0;
    m_dw18 = 0;
    m_dw20 = 0;
    m_dw24 = 0;
    m_dw64 = 0;
    m_n68 = 0;
    m_dw78 = 0xFF;
    m_str28.clear();
    m_str44.clear();
    m_dw60 = 0;
}

void _LogItem::Assign(const _LogItem& src)
{
    m_nKind = src.m_nKind;
    m_dwCharID = src.m_dwCharID;
    m_dw0C = src.m_dw0C;
    m_dw10 = src.m_dw10;
    m_dw14 = src.m_dw14;
    m_dw18 = src.m_dw18;
    m_ab1C[0] = src.m_ab1C[0];
    m_ab1C[1] = src.m_ab1C[1];
    m_ab1C[2] = src.m_ab1C[2];
    m_ab1C[3] = src.m_ab1C[3];
    m_dw20 = src.m_dw20;
    m_dw24 = src.m_dw24;
    m_str28.assign(src.m_str28, 0, std::string::npos);
    m_str44.assign(src.m_str44, 0, std::string::npos);
    m_dw60 = src.m_dw60;
    m_dw64 = src.m_dw64;
    m_n68 = src.m_n68;
    m_n70 = src.m_n70;
    m_dw78 = src.m_dw78;
}

void _LogSiegeFortress::Reset()
{
    m_nKind = 4;
    m_dwFortressID = 0;
    m_by0C = 0;
    m_dw10 = 0;
    m_dw14 = 0;
    m_dw18 = 0;
    m_str1C.clear();
}

void _LogServerEvent::Reset()
{
    m_nKind = 5;
    m_dwEventID = 0;
    m_by0C = 0;
    m_str10.clear();
}

void _LogSchedule::Reset()
{
    m_nKind = 6;
    m_str08.clear();
    m_dw24 = 0;
    m_str28.clear();
    m_dw44 = 0;
    m_str48.clear();
}

void _LogSchedule::Assign(const _LogSchedule& src)
{
    m_nKind = src.m_nKind;
    m_str08.assign(src.m_str08, 0, std::string::npos);
    m_dw24 = src.m_dw24;
    m_str28.assign(src.m_str28, 0, std::string::npos);
    m_dw44 = src.m_dw44;
    m_str48.assign(src.m_str48, 0, std::string::npos);
}

// ---------------------------------------------------------------------------------------------
// AQ_LogWriter

AQ_LogWriter::AQ_LogWriter()
{
    m_pLog = NULL;
}

void AQ_LogWriter::ReleaseId()
{
    COverlapJob::ReleaseId();
    m_LogChar.Reset();
    m_LogItem.Reset();
    m_LogServerEvent.Reset();
    m_pLog = NULL;
}

bool AQ_LogWriter::Execute()
{
    if (!m_pLog)
    {
        BSAssertFail();
        return false;
    }
    InterlockedIncrement(&g_lQueryCount);
    std::string strQuery;
    m_pLog->MakeQuery(&strQuery);
    int nKind = m_pLog->m_nKind;
    if (nKind == -1)
    {
        BSAssertFail();
        return false;
    }
    if (!g_pShardDB)
        BSAssertFail();
    int nResult = CDatabase::ExecDirectWithReturnValue(g_pShardDB->GetLogSession(), nKind,
                                                       strQuery.c_str(), 1, NULL);
    return (nResult & ~1) == 0;
}

bool AQ_LogWriter::InitChar(const _LogChar& log)
{
    InitOwner();
    m_LogChar.Reset();
    m_LogChar.Assign(log);
    if (!m_LogChar.m_dwCharID)
        return false;
    m_pLog = &m_LogChar;
    return true;
}

bool AQ_LogWriter::InitItem(const _LogItem& log)
{
    InitOwner();
    m_LogItem.Reset();
    m_LogItem.Assign(log);
    if (!m_LogItem.m_dwCharID)
        return false;
    m_pLog = &m_LogItem;
    return true;
}

// The copy of the fortress record is inlined.
bool AQ_LogWriter::InitSiegeFortress(const _LogSiegeFortress& log)
{
    InitOwner();
    m_LogFortress.Reset();
    m_LogFortress.m_nKind = log.m_nKind;
    m_LogFortress.m_dwFortressID = log.m_dwFortressID;
    m_LogFortress.m_by0C = log.m_by0C;
    m_LogFortress.m_dw10 = log.m_dw10;
    m_LogFortress.m_dw14 = log.m_dw14;
    m_LogFortress.m_dw18 = log.m_dw18;
    m_LogFortress.m_str1C.assign(log.m_str1C, 0, std::string::npos);
    if (!m_LogFortress.m_dwFortressID)
        return false;
    m_pLog = &m_LogFortress;
    return true;
}

// The copy of the event record is inlined.
bool AQ_LogWriter::InitServerEvent(const _LogServerEvent& log)
{
    InitOwner();
    m_LogServerEvent.Reset();
    m_LogServerEvent.m_nKind = log.m_nKind;
    m_LogServerEvent.m_dwEventID = log.m_dwEventID;
    m_LogServerEvent.m_by0C = log.m_by0C;
    m_LogServerEvent.m_str10.assign(log.m_str10, 0, std::string::npos);
    if (!m_LogServerEvent.m_dwEventID)
        return false;
    m_pLog = &m_LogServerEvent;
    return true;
}

bool AQ_LogWriter::InitSchedule(const _LogSchedule& log)
{
    InitOwner();
    m_LogSchedule.Reset();
    m_LogSchedule.Assign(log);
    m_pLog = &m_LogSchedule;
    return true;
}
