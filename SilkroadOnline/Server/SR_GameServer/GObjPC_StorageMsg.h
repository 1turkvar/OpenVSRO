#pragma once

#include <winsock2.h>
#include <windows.h>

class CMsg;
struct STORAGE_UPDATE;

// GObjPC_StorageMsg.cpp: the storage operation in a message (the mirror of
// Msg_ReadStorageUpdate, GObjPC.h).

// sub_4F76E0 (message in eax; update, mode pushed; CGObjPC::vf386, sub_4DF6B0, sub_4E6980,
// sub_4E9480, sub_4EC340): the operation byte, the gold amount clamped into the price block
// (0x0A / 0x18: 100000000, else 1000000000), then the fields of the operation. nMode 1 writes
// the answer form of some operations (the moved stacks, the slot lists), any other value the
// request form. An unknown operation is asserted.
void Msg_WriteStorageUpdate(CMsg* pMsg, STORAGE_UPDATE* pUpdate, int nMode);
