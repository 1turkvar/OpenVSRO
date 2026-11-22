#include "SR_GameServer/RgnProxyTerrain.h"

#include "SR_GameServer/GObj.h"

BS_IMPLEMENT_RUNTIME_CLASS(CRgnProxyTerrain, NULL, NULL, &CRegion::classCRegion)

// ---------------------------------------------------------------------------------------------
// CRgnProxyTerrain

CRgnProxyTerrain::CRgnProxyTerrain(WORD wServerIndex)
    : CRegion(wServerIndex)
{
    m_dw0C = 0;
    m_nType = 1;
}

BOOL CRgnProxyTerrain::CanEnter(CGObj* pObj, CRegion* pOldRegion)
{
    BOOL bResult = CRegion::CanEnter(pObj, pOldRegion);
    if (!bResult)
        return bResult;
    return pObj->CanEnterProxyTerrain() != 0;
}
