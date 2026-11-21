#pragma once

#include <winsock2.h>
#include <windows.h>

// BasicQuest.h: leaf helpers of the quest objects of the quest scripts (CBasicQuest, vftable
// CQuestAType 0xB2A914, 103 slots; the quests of the vector 0xD67510). Their callers are the
// script bindings of sub_8706B0 (LuaSetStartCodition, LuaSetMissionData, ...). The class comes
// with a later chunk; the helpers reach its members and slots by offset until then.

class CBasicQuest;

// The 4-byte value +0x570 (WORD value, WORD set flag).
struct BASIC_QUEST_570
{
    WORD    wValue;         // +0
    WORD    wSet;           // +2
};

// Obj::SetField_0x56C (quest in eax, value pushed; sub_86A710): BYTE +0x56C. Returns the quest.
CBasicQuest* BasicQuest_Set56C(CBasicQuest* pQuest, BYTE byValue);
// Obj::SetField_0x484 (quest in eax, value in ecx; sub_86A600): DWORD +0x484. Returns the quest.
CBasicQuest* BasicQuest_Set484(CBasicQuest* pQuest, DWORD dwValue);
// Obj::GetField_0x48C (quest in eax; sub_86FEB0): DWORD +0x48C.
DWORD BasicQuest_Get48C(CBasicQuest* pQuest);
// sub_9286E0 (value in edi, quest in esi; sub_8703A0): slot 57 with the value, then the pair
// (BYTE +0x495, value) is inserted into the std::map<BYTE, DWORD> +0x3FC (an existing key keeps
// its value). eax is the address of a local pair (not usable).
void BasicQuest_Sub9286E0(DWORD dwValue, CBasicQuest* pQuest);
// sub_928720 (quest in ecx, value in edx; sub_86D2E0): slot 93 (value, 1); its result.
int BasicQuest_CallSlot93(CBasicQuest* pQuest, DWORD dwValue);
// sub_928730 (out in eax, quest in ecx; sub_86D3A0, sub_86F9B0, sub_86FAB0): a copy of +0x570.
// Returns pOut.
BASIC_QUEST_570* BasicQuest_Get570(BASIC_QUEST_570* pOut, CBasicQuest* pQuest);
// sub_928740 (quest in eax, value in cx; sub_86A710): +0x570 = value, +0x572 = 1. Returns the
// quest.
CBasicQuest* BasicQuest_Set570(CBasicQuest* pQuest, WORD wValue);
// sub_928760 (quest in ecx, first in edx, second pushed; sub_86DEB0, sub_86E120): slot 70
// (second, first); its result.
int BasicQuest_CallSlot70(CBasicQuest* pQuest, DWORD dwFirst, DWORD dwSecond);
// sub_928780 (quest in ecx, value in edx; sub_86E060): slot 59 (value); its result.
int BasicQuest_CallSlot59(CBasicQuest* pQuest, DWORD dwValue);
// sub_928790 (quest in ecx, value in edx; sub_86E120): slot 63 (value, 0); its result.
int BasicQuest_CallSlot63(CBasicQuest* pQuest, DWORD dwValue);
// Obj::GetField_0x308 / Obj::GetField_0x300 (quest in eax; sub_86E120): DWORD +0x308 / +0x300.
DWORD BasicQuest_Get308(CBasicQuest* pQuest);
DWORD BasicQuest_Get300(CBasicQuest* pQuest);
