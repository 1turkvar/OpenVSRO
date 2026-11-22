#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <set>
#include <string>
#include <vector>

#include "BSLib/ChunkAllocator.h"
#include "BSLib/DB/Database.h"             // CDBRecordList
#include "ServerFramework/Trigger.h"

// TimedJob.h: CTimedJob (vftable 0xB04EEC, 15 slots, 0x14 bytes), the base of the timed jobs of
// a player or a pet (CTJ_CharParamKeeper, CTJ_CoolTimeKeeper, CTJ_NoneSkillExpDateJob, ...).
// Only the constructor is ported here; the destructor (0x650970, scalar deleting 0x650950) and
// the slots come with later chunks (AQTimedJob.h reaches the record and slots 6 / 10 by offset
// until then).

class CMsg;

class CGObjChar;
class AQ_TimedJob;
class CTimedJobManager;
class ITimedJobCommonData;

class CTimedJob
{
public:
    // sub_650930 (job in eax; the constructors of the CTJ_* jobs)
    CTimedJob();
    // 0x650970: the vftable, then the body of slot 9 (0x650BA0).
    virtual ~CTimedJob();                                                   // 0

    // Slots 1 .. 11 and 13 (vftable 0xB04EEC): bodies and the other real signatures come with the
    // chunks of 0x650C90 .. 0x650BA0; declared here to keep the slot order.
    // Slot 1 (0x650C90): the string is cleared; a record with an ID gets its update statement
    // (CDBRecord::BuildUpdate, -1). eax: that result or the record's ID / the clear result.
    virtual INT_PTR BuildSaveQuery(std::string* pstrQuery);                 // 1  0x650C90
    virtual int Slot02();                                                   // 2  0x650C20
    // Slot 3 (0x650C50, chunk 30; CTimedJobManager::Init): the manager, the owner and the
    // record are set (the record asserted unset before), then slot 13. Returns 1.
    virtual int Initialize(CTimedJobManager* pMgr, CGObjChar* pOwner, ITimedJobCommonData* pRecord,
                           int nArg4);                                      // 3
    virtual int Slot04();                                                   // 4  0x6500A0
    virtual int Slot05();                                                   // 5  0x6500B0
    virtual int Slot06();                                                   // 6  0x650980
    virtual int Slot07();                                                   // 7  0x650AF0
    // Slot 8: the job runs fElapsed seconds; nonzero while it goes on.
    virtual int Update(float fElapsed) = 0;                                 // 8
    virtual int Slot09();                                                   // 9  0x650BA0
    // Slot 10 (__stdcall: the job pushed): the job goes back to the pool of its class.
    virtual void __stdcall ReturnToPool() = 0;                              // 10
    virtual int Slot11();                                                   // 11 0x559C70
    // Slot 12 (pure): starts the job (CTimedJobManager::Start). The slots return 1; the only
    // caller ignores it.
    virtual void Start() = 0;                                               // 12
    virtual int Slot13();                                                   // 13 0x66B100
    // Slot 14 (empty in the base, 0x9371F0): a state of the owner changed (kind, value;
    // CTimedJobManagerForPC::OnPKStateChanged passes kind 7).
    virtual void OnOwnerStateChanged(int nKind, int nValue);                // 14

public:
    void*   m_pOwner;       // +04 the object whose slot 7 slot 6 calls
    void*   m_pRecord;      // +08 the record (ITimedJobCommonData*, TimedJob_GetRecord)
    float   m_f0C;          // +0C
    CTimedJobManager* m_pPeer; // +10 the manager (its slot 7 allocates, slot 8 sends)
};

C_ASSERT(sizeof(CTimedJob) == 0x14);

// ---------------------------------------------------------------------------------------------
// CTJ_PremiumKeeper (vftable 0xB04FBC, 16 slots, 0x24 bytes; ctor 0x650260): the premium
// service ticket of a player (the service set entry of GObjPC_OnServiceEntryReq). Only the
// members of chunk 4 are defined; slots 8 / 9 / 10 / 12 / 15 come later.

