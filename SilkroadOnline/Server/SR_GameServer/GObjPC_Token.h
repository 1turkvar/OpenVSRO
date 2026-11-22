#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>

#include "SR_GameServer/LogBuilder.h"          // GOBJPC_TOKEN, GObjPCTokenMap

class CGObjPC;
struct STORAGE_UPDATE;

// GObjPC_Token.cpp: the token items of a player (CGObjPC::m_mapToken, +0x22A4): per kind the
// inventory stacks of the token item (6 .. 9 ITEM_ETC_SD_TOKEN_01 .. 04, 10 ITEM_ETC_ARENA_COIN)
// that the token shops are paid with.

// sub_4F1A30 (__stdcall; sub_4F1EE0, sub_617360): the stacks of the kind; with bRefresh 1 the
// inventory (from slot 13) is searched first and a non-empty result replaces the entry (an empty
// one leaves it). NULL without an entry. Another kind is asserted (no item name then).
std::vector<GOBJPC_TOKEN>* __stdcall GObjPC_GetTokens(CGObjPC* pPC, int nKind, int bRefresh);
// sub_4F1DA0 (player in ecx; CGObjPC::vf214, sub_4E73D0, sub_4E9110, sub_4E9480, sub_617360,
// sub_617950, sub_618FE0): the token map emptied.
void GObjPC_ReleaseTokens(CGObjPC* pPC);
// sub_4F1EE0 (player in ecx, update in edx, kind pushed; sub_618930): the price of the kind
// (the value nKind of the price block of the update) is taken from the stacks of the kind in
// their order; one sub-update 0x0F per stack used goes into the update.
void GObjPC_PayWithTokens(CGObjPC* pPC, STORAGE_UPDATE* pUpdate, int nKind);
