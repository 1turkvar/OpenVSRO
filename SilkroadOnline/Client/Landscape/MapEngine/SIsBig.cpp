#include "Landscape/MapEngine/SIsBig.h"

namespace
{
    // The empty-box sentinels of the constructor (9.9999997e37).
    const float kBoundsHuge = 1e38f;
}

// 0xA39170 (CInstPool's first construction of the item)
SIsBig::SIsBig()
{
    vLocalMin = D3DXVECTOR3(kBoundsHuge, kBoundsHuge, kBoundsHuge);
    vLocalMax = D3DXVECTOR3(-kBoundsHuge, -kBoundsHuge, -kBoundsHuge);
    vWorldMin = D3DXVECTOR3(kBoundsHuge, kBoundsHuge, kBoundsHuge);
    vWorldMax = D3DXVECTOR3(-kBoundsHuge, -kBoundsHuge, -kBoundsHuge);
    dw33 = 1;
    dwPlacementKey = 0;
}

// 0xA38D20
void SIsBig::ResetForPool(int bAcquire)
{
    if ( !bAcquire )
        return;
    pResource = NULL;
    fFade = 0.0f;
    byFadeState = 0;
    pName = NULL;
    dwPlacementKey = 0;
}