class CTJ_PremiumKeeper : public CTimedJob
{
public:
    // 0x650260 (__thiscall)
    CTJ_PremiumKeeper();

    virtual int Update(float fElapsed);                                     // 8  0x6529D0
    virtual int Slot09();                                                   // 9  0x653790
    virtual void __stdcall ReturnToPool();                                  // 10 0x652470
    virtual void Start();                                                   // 12 0x6524B0
    // 0x6537A0: a BYTE of the owner's slot 7 object (+0x30, then +0x0D); 0 without one.
    virtual BYTE Slot15();                                                  // 15

    // sub_653560 (job in esi, value in al; sub_51A840 GObjPC_OnServiceEntryReq): the player's
    // request on the ticket. 1 when it was accepted (m_dw20 = 1), else 0 after an answer
    // 0x3206 or a disconnect.
    int OnServiceEntryReq(BYTE byValue);
    // sub_653510 (job in esi; CGObjPC::IsUsingBunusTimeOfGoldTimeItem): slot 15 and the
    // record's Data2 are both set.
    BOOL IsBonusTime();

public:
    float   m_f14;          // +14
    float   m_f18;          // +18
    float   m_f1C;          // +1C
    DWORD   m_dw20;         // +20 1 while a request is accepted
};

C_ASSERT(sizeof(CTJ_PremiumKeeper) == 0x24);

// ---------------------------------------------------------------------------------------------
// CTJ_SkillKeeper (vftable 0xB04F2C, 15 slots, 0x30 bytes; ctor 0x6500C0; pool 0xD15A58): a
// timed skill of a player (a mall buff): Start casts the skill on the owner for the time left,
// Update counts it down (a record with Data2 1 keeps an end time, else the seconds left) and
// saves the record every 300 seconds; the job ends the buff when the time is over.
// CTJ_SkillKeeperForPet inherits slots 1, 8, 9 and 12.

class CTJ_SkillKeeper : public CTimedJob
{
public:
    // 0x6500C0 (__thiscall); the trigger's constructor (CClassTrigger_CTJ_SkillKeeper::ctor
    // 0x656960, chunk 59) sets its slot 1 target to OnTrigger.
    CTJ_SkillKeeper();

    // CTJ_SkillKeeper::vf01 (0x6514A0): nothing without a record ID; an active job saves its
    // record (CTimedJob's slot 1), an ended one deletes it ("DELETE _TIMEDJOB WHERE ID = %d").
    // eax: the record ID 0, the base result or the string.
    virtual INT_PTR BuildSaveQuery(std::string* pstrQuery);                 // 1
    // CTJ_SkillKeeper::vf08 (0x6511D0): m_bActive.
    virtual int Update(float fElapsed);                                     // 8
    // CTJ_SkillKeeper::vf09 (0x650D20): CTimedJob's slot 9, then the tick and the stop request
    // are cleared. eax: the base result.
    virtual int Slot09();                                                   // 9
    // CTJ_SkillKeeper::vf10 (0x650CE0): slot 9, then back to g_TJSkillKeeperPool.
    virtual void __stdcall ReturnToPool();                                  // 10
    // CTJ_SkillKeeper::vf12 (0x650E70): see the class comment. Always 1.
    virtual void Start();                                                   // 12

    // sub_651480 (the trigger's slot 1): kind 1 stops the job at the next Update (no buff end
    // there: m_bStopRequested). Always 0.
    int OnTrigger(DWORD dwKind, DWORD dwArg);
    // sub_650D40 (skill ID in eax, ecx unused, character in ebx): a target block of the skill
    // (its duration capped at 'dura' with an assert) passes CheckSkillPreEngageCondition_2 (kind
    // 255); else the error goes to the player's COS owner (0xB070 {2, error}) or the character's
    // skill block (SendError). TRUE without an error.
    static BOOL CanEngage(DWORD dwSkillID, CGObjChar* pChar);

public:
    DWORD                                           m_bActive;          // +14 1 after the ctor
    DWORD                                           m_bStopRequested;   // +18
    float                                           m_fTick;            // +1C
    ServerFramework::CClassTrigger<CTJ_SkillKeeper> m_Trigger;          // +20
};

