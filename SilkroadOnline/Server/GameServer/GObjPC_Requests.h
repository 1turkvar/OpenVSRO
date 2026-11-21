#pragma once

#include <winsock2.h>
#include <windows.h>

// GObjPC_Requests.cpp: NPC and COS requests of a player (part 41). The request handlers are
// reached through the player's message table (g_apfnPCMsgHandler, GObjPC_Msg.cpp).

class CGObjPC;
class CharData;
class CMsg;

// sub_511570 (player in ecx): the gacha request of an NPC (answer 0xB118 on an error).
void GObjPC_OnGachaReq(CGObjPC* pPC, CMsg* pMsg);
// sub_5115E0 (player in ecx): interaction 18 of an NPC (answer 0xB119 on an error).
void GObjPC_OnInteraction18Req(CGObjPC* pPC, CMsg* pMsg);
// sub_5119B0 (player in ecx): mounting / dismounting a COS (answer 0xB0CB on an error).
void GObjPC_OnMountReq(CGObjPC* pPC, CMsg* pMsg);
// sub_511DE0 (player in ecx): a command for the player's COS of the ID.
WORD GObjPC_OnCOSCommandReq(CGObjPC* pPC, CMsg* pMsg);
// NoOp_4 (0x511EF0; player in ecx, data in edi; CGItemCOSSummoner::vf304): the pet data goes to
// the COS manager (CGObjPC_COSManager::AddPetData).
BOOL GObjPC_AddPetData(CGObjPC* pPC, CharData* pData);
