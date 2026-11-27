#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/NewSchedule/ScheduleExecutor.h"

// GameScheduleExecutor.cpp: CGame_ScheduleExecutor (vftable 0xB07340, 1 slot, 0x18 bytes), the
// game server's schedule executor, the static object g_GameScheduleExecutor (0xD161F4). Its
// dynamic initializer is sub_674D70 (the base constructor sub_674CB0 with the object as a
// constant); the atexit destructor sub_975750 is ~CScheduleExecutor (DeleteAllJobs sub_975890).
// The slot and the job dispatch (0x676C90 .. 0x676E30) come with chunk 87.

class CMsg;

class CGame_ScheduleExecutor : public NewSchedule::CScheduleExecutor
{
public:
    // sub_674D70: the base, then the DWORD +0x14 is cleared.
    CGame_ScheduleExecutor() { m_dw14 = 0; }

    // CGame_ScheduleExecutor::vf00 (0x676C90): by info.bBegin 0 EndScheduleJob, 1
    // BeginScheduleJob, 2 UpdateScheduleJob (no message; another value asserts). The binary
    // returns the handler's eax (1 after the assert).
    virtual void Dispatch(NewSchedule::sScheduleInfo& info);                    // 0

    // sub_676CF0 (info in eax, executor in ebx, message pushed): a running copy of the
    // registered job of info.strDefine (slot 2) gets the info (slot 1) and the message (slot
    // 8), then AddJob (sub_975B10 = CScheduleExecutor::AddJob); a failed insert is only
    // logged. 0 (logged) without the registered job or the copy, else 1.
    BOOL BeginScheduleJob(NewSchedule::sScheduleInfo& info, CMsg* pMsg);        // 0x676CF0
    // sub_676DB0 (executor in ebx, info in edi, message pushed): the running job of the
    // schedule ID gets the message (slot 10), ends (EndJob) and deletes its instance (slot 3).
    // 0 (logged) without the job, else 1.
    BOOL EndScheduleJob(NewSchedule::sScheduleInfo& info, CMsg* pMsg);          // 0x676DB0
    // sub_676E30 (info in esi; executor, message pushed): slot 9 of the running job with the
    // message and 0. 0 (logged) without the job, else 1.
    BOOL UpdateScheduleJob(NewSchedule::sScheduleInfo& info, CMsg* pMsg);       // 0x676E30

public:
    DWORD   m_dw14;         // +14
};

C_ASSERT(sizeof(CGame_ScheduleExecutor) == 0x18);

extern CGame_ScheduleExecutor g_GameScheduleExecutor;

class CMsg;

// The level of the schedule log lines of the CGameSJ_* jobs: fatal (0x2000001) while the
// executor's m_dw14 (0xD16208) is 1, else 0 (inlined in every slot 5 / 7).
DWORD GameSJ_ScheduleLogLevel();
// The _LogSchedule of a job (inlined in the slots 5 / 7 of the CGameSJ_* jobs): "SR_GameServer",
// the server ID (-1 without the server body), the define, the schedule ID and "Start" / "End" by
// bBegin. The strings are built in the binary's order (state, define, module).
void GameSJ_LogSchedule(const NewSchedule::IScheduleJob* pJob);

// ---------------------------------------------------------------------------------------------
// IGame_ScheduleJob (vftable 0xB07310, 11 slots; ctor 0x674ED0, chunk 95): the base of the game
// server's schedule jobs. Slots 0 / 1 are IScheduleJob's, 2 .. 7 pure; 8 .. 10 are empty
// (nullsub_2 0x9371F0, ret 8). Slot 8 gets the start message of the shard manager.

class IGame_ScheduleJob : public NewSchedule::IScheduleJob
{
public:
    IGame_ScheduleJob();                                                        // 0x674ED0

    // 8: the start message of the job (NULL when there is none) and a second value. The base
    // does not set eax; 0 here.
    virtual BOOL OnBeginMsg(CMsg* pMsg, DWORD dwArg2)                           // 8
    {
        return 0;
    }
    virtual void OnTickParam(DWORD dwArg1, DWORD dwArg2) {}                     // 9
    // 10: the end message of the job (the temple gates read their state from it). The base
    // does not set eax; 0 here.
    virtual BOOL OnEndMsg(CMsg* pMsg, DWORD dwArg2)                             // 10
    {
        return 0;
    }
};

