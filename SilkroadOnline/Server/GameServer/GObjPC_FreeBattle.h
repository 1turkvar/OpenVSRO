#pragma once

#include <winsock2.h>
#include <windows.h>

class CGObjPC;
class CMsg;

// sub_51B7B0 (__thiscall player, request pushed; GObjPC_FreeBattle.cpp, part 43): {team 0 .. 5}:
// the player joins the free battle team (0x3041 {GameID, 2, 1, 10} to the region while the
// state 0x13 job runs) or leaves it with team 0 while the job runs. A refusal is 0xB516 with
// 0x8006 (join), 0x8008 (leave), 0x800A (state) or 0x8007 (a job suit is worn).
void GObjPC_OnFreeBattleTeamReq(CGObjPC* pPC, CMsg* pMsg);