C_ASSERT(FIELD_OFFSET(CTJ_SkillKeeper, m_bActive) == 0x14);
C_ASSERT(FIELD_OFFSET(CTJ_SkillKeeper, m_Trigger) == 0x20);
C_ASSERT(sizeof(CTJ_SkillKeeper) == 0x30);

// The pool of the skill keepers (0xD15A58; Provided by chunk 59 with its initializer, the
// AllocItemBlock body 0x65A210 is the template's).
extern CChunkAllocatorST<CTJ_SkillKeeper> g_TJSkillKeeperPool;

// ---------------------------------------------------------------------------------------------
// CTimedJobManager (vftable 0xB04EBC, 10 slots, 0x124 bytes; ctor sub_655970, dtor sub_655A50):
// the timed jobs of a character. The set holds every job; the 17 vectors (eh vector constructor
// of sub_655970, 0x10 each) hold the jobs by kind. Slot 1 (0x6565F0) creates a job by kind,
// slots 2 .. 9 are pure (the CMsg / log slots 5 .. 8 are the ones CTimedJob::m_pPeer calls).
// CTimedJobManagerForPC (ctor 0x6566D0, dtor sub_656750) is the player's (CGObjPC +0x1DFC, slot
// 374; OpenMarket.h reads it as GOBJ_SERVICE_SET); CTimedJobManagerForPet (GObjCOS_Pet.h) is the
// pet's (COS slot 374).

const int TIMED_JOB_KIND_COUNT = 17;

typedef std::list<std::string> TimedJobQueryList;

class CTimedJobManager
{
public:
    // sub_655970 (__stdcall)
    CTimedJobManager();
    // sub_655A50 (scalar deleting 0x6559E0): the vectors, then the set (sub_655A00). The body
    // is empty. eax: the set destructor's result (the callers are destructors).
    virtual ~CTimedJobManager();                                            // 0

    // 0x6565F0 (chunk 59): a new job of the category and job ID, NULL for an unknown one.
    virtual CTimedJob* CreateJob(BYTE byCategory, int nJobID);              // 1
    virtual void* CreateRecord() = 0;                                       // 2
    // Slot 3: a new insert job for a timed job (AQ_TimedJob of the manager's class).
    virtual AQ_TimedJob* CreateInsertJob() = 0;                             // 3
    // Slot 4: the record of a removed job is deleted (CTimedJobManagerForPC: "DELETE _TIMEDJOB
    // WHERE ID = %d").
    virtual BYTE DeleteJobRecord(CTimedJob* pJob) = 0;                      // 4
    virtual void OnJobEvent(int nEvent, int nArg1, int nArg2, int nArg3, int nValue) = 0; // 5
    virtual void Slot06() = 0;                                              // 6
    virtual CMsg* AllocMsg(WORD wOpcode) = 0;                               // 7
    virtual void SendMsg(CMsg* pMsg) = 0;                                   // 8
    // Slot 9: posts the insert job (the second argument 1); nonzero on success.
    virtual BOOL PostInsertJob(AQ_TimedJob* pJob, int nArg2) = 0;           // 9

