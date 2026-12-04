#include "Landscape/MapEngine/SMapDungeon.h"

namespace
{
    // The empty-box sentinels of the constructor (9.9999997e37).
    const float kBoundsHuge = 1e38f;
}

// 0xA390D0
SMapDungeon::SMapDungeon()
{
    vMin = D3DXVECTOR3(kBoundsHuge, kBoundsHuge, kBoundsHuge);
    vMax = D3DXVECTOR3(-kBoundsHuge, -kBoundsHuge, -kBoundsHuge);
    vWorldMin = D3DXVECTOR3(kBoundsHuge, kBoundsHuge, kBoundsHuge);
    vWorldMax = D3DXVECTOR3(-kBoundsHuge, -kBoundsHuge, -kBoundsHuge);
}

// 0xA38E40
void SMapDungeon::ClearLinks()
{
    pDungeonObj = NULL;
    pBlock = NULL;
}
