#pragma once
#include <winsock2.h>
#include <windows.h>
#include <map>
#include <utility>
#include <vector>
#include "SR_GameServer/ServiceCondition.h"

class CGObjPC;

// SCNothing (vftable 0xB02A50): no condition.
class SCNothing : public SCBase
{
public:
    // Slot 0 is the shared "return 1" (ReturnConst_1_4, 0x677A00).
    virtual BOOL IsValid(const SC_CONDITION_HEAD* /*pCond*/) { return TRUE; } // 0
    // SCNothing::vf01 (0x61BA30): 2 (mov ax, 2; the upper bits of eax are not set).
    virtual WORD Check(const SC_CONDITION_HEAD* pCond, CGObjPC** ppPC);     // 1
};
