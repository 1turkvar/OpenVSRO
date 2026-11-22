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
#include "SR_GameServer/GameWorldExtern.h"     // g_pRegionManager, GObj_Place
#include "SR_GameServer/GItem.h"               // CMap::FitPlace
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/WorldLayerObjContainer.h"
#include "SR_GameServer/AINavDataManager.h"
#include "SR_GameServer/GObjPC.h"             // m_WorldContext
#include "NavMesh_new/RegionManagerBody.h"
#include "SR_GameServer/EventArg.h"

BOOL Wicket_IsOnThisServer(CWicket* pWicket)
{
    const BYTE* pObj = *(const BYTE**)((const BYTE*)pWicket + 8);
    return pObj && *(const WORD*)(pObj + 8) == g_wGameServerIndex;
}
