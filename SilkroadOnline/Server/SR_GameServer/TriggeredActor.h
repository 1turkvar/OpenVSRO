#pragma once

#include <winsock2.h>
#include <windows.h>

#include <string>

// TriggeredActor.h: leaf functions of the triggered actors of a game world layer
// (CTriggeredActor and its CTriggerData / CTriggerDataPrototype, CTriggeredMsgSender,
// CTriggeredPortalSpawner, CTriggeredWaveSpawner). The classes come with later chunks.
//
// The layout these functions use: CTriggeredActor +0x40 / +0x44 / +0x48 / +0x94 / +0x98 DWORDs,
// +0x4C std::vector, +0x70 std::deque<DWORD> (the queued entries); the trigger data has a
// std::map<std::string, std::string> at +4 (its parameters).

class CTriggeredActor;

// sub_640D30 (actor in eax; sub_640A40): the DWORDs +0x40 .. +0x48, +0x94 and +0x98 are
// cleared and the vector +0x4C is emptied. The caller ignores eax (the erase's result).
void TriggeredActor_Reset(CTriggeredActor* pActor);
// sub_641160 (CTriggeredActor::dtor, sub_63F300): the first entry of the deque +0x70, taken out
// of it; 0 when the deque is empty.
DWORD TriggeredActor_PopQueued(CTriggeredActor* pActor);

// sub_641F40 (key in eax, trigger data in ecx; sub_641E90, sub_6421A0, sub_642D20): the value of
// the parameter strKey (map +4), NULL without one.
std::string* TriggerData_FindValue(const std::string& strKey, void* pData);
