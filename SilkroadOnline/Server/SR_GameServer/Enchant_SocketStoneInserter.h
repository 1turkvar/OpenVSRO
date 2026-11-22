#pragma once

#include <winsock2.h>
#include <windows.h>

// GObjPC_MakeStuff.cpp: the enchant requests of a player and the make-stuff steps of the
// player's tick (CGObjPC::vf415). A request checks the items with a temporary enchant object
// and stores them in the make-stuff block (CGObjPC +0x2210: +01 the kind, +02 active, +06,
// +0A the steps, +0E the steps done, +00 the socket); the tick then creates the enchant again
// and runs it.

class CGItem;
class CGObjPC;
class CMsg;

// The make-stuff kinds (PC_MAKESTUFF_STATE::by01, the kind byte of the requests).
enum
{
    MAKESTUFF_KIND_REINFORCE        = 3,    // CEnchant_Reinforce
    MAKESTUFF_KIND_MAGIC_STONE      = 4,    // CEnchant_EnchantMagicStone
    MAKESTUFF_KIND_ATTR_STONE       = 5,    // CEnchant_EnchantAttrStone
    MAKESTUFF_KIND_AVATAR           = 7,    // CEnchant_EnchantAvatarItem
    MAKESTUFF_KIND_UPPER_REINFORCE  = 8,    // CEnchant_UpperReinforce
    MAKESTUFF_KIND_SOCKET_INSERT    = 9,    // CEnchant_SocketStoneInserter
    // The socket request uses 8 for the socket maker and 10 for the socket stone eraser.
    MAKESTUFF_KIND_SOCKET_MAKE      = 8,
    MAKESTUFF_KIND_SOCKET_ERASE     = 10,
};

// sub_506740 (__stdcall; CGObjPC::vf415): runs the stored request (kinds 3 .. 8); answers
// 0xB150 / 0xB151 / 0x34A8.
void GObjPC_ExecuteMakeStuff(CGObjPC* pPC);
// sub_5076A0 (__stdcall; CGObjPC::vf415): runs the stored socket stone insertion (kind 9);
// answers 0xB16A.
void GObjPC_ExecuteSocketInsert(CGObjPC* pPC);

// sub_506E20 (player in ecx): the 0x7150 request (answer 0xB150): byte 2 starts a request of
// the kind that follows, anything else cancels a running one.
void GObjPC_OnReinforceReq(CGObjPC* pPC, CMsg* pMsg);
// sub_506EE0 (player in ecx): the 0x7151 request (answer 0xB151), the same way.
void GObjPC_OnStoneEnchantReq(CGObjPC* pPC, CMsg* pMsg);
// sub_506FA0 (player in ecx): the 0x716A socket request: 1 cancels, 2 an insertion, 3 / 4 a
// new socket or an erased stone (by the kind byte).
void GObjPC_OnSocketReq(CGObjPC* pPC, CMsg* pMsg);
// sub_507910 (player in ecx): the 0x34A8 avatar enchant request (kind 7).
void GObjPC_OnAvatarEnchantReq(CGObjPC* pPC, CMsg* pMsg);
// sub_5079C0 (player in ecx): the 0x34AA request: an NPC blesses an avatar item.
void GObjPC_OnBlessAvatarItemReq(CGObjPC* pPC, CMsg* pMsg);

// sub_5070C0 (__stdcall): a new socket (kind 8) or an erased socket stone (kind 10), run at
// once.
void GObjPC_SocketMakeOrErase(CGObjPC* pPC, BYTE byKind, CMsg* pMsg);
// sub_507420 (packet in ebx; player, kind pushed): stores a socket stone insertion (kind 9).
void GObjPC_PrepareSocketInsert(CGObjPC* pPC, BYTE byKind, CMsg* pMsg);
// sub_507CF0 (__stdcall): stores a make-stuff request of the kind (the item count, then the
// inventory slots).
void GObjPC_PrepareMakeStuff(CGObjPC* pPC, BYTE byKind, CMsg* pMsg);
// sub_507FE0 (item in esi): the target of an enchantment is an equipment but no job equipment;
// a devil spirit only with Params[1] 1.
WORD MakeStuff_CheckTarget(CGItem* pItem);
