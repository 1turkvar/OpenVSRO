#pragma once

#include <winsock2.h>
#include <windows.h>

// ServiceCondition.h: the condition objects SCNothing, SCUserLevelLimit and SCGuildLevelLimit
// (vftables 0xB02A50 / 0xB02A5C / 0xB02A68, two __stdcall slots each, no destructor slot). The
// base class has no RTTI name; SCBase stands for it. SCUserLevelLimit / SCGuildLevelLimit come
// with a later chunk.

class SCBase
{
public:
    // Slot 0: the condition's own parameters are valid.
    virtual BOOL __stdcall IsValid() = 0;                                   // 0
    // Slot 1: the check of the argument; a WORD result (2 for SCNothing).
    virtual WORD __stdcall Check(void* pArg) = 0;                           // 1
};

// SCNothing (vftable 0xB02A50): no condition.
class SCNothing : public SCBase
{
public:
    // Slot 0 is the shared "return 1" (ReturnConst_1_4, 0x677A00).
    virtual BOOL __stdcall IsValid() { return TRUE; }                       // 0
    // SCNothing::vf01 (0x61BA30): 2 (mov ax, 2; the upper bits of eax are not set).
    virtual WORD __stdcall Check(void* pArg);                               // 1
};
