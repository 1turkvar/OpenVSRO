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
// CGameWorld_Siege (vftable 0xB00FDC, 62 slots, 0x90 bytes; ctor 0x600C60): the world of a
// fortress war. Layer 1 is the battlefield; the fortress (slot 59) owns the structures and the
// guilds of the war (CSiegeFortress::GetGuildMap88).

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
    // sub_600D20 (scalar deleting CGameWorld_Siege::vf00 0x600D00): only the base destructor.
    virtual ~CGameWorld_Siege();

    // CGameWorld_Siege::vf10 (0x600DB0): the kinds 0 .. 5 go to slots 11, 12, 55 .. 58 (the
    // world ID asserted first); another kind is asserted (eax: the assert's).
    virtual int Slot10(const WORD* pwWorldID, WORD wKind, DWORD a3, DWORD a4);      // 10
    // CGameWorld_Siege::vf28 (0x600C50): 11.0.
    virtual float Slot28();                                                         // 28
    // CGameWorld_Siege::vf32 (0x6019F0): the FortressID of the fortress (record asserted), 0
    // without a fortress.
    virtual int Slot32();                                                           // 32
    // CGameWorld_Siege::vf36 (0x601700): the owner guild returns to a structure point of mode 2
    // of its world, an alliance guild to one of mode 1, another guild of the war to its own
    // structure (CSiegeFortress::GetStructTeleportPos); else, and for a player without a guild,
    // the fortress point (GetDefaultReturnPoint). FALSE (asserted; "Failed to
    // GetTeleportFortressGatePos" logged when no point is found) without the fortress.
    virtual BOOL GetReturnPoint(CGObjPC* pPC, WORD* pwWorld, WORD* pwRegion,
                                Vector3* pPos);                                     // 36
    // CGameWorld_Siege::vf37 (0x601860): the structure info (0x385F, WriteStructInfo) to every
    // player of layer 1 (one CAgentMsg); nothing without the fortress, layer 1 or an object in
    // it. eax: the release's result (else 0 / the layer count).
    virtual int Slot37();                                                           // 37
    // CGameWorld_Siege::vf38 (0x6019A0): the structure info to the player (dwPC: CGObjPC*;
    // asserted without the fortress).
    virtual void Slot38(DWORD dwPC);                                                // 38
    // CGameWorld_Siege::vf39 / vf40 (0x601A10 / 0x601B10): the players of layer 1 whose guild
    // is (39) / the objects of layer 1 minus the players whose guild is (40) in the war
    // (GetGuildMap88). 0 (asserted) without layer 1 or the fortress.
    virtual int Slot39();                                                           // 39
    virtual int Slot40();                                                           // 40
    // CGameWorld_Siege::vf41 / vf42 (0x601C20 / 0x601C40): the DWORDs +0x84 / +0x88.
    virtual int Slot41();                                                           // 41
    virtual int Slot42();                                                           // 42
    // CGameWorld_Siege::vf43 (0x601690): the gate point of the fortress (its m_dw78 in the
    // teleport map +0xB8 of the reference data). 0 (asserted) without the fortress or point.
    virtual int GetFortressGatePos(WORD* pwWorld, WORD* pwRegion, Vector3* pPos);   // 43
    // CGameWorld_Siege::vf44 (0x601C50): slot 45 is 0.
    virtual int Slot44();                                                           // 44

    // Slots 55 .. 58 (the kinds 2 .. 5 of slot 10): 55 / 56 / 58 call slot 61 with 0 / 2 / 1;
    // 57 sets the DWORD +0x8C to 180 and timer 5 and sends 0x385F {10, FortressID} to layer 1
    // (slot 25).
    virtual int Slot55(const WORD* pwWorldID, DWORD a2, DWORD a3);                  // 55
    virtual int Slot56(const WORD* pwWorldID, DWORD a2, DWORD a3);                  // 56
    virtual int Slot57(const WORD* pwWorldID, DWORD a2, DWORD a3);                  // 57
    virtual int Slot58(const WORD* pwWorldID, DWORD a2, DWORD a3);                  // 58
    // CGameWorld_Siege::vf59 (0x600C30) / vf60 (0x600C40): the fortress of the world (+0x7C);
    // slot 59 returns it.
    virtual CSiegeFortress* SetFortress(CSiegeFortress* pFortress);                 // 59
    virtual CSiegeFortress* GetFortress();                                          // 60
    // CGameWorld_Siege::vf61 (0x601100): kind 0 sets timer 1, kind 1 timer 3 and starts the
    // siege (StartSiege), kind 2 timer 2; another kind is asserted. Always 1.
    virtual int Slot61(DWORD dwKind);                                               // 61

    // GetTickCount_wrap_7 (0x600D70; world in esi; sub_5F5B60 after slot 59): every timer
    // cleared, then the first one set to now; eax the tick.
    DWORD ResetTimers();
    // CGameWorld_Siege::SetField_0x88 (0x601C30, world in eax, value in ecx) / SetField_0x8C
    // (0x601C70): eax: this.
    CGameWorld_Siege* SetDword88(DWORD dwValue);
    CGameWorld_Siege* SetDword8C(DWORD dwValue);
    // sub_601400 (__stdcall world; slot 61 kind 1): the DWORD +0x84 0, +0x88 300; every guild
    // of the war gets the fortress guild info in world 1 / layer 1 (CGameWorldMgr::
    // SendFortressGuildInfo); the players of layer 1 not in the war get the fortress info, the
    // others are moved to a structure point of mode 1 (slot 222 with mode 2). 1; 0 (asserted)
    // without layer 1 or the fortress.
    int StartSiege();
    // sub_601C90 (world in edi): a structure point of mode 1 of the fortress (Slot32) into the
    // outputs; 1, 0 without one.
    int GetDefaultReturnPoint(WORD* pwWorld, WORD* pwRegion, Vector3* pPos);

public:
    // +4C timers: 0 ResetTimers, 1 slot 61 kind 0, 2 kind 2, 3 kind 1, 5 slot 57.
    SIEGE_WORLD_TIMER       m_aTimer[6];        // +4C
    CSiegeFortress*         m_pFortress;        // +7C slot 59
    DWORD                   m_dw80;             // +80
    DWORD                   m_dw84;             // +84 (1) slot 41, 0 by StartSiege
    DWORD                   m_dw88;             // +88 slot 42, SetDword88
    DWORD                   m_dw8C;             // +8C slot 45, SetDword8C
};

C_ASSERT(FIELD_OFFSET(CGameWorld_Siege, m_aTimer) == 0x4C);

C_ASSERT(FIELD_OFFSET(CGameWorld_Siege, m_pFortress) == 0x7C);

C_ASSERT(sizeof(CGameWorld_Siege) == 0x90);