// ---------------------------------------------------------------------------------------------
// CGameSJ_ChinsTomb (vftable 0xB07438, 11 slots, 0x74 bytes; ctor 0x675430, chunk 95): the
// schedule job of Chin's tomb. The start message carries its two WORDs.

class CGameSJ_ChinsTomb : public IGame_ScheduleJob
{
public:
    CGameSJ_ChinsTomb();                                                        // 0x675430

    // CGameSJ_ChinsTomb::vf02 (0x6754C0): a new job (operator new 0x74), kept in m_pInstance
    // (NULL when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance): the running
    // copy is deleted.
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete pInstance;
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    virtual BOOL OnBegin();                                                     // 5 (0x677CF0)
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    virtual void OnEnd(CDateTime& now);                                         // 7 (0x678210)
    // CGameSJ_ChinsTomb::vf08 (0x678590): the two WORDs of the message (CMsg::Read, which pops
    // them from the end when the message reads backwards); without a message the log
    // "ScheduleJob : Msg is NULL - Start(State) %s(Define)" with the code name of the info.
    // Returns the second read's / the log's al.
    virtual BOOL OnBeginMsg(CMsg* pMsg, DWORD dwArg2);                          // 8

public:
    WORD    m_w70;      // +70
    WORD    m_w72;      // +72
};

C_ASSERT(sizeof(CGameSJ_ChinsTomb) == 0x74);

// ---------------------------------------------------------------------------------------------
// CGameSJ_TempleOfSelkisAndNeithGate (vftable 0xB07468, 11 slots, 0x88 bytes; ctor 0x675530
// __stdcall, chunk 95, with the define SCHEDULE_DEF_EGYPT_TEMPLE_OF_SELKIS_AND_NEITH): the
// schedule job of the gate of the temple of Selkis and Neith. The end message carries the two
// (world, layer) pairs of the temple instances, which are unbound when the job ends.

class CGameSJ_TempleOfSelkisAndNeithGate : public IGame_ScheduleJob
{
public:
    CGameSJ_TempleOfSelkisAndNeithGate();                                       // 0x675530 (chunk 95)

    // CGameSJ_TempleOfSelkisAndNeithGate::vf01 (0x67A580): the base's info, then the three
    // state bytes 0; TRUE.
    virtual BOOL SetScheduleInfo(const NewSchedule::sScheduleInfo& info);       // 1
    // CGameSJ_TempleOfSelkisAndNeithGate::vf02 (0x6755C0): a new job (operator new 0x88), kept
    // in m_pInstance (NULL when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance).
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete pInstance;
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    // CGameSJ_TempleOfSelkisAndNeithGate::vf05 (0x67A2F0): the start log line and the schedule
    // log (LogScheduleJob); TRUE.
    virtual BOOL OnBegin();                                                     // 5
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    // CGameSJ_TempleOfSelkisAndNeithGate::vf07 (0x67A430): CloseGates, the end log line and the
    // schedule log. The binary returns 1.
    virtual void OnEnd(CDateTime& now);                                         // 7
    // CGameSJ_TempleOfSelkisAndNeithGate::vf09 (0x67A5B0, chunk 95).
    virtual void OnTickParam(DWORD dwArg1, DWORD dwArg2);                       // 9
    // 0x67B5B0 (one folded body with CGameSJ_TempleOfAnubisAndIsisGate slot 10): a BYTE (not
    // kept), the worlds m_awWorld[0], m_awLayer[0], m_awWorld[1], m_awLayer[1] and the bytes
    // m_by71 and m_by73 (CMsg::Read, which pops them from the end when the message reads
    // backwards); without a message the log "ScheduleJob : Msg is NULL - End(State)
    // %s(Define)" with the define of the info. Returns the last read's / the log's al (1 here
    // after the reads).
    virtual BOOL OnEndMsg(CMsg* pMsg, DWORD dwArg2);                            // 10

