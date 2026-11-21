#pragma once

#include <winsock2.h>
#include <windows.h>
#include <set>
#include <vector>

// TimedJob.h: CTimedJob (vftable 0xB04EEC, 15 slots, 0x14 bytes), the base of the timed jobs of
// a player or a pet (CTJ_CharParamKeeper, CTJ_CoolTimeKeeper, CTJ_NoneSkillExpDateJob, ...).
// Only the constructor is ported here; the destructor (0x650970, scalar deleting 0x650950) and
// the slots come with later chunks (AQTimedJob.h reaches the record and slots 6 / 10 by offset
// until then).

class CMsg;

// Provided by a later chunk: the class of CTimedJob +0x10 (only the two slots the jobs call).
class ITimedJobPeer
{
public:
    virtual void Slot00() = 0;                                              // 0
    virtual void Slot01() = 0;                                              // 1
    virtual void Slot02() = 0;                                              // 2
    virtual void Slot03() = 0;                                              // 3
    virtual void Slot04() = 0;                                              // 4
    virtual void Slot05() = 0;                                              // 5
    virtual void Slot06() = 0;                                              // 6
    virtual CMsg* AllocMsg(WORD wOpcode) = 0;                               // 7
    virtual void SendMsg(CMsg* pMsg) = 0;                                   // 8
};

class CTimedJob
{
public:
    // sub_650930 (job in eax; the constructors of the CTJ_* jobs)
    CTimedJob();
    // 0x650970: the vftable, then the body of slot 9 (0x650BA0).
    virtual ~CTimedJob();                                                   // 0

    // Slots 1 .. 11 and 13 (vftable 0xB04EEC): bodies and real signatures come with the chunks
    // of 0x650C90 .. 0x650BA0; declared here to keep the slot order.
    virtual int Slot01();                                                   // 1  0x650C90
    virtual int Slot02();                                                   // 2  0x650C20
    virtual int Slot03();                                                   // 3  0x650C50
    virtual int Slot04();                                                   // 4  0x6500A0
    virtual int Slot05();                                                   // 5  0x6500B0
    virtual int Slot06();                                                   // 6  0x650980
    virtual int Slot07();                                                   // 7  0x650AF0
    virtual int Slot08() = 0;                                               // 8
    virtual int Slot09();                                                   // 9  0x650BA0
    virtual int Slot10() = 0;                                               // 10
    virtual int Slot11();                                                   // 11 0x559C70
    // Slot 12 (pure): starts the job (CTimedJobManager::Start).
    virtual void Start() = 0;                                               // 12
    virtual int Slot13();                                                   // 13 0x66B100
    // Slot 14 (empty in the base, 0x9371F0): a state of the owner changed (kind, value;
    // CTimedJobManagerForPC::OnPKStateChanged passes kind 7).
    virtual void OnOwnerStateChanged(int nKind, int nValue);                // 14

public:
    void*   m_pOwner;       // +04 the object whose slot 7 slot 6 calls
    void*   m_pRecord;      // +08 the record (ITimedJobCommonData*, TimedJob_GetRecord)
    float   m_f0C;          // +0C
    ITimedJobPeer* m_pPeer; // +10 the messages of the job (slot 7 allocates, slot 8 sends)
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

    virtual int Slot08();                                                   // 8  0x6529D0
    virtual int Slot09();                                                   // 9  0x653790
    virtual int Slot10();                                                   // 10 0x652470
    virtual void Start();                                                   // 12 0x6524B0
    // 0x6537A0: a BYTE of the owner's slot 7 object (+0x30, then +0x0D); 0 without one.
    virtual BYTE Slot15();                                                  // 15

    // sub_653560 (job in esi, value in al; sub_51A840 GObjPC_OnServiceEntryReq): the player's
    // request on the ticket. 1 when it was accepted (m_dw20 = 1), else 0 after an answer
    // 0x3206 or a disconnect.
    int OnServiceEntryReq(BYTE byValue);

public:
    float   m_f14;          // +14
    float   m_f18;          // +18
    float   m_f1C;          // +1C
    DWORD   m_dw20;         // +20 1 while a request is accepted
};

C_ASSERT(sizeof(CTJ_PremiumKeeper) == 0x24);

// ---------------------------------------------------------------------------------------------
// CTimedJobManager (vftable of sub_655970, 0x124 bytes): the timed jobs of a character. The set
// holds every job; the 17 vectors (eh vector constructor of sub_655970, 0x10 each) hold the
// jobs by kind. Slot 1 (0x6565F0) creates a job by kind. CTimedJobManagerForPC (ctor 0x6566D0,
// dtor sub_656750) is the player's (CGObjPC +0x1DFC, slot 374; OpenMarket.h reads it as
// GOBJ_SERVICE_SET); CTimedJobManagerForPet is the pet's (COS slot 374). Constructors,
// destructors and the other slots come with later chunks.

const int TIMED_JOB_KIND_COUNT = 17;

class CTimedJobManager
{
public:
    // sub_655970 (__stdcall)
    CTimedJobManager();
    // sub_655A50 (scalar deleting 0x6559E0)
    virtual ~CTimedJobManager();                                            // 0

    // sub_656060 (manager in eax; CGObjPC::vf391, CGObjPC_COSManager::SpawnCOS): slot 12 of
    // every job. Returns the container of the set iterator (&m_setJobs), what the loop leaves
    // in eax.
    std::set<CTimedJob*>* Start();

public:
    void*                   m_pOwner;                                   // +04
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
    // sub_656750 (scalar deleting 0x656730)
    virtual ~CTimedJobManagerForPC();

    // sub_656500 (manager in eax, state pushed; sub_4E2940 GObjPC_SetPKState): slot 14 (7,
    // state) of every job of kind 7. The binary leaves the end pointer of that vector in eax
    // (NULL when it never held a job); the only caller returns it from a function the rewrite
    // keeps void, so void here.
    void OnPKStateChanged(int nState);
};

C_ASSERT(sizeof(CTimedJobManagerForPC) == 0x124);
