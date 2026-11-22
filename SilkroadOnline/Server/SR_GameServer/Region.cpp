#include "SR_GameServer/Region.h"

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"         // g_pBSNet
#include "ServerCommon/ShardDB.h"               // g_pShardDB
#include "SR_GameServer/Game.h"                    // CGame::RemoveObject
#include "SR_GameServer/GameExtern.h"              // DBTable_CreateBoundHelper, CGObjFactory::CreateNPC
#include "SR_GameServer/GObjRelationMgr.h"
#include "SR_GameServer/GameServerExtern.h"        // g_pGame
#include "SR_GameServer/GObjChar.h"                // DBTable_ReleaseRecord
#include "SR_GameServer/WorldLayerObjContainer.h"
#include "SR_GameServer/AINavDataManager.h"

#include "SR_GameServer/MsgBlockTerrain.h"
#include <algorithm>
#include <new>
#include "SR_GameServer/AgentMsg.h"
#include "SR_GameServer/FleaMarket.h"              // CGObjPC::GetClientContext
#include "EngineCommon/EngineMath.h"                // Vec3_Normalize
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPCProvidedB.h"         // g_PCDataBuffer
#include "SR_GameServer/MapFind.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/RgnTerrain.h"

void Plane_FromPoints(Plane* pPlane, const Vector3* p1, const Vector3* p2, const Vector3* p3)
{
    float e1x = p3->x - p1->x;
    float e1y = p3->y - p1->y;
    float e1z = p3->z - p1->z;
    float e2x = p2->x - p1->x;
    float e2y = p2->y - p1->y;
    float e2z = p2->z - p1->z;
    Vector3 n;
    n.x = e1z * e2y - e2z * e1y;
    n.y = e2z * e1x - e1z * e2x;
    n.z = e1y * e2x - e1x * e2y;
    Vec3_Normalize(&n);
    pPlane->a = n.x;
    pPlane->b = n.y;
    pPlane->c = n.z;
    pPlane->d = -(n.z * p1->z + n.y * p1->y + n.x * p1->x);
}

BS_IMPLEMENT_RUNTIME_CLASS(CRegion, NULL, NULL, NULL)

// ---------------------------------------------------------------------------------------------
// CRegion

CRegion::CRegion(WORD wRegionID)
    : m_wTime(0)
{
    m_nType = -1;
    m_wRegionID = wRegionID;
    m_pRef = NULL;
    m_dw0C = 0;
    m_dw14 = 0;
}

BOOL CRegion::Initialize(const void* pRef, DWORD /*dwLayerCount*/)
{
    m_pRef = pRef;
    return TRUE;
}

BOOL CRegion::CanEnter(CGObj* /*pObj*/, CRegion* /*pOldRegion*/)
{
    return m_dw0C != 0;
}

int CRegion::Activate(const WORD* pwWorldLayer)
{
    if (!m_pRef)
        BSAssertFail();
    LinkNeighbours(pwWorldLayer);
    BuildBlocks();
    // The original returns what slot 16 leaves in eax (no defined value; 0 here).
    return 0;
}

DWORD CRegion::CollectBlocks(const DWORD* /*pdwWorldLayer*/, const GOBJ_PLACE* /*pPlace*/,
                             float /*fRadius*/, MsgBlockVector* /*pOut*/)
{
    // An empty function: eax stays what the caller loaded (0 here).
    return 0;
}

LONG CRegion::SetTime(const WORD* pwTime)
{
    m_wTime = *pwTime;
    CMsg* pMsg = GameMsg_Alloc(0x3809);
    pMsg->WriteBytes(&m_wTime, 2);
    SendToLayer(0xFFFF, pMsg);
    pMsg->SkipRemaining();
    return g_pBSNet->ReleaseMsg(pMsg);
}

BOOL CRegion::CreateNPCs(WORD /*wWorldLayer*/)
{
    return FALSE;
}

CMsgBlock* CRegion::GetBlock(UINT /*nIndex*/)
{
    return NULL;
}

void* CRegion::GetCellData(UINT /*nRow*/, UINT /*nColumn*/)
{
    return NULL;
}

int CRegion::GetLayerPCCountAt(DWORD dwWorldLayer, GOBJ_PLACE place)
{
    CMsgBlock* pBlock = FindBlock(place);
    if (!pBlock)
        return 0;
    return pBlock->GetLayerPCCount((const WORD*)&dwWorldLayer);
}

int CRegion::GetObjLayerPCCountAt(CGObj* pObj, GOBJ_PLACE place)
{
    CMsgBlock* pBlock = FindBlock(place);
    if (!pBlock)
        return 0;
    return pBlock->GetObjLayerPCCount(pObj);
}
