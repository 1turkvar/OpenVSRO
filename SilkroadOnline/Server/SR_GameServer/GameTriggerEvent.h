#pragma once
#include <winsock2.h>
#include <windows.h>
#include "SR_GameServer/GameTriggerCommon.h"

// CGameTriggerEvent (vftable 0xB07E24, 6 slots; 0x44 bytes: the leaf events keep their pool's
// in-use byte at +0x44): the events of a game trigger. The constructor (CGameTriggerEvent::ctor)
// and the other slots come with later chunks.

class CGameEventArg;

class CGameTrigger;

struct RefTriggerEvent;

class CGameTriggerEvent : public CGameTriggerCommon
{
public:
    CGameTriggerEvent();
    // 0x67D3D0
    virtual ~CGameTriggerEvent();                                           // 0
    // 0x699A10
    virtual void Clear();                                                   // 1
    // Slot 3: the event of the type happened (CGameTrigger::FireEvents; the argument is
    // rewound first).
    virtual int OnEvent(const DWORD* pdwType, CGameEventArg* pArg) = 0;     // 3
    // Slot 4: the release to the pool of the leaf class.
    virtual void Release() = 0;                                             // 4
    // Slot 5 (0x699DD0): the set-up from the reference row; 1 on success.
    virtual int Init(const RefTriggerEvent* pRef, CGameTrigger* pTrigger);  // 5

    // sub_699BC0 (trigger in ebx, row in edi; CGameTrigger::LoadEvents): the leaf event of the
    // row's _RefTriggerCommon (TID1 1; TID2 / TID3 pick the class) from its pool, set up by
    // slot 5. NULL (asserted) for a NULL row or trigger, a missing common row or an unknown
    // type; NULL (not asserted) when slot 5 fails.
    static CGameTriggerEvent* Create(const RefTriggerEvent* pRef, CGameTrigger* pTrigger);
    // sub_67E530 (event in eax, map pushed; CGameTrigger::LoadEvents): the event goes into the
    // map under its type (m_dw3C). 1; 0 for a NULL event.
    static int Register(CGameTriggerEvent* pEvent, GameTriggerEventMap* pMap);

public:
    DWORD           m_dw40;         // +40
};

C_ASSERT(sizeof(CGameTriggerEvent) == 0x44);
