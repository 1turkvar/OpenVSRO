#pragma once

#include <winsock2.h>
#include <windows.h>

// Manager_D6A9B4.h: the leaf functions of the manager 0xD6A9B4 (g_pManager_D6A9B4,
// GetSingleton_D6A9B4; the special spawn table of the AI nests and the monsters with a fixed
// skill damage). The class comes with a later chunk.
//
// The layout these functions use: +0x00 std::vector of entries (first +0x04, last +0x08); an
// entry has the RefObjID at +0x10.

class CManager_D6A9B4;

// sub_6159E0 (manager in ecx, RefObjID in edx; sub_55EA90 AI::CAIHive::SpawnNests, sub_582750,
// sub_5830B0, sub_58E5F0): an entry of the vector has the RefObjID.
BOOL Manager_D6A9B4_HasRefObj(CManager_D6A9B4* pMgr, DWORD dwRefObjID);
// The name SkillAction.h gives the same function.
int Manager_D6A9B4_Sub6159E0(CManager_D6A9B4* pMgr, DWORD dwRefObjID);
