#pragma once

#include <winsock2.h>
#include <windows.h>

class IGObj;

// QSP_ALL_POTION_2.h: the .obj of the quest QSP_ALL_POTION_2 (0x88CBF0 .. 0x88E670). The class
// CQSP_ALL_POTION_2 (vftable 0xB2DACC) comes with a later chunk; its first function is a free
// helper the other potion quests call too.

// sub_88CBF0 (count in eax, player in esi, code name pushed): nCount items of the code name are
// to be deleted from the stacks of the player in turn. TRUE for a count of 0 or less; FALSE
// when the player has no such item.
// BUG(GS-2456): the result of DelItem_EXT is written to the address of the function's own
// return address (lea of the wrong stack slot) and the WORD that is checked stays 0: the first
// deletion asserts and returns FALSE, with the return address overwritten.
BOOL QSP_DeleteItemCount(int nCount, IGObj* pObj, const char* pszCodeName);
