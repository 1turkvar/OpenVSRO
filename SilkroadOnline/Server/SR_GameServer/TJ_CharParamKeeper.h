#pragma once
#include <winsock2.h>
#include <windows.h>
#include <list>
#include <set>
#include <string>
#include <vector>
#include "BSLib/DB/Database.h"             // CDBRecordList
#include "SR_GameServer/AsyncQuery_TimedJob.h"
#include "SR_GameServer/BattleArenaInfoFlag.h"
#include "SR_GameServer/UsedItemLimit.h"
#include "SR_GameServer/TJ_PenaltyKeeper.h"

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
    // sub_655BE0 (manager in edi, the rest pushed; CGObjPC::RegisterTimedJob,
    // CGObjPC::OffsetPKPenaltyPoint, PC_BLOCK_1F40::StartItemCoolTime / StartSkillCoolTime,
    // sub_5C8B00, sub_5DFA80): a new job of the category and job ID (slot 1) with a new record
    // (slot 2: the owner's CharID (slot 224), the category, job ID, TimeToKeep, Data1 .. Data5,
    // Data6 .. Data8 0, Serial64, JID; the dirty bits cleared), initialized for the owner (the
    // record freed when the job took none) and started (slot 12); then an insert job (slot 3)
    // is initialized and posted (slot 9) and the job joins the set. 1 on success; 0 when a step
    // fails (the jobs go back to their pools).
    int AddJob(int nCategory, int nJobID, int nTimeToKeep, int nData1, int nData2, int nData3,
               int nData4, int nData5, __int64 nSerial64, int nJID);
    // sub_656570 (manager in eax, category in bl; CGObjPC::vf175 / vf176,
    // CGObjPC::HasServiceOfKind,
    // CGObjPC::InitStates): 1 when a job's record has the category, else 0.
    int HasJobOfCategory(BYTE byCategory);
    // sub_6563F0 (manager in eax, job pushed; CTJ_PenaltyKeeper's slot 13): the job joins the
    // jobs of kind 7 (OnPKStateChanged) unless it is there ("already registered timed job state
    // handler !!!"). al: the log's or the insert's leftover; the caller ignores it.
    void RegisterPKStateJob(CTimedJob* pJob);                           // 0x6563F0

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

    // sub_656500 (manager in eax, state pushed; sub_4E2940 CGObjPC::SetPKState): slot 14 (7,
    // state) of every job of kind 7. The binary leaves the end pointer of that vector in eax
    // (NULL when it never held a job); the only caller returns it from a function the rewrite
    // keeps void, so void here.
    void OnPKStateChanged(int nState);
};

C_ASSERT(sizeof(CTimedJobManagerForPC) == 0x124);
