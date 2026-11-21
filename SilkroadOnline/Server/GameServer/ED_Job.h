#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>
#include <vector>

class CMsg;

// The jobs of the event daemon (part 44): a GM registers a named job (GM command 21, 0x7010)
// whose actions spawn objects (EDA_SpawnGObj) or show texts (EDA_ShowMsg). The stream of a job
// starts with the version 100; each action is preceded by its type BYTE.

// The position of an action (sub_5229A0 reads it, sub_5226B0 writes it).
struct ED_POS
{
    WORD    wRegion;        // +00
    float   x;              // +04
    float   y;              // +08
    float   z;              // +0C
};

C_ASSERT(sizeof(ED_POS) == 0x10);

enum
{
    ED_ACTION_SPAWN_GOBJ    = 0,
    ED_ACTION_SHOW_MSG      = 1,
};

// The common part of the actions (no vtable of its own in the binary, no virtual destructor:
// ED_Job frees its actions through this type).
class ED_Action
{
public:
    // slot 0: the action into the message; FALSE on failure.
    virtual BOOL Write(CMsg* pMsg) = 0;                                     // 0
    // slot 1: the action from the message; FALSE on failure.
    virtual BOOL Read(CMsg* pMsg) = 0;                                      // 1

public:
    int     m_nType;        // +04 ED_ACTION_*, set by ED_Job::Read
};

C_ASSERT(FIELD_OFFSET(ED_Action, m_nType) == 4);

// EDA_SpawnGObj (vftable 0xAF719C, 0x288 bytes; the constructor is inlined in ED_Job::Read).
class EDA_SpawnGObj : public ED_Action
{
public:
    enum { MAX_REF_OBJ = 140 };

    EDA_SpawnGObj() : m_by26C(0), m_dw270(0), m_by274(0) {}

    // EDA_SpawnGObj::vf00 (0x5224B0)
    virtual BOOL Write(CMsg* pMsg);                                         // 0
    // EDA_SpawnGObj::vf01 (0x522700)
    virtual BOOL Read(CMsg* pMsg);                                          // 1

public:
    ED_POS  m_Pos;                      // +008
    BYTE    m_byKind;                   // +018 0 or 1
    BYTE    m_by19;                     // +019
    DWORD   m_dwMode;                   // +01C kind 0: 0 or 1
    BYTE    m_by20;                     // +020 kind 0, mode 0
    BYTE    m_byCount;                  // +024 mode 1: the number of m_adwRefObj; mode 0: a value
    BYTE    m_by25;                     // +025 mode 0
    DWORD   m_adwRefObj[MAX_REF_OBJ];   // +028 mode 1
    BYTE    m_byPosMode;                // +258 0: m_Pos2 follows
    ED_POS  m_Pos2;                     // +25C
    BYTE    m_by26C;                    // +26C
    WORD    m_w26E;                     // +26E
    DWORD   m_dw270;                    // +270 read as DWORD, written as BYTE
    BYTE    m_by274;                    // +274
    DWORD   m_dw278;                    // +278
    DWORD   m_dw27C;                    // +27C kind 1
    BYTE    m_by280;                    // +280 kind 1
    WORD    m_w282;                     // +282 kind 1
    BYTE    m_by284;                    // +284 kind 1
};

C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_Pos) == 0x08);
C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_byKind) == 0x18);
C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_dwMode) == 0x1C);
C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_byCount) == 0x24);
C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_adwRefObj) == 0x28);
C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_byPosMode) == 0x258);
C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_Pos2) == 0x25C);
C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_dw270) == 0x270);
C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_dw27C) == 0x27C);
C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_by284) == 0x284);
C_ASSERT(sizeof(EDA_SpawnGObj) == 0x288);

// EDA_ShowMsg (vftable 0xAF7190, 0x1C bytes).
class EDA_ShowMsg : public ED_Action
{
public:
    enum { MAX_TEXT = 10 };

    // EDA_ShowMsg::ctor (0x522A10)
    EDA_ShowMsg();

    // EDA_ShowMsg::vf00 (0x522A60)
    virtual BOOL Write(CMsg* pMsg);                                         // 0
    // EDA_ShowMsg::vf01 (0x522BF0)
    virtual BOOL Read(CMsg* pMsg);                                          // 1

public:
    BYTE                        m_by08;     // +08
    std::vector<std::string>    m_vecText;  // +0C
};

C_ASSERT(FIELD_OFFSET(EDA_ShowMsg, m_by08) == 0x08);
C_ASSERT(FIELD_OFFSET(EDA_ShowMsg, m_vecText) == 0x0C);
C_ASSERT(sizeof(EDA_ShowMsg) == 0x1C);

// ED_Job (vftable 0xAF71A8, 0x40 bytes).
class ED_Job
{
public:
    // sub_5235D0
    ED_Job();
    // ED_Job::dtor (0x521B10; sub_520330 is the deleting form)
    ~ED_Job();

    // ED_Job::vf00 (0x521BB0): the version, the job and its actions.
    virtual BOOL Write(CMsg* pMsg, DWORD dwVersion);                        // 0
    // ED_Job::vf01 (0x521D60): FALSE (the rest of the message skipped) unless the version is
    // 100 and every action reads.
    virtual BOOL Read(CMsg* pMsg);                                          // 1

    // sub_523530 (job in eax): the name is emptied and the actions are freed.
    void Clear();

public:
    std::string                 m_strName;  // +04
    BYTE                        m_by20;     // +20
    DWORD                       m_dw24;     // +24
    DWORD                       m_dw28;     // +28
    DWORD                       m_dw2C;     // +2C
    std::vector<ED_Action*>     m_vecAction; // +30
};

C_ASSERT(FIELD_OFFSET(ED_Job, m_strName) == 0x04);
C_ASSERT(FIELD_OFFSET(ED_Job, m_by20) == 0x20);
C_ASSERT(FIELD_OFFSET(ED_Job, m_dw2C) == 0x2C);
C_ASSERT(FIELD_OFFSET(ED_Job, m_vecAction) == 0x30);
C_ASSERT(sizeof(ED_Job) == 0x40);
