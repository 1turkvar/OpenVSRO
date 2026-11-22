#pragma once
#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>
#include <vector>
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GameWorld.h"

class CSiegeFortress;

// ---------------------------------------------------------------------------------------------
// CGameWorld_Siege (vftable 0xB00FDC, 62 slots, 0x90 bytes; ctor 0x600C60)

// One timer of the siege world: set, and the tick it was set at.
struct SIEGE_WORLD_TIMER
{
    BYTE    bSet;           // +0
    DWORD   dwTick;         // +4
};

class CGameWorld_Siege : public CGameWorld
{
public:
    // CGameWorld_Siege::ctor (0x600C60)
    CGameWorld_Siege();
    // sub_600D20 (scalar deleting CGameWorld_Siege::vf00 0x600D00)
    virtual ~CGameWorld_Siege();

    // Slots 55 .. 58 (the kinds 2 .. 5 of slot 10).
    virtual int Slot55(const WORD* pwWorldID, DWORD a2, DWORD a3);                  // 55
    virtual int Slot56(const WORD* pwWorldID, DWORD a2, DWORD a3);                  // 56
    virtual int Slot57(const WORD* pwWorldID, DWORD a2, DWORD a3);                  // 57
    virtual int Slot58(const WORD* pwWorldID, DWORD a2, DWORD a3);                  // 58
    // CGameWorld_Siege::vf59 (0x600C30) / vf60 (0x600C40): the fortress of the world (+0x7C).
    virtual void SetFortress(CSiegeFortress* pFortress);                            // 59
    virtual CSiegeFortress* GetFortress();                                          // 60
    virtual int Slot61(DWORD a1);                                                   // 61

    // GetTickCount_wrap_7 (0x600D70; world in esi; sub_5F5B60 after slot 59): every timer
    // cleared, then the first one set to now; eax the tick.
    DWORD ResetTimers();

public:
    SIEGE_WORLD_TIMER       m_aTimer[6];        // +4C
    CSiegeFortress*         m_pFortress;        // +7C slot 59
    DWORD                   m_dw80;             // +80
    DWORD                   m_dw84;             // +84 (1)
    DWORD                   m_dw88;             // +88
    DWORD                   m_dw8C;             // +8C slot 45
};

C_ASSERT(FIELD_OFFSET(CGameWorld_Siege, m_aTimer) == 0x4C);

C_ASSERT(FIELD_OFFSET(CGameWorld_Siege, m_pFortress) == 0x7C);

C_ASSERT(sizeof(CGameWorld_Siege) == 0x90);
