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
struct ED_Action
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