    // sub_67A700 (__stdcall job; vf09): when the game world INS_TEMPLE_DEFAULT exists and has
    // its reference, 0x300C {WORD 0x0C17, m_by71, m_by72} goes to its layer 1 (slot 25).
    void NotifyTempleWorld();
    // sub_67AFB0 (__thiscall; vf07): both (world, layer) pairs are unbound from the public
    // instance manager (the world reference is looked up first and not used), then "[%s]
    // Temple gate is now closed!!" with "Selkis And Neith".
    void CloseGates();

public:
    BYTE    m_by70;         // +70 (0 by SetScheduleInfo)
    BYTE    m_by71;         // +71 (0 by SetScheduleInfo, from the end message)
    BYTE    m_by72;         // +72 (0 by SetScheduleInfo)
    BYTE    m_by73;         // +73 (from the end message)
    BYTE    ab74[0x0C];     // +74
    WORD    m_awWorld[2];   // +80 the temple instance worlds
    WORD    m_awLayer[2];   // +84 their layers
};

C_ASSERT(FIELD_OFFSET(CGameSJ_TempleOfSelkisAndNeithGate, m_by70) == 0x70);

C_ASSERT(FIELD_OFFSET(CGameSJ_TempleOfSelkisAndNeithGate, m_awWorld) == 0x80);

C_ASSERT(sizeof(CGameSJ_TempleOfSelkisAndNeithGate) == 0x88);

// ---------------------------------------------------------------------------------------------
// CGameSJ_TempleOfAnubisAndIsisGate (vftable 0xB07498, 11 slots, 0x90 bytes; ctor 0x675630,
// chunk 95, define SCHEDULE_DEF_EGYPT_TEMPLE_OF_ANUBIS_AND_ISIS): the gate of the temple of
// Anubis and Isis. Its slot 10 is the folded body of CGameSJ_TempleOfSelkisAndNeithGate::
// OnEndMsg (0x67B5B0), so +0x70 .. +0x87 are laid out like there. Slots 2 / 5 and sub_67B6C0:
// chunk 87 (GameSJ_TempleOfAnubisAndIsisGate.cpp; slot 2 in GameSJ_TempleOfSelkisAndNeithGate.cpp
// by the address); the ctor and slots 7 / 9: chunk 95.

class CGameSJ_TempleOfAnubisAndIsisGate : public IGame_ScheduleJob
{
public:
    CGameSJ_TempleOfAnubisAndIsisGate();                                        // 0x675630 (chunk 95)

    // CGameSJ_TempleOfAnubisAndIsisGate::vf02 (0x6756C0): a new job (operator new 0x90), kept
    // in m_pInstance (NULL when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance).
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete pInstance;
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    // CGameSJ_TempleOfAnubisAndIsisGate::vf05 (0x67B140): the start log line and the schedule
    // log; TRUE.
    virtual BOOL OnBegin();                                                     // 5
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    virtual void OnEnd(CDateTime& now);                                         // 7 (0x67B280, chunk 95)
    virtual void OnTickParam(DWORD dwArg1, DWORD dwArg2);                       // 9 (0x67B3D0, chunk 95)
    // 0x67B5B0: the body of CGameSJ_TempleOfSelkisAndNeithGate::OnEndMsg (one folded code).
    virtual BOOL OnEndMsg(CMsg* pMsg, DWORD dwArg2);                            // 10

    // sub_67B6C0 (__stdcall job; the twin of CGameSJ_TempleOfSelkisAndNeithGate::
    // NotifyTempleWorld): when the game world INS_TEMPLE_DEFAULT exists and has its reference,
    // 0x300C {WORD 0x0C17, m_by71, m_by72} goes to its layer 1 (slot 25).
    void NotifyTempleWorld();                                                   // 0x67B6C0
    // 0x67C1A0 (IDA's CMsg::WriteBytes_wrap; job in eax, packet in ebx; sub_67B7E0): the two
    // rows of four gate bytes, byte by byte; nothing without a packet. The caller ignores ax.
    void WriteGateStates(CMsg* pMsg);

public:
    BYTE    m_by70;             // +70
    BYTE    m_by71;             // +71
    BYTE    m_by72;             // +72
    BYTE    m_by73;             // +73
    BYTE    ab74[0x0C];         // +74
    WORD    m_awWorld[2];       // +80
    WORD    m_awLayer[2];       // +84
    BYTE    m_abGate[2][4];     // +88
};

