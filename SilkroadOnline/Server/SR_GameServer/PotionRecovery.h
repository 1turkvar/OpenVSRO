#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>

class CGObjChar;

// PotionRecovery.cpp: the HP / MP a player gets back over time from potions (a member of
// CGObjPC: vf212 Init, vf214 Clear, vf415 Tick; sub_4EF450 Add). List 0 is HP, list 1 MP; an
// entry gives nAmount per tick for nTicks ticks.

struct POTION_RECOVERY
{
    int     nAmount;        // +0
    int     nTicks;         // +4

    // sub_49A0C0 (entry in esi): a fifth of the total (asserted positive) for 4 ticks,
    // clamped to 1 .. 1000000.
    explicit POTION_RECOVERY(int nTotal);
};

class CPotionRecovery
{
public:
    typedef std::list<POTION_RECOVERY> RecoveryList;

    // sub_49A4A0 (recovery in esi): Clear, then the owner.
    void Init(CGObjChar* pOwner);
    // sub_49A4C0 (recovery in eax): empties both lists.
    void Clear();
    // sub_49A510 (__stdcall): one tick of the first entry of each list (the entry is dropped
    // after its last tick); the owner gets the amounts back (flags 0x20) when either is
    // positive.
    void Tick();
    // sub_49A5B0 (__stdcall). bOverTime: a fifth of each amount is given at once and queued
    // for 4 more ticks (HP when HP plus the queue does not exceed the maximum, MP only when it
    // stays below). Otherwise the amounts are given at once and the queued entries that would
    // overflow the maximum are dropped (the whole list when the amount alone overflows).
    void Add(BOOL bOverTime, int nHP, int nMP);

private:
    // j_STL_list_Xinvarg_21 (index in ecx, recovery in edx): what the list still gives.
    int GetQueued(int nIndex);

public:
    RecoveryList    m_list[2];          // +00 HP, +0C MP
    CGObjChar*      m_pOwner;           // +18
};

C_ASSERT(sizeof(CPotionRecovery) == 0x1C);
