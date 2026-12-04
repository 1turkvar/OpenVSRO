#include "Landscape/MapEngine/SBlockCache.h"
#include "Landscape/MapEngine/SWorld.h"         // g_World: the SLOD pool
#include "client/CGlobalObj.h"                  // g_GlobalObj (0x01112FB0): the resource manager

namespace
{
    // The empty-box sentinels of the constructors (9.9999997e37).
    const float kBoundsHuge = 1e38f;
}

// 0xA344C0 (CInstPool's first construction of the item)
SBlockCache::SBlockCache()
{
    for ( int nLayer = 0; nLayer < kLayerCount; ++nLayer )
        apLayer[nLayer] = NULL;
    vLocalMin = D3DXVECTOR3(kBoundsHuge, kBoundsHuge, kBoundsHuge);
    vLocalMax = D3DXVECTOR3(-kBoundsHuge, -kBoundsHuge, -kBoundsHuge);
    vWorldMin = D3DXVECTOR3(kBoundsHuge, kBoundsHuge, kBoundsHuge);
    vWorldMax = D3DXVECTOR3(-kBoundsHuge, -kBoundsHuge, -kBoundsHuge);
}

// 0xA033D0
void SBlockCache::ResetForPool(int bAcquire)
{
    if ( bAcquire )
    {
        pVertexBuffer = NULL;
        byLayer = 0;
        byA24 = 0;
        for ( int nLayer = 0; nLayer < kLayerCount; ++nLayer )
            apLayer[nLayer] = NULL;
        for ( int i = 0; i < 4; ++i )
            abLayerState[i] = 0;
        return;
    }

    for ( int nLayer = 0; nLayer < kLayerCount; ++nLayer )
    {
        SLOD* pLayer = apLayer[nLayer];
        if ( !pLayer )
            continue;
        // BUG(CL-1065): the original reads the layer's index buffer after the pool took the layer back
        // (freed memory once the pool's last layer goes); the rewrite reads it first.
        void* pIndexBuffer = pLayer->pIndexBuffer;
        g_World.m_lodObjectPool.Delete(pLayer);
        if ( pIndexBuffer )
            g_GlobalObj.GetResourceManager()->DestroyStaticIndexBuffer(pIndexBuffer);
        apLayer[nLayer] = NULL;
    }
}
