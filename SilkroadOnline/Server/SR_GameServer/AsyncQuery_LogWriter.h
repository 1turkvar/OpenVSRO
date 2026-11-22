#pragma once

#include <string>

#include "SR_GameServer/AQBase.h"

// The log records of the game server (RTTI _LogData and its five classes). Each one makes the
// statement of its log (vf00) and names the connection of the log session it runs on (+4, the
// kind). The member names are neutral where only the copy and reset code is known. Each
// constructor builds the strings and resets the record. None has a destructor of its own.
class _LogData
{
public:
    // sub_43A940 (record in eax)
    _LogData()
    {
        m_nKind = -1;
    }

    // vf00 (pure in _LogData 0xAE12B8): the statement into *pstrQuery.
    virtual void MakeQuery(std::string* pstrQuery) = 0;                     // 0

public:
    int     m_nKind;        // +04 connection of the log session (-1 asserts)
};

// _LogChar (vftable 0xAE12C0, 0x50 bytes), kind 0.
class _LogChar : public _LogData
{
public:
    // _LogChar::ctor (0x43a2d0, record on the stack)
    _LogChar();
    // _LogChar::vf00 (0x43a350): _ADDLOGCHAR.
    virtual void MakeQuery(std::string* pstrQuery);

    // sub_43A950 (record in esi)
    void Reset();
    // sub_43AED0 (source in eax, record in esi)
    void Assign(const _LogChar& src);

public:
    DWORD           m_dwCharID;     // +08 (0: Init fails)
    BYTE            m_byOperation;  // +0C
    DWORD           m_dwData1;      // +10
    DWORD           m_dwData2;      // +14
    std::string     m_strPos;       // +18
    std::string     m_strDesc;      // +34
};

C_ASSERT(sizeof(_LogChar) == 0x50);

// _LogItem (vftable 0xAE12D0, 0x80 bytes), kind 1.
class _LogItem : public _LogData
{
public:
    // _LogItem::ctor (0x43a510, record on the stack)
    _LogItem();
    // _LogItem::vf00 (0x43a590): _ADDLOGITEM; +10/+14 and +20/+24 are its two %I64d values.
    virtual void MakeQuery(std::string* pstrQuery);

    // sub_43A9A0 (record in esi): +70 is not reset.
    void Reset();
    // sub_43AF80 (source in edi, record in esi)
    void Assign(const _LogItem& src);

public:
    DWORD           m_dwCharID;     // +08 (0: Init fails)
    DWORD           m_dwRefItemID;  // +0C
    DWORD           m_dwSerialLow;  // +10
    DWORD           m_dwSerialHigh; // +14
    DWORD           m_dwData;       // +18
    BYTE            m_abyStorageOpFromTo[4]; // +1C
    DWORD           m_dwGoldLow;    // +20
    DWORD           m_dwGoldHigh;   // +24
    std::string     m_strPos;       // +28
    std::string     m_strDesc;      // +44
    DWORD           m_dwOwnerCharID; // +60
    DWORD           m_dw64;         // +64
    __int64         m_n68;          // +68
    __int64         m_n70;          // +70
    DWORD           m_dw78;         // +78 0xFF after Reset
};

C_ASSERT(FIELD_OFFSET(_LogItem, m_strPos) == 0x28);
C_ASSERT(FIELD_OFFSET(_LogItem, m_dwOwnerCharID) == 0x60);
C_ASSERT(FIELD_OFFSET(_LogItem, m_dw78) == 0x78);
C_ASSERT(sizeof(_LogItem) == 0x80);

// _LogSiegeFortress (vftable 0xAE12C8, 0x38 bytes), kind 4.
class _LogSiegeFortress : public _LogData
{
public:
    // _LogSiegeFortress::ctor (0x43a400, record on the stack)
    _LogSiegeFortress();
    // _LogSiegeFortress::vf00 (0x43a470): _ADDLOGSIEGEFORTRESS.
    virtual void MakeQuery(std::string* pstrQuery);

    // j_STL_string_clear (0x43A980, record in eax)
    void Reset();

public:
    DWORD           m_dwFortressID; // +08 (0: Init fails)
    BYTE            m_byOperation;  // +0C
    DWORD           m_dw10;         // +10
    DWORD           m_dw14;         // +14
    DWORD           m_dw18;         // +18
    std::string     m_strDesc;      // +1C
};

C_ASSERT(sizeof(_LogSiegeFortress) == 0x38);

