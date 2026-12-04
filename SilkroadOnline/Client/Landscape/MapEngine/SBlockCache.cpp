#include "Landscape/MapEngine/SBlockCache.h"
#include "Landscape/MapEngine/SWorld.h"         // g_World: the SLOD pool
#include "Landscape/MapEngine/SRegionCell.h"
#include "Landscape/MapEngine/SMapDungeon.h"
#include "Landscape/MapEngine/SIsBig.h"
#include "client/CGlobalObj.h"                  // g_GlobalObj (0x01112FB0): the resource manager
#include "client/CCompoundObj.h"
#include "client/CDungeonObj.h"                 // CRTDunBlock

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
        byPrevLayer = 0;
        for ( int nLayer = 0; nLayer < kLayerCount; ++nLayer )
            apLayer[nLayer] = NULL;
        for ( int i = 0; i < 4; ++i )
            abEdgeLayer[i] = 0;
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

// 0xA34200
void SBlockCache::PrepareDungeons()
{
    if ( pCell->byPrepared & SRegionCell::PREPARED_DUNGEONS )
        return;
    pCell->byPrepared |= SRegionCell::PREPARED_DUNGEONS;
    int nCount = (WORD)pCell->vecDungeons.size();   // the count is cut to 16 bits (as in the original)
    for ( int i = 0; i < nCount; ++i )
    {
        if ( pCell->vecDungeons[i]->EnsureResource(wRegionId) )
            pCell->vecDungeons[i]->record.wState = 0xFFFF;
    }
    UpdateObjectBounds(SRegionCell::PREPARED_DUNGEONS);
}

// 0xA34140
void SBlockCache::PrepareObjects()
{
    if ( pCell->byPrepared & SRegionCell::PREPARED_OBJECTS )
        return;
    pCell->byPrepared |= SRegionCell::PREPARED_OBJECTS;
    int nCount = (WORD)pCell->vecObjects.size();
    for ( int i = 0; i < nCount; ++i )
    {
        SIsBig* pObject = pCell->vecObjects[i];
        if ( !pObject->EnsureMapObjectResource() )
            continue;
        DWORD dwKey = pObject->dwPlacementKey;
        if ( dwKey && dwKey != (DWORD)-1 && g_World.m_pfnBindControl )
            g_World.m_pfnBindControl(0, dwKey, &pObject->pResource);
        pObject->record.wState = 0xFFFF;
        pObject->PlayAnimation(SIsBig::s_strDefaultAnimation, 0);
    }
    UpdateObjectBounds(SRegionCell::PREPARED_OBJECTS);
}

// 0xA342B0
void SBlockCache::PrepareNearObjects()
{
    if ( pCell->byPrepared & SRegionCell::PREPARED_NEAR_OBJECTS )
        return;
    pCell->byPrepared |= SRegionCell::PREPARED_NEAR_OBJECTS;
    int nCount = (WORD)pCell->vecNearObjects.size();
    for ( int i = 0; i < nCount; ++i )
    {
        SIsBig* pObject = pCell->vecNearObjects[i];
        if ( pObject->EnsureMapObjectResource() )
        {
            pObject->record.wState = 0xFFFF;
            pObject->PlayAnimation(SIsBig::s_strDefaultAnimation, 0);
        }
    }
    UpdateObjectBounds(SRegionCell::PREPARED_NEAR_OBJECTS);
}

// 0xA33670
void SBlockCache::UpdateObjectBounds(BYTE byMask)
{
    if ( byMask & SRegionCell::PREPARED_DUNGEONS )
    {
        int nCount = (WORD)pCell->vecDungeons.size();
        for ( int i = 0; i < nCount; ++i )
        {
            SMapDungeon* pDungeon = pCell->vecDungeons[i];
            pDungeon->record.ComputeRelativePosition(&pDungeon->vWorldPosition, pDungeon->record.wRegionId);
            pDungeon->worldBox.vMin = pDungeon->vWorldPosition + pDungeon->vMin;
            pDungeon->worldBox.vMax = pDungeon->vMax + pDungeon->vWorldPosition;
            pDungeon->worldBox.ComputeCorners();
            if ( pDungeon->pBlock )
            {
                // Vector3 (the nav mesh's xyz) has the layout of D3DXVECTOR3.
                pDungeon->pBlock->vtbl->SetPosition(pDungeon->pBlock,
                                                    reinterpret_cast<const Vector3*>(&pDungeon->vWorldPosition));
            }
        }
    }
    if ( byMask & SRegionCell::PREPARED_OBJECTS )
    {
        int nCount = (WORD)pCell->vecObjects.size();
        for ( int i = 0; i < nCount; ++i )
            pCell->vecObjects[i]->UpdateWorldBounds();
    }
    if ( byMask & SRegionCell::PREPARED_NEAR_OBJECTS )
    {
        int nCount = (WORD)pCell->vecNearObjects.size();
        for ( int i = 0; i < nCount; ++i )
            pCell->vecNearObjects[i]->UpdateWorldBounds();
    }
}
