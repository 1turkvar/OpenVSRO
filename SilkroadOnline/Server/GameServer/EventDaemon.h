#pragma once

#include <winsock2.h>
#include <windows.h>

// EventDaemon.h: the leaf functions of the game server's event daemons (CGEventDaemon, a game
// object linked in CClassLink<CGEventDaemon> 0xC826E0 .., pooled at 0xD15588) and of their
// actions (CEventDaemon_Action and the CEDA_* actions). The classes come with later chunks.

class CGEventDaemon;

// CEventDaemon_Action (vftable 0xB02290, 5 slots; scalar deleting destructor 0x60EA80): the
// base of the actions of an event daemon (CEDA_MessageShower, CEDA_ObjSpawner) with two DWORDs.
class CEventDaemon_Action
{
public:
    virtual ~CEventDaemon_Action();                                         // 0 (0x60EA80)
    // CEventDaemon_Action::vf01 (0x60EC30): stores both values; TRUE.
    virtual BOOL Init(DWORD dwParam1, DWORD dwParam2);                      // 1
    // CEventDaemon_Action::vf02 (0x60EA70): clears both values; FALSE.
    virtual BOOL Reset();                                                   // 2
    // Slots 3 and 4 are pure here (CEDA_MessageShower::vf03 0x60EC90 / vf04 0x60EC60); their
    // signatures come with the derived actions.
    virtual int vf03() = 0;                                                 // 3
    virtual int vf04() = 0;                                                 // 4

public:
    DWORD   m_dwParam1;     // +04
    DWORD   m_dwParam2;     // +08
};

// sub_611FD0 (daemon in eax; sub_6121A0 = EventDaemon_FindByName): the first entry of the
// vector<DWORD> +0x164 of the daemon (first +0x168), 0 when it is empty.
DWORD GEventDaemon_GetFirst164(CGEventDaemon* pDaemon);
