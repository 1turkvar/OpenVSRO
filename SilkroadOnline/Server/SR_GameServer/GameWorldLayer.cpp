#include "SR_GameServer/GameWorld.h"

#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "ServerCommon/RefDataTeleport.h"           // RefTeleportLinkedEvent
#include "ServerCommon/ReferenceData.h"             // RefRegionRow
#include "ServerCommon/ShardDB.h"                   // GetSingleton_CShardDB
#include "SR_GameServer/GameExtern.h"                  // GObjFactory_CreateNPC, DBTable_CreateBoundHelper
#include "SR_GameServer/GameInstance.h"                // GameWorld_MakeKey
#include "SR_GameServer/GameServerExtern.h"            // GetSingleton_CGameWorldMgr / _CGameReferenceData
#include "SR_GameServer/GameWorldExtern.h"             // GObj_EnterWorld
#include "SR_GameServer/GameWorldMgr.h"                // CGameWorldMgr::FindWorld
#include "SR_GameServer/GObjChar.h"                    // DBTable_ReleaseRecord
#include "SR_GameServer/OpenMarketAgent.h"                  // Game_RemoveObject
#include "SR_GameServer/Region.h"
#include "SR_GameServer/WorldMap.h"

// GameWorldLayer.cpp: the members of CGameWorldLayer (GameWorld.h) ported so far.

// The place data of an event zone (the _RefEventZone row's +0xDC): +0xC the region, +0x10 /
// +0x14 / +0x18 the position, +0x1C the angle.
static const BYTE* EventZone_GetPlaceData(const RefTeleportLinkedEvent* pZone)
{
    return (const BYTE*)pZone->dwDC;
}

// sub_5F3310
CGObjChar* CGameWorldLayer::CreateEventZoneObject(const RefTeleportLinkedEvent* pZone)
{
    if (!pZone || !pZone->dwDC || !m_wLayerID)
        return NULL;

    DWORD dwWorldLayer = GameWorld_MakeKey(m_dwWorldID, m_wLayerID);
    const BYTE* pRefObj;
    {
        std::string strCodeName("STORE_EVENTZONE_DEFAULT");
        pRefObj = GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(),
                                                      strCodeName);
    }
    if (!pRefObj)
        return NULL;
    WORD wTypeID = *(const WORD*)(pRefObj + 0x80);
    if (!TypeID_Is4_2(&wTypeID))
        return NULL;

    // Instance table 27 (_STRUCT, CInstanceStruct): the record gets the reference object's ID.
    CDBTable* pTable = GetSingleton_CShardDB()->GetTable(0x1B);
    if (!pTable)
        return NULL;
    DWORD dwRefObjID = *(const DWORD*)(pRefObj + 0x08);
    CDBRecord* pRecord = DBTable_CreateBoundHelper(pTable);
    *(DWORD*)((BYTE*)pRecord + 0x20) = dwRefObjID;          // CInstanceStruct::m_nRefObjID
    if (!dwRefObjID)
        BSAssertFail();
    CGObjChar* pObj = GObjFactory_CreateNPC(dwWorldLayer, pRecord, NULL, (void*)pZone, 1);
    if (!pObj)
    {
        DBTable_ReleaseRecord(pTable, pRecord);
        return NULL;
    }

    const BYTE* pData = EventZone_GetPlaceData(pZone);
    GOBJ_PLACE place;
    place.dw00 = 0;
    place.dw04 = 0;
    place.wRegionID = *(const WORD*)(pData + 0x0C);
    place.w0A = 0;          // the original leaves the stack's high WORD here
    place.x = *(const float*)(pData + 0x10);
    place.y = *(const float*)(pData + 0x14);
    place.z = *(const float*)(pData + 0x18);
    float fAngle = *(const float*)(pData + 0x1C);
    if (!GObj_EnterWorld((CGObj*)pObj, dwWorldLayer, place, place, fAngle, 1))
    {
        Game_RemoveObject((CGObj*)pObj);
        return NULL;
    }
    return pObj;
}

// sub_5F2A40
void CGameWorldLayer::CreateEventZoneObjects()
{
    if (!m_wLayerID)
        return;
    CGameWorld* pWorld = GetSingleton_CGameWorldMgr()->FindWorld((WORD)m_dwWorldID);
    if (!pWorld)
        return;

    RegionMap& regions = pWorld->GetWorldMap()->m_mapRegion;
    for (RegionMap::iterator it = regions.begin(); it != regions.end(); ++it)
    {
        const RefRegionRow* pRef = (const RefRegionRow*)it->second->m_pRef;
        std::vector<RefTeleportLinkedEvent*> vecZone(pRef->vecEventZone);
        for (UINT i = 0; i < vecZone.size(); ++i)
        {
            if (!CreateEventZoneObject(vecZone[i]))
                BSAssertFail();
        }
    }
}
