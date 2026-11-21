#pragma once

#include <winsock2.h>
#include <windows.h>

// CollectionBook.h: leaf helpers of the player's collection book (the theme / item code of
// sub_69E030 "Can't find RefCollectionBook_Theme ID : %u"). The rest comes with later chunks.

// Obj::ZeroFirstDword (0x69DFB0, object in eax; sub_69E030): the 4-byte value object handed to
// sub_69F290 is set to 0. Returns the object.
DWORD* CollectionBookValue_Init(DWORD* pValue);
