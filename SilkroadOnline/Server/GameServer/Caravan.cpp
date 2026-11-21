#include "GameServer/Caravan.h"

// sub_60BC00
Caravan* Caravan_Alloc()
{
    Caravan* pCaravan = g_CaravanPool.Alloc();
    pCaravan->m_bInUse = 1;
    return pCaravan;
}