// _LogServerEvent (vftable 0xAE12D8, 0x2C bytes), kind 5.
class _LogServerEvent : public _LogData
{
public:
    // _LogServerEvent::ctor (0x43a660, record on the stack)
    _LogServerEvent();
    // _LogServerEvent::vf00 (0x43a6d0): _AddLogServerEvent.
    virtual void MakeQuery(std::string* pstrQuery);

    // j_STL_string_clear_2 (0x43AA00, record in eax)
    void Reset();

public:
    DWORD           m_dwEventID;    // +08 (0: Init fails)
    BYTE            m_byType;       // +0C
    std::string     m_strDesc;      // +10
};

C_ASSERT(sizeof(_LogServerEvent) == 0x2C);

// _LogSchedule (vftable 0xAE12E0, 0x64 bytes), kind 6.
class _LogSchedule : public _LogData
{
public:
    // _LogSchedule::ctor (0x43a760, record on the stack)
    _LogSchedule();
    // _LogSchedule::vf00 (0x43a7f0): _AddLogSchedule with the current local time.
    virtual void MakeQuery(std::string* pstrQuery);

    // sub_43AA20 (record in esi)
    void Reset();
    // sub_43B190 (source in eax, record in esi)
    void Assign(const _LogSchedule& src);

public:
    std::string     m_strModule;    // +08
    DWORD           m_dwServerID;   // +24
    std::string     m_strDefine;    // +28
    DWORD           m_dwScheduleID; // +44
    std::string     m_strState;     // +48
};

C_ASSERT(sizeof(_LogSchedule) == 0x64);

// AQ_LogWriter (vftable 0xAE12E8, 0x1C8 bytes): writes one log record to the log database.
// The constructor leaves the kind of the job at -1.
class AQ_LogWriter : public CGameAQJobT<AQ_LogWriter>
{
public:
    // AQ_LogWriter::ctor (0x43aa60)
    AQ_LogWriter();
    // sub_43ADD0 (deleting vf00 0x43ba80)
    virtual ~AQ_LogWriter() {}                                              // 0

    // AQ_LogWriter::vf02 (0x43b1e0): the fortress and schedule records are not reset.
    virtual void ReleaseId();                                               // 2
    // AQ_LogWriter::vf06 (0x43b220): the statement of the record on the connection of its
    // kind of the log session.
    virtual bool Execute();                                                 // 6
    AQ_JOB_RETURN_TRUE(OnComplete)                                          // 7
    AQ_JOB_RETURN_TRUE(OnFail)                                              // 8
    // nullsub_1 (0x66b100)
    virtual void OnPost() {}                                                // 9
    virtual void OnUnpost() {}                                              // 10

    // sub_43AE70 (job in edi), sub_43AF20 (job in ebx, source in edi), sub_43B020 (source in
    // eax, job in ebx), sub_43B0B0 (the same), sub_43B130 (job in edi): the owner task and a
    // copy of the record, which becomes the one to write; false when its ID (+8) is 0 (the
    // schedule always succeeds).
    bool InitChar(const _LogChar& log);
    bool InitItem(const _LogItem& log);
    bool InitSiegeFortress(const _LogSiegeFortress& log);
    bool InitServerEvent(const _LogServerEvent& log);
    bool InitSchedule(const _LogSchedule& log);

public:
    _LogChar            m_LogChar;          // +028
    _LogItem            m_LogItem;          // +078
    _LogSiegeFortress   m_LogFortress;      // +0F8
    _LogServerEvent     m_LogServerEvent;   // +130
    _LogSchedule        m_LogSchedule;      // +15C
    _LogData*           m_pLog;             // +1C0 the record to write
};

C_ASSERT(FIELD_OFFSET(AQ_LogWriter, m_LogChar) == 0x28);
C_ASSERT(FIELD_OFFSET(AQ_LogWriter, m_LogItem) == 0x78);
C_ASSERT(FIELD_OFFSET(AQ_LogWriter, m_LogFortress) == 0xF8);
C_ASSERT(FIELD_OFFSET(AQ_LogWriter, m_LogServerEvent) == 0x130);
C_ASSERT(FIELD_OFFSET(AQ_LogWriter, m_LogSchedule) == 0x15C);
C_ASSERT(FIELD_OFFSET(AQ_LogWriter, m_pLog) == 0x1C0);
C_ASSERT(sizeof(AQ_LogWriter) == 0x1C8);

AQ_JOB_POOL_DECL(AQ_LogWriter);
