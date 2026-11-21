#pragma once

#include <winsock2.h>
#include <windows.h>

// BattleArena.h: leaf functions of the battle arena (CBattleArenaManager 0xD6A9FC and the
// BATTLE_ARENA_EVENT_HANDLERS). The classes come with later chunks.

// sub_662150 (entry in eax, value in ecx; sub_668DE0 "Battle Arena Begin Play %d!!"): the DWORD
// +0x58 of the arena entry is set (sub_668DE0 passes the entry of sub_6675C0 without a NULL
// check and tests the returned pointer afterwards). Returns the entry.
void* BattleArenaEntry_Set58(void* pEntry, DWORD dwValue);
