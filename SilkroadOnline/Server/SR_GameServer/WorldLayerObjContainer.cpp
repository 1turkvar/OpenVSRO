#include "SR_GameServer/WorldLayerObjContainer.h"

// ---------------------------------------------------------------------------------------------
// CWorldLayerObjContainer

CWorldLayerObjContainer::~CWorldLayerObjContainer()
{
    m_vecLayer.clear();
}

WORLD_LAYER_OBJS* CWorldLayerObjContainer::GetLayer(WORD wLayerID)
{
    if (!wLayerID)
        return &m_Layer0;
    if (wLayerID > m_vecLayer.size())
        BSAssertFail();
    return &m_vecLayer[wLayerID - 1];
}

void CWorldLayerObjContainer::GetPCs(WORD wLayerID, LayerPCMap::iterator* pItFirst,
                                     DWORD* pdwCount)
{
    LayerPCMap& map = GetLayer(wLayerID)->mapPC;
    *pdwCount = (DWORD)map.size();
    *pItFirst = map.begin();
}

void CWorldLayerObjContainer::GetObjs(WORD wLayerID, LayerObjMap::iterator* pItFirst,
                                      DWORD* pdwCount)
{
    LayerObjMap& map = GetLayer(wLayerID)->mapObj;
    *pdwCount = (DWORD)map.size();
    *pItFirst = map.begin();
}