C_ASSERT(FIELD_OFFSET(CGameSJ_TempleOfAnubisAndIsisGate, m_abGate) == 0x88);

C_ASSERT(sizeof(CGameSJ_TempleOfAnubisAndIsisGate) == 0x90);

// ---------------------------------------------------------------------------------------------
// CGameSJ_TempleOfHaroerisGate (vftable 0xB074C8, 11 slots, 0x88 bytes; ctor 0x675730, chunk
// 95, define SCHEDULE_DEF_EGYPT_TEMPLE_HAROERIS_AND_SETH): the gate of the temple of Haroeris and
// Seth. Slots 2 / 5 / 10 and sub_67C6E0: chunk 81 (GameSJ_TempleOfHaroerisGate.cpp, slot 2 in
// GameSJ_TempleOfSelkisAndNeithGate.cpp by the address); slots 7 / 9 chunks 95 / 111.

class CGameSJ_TempleOfHaroerisGate : public IGame_ScheduleJob
{
public:
    CGameSJ_TempleOfHaroerisGate();                                             // 0x675730 (chunk 95)

    // CGameSJ_TempleOfHaroerisGate::vf02 (0x6757C0): a new job (operator new 0x88), kept in
    // m_pInstance (NULL when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance).
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete pInstance;
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    // CGameSJ_TempleOfHaroerisGate::vf05 (0x67C1E0): the start log line and the schedule log;
    // TRUE.
    virtual BOOL OnBegin();                                                     // 5
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    virtual void OnEnd(CDateTime& now);                                         // 7 (0x67C320, chunk 95)
    virtual void OnTickParam(DWORD dwArg1, DWORD dwArg2);                       // 9 (0x67C470, chunk 111)
    // CGameSJ_TempleOfHaroerisGate::vf10 (0x67C610): a BYTE (not kept), the world m_wWorld,
    // the layer m_wLayer and the bytes m_by71 / m_by73 (CMsg::Read, which pops them from the end
    // when the message reads backwards); without a message the log "ScheduleJob : Msg is NULL -
    // End(State) %s(Define)" with the define of the info. Returns the last read's / the log's
    // al (1 here after the reads).
    virtual BOOL OnEndMsg(CMsg* pMsg, DWORD dwArg2);                            // 10

    // sub_67C6E0 (__stdcall job): when the game world INS_TEMPLE_DEFAULT exists and has its
    // reference, 0x300C {WORD 0x0C17, m_by71, m_by72} goes to its layer 1 (slot 25).
    void NotifyTempleWorld();                                                   // 0x67C6E0
    // 0x67D0C0 (IDA's CMsg::WriteBytes_wrap_2; job in eax, packet in ebx; sub_67C800): the two
    // rows of four gate bytes, byte by byte; nothing without a packet. The caller ignores ax.
    void WriteGateStates(CMsg* pMsg);

public:
    BYTE    m_by70;             // +70
    BYTE    m_by71;             // +71 from the end message
    BYTE    m_by72;             // +72
    BYTE    m_by73;             // +73 from the end message
    BYTE    ab74[6];            // +74
    WORD    m_wWorld;           // +7A the temple instance (end message)
    WORD    m_wLayer;           // +7C
    BYTE    m_abGate[2][4];     // +7E
    BYTE    ab86[2];            // +86
};

C_ASSERT(FIELD_OFFSET(CGameSJ_TempleOfHaroerisGate, m_wWorld) == 0x7A);

C_ASSERT(FIELD_OFFSET(CGameSJ_TempleOfHaroerisGate, m_abGate) == 0x7E);

C_ASSERT(sizeof(CGameSJ_TempleOfHaroerisGate) == 0x88);

// ---------------------------------------------------------------------------------------------
// CGameSJ_Roc (vftable 0xB07408, 11 slots, 0x74 bytes; ctor 0x675300, chunk 110): the schedule
// job of the Roc top world. The start message carries the layer of the world.

class CGameSJ_Roc : public IGame_ScheduleJob
{
public:
    CGameSJ_Roc();                                                              // 0x675300 (chunk 110)

