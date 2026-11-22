// The COS summon slots of CGObjPC (329, 330) and their wrappers of GItemCOSSummoner.h.

#include "BSLib/BSDebug.h"
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/AsyncQuery.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/InstanceCOS.h"
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GItemCOSSummoner.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPC_COS.h"

namespace
{

// The results of the summon slots.
const WORD COS_ERROR_SUMMON_FAILED  = 0x1811;
const WORD COS_ERROR_BUSY           = 0x1878;
const WORD COS_ERROR_NOT_ALIVE      = 0x1889;
const WORD COS_ERROR_RIDING         = 0x1896;
const WORD COS_ERROR_TOO_FAR        = 0x1897;

// The distance within which a stored COS is taken back.
const double COS_STORE_DISTANCE     = 100.0;                // dbl_B45AF0

} // namespace

// CGObjPC::vf329 (0x4E8F20): a new COS of the reference object (dwArg1) for the item (dwArg2,
// asserted to be an item; 2) by an AQ_COSManipulator of kind 0; *(WORD*)dwArg3 gets 1 or
// 0x1811.
int CGObjPC::vf329(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3)
{
    CGItem* pItem = (CGItem*)dwArg2;
    WORD* pwResult = (WORD*)dwArg3;
    if (!pItem->IsItem())
    {
        BSAssertFail();
        *pwResult = 2;
        return 0;
    }
    AQ_COSManipulator* pJob = AQ_COSManipulator::Alloc();               // sub_440040
    if (!pJob->Init((DWORD_PTR)pItem, 0, this, (DWORD_PTR)dwArg1))
    {
        pJob->ReturnToPool();
        *pwResult = COS_ERROR_SUMMON_FAILED;
        return 0;
    }
    if (!GameDBJob_Post(pJob, 1))
    {
        *pwResult = COS_ERROR_SUMMON_FAILED;
        return 0;
    }
    *pwResult = 1;
    return 1;
}

// CGObjPC::vf330 (0x4E8FC0): the COS of the character data (dwArg1; its record +0x20 the COS
// ID) for the item (dwArg2): not while the state byte 0x0D is set (0x1878) or the player is not
// alive (0x1889); an unknown COS is loaded (1). A known one is stored again unless the player
// rides and it can be ridden (0x1896) or it is not within 100 in a near region (0x1897); 1, or 2
// when it cannot be stored.
int CGObjPC::vf330(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3)
{
    CharData* pData = (CharData*)dwArg1;
    WORD* pwResult = (WORD*)dwArg3;
    if (m_pLifeState[0x0D])
    {
        *pwResult = COS_ERROR_BUSY;
        return 0;
    }
    if (GetLifeState() != 1)
    {
        *pwResult = COS_ERROR_NOT_ALIVE;
        return 0;
    }
    DWORD dwCOSID = *(DWORD*)((BYTE*)pData->m_pRecord + 0x20);
    CGObjPC_COSManager* pMgr = &m_COSManager;
    BYTE* pEntry = (BYTE*)pMgr->FindDataByCOSID(dwCOSID);
    if (!pEntry)
    {
        pMgr->PostLoadJob(dwCOSID, dwArg2);
        *pwResult = 1;
        return 1;
    }
    CGObj* pCOS = *(CGObj**)(pEntry + 0x0C);
    if (m_pLifeState[0x0E] == 1 && pCOS->CanBeVehicle() == 1)
    {
        *pwResult = COS_ERROR_RIDING;
        return 0;
    }
    const BYTE* pCOSPlace = (const BYTE*)&pCOS->m_WorldContext.m_dw08;
    const WORD* pCOSRegion = (const WORD*)(pCOSPlace + 0x08);
    const WORD* pRegion = &m_WorldContext.m_wRegionID;
    if (!Region_IsNear(pRegion, pCOSRegion))
    {
        *pwResult = COS_ERROR_TOO_FAR;
        return 0;
    }
    float afOffset[3];
    Region_GetOffsetXZ(afOffset, &m_WorldContext.m_fX, (const float*)(pCOSPlace + 0x0C), pRegion,
                       pCOSRegion);
    if (!(Vec3_Length(afOffset) < COS_STORE_DISTANCE))
    {
        *pwResult = COS_ERROR_TOO_FAR;
        return 0;
    }
    int nResult = pMgr->StoreCOS((COSData*)pEntry);
    if (nResult)
    {
        *pwResult = 1;
        return 1;
    }
    *pwResult = 2;
    return nResult;
}

// The slot calls GItemCOSSummoner.cpp uses.
BOOL GObjPC_SummonNewCOS(CGObjPC* pPC, const RefObjCommon* pRefCOS, CGItem* pItem,
                         WORD* pwResult)
{
    return pPC->vf329((DWORD)pRefCOS, (DWORD)pItem, (DWORD)pwResult);
}

void GObjPC_SummonCOS(CGObjPC* pPC, CharData* pData, CGItem* pItem, WORD* pwResult)
{
    pPC->vf330((DWORD)pData, (DWORD)pItem, (DWORD)pwResult);
}
