#pragma once

#include <winsock2.h>
#include <windows.h>

class CGObjPC;
class CMsg;

// GObjPC_Trade.cpp (part 42): the trade requests of a player (__thiscall on the player, request
// pushed; the player's message table).

// sub_515490 (error in ax; sub_515820, sub_5158F0, sub_526910, sub_526A50, sub_526E20): the
// result of a trade step ends the trade (2, 3, 5, 0x1811, 0x181B, 0x181C, 0x181F, 0x1820,
// 0x1823, 0x1825, 0x1841).
BOOL GObjPC_IsTradeCloseError(WORD wError);
// sub_5154E0: a trade with the target player (closer than 320; a running trade with another
// player is cancelled first; 0xB081).
void GObjPC_OnTradeReq(CGObjPC* pPC, CMsg* pMsg);
// sub_515820 / sub_5158F0: the confirm (0xB082) and the exchange (0xB083) of the trade.
void GObjPC_OnTradeConfirmReq(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnTradeExchangeReq(CGObjPC* pPC, CMsg* pMsg);
// sub_5159C0 (also sub_5154E0 with a message of its own): the trade is cancelled (0x182C;
// 0xB084).
void GObjPC_OnTradeCancelReq(CGObjPC* pPC, CMsg* pMsg);
