#include "GameServer/BattleArena.h"

// sub_662150
void* BattleArenaEntry_Set58(void* pEntry, DWORD dwValue)
{
    *(DWORD*)((BYTE*)pEntry + 0x58) = dwValue;
    return pEntry;
}