    // sub_655AC0 (__stdcall; CGObjPC::Release, CGObjCOS_Pet::Release): the owner is cleared,
    // the vectors are emptied, every job goes back to its pool (slot 10), the set is emptied.
    // eax: the set's head node; every caller ignores it.
    void Clear();
    // sub_655F10 (__stdcall; CGObjPC::vf212, CGObjPC_COSManager::SpawnCOS): the owner, then a
    // job (slot 1 by the record's category and job ID, initialized with slot 3) for every
    // record of the list; the record leaves the list. FALSE when a job fails to initialize
    // (the job goes back to its pool), else TRUE.
    BOOL Init(CGObjChar* pOwner, CDBRecordList* pList);
    // sub_656060 (manager in eax; CGObjPC::vf391, CGObjPC_COSManager::SpawnCOS): slot 12 of
    // every job. Returns the container of the set iterator (&m_setJobs), what the loop leaves
    // in eax.
    std::set<CTimedJob*>* Start();
    // sub_6560C0 (__stdcall; CGObjPC slot 415 / CGObjCOS_Pet::OnTick1s with 1.0): every job
    // runs fElapsed seconds; a job that ends is removed (slot 4), leaves the set and goes back
    // to its pool. Returns &m_setJobs (what the loop leaves in eax).
    std::set<CTimedJob*>* Update(float fElapsed);
    // sub_656170 (__stdcall; RenewTradeTimedJob): the first job whose record has category 7
    // and job ID 0 is removed (slot 4), leaves the set and goes back to its pool. The callers
    // ignore eax.
    void RemoveTradeJob();
    // sub_656220 (__thiscall; the BackupDB slots with bit 0x100): the save statement of every
    // job (slot 1) that is not empty is appended to the list.
    void CollectUpdateQueries(TimedJobQueryList* pQueries);
    // sub_656370 (manager in esi, result in ebx, timed job in edi; slot 373 for AQ type 10;
    // Provided by chunk 59): the inserted timed job gets its record ID.
    BOOL OnJobInserted(DWORD dwResult, CTimedJob* pTimedJob);
    // sub_655DA0 (manager in edi, CharID pushed; CGuild::RemoveMember for a member that is not
    // online, through the manager of an online member): a job of category 2, job ID 1 (slot 1)
    // with a new record (slot 2: the CharID, category 2, job ID 1, 259200 seconds, Data1 1, the
    // rest 0, the dirty bits cleared), initialized for the owner (the record freed when the job
    // took none), then an insert job (slot 3) that releases the timed job when the player is not
    // found, posted with slot 9. TRUE when posted (then the insert job's slot 10); FALSE when a
    // step fails (the jobs go back to their pools).
    BOOL AddGuildLeaveJob(DWORD dwCharID);
    // sub_656570 (manager in eax, category in bl; CGObjPC::vf175 / vf176, GObjPC_HasServiceOfKind,
    // GObjPC_InitStates): 1 when a job's record has the category, else 0.
    int HasJobOfCategory(BYTE byCategory);

public:
    CGObjChar*              m_pOwner;                                   // +04
    std::set<CTimedJob*>    m_setJobs;                                  // +08
    std::vector<CTimedJob*> m_avecJobsByKind[TIMED_JOB_KIND_COUNT];     // +14
};

C_ASSERT(FIELD_OFFSET(CTimedJobManager, m_setJobs) == 0x08);
C_ASSERT(FIELD_OFFSET(CTimedJobManager, m_avecJobsByKind) == 0x14);
C_ASSERT(sizeof(CTimedJobManager) == 0x124);

class CTimedJobManagerForPC : public CTimedJobManager
{
public:
    // 0x6566D0 (__stdcall)
    CTimedJobManagerForPC();
    // sub_656750 (scalar deleting 0x656730): the vftable, then the base destructor (the body is
    // empty). eax: the base destructor's.
    virtual ~CTimedJobManagerForPC();

    // Slots 2 .. 9 (0x6567A0 .. 0x656940): chunk 83.
    virtual void* CreateRecord();                                           // 2
    virtual AQ_TimedJob* CreateInsertJob();                                 // 3
    virtual BYTE DeleteJobRecord(CTimedJob* pJob);                          // 4
    virtual void OnJobEvent(int nEvent, int nArg1, int nArg2, int nArg3, int nValue); // 5
    virtual void Slot06();                                                  // 6
    virtual CMsg* AllocMsg(WORD wOpcode);                                   // 7
    virtual void SendMsg(CMsg* pMsg);                                       // 8
    virtual BOOL PostInsertJob(AQ_TimedJob* pJob, int nArg2);               // 9

    // sub_656500 (manager in eax, state pushed; sub_4E2940 GObjPC_SetPKState): slot 14 (7,
    // state) of every job of kind 7. The binary leaves the end pointer of that vector in eax
    // (NULL when it never held a job); the only caller returns it from a function the rewrite
    // keeps void, so void here.
    void OnPKStateChanged(int nState);
};

C_ASSERT(sizeof(CTimedJobManagerForPC) == 0x124);
