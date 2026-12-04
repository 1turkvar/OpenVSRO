#include "Landscape/MapEngine/SMapDungeon.h"
#include "Landscape/MapEngine/SWorld.h"         // g_World: m_mapObjExtInfo (objext.ifo)
#include "Landscape/MapEngine/SModelNameEntry.h"
#include "client/CGlobalObj.h"                  // g_GlobalObj: the resource manager
#include "client/ResourceMgr.h"
#include "client/CDungeonObj.h"                 // IDungeonObj / CRTDunBlock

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
    worldBox.vMin = D3DXVECTOR3(kBoundsHuge, kBoundsHuge, kBoundsHuge);
    worldBox.vMax = D3DXVECTOR3(-kBoundsHuge, -kBoundsHuge, -kBoundsHuge);
}

// 0xA38E40
void SMapDungeon::ClearLinks()
{
    pDungeonObj = NULL;
    pBlock = NULL;
}

// 0xA39240
BOOL SMapDungeon::EnsureResource(WORD wRegion)
{
    if ( pDungeonObj )
        return FALSE;
    void* pAcquired = NULL;
    g_GlobalObj.GetResourceManager()->AcquireDungeonObject(&pName->strName, 0, &pAcquired);
    pDungeonObj = static_cast<IDungeonObj*>(pAcquired);

    DWORD dwKey = record.wObjectId | ((DWORD)wRegion << 16);
    SWorld::ObjExtInfoMap::iterator it = g_World.m_mapObjExtInfo.find(dwKey);
    if ( it == g_World.m_mapObjExtInfo.end() )
        return FALSE;
    pBlock = pDungeonObj->FindBlockByName(it->second.strBlockName);
    if ( !pBlock )
        return FALSE;
    pBlock->vtbl->Prepare(pBlock);
    fade.SetRadiusFromBounds(pBlock->vtbl->GetBounds(pBlock));
    return TRUE;
}
