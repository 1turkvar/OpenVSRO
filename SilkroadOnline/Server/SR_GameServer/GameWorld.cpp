#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameEventArg.h"

#include <hash_map>
#include <map>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/InstanceRecords.h"   // InstanceRecord_IsCOSTypeID4_3or4
#include "ServerCommon/RefDataObj.h"
#include "SR_GameServer/GameExtern.h"          // g_wGameServerIndex
#include "SR_GameServer/GameServerExtern.h"    // GetSingleton_CMap
#include "SR_GameServer/GameWorld.h"
#include "SR_GameServer/GameWorldExtern.h"     // g_pRegionManager, CGObj::GetPlace
#include "SR_GameServer/GItem.h"               // CMap::FitPlace
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/WorldLayerObjContainer.h"
#include "SR_GameServer/AINavDataManager.h"
#include "SR_GameServer/GObjPC.h"             // m_WorldContext
#include "NavMesh_new/RegionManagerBody.h"
#include "SR_GameServer/EventArg.h"
#include "SR_GameServer/BoxOffice.h"
#include "SR_GameServer/GObjExtern.h"          // GameReferenceData_GetLevelData

// sub_5ECFB0
BOOL CWicket::IsOnThisServer() const
{
    return m_pTarget && m_pTarget->wServerIndex == g_wGameServerIndex;
}

// The members of a layer that GiveExp*Members rewards; bAlliance: the alliance ID with a guild.
static void GameWorld_GiveExpToMembers(CGameWorldLayer* pLayer, BOOL bAlliance, DWORD dwID,
                                       __int64 nMultiplier)
{
    GObjUserMap* pUsers = pLayer->GetUsers();
    for (GObjUserMap::iterator it = pUsers->begin(); it != pUsers->end(); ++it)
    {
        CGObj* pObj = it->second;
        if (!pObj || !pObj->IsPC())
            continue;
        CGObjPC* pPC = dynamic_cast<CGObjPC*>(pObj);
        if (!pPC)
            continue;
        if (bAlliance)
        {
            if (!pPC->GetGuildID() || pPC->GetAllianceID() != dwID)
                continue;
        }
        else if (pPC->GetGuildID() != dwID)
        {
            continue;
        }
        CGameReferenceData* pRef = GetSingleton_CGameReferenceData();
        BYTE byLevel = GObj_Cast(pPC)->GetLevel();
        // j_STL_vector_Xran_12 (0x411130): the level row.
        const BYTE* pLevel = GameReferenceData_GetLevelData(pRef, byLevel);
        if (!pLevel)
        {
            BSAssertFail();
            return;
        }
        __int64 nExp = (__int64)*(const DWORD*)(pLevel + 0x1C) * nMultiplier;
        // The sixth argument is a stale stack DWORD in the binary (slot 92 takes 0x18 bytes, five
        // are pushed); 0 here.
        GObj_Cast(pPC)->OffsetExpPoint(0, 0, 0, (int)(DWORD)nExp, (int)(DWORD)(nExp >> 32), 0);
    }
}

// sub_5ECCE0
void CGameWorld::GiveExpToGuildMembers(WORD wLayerID, DWORD dwGuildID, __int64 nMultiplier)
{
    CGameWorldLayer* pLayer = m_vecLayer.at(wLayerID);
    if (!pLayer)
    {
        BSAssertFail();
        return;
    }
    GameWorld_GiveExpToMembers(pLayer, FALSE, dwGuildID, nMultiplier);
}

// sub_5ECE20
void CGameWorld::GiveExpToAllianceMembers(WORD wLayerID, DWORD dwAllianceID,
                                          __int64 nMultiplier)
{
    CGameWorldLayer* pLayer = m_vecLayer.at(wLayerID);
    if (!pLayer)
    {
        BSAssertFail();
        return;
    }
    GameWorld_GiveExpToMembers(pLayer, TRUE, dwAllianceID, nMultiplier);
}
