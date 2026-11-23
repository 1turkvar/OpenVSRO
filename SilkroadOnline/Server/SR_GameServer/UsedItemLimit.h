#pragma once

#include <winsock2.h>
#include <windows.h>

#include <string>

class CMsg;
class CTimedJob;

// CompositeItemWork.h: CCompositeItemWork (vftable 0xB050DC, 7 slots), the base of the works of
// a composite item keeper (CBuffItem, CBuffCharacterStatus, CUsedObjectLimit, ...). m_pJob is
// the timed job (CTJ_CompositeItemKeeper) whose peer (+0x10) carries the messages. Only the
// members of chunk 4 are defined; the other slots come with later chunks.

class CCompositeItemWork
{
public:
    // 0x653890 (work in eax; the constructors of the derived works): the vftable, then the
    // body of Reset (slot 3, called directly).
    CCompositeItemWork();
    // 0x650640 (scalar deleting)
    virtual ~CCompositeItemWork();                                          // 0

    virtual int Slot01() = 0;                                               // 1
    // 0x6538A0: m_fValue += fValue.
    virtual void AddValue(float fValue);                                    // 2
    // 0x6538B0: m_fValue 0, m_dw0C 1, m_pJob NULL, m_f04 the default (flt_B45BA8).
    virtual void Reset();                                                   // 3
    virtual int Slot04() = 0;                                               // 4
    // 0x6505E0 / 0x650610 (ret 4; chunk 76 fixed the signatures): slot 6 / 7 of the job
    // (BuildInsertQuery / BuildDeleteQuery, a tail jump); asserted without a job, then FALSE.
    virtual BOOL BuildInsertQuery(std::string* pstrQuery);                  // 5  0x6505E0
    virtual BOOL BuildDeleteQuery(std::string* pstrQuery);                  // 6  0x650610

    // sub_653920 (work in eax, opcode pushed; tail jump): slot 7 of the job's peer.
    CMsg* AllocMsg(WORD wOpcode);
    // sub_653930 (work in eax, message pushed; tail jump): slot 8 of the job's peer. The
    // binary leaves the peer's return value in eax; the derived works' slots ignore it.
    void SendMsg(CMsg* pMsg);

    // The use counts of a limited use work (CUsedObjectLimit::vf01 / vf02, CUsedItemLimit::vf07;
    // the class is not declared yet): Data5 of the job's record holds the uses left in its high
    // WORD and the uses at the start in its low WORD.
    // sub_653F70 (work in eax): Data5 >> 16.
    DWORD GetRemainCount();
    // sub_653F90 (work in eax): Data5.
    DWORD GetMaxCount();
    // sub_653F20 (work in eax): one use less (none below 0); eax: SetData5's leftover.
    void UseOnce();

public:
    float       m_f04;      // +04
    float       m_fValue;   // +08
    DWORD       m_dw0C;     // +0C
    CTimedJob*  m_pJob;     // +10
};

C_ASSERT(FIELD_OFFSET(CCompositeItemWork, m_pJob) == 0x10);

// ---------------------------------------------------------------------------------------------
// The works CTJ_CompositeItemKeeper::CreateWork (slot 15, chunk 65) creates. Chunk 65 only
// declares them (the constructors and slots come with the chunks named at each one).

// CUsedObjectLimit (vftable 0xB05140, 8 slots, 0x1C bytes; ctor 0x653940 chunk 70): a work
// with a limited number of uses (the counts in the record's Data5, see GetRemainCount). The four
// opcodes are those of the messages of the derived work (0 after Reset).
class CUsedObjectLimit : public CCompositeItemWork
{
public:
    // CUsedObjectLimit::ctor (0x653940, chunk 70): the base, then Reset.
    CUsedObjectLimit();

    virtual int Slot01();                                                   // 1  0x653B40 (chunk 110)
    virtual void AddValue(float fValue);                                    // 2  0x653C30 (chunk 110)
    // CUsedObjectLimit::vf03 (0x653F00, chunk 70): the base's, then the opcodes 0.
    virtual void Reset();                                                   // 3
    // CUsedObjectLimit::vf04 (0x653E80): with m_dw0C set, the message of m_awOpcode[1] {job ID,
    // Data2} (sent also when none was allocated, see BUG(GS-2530)). eax: a leftover (the slot's
    // callers ignore it).
    virtual int Slot04();                                                   // 4
    virtual int Slot07() = 0;                                               // 7

    // sub_653A10 (work in eax; vf01): the seconds left until Data4 of the job's record
    // (CTimedJob::GetRemainSeconds with time(NULL), taken before the record is read).
    int GetRemainSeconds();

public:
    WORD    m_awOpcode[4];  // +14
};

C_ASSERT(FIELD_OFFSET(CUsedObjectLimit, m_awOpcode) == 0x14);
C_ASSERT(sizeof(CUsedObjectLimit) == 0x1C);

// CUsedItemLimit (vftable 0xB05164, 8 slots, 0x1C bytes; ctor 0x653FA0 chunk 81): the opcodes
// 0x3159 / 0x315B / 0x315A / 0x3161.
class CUsedItemLimit : public CUsedObjectLimit
{
public:
    CUsedItemLimit();                                                       // 0x653FA0 (chunk 81)
    virtual ~CUsedItemLimit();                                              // 0  0x654010 (chunk 81)
    virtual int Slot07();                                                   // 7  0x654080 (chunk 81)
};

C_ASSERT(sizeof(CUsedItemLimit) == 0x1C);

// CUsedQuestLimit (vftable 0xB05188, 8 slots, 0x1C bytes; ctor 0x6543D0 chunk 87; the ctor
// sets m_dw0C to 0).
class CUsedQuestLimit : public CUsedObjectLimit
{
public:
    CUsedQuestLimit();                                                      // 0x6543D0 (chunk 87)
    virtual ~CUsedQuestLimit();                                             // 0  0x654430 (chunk 87)
    virtual int Slot07();                                                   // 7  0x6544A0 (chunk 87)
};

C_ASSERT(sizeof(CUsedQuestLimit) == 0x1C);

// CBuffItem (vftable 0xB051AC, 7 slots, 0x14 bytes; ctor 0x6544B0 chunk 67): the base's
// constructor, then the vftable.
class CBuffItem : public CCompositeItemWork
{
public:
    CBuffItem();                                                            // 0x6544B0 (chunk 67)
    virtual ~CBuffItem();                                                   // 0  0x654510 (chunk 67)
    virtual int Slot01();                                                   // 1  0x654580 (chunk 67)
    virtual void AddValue(float fValue);                                    // 2  0x654630 (chunk 67)
    virtual void Reset();                                                   // 3  0x654780 (chunk 67)
    virtual int Slot04();                                                   // 4  0x654710 (chunk 67)
};

C_ASSERT(sizeof(CBuffItem) == 0x14);
