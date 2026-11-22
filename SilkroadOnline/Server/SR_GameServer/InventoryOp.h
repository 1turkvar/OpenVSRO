#pragma once

#include <windows.h>

#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GStorageOP.h"

class CGItem;
class CGObjPC;
class CGStorage;
struct STORAGE_UPDATE;

// InventoryOp.cpp: the inventory operations of a storage update that lie before GParamKeeper.cpp
// (0x4B2450 .. 0x4B2AB0): moving inside a storage, a free slot for an item, the pick up and the
// drop of an item. The results are the error codes of the storage packets (1: done).

// The inventory of a player (CGObjPC +0x1C10); its first 13 slots are the equipment when the
// storage type is 0.
inline CGStorage* GObjPC_GetInventoryStorage(CGObjPC* pPC)
{
    return (CGStorage*)((BYTE*)pPC + 0x1C10);
}

// sub_4B2450 (update in edi, storage pushed; sub_523860, sub_523EC0, sub_5248A0, sub_526F20):
// moves the count of the update from slot +3 to slot +4: a move into an empty slot, a split, a
// merge into a stack of the same item or a swap (+1 the kind: 0 move, 1 merge, 2 split, 3
// swap).
WORD InventoryOp_MoveItem(STORAGE_UPDATE* pUpdate, CGStorage* pStorage);
// sub_4B26C0 (__fastcall; CGObjPC::vf139, sub_508950): the inventory slot of a stack of the
// item with the code name that takes nCount more, 0xFF when there is none.
BYTE GObjPC_FindStackSlotByCodeName(const char* pszCodeName, CGObjPC* pPC, int nCount);
// sub_4B2890 (player in eax, item pushed): the inventory slot for the item: a stack it merges
// into completely, else the first empty slot; 0xFF when there is none.
BYTE GObjPC_FindSlotForItem(CGObjPC* pPC, CGItem* pItem);
// sub_4B29A0 (item in edi; player, update pushed; CGObjCOS_Pet::vf386, sub_526090): the item
// goes into the inventory (gold to the price block, slot 0xFE).
WORD InventoryOp_PickItem(CGItem* pItem, CGObjPC* pPC, STORAGE_UPDATE* pUpdate);
// sub_4B2AB0 (__stdcall; sub_5264E0): the item of slot +3 drops to the player's place.
WORD InventoryOp_DropItem(CGObjPC* pPC, STORAGE_UPDATE* pUpdate);

// ---------------------------------------------------------------------------------------------
// sub_4B80F0 .. sub_4B8670 (the CGStorage calls into the operations, GS28): GStorageOP.h.

// Provided by the CGItemExpendable part: slot 325 (+0x514) of the stack item (CGItem has 325
// slots; GItem.h).
int GItem_Slot325(CGItem* pItem);
