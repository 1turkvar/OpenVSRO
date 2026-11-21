#pragma once

#include <winsock2.h>
#include <windows.h>

// GObjPC_Death.cpp: CGObjPC slot 311 and the death penalties (0x4E6820 .. 0x4E6EC0).

class CGObjChar;
class CGObjPC;
class CMsg;
struct STORAGE_UPDATE;

// ---------------------------------------------------------------------------------------------
// Defined in GObjPC_Death.cpp

// sub_4E6EC0 (player in eax, killer in esi)
void GObjPC_ApplyDeathPenalty(CGObjPC* pPC, CGObjChar* pKiller);
// sub_4E6820 (player in eax, killer pushed)
void GObjPC_TrijobDeathPenalty(CGObjPC* pPC, CGObjChar* pKiller);
// sub_4E6930 (player in eax)
int GObjPC_GetDeathDropChance(CGObjPC* pPC);
// sub_4E6980 (killer in ecx, player pushed)
void GObjPC_DeathPenalty(CGObjChar* pKiller, CGObjPC* pPC);
// sub_4E6D60 (killer in eax, player in ebx)
void GObjPC_SiegeDeathPenalty(CGObjChar* pKiller, CGObjPC* pPC);

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjPC_Death.cpp calls

// GS34: sub_4E2830 (player in edi, amount pushed): the trijob experience offset (a gain scaled by
// the rate +0x2280).
void GObjPC_OffsetTrijobExp(CGObjPC* pPC, int nAmount);
// GS38: sub_4F76E0 (message in eax; update, 0 pushed): the storage update as a request message
// (the mirror of Msg_ReadStorageUpdate).
void Msg_WriteStorageUpdate(CMsg* pMsg, STORAGE_UPDATE* pUpdate, int nZero);
