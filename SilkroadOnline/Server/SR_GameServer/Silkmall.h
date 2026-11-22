#pragma once

#include <windows.h>
#include <map>
#include <vector>

#include "SR_GameServer/GameSingleton.h"
class CSilkmallChild;
class CSilkmallItem;

class CSilkmall;

// 0xD6A8FC: the CSilkmall object (set and cleared by it only; no other code reads it).
extern CSilkmall* g_pSilkmallObject;

// CSilkmall (RTTI CSilkmall / CSingletonT<CSilkmall>, vftable 0xAE0B64 with the deleting
// destructor only): a static object (0xCC41C0, dynamic initializer sub_42FEC0, destroyed at
// exit) whose map no code of the binary fills or reads. The element type of the inner vectors is
// not known (4-byte placeholder). The game's silkmall object with the item factory (0xD6A9E4,
// g_pSilkmall of GameExtern.h, slot 1) is another class.
class CSilkmall : public CGameSingletonT<CSilkmall, &g_pSilkmallObject>
{
public:
    typedef std::vector<std::vector<DWORD> > EntryVector;
    typedef std::map<DWORD, EntryVector> EntryMap;

    // inlined in sub_42FEC0: the singleton step, then the map (sub_430020).
    CSilkmall();
    // sub_42FFB0 (deleting destructor vf00 0x42FF40): the map, then the singleton pointer.
    virtual ~CSilkmall();                                                   // 0

public:
    EntryMap    m_mapEntry;     // +04

public:
    // Former free functions (R4b, CSilkmall placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    void Build();                                           // 0x411B30
    CSilkmallItem* AddItem(const BYTE* pRef);               // 0x411BC0
    CSilkmallChild* FindChild(WORD wGroupID, BYTE byIndex); // 0x523740
};

C_ASSERT(sizeof(CSilkmall) == 0x10);

// 0xCC41C0
extern CSilkmall g_Silkmall;

// ---------------------------------------------------------------------------------------------
// The shops of the game's item mall (g_pSilkmall 0xD6A9E4, GameExtern.h; the shop class comes
// with a later chunk)

// sub_619AF0 (shop in eax; sub_619C10 = Silkmall_FindShopByNPC): slot 1 of the shop's object
// +0x30 (the RefObjID of the shop's NPC), 0 without an object.
DWORD SilkmallShop_GetNPCRefObjID(void* pShop);