    // CGameSJ_Roc::vf02 (0x675390): a new job (operator new 0x74), kept in m_pInstance (NULL
    // when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance).
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete pInstance;
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    // CGameSJ_Roc::vf05 (0x679010): the Roc top world opens with the layer m_wLayer
    // (CManager_D6A9F8::Open; g_pRocTopManager asserted), then the start log line and the
    // schedule log; TRUE.
    virtual BOOL OnBegin();                                                     // 5
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    virtual void OnEnd(CDateTime& now);                                         // 7 (0x679170, chunk 110)
    // CGameSJ_Roc::vf08 (0x6792D0): the WORD m_wLayer of the message (CMsg::Read, which pops
    // it from the end when the message reads backwards); without a message the log
    // "ScheduleJob : Msg is NULL - Start(State) %s(Define)" with the define of the info.
    // Returns the read's / the log's al (1 here after the read).
    virtual BOOL OnBeginMsg(CMsg* pMsg, DWORD dwArg2);                          // 8

public:
    WORD    m_wLayer;       // +70
};

C_ASSERT(sizeof(CGameSJ_Roc) == 0x74);

// ---------------------------------------------------------------------------------------------
// CGameSJ_SiegeRequestPeriod (vftable 0xB07378, 11 slots, 0x90 bytes; ctor 0x675000 __stdcall,
// chunk 111, define SCHEDULE_DEF_SIEGE_REQUEST_PERIOD): the period in which guilds request a
// fortress siege. Slots 2 / 5 / 7 / 10: chunk 80. Slot 10 (0x6796A0) is one folded body with
// CGameSJ_SiegePeriod's slot 10, which lays out +0x70 .. +0x8F the same way.

class CGameSJ_SiegeRequestPeriod : public IGame_ScheduleJob
{
public:
    CGameSJ_SiegeRequestPeriod();                                   // 0x675000 (chunk 111)

    // CGameSJ_SiegeRequestPeriod::vf02 (0x675090): a new job (operator new 0x90), kept in
    // m_pInstance (NULL when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance).
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete pInstance;
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    // CGameSJ_SiegeRequestPeriod::vf05 (0x679320): the shard info's bRequestPeriod set, 0x385F
    // {0x33} to every player of the game worlds (CSiegeFortressMgr::Broadcast), the start log
    // line and the schedule log; TRUE.
    virtual BOOL OnBegin();                                                     // 5
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    // CGameSJ_SiegeRequestPeriod::vf07 (0x6794C0): bRequestPeriod cleared, the two times of the
    // end message become the shard info's stPeriodBegin / stPeriodEnd, 0x385F {0x34} to every
    // player, the end log line and the schedule log. The binary returns 1.
    virtual void OnEnd(CDateTime& now);                                         // 7
    // 0x6796A0: the two SYSTEMTIMEs of the end message (CMsg::Read, which pops them from the end
    // when the message reads backwards: sub_5E2C20 / sub_403FB0); without a message the log
    // "ScheduleJob : Msg is NULL - End(State) %s(Define)" with the define of the info. Returns
    // the last read's / the log's al (1 here after the reads).
    virtual BOOL OnEndMsg(CMsg* pMsg, DWORD dwArg2);                            // 10

public:
    SYSTEMTIME  m_stPeriodBegin;    // +70 from the end message
    SYSTEMTIME  m_stPeriodEnd;      // +80
};

C_ASSERT(FIELD_OFFSET(CGameSJ_SiegeRequestPeriod, m_stPeriodBegin) == 0x70);

C_ASSERT(sizeof(CGameSJ_SiegeRequestPeriod) == 0x90);

// ---------------------------------------------------------------------------------------------
// CGame_SiegeTaxPeriod (vftable 0xB073D8, 11 slots, 0x70 bytes; ctor 0x675200, chunk 111): the
// period in which the fortress owners collect taxes. Slots 2 / 5 / 7: chunk 87; 8 .. 10 are the
// base's.

class CGame_SiegeTaxPeriod : public IGame_ScheduleJob
{
public:
    CGame_SiegeTaxPeriod();                                                     // 0x675200 (chunk 111)

