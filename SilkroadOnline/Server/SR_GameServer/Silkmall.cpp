#include "SR_GameServer/Silkmall.h"

CSilkmall* g_pSilkmallObject = NULL;

CSilkmall g_Silkmall;

CSilkmall::CSilkmall()
{
}

CSilkmall::~CSilkmall()
{
}

// sub_619AF0
DWORD SilkmallShop_GetNPCRefObjID(void* pShop)
{
    void** pObj = *(void***)((BYTE*)pShop + 0x30);
    if (!pObj)
        return 0;
    typedef DWORD (__thiscall* PFN_SLOT1)(void*);
    return ((PFN_SLOT1)(*(void***)pObj)[1])(pObj);
}
