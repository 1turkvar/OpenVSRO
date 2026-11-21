#pragma once

#include <winsock2.h>
#include <windows.h>

// GObjPC_Place.cpp: CGObjPC slots 235, 299 and 312. GObjPC_OffsetItemDurability (the body of
// slot 312) is declared in GItemExpendable.h.

class CInstancePC;

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjPC_Place.cpp calls

// GS38: sub_4F9850 (record in esi, position in edi): PosX / PosY / PosZ of the record (dirty
// group 5).
void PCRecord_SetPos(CInstancePC* pRecord, const float* pPos);
// GS63: sub_59F0E0 (skill block pushed): the skills follow the changed equipment.
void SkillBlock_Sub59F0E0(void* pBlock);
