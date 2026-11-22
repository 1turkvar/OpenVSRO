#include "SR_GameServer/DisplayEffect.h"

#include "ServerCommon/PoolObject.h"

CChunkAllocatorST<sDisplayEffect> sDisplayEffect::s_Pool(NULL, 0, 500, "sDisplayEffect");

void sDisplayEffect::Release()
{
    PoolObject_Release(this, "sDisplayEffect");
}

sDisplayEffect* DisplayEffect_New()
{
    return PoolObject_Alloc<sDisplayEffect>();
}

void DisplayEffect_Delete(sDisplayEffect** ppEffect)
{
    PoolObject_FreePtr(*ppEffect);
}
