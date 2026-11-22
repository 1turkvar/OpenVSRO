#include "GameServer/CollectionBook.h"

// Obj::ZeroFirstDword
DWORD* CollectionBookValue_Init(DWORD* pValue)
{
    *pValue = 0;
    return pValue;
}

// 0x69ED80
void sThemeData::SetSlot(DWORD dwSlot)
{
    DWORD dwBit = dwSlot - 1;
    m_vecSlotBits.at(dwBit >> 5) |= 1 << (dwBit & 0x1F);
}
