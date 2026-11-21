#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>
#include <vector>

class CGObjPC;
class CMsg;

// GObjPC_Messenger.cpp (part 42): the messenger requests of a player (__thiscall on the player,
// request pushed; the player's message table).

// sub_517F90 / sub_5180B0: 0xB302 (a name) / 0xB304 (a DWORD).
void GObjPC_OnMessengerReqB302(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnMessengerReqB304(CGObjPC* pPC, CMsg* pMsg);
// sub_518120: two names through the name check (the first refused: 2, the second: 0x6410;
// 0xB309).
void GObjPC_OnMessengerReqB309(CGObjPC* pPC, CMsg* pMsg);
// sub_518330: a mail to the members of the guild (kind 1: the listed names that are members,
// guild level 3; kind 2: every listed name, guild level 4); a name or text the check refuses
// ends the request without an answer (0xB30C).
void GObjPC_OnGuildMailReq(CGObjPC* pPC, CMsg* pMsg);
// sub_518780 / sub_5187D0: 0xB308 / 0xB30A (a BYTE).
void GObjPC_OnMessengerReqB308(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnMessengerReqB30A(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// Provided by GS72 (the messenger manager 0xD6A998; the callers assert it, it is not passed).
// Each is the only callee of its request handler.

// sub_5D7620 (player in ecx, name in ebx)
WORD MessengerMgr_Sub5D7620(CGObjPC* pPC, const std::string* pName);
// sub_5D77D0 (player in eax, value in esi)
WORD MessengerMgr_Sub5D77D0(CGObjPC* pPC, DWORD dwValue);
// sub_5D7890 (player in ecx, the first name in edx, the second in eax)
WORD MessengerMgr_Sub5D7890(CGObjPC* pPC, const std::string* pName1, const std::string* pName2);
// sub_5D7900 (names in eax; player, text pushed): the guild mail.
WORD MessengerMgr_SendGuildMail(std::vector<std::string>* pNames, CGObjPC* pPC,
                                const std::string* pText);
// sub_5D79C0 / sub_5D7A90 (player, BYTE pushed)
WORD MessengerMgr_Sub5D79C0(CGObjPC* pPC, BYTE byValue);
WORD MessengerMgr_Sub5D7A90(CGObjPC* pPC, BYTE byValue);
