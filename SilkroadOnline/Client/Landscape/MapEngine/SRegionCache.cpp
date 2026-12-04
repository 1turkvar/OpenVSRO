#include "Landscape/MapEngine/SRegionCache.h"

// 0xA35470 (the constructor 0xA35F80 is the members' own: the texture, the hash map, the 36 cells)
void SRegionCache::ResetForPool(int bAcquire)
{
    if ( !bAcquire )
        return;
    byState = 0;
    for ( int nCell = 0; nCell < kCellCount; ++nCell )
    {
        aCell[nCell].vecDungeons.clear();
        aCell[nCell].vecObjects.clear();
        aCell[nCell].vecNearObjects.clear();
    }
}
