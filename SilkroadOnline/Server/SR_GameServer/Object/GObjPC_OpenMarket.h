#pragma once

#include <winsock2.h>
#include <windows.h>

class CGObjPC;
class CMsg;

// GObjPC_OpenMarket.cpp (part 43): the open market search of a player (state byte 6 of the
// state block is 9 while it runs). GObjPC_EndOpenMarketSearch (sub_51B5D0) is declared in
// GObjPCProvidedA.h.

// sub_51B580 (player in eax; the NPC talk kind 35, GObjPC_NPCTalk.cpp): 0x7016 while
// GObjPC_4F0A00 (kind 1) refuses; else the motion 4 ends, slot 426 runs and the search starts
// (state 9); 1.
WORD GObjPC_StartOpenMarketSearch(CGObjPC* pPC);
// sub_51B610 (__thiscall player): the search ends (0xB507 {1}).
void GObjPC_OnOpenMarketSearchEndReq(CGObjPC* pPC, CMsg* pMsg);
