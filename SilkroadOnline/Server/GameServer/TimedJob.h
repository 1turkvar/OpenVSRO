#pragma once

#include <winsock2.h>
#include <windows.h>

// TimedJob.h: CTimedJob (vftable 0xB04EEC, 15 slots, 0x14 bytes), the base of the timed jobs of
// a player or a pet (CTJ_CharParamKeeper, CTJ_CoolTimeKeeper, CTJ_NoneSkillExpDateJob, ...).
// Only the constructor is ported here; the destructor (0x650970, scalar deleting 0x650950) and
// the slots come with later chunks (AQTimedJob.h reaches the record and slots 6 / 10 by offset
// until then).

class CTimedJob
{
public:
    // sub_650930 (job in eax; the constructors of the CTJ_* jobs)
    CTimedJob();
    // 0x650970: the vftable, then the body of slot 9 (0x650BA0).
    virtual ~CTimedJob();                                                   // 0

public:
    void*   m_pOwner;       // +04 the object whose slot 7 slot 6 calls
    void*   m_pRecord;      // +08 the record (ITimedJobCommonData*, TimedJob_GetRecord)
    float   m_f0C;          // +0C
    DWORD   m_dw10;         // +10
};

C_ASSERT(sizeof(CTimedJob) == 0x14);