    // CGame_SiegeTaxPeriod::vf02 (0x675290): a new job (operator new 0x70), kept in
    // m_pInstance (NULL when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance).
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete pInstance;
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    // CGame_SiegeTaxPeriod::vf05 (0x679B00): the shard info's bTaxPeriod set, 0x385F {0x31}
    // to every player (CSiegeFortressMgr::Broadcast), the start log line and the schedule log;
    // TRUE.
    virtual BOOL OnBegin();                                                     // 5
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    // CGame_SiegeTaxPeriod::vf07 (0x679CA0): bTaxPeriod cleared, 0x385F {0x32} to every
    // player, the end log line and the schedule log. The binary returns 1.
    virtual void OnEnd(CDateTime& now);                                         // 7
};

C_ASSERT(sizeof(CGame_SiegeTaxPeriod) == 0x70);

// ---------------------------------------------------------------------------------------------
// CGameSJ_FlagWorldParticipation (vftable 0xB074F8, 11 slots, 0x78 bytes; ctor 0x675830,
// chunk 95): the participation period of the flag world. Slots 2 / 8 / 10: chunk 87; 5 / 7:
// chunk 95.

class CGameSJ_FlagWorldParticipation : public IGame_ScheduleJob
{
public:
    CGameSJ_FlagWorldParticipation();                                           // 0x675830 (chunk 95)

    // CGameSJ_FlagWorldParticipation::vf02 (0x6758C0): a new job (operator new 0x78), kept in
    // m_pInstance (NULL when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance).
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete pInstance;
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    virtual BOOL OnBegin();                                                     // 5 (0x678960, chunk 95)
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    virtual void OnEnd(CDateTime& now);                                         // 7 (0x678AC0, chunk 95)
    // CGameSJ_FlagWorldParticipation::vf08 (0x678C20): the BYTE m_by70 and the DWORD m_dw74 of
    // the message (CMsg::Read, which pops them from the end when the message reads backwards).
    // The message is not checked for NULL. Returns the second read's ax (1 here).
    virtual BOOL OnBeginMsg(CMsg* pMsg, DWORD dwArg2);                          // 8
    // CGameSJ_FlagWorldParticipation::vf10 (0x678C70): the BYTE m_by70 of the message (not
    // checked for NULL). Returns the read's ax (1 here).
    virtual BOOL OnEndMsg(CMsg* pMsg, DWORD dwArg2);                            // 10

public:
    BYTE    m_by70;         // +70 from the messages
    BYTE    ab71[3];        // +71
    DWORD   m_dw74;         // +74 from the start message
};

C_ASSERT(FIELD_OFFSET(CGameSJ_FlagWorldParticipation, m_dw74) == 0x74);

C_ASSERT(sizeof(CGameSJ_FlagWorldParticipation) == 0x78);

// ---------------------------------------------------------------------------------------------
// CGameSJ_FlagWorld (vftable 0xB07528, 11 slots, 0x74 bytes; ctor 0x675930, chunk 95): the
// flag world event itself. Slots 2 / 8 / 10 (one body): chunk 87; 5 / 7 / 9: chunk 95.

class CGameSJ_FlagWorld : public IGame_ScheduleJob
{
public:
    CGameSJ_FlagWorld();                                                        // 0x675930 (chunk 95)

    // CGameSJ_FlagWorld::vf02 (0x6759C0): a new job (operator new 0x74), kept in m_pInstance
    // (NULL when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance).
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete pInstance;
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    virtual BOOL OnBegin();                                                     // 5 (0x678CA0, chunk 95)
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    virtual void OnEnd(CDateTime& now);                                         // 7 (0x678DF0, chunk 95)
    // CGameSJ_FlagWorld::vf08 (0x678FC0, slots 8 and 10): the BYTE m_by70 of the message
    // (CMsg::Read, which pops it from the end when the message reads backwards); without a
    // message the log "ScheduleJob : Msg is NULL - Update(State) %s(Define)" with the define
    // of the info. Returns the read's / the log's al (1 here after the read).
    virtual BOOL OnBeginMsg(CMsg* pMsg, DWORD dwArg2);                          // 8
    virtual void OnTickParam(DWORD dwArg1, DWORD dwArg2);                       // 9 (0x678F50, chunk 95)
    // 0x678FC0: the body of slot 8 (one code in the binary).
    virtual BOOL OnEndMsg(CMsg* pMsg, DWORD dwArg2);                            // 10

public:
    BYTE    m_by70;         // +70 from the messages
};

C_ASSERT(sizeof(CGameSJ_FlagWorld) == 0x74);
