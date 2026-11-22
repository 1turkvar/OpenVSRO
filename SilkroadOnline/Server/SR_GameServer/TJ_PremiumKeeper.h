#pragma once
#include <winsock2.h>
#include <windows.h>
#include <list>
#include <set>
#include <string>
#include <vector>
#include "SR_GameServer/UsedItemLimit.h"

// ---------------------------------------------------------------------------------------------
// CTJ_PremiumKeeper (vftable 0xB04FBC, 16 slots, 0x24 bytes; ctor 0x650260): the premium
// service ticket of a player (the service set entry of CGObjPC::OnServiceEntryReq). Only the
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

    // sub_653560 (job in esi, value in al; sub_51A840 CGObjPC::OnServiceEntryReq): the player's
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
