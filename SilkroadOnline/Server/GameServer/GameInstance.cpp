#include "GameServer/GameInstance.h"

#include <string>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "GameServer/Game.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/MapFind.h"

// The instance worlds of the shard manager's packets: the gate of Chin's tomb, the monsters of
// the default instance and the teleports of the temple.

namespace
{

struct GATE_PARAM_NAMES
{
    const char* pszRegion;
    const char* pszX;
    const char* pszY;
    const char* pszZ;
    const char* pszTargetRegion;
    const char* pszTargetX;
    const char* pszTargetY;
    const char* pszTargetZ;
};

const GATE_PARAM_NAMES ENTER_GATE_PARAMS =
{
    "ENTER_GATE_REGION", "ENTER_GATE_X", "ENTER_GATE_Y", "ENTER_GATE_Z",
    "ENTER_GATE_TARGAET_REGION", "ENTER_GATE_TARGAET_X", "ENTER_GATE_TARGAET_Y",
    "ENTER_GATE_TARGAET_Z",
};

const GATE_PARAM_NAMES LEAVE_GATE_PARAMS =
{
    "LEAVE_GATE_REGION", "LEAVE_GATE_X", "LEAVE_GATE_Y", "LEAVE_GATE_Z",
    "LEAVE_GATE_TARGAET_REGION", "LEAVE_GATE_TARGAET_X", "LEAVE_GATE_TARGAET_Y",
    "LEAVE_GATE_TARGAET_Z",
};

// The body of sub_41AF60 / sub_41B0C0: the region is read into an int and stored as a WORD.
BOOL ReadGate(const GATE_PARAM_NAMES& names, GAME_POINT* pTarget, const BYTE* pWorldRef,
              GAME_POINT* pGate)
{
    if (!pWorldRef)
        return FALSE;
    int nRegion = 0;
    const BYTE* pParams = pWorldRef + 0x34;
    if (!GameReferenceData_GetParamInt(names.pszRegion, GetSingleton_CGameReferenceData(),
                                       pParams, &nRegion))
        return FALSE;
    pGate->wRegionID = (WORD)nRegion;
    if (!GameReferenceData_GetParamFloat(names.pszX, GetSingleton_CGameReferenceData(), pParams,
                                         &pGate->x))
        return FALSE;
    if (!GameReferenceData_GetParamFloat(names.pszY, GetSingleton_CGameReferenceData(), pParams,
                                         &pGate->y))
        return FALSE;
    if (!GameReferenceData_GetParamFloat(names.pszZ, GetSingleton_CGameReferenceData(), pParams,
                                         &pGate->z))
        return FALSE;
    nRegion = 0;
    if (!GameReferenceData_GetParamInt(names.pszTargetRegion, GetSingleton_CGameReferenceData(),
                                       pParams, &nRegion))
        return FALSE;
    pTarget->wRegionID = (WORD)nRegion;
    if (!GameReferenceData_GetParamFloat(names.pszTargetX, GetSingleton_CGameReferenceData(),
                                         pParams, &pTarget->x))
        return FALSE;
    if (!GameReferenceData_GetParamFloat(names.pszTargetY, GetSingleton_CGameReferenceData(),
                                         pParams, &pTarget->y))
        return FALSE;
    return GameReferenceData_GetParamFloat(names.pszTargetZ, GetSingleton_CGameReferenceData(),
                                           pParams, &pTarget->z) != 0;
}

} // namespace

// sub_41AF60
BOOL GameGate_ReadEnterGate(GAME_POINT* pTarget, const BYTE* pWorldRef, GAME_POINT* pGate)
{
    return ReadGate(ENTER_GATE_PARAMS, pTarget, pWorldRef, pGate);
}

// sub_41B0C0
BOOL GameGate_ReadLeaveGate(GAME_POINT* pTarget, const BYTE* pWorldRef, GAME_POINT* pGate)
{
    return ReadGate(LEAVE_GATE_PARAMS, pTarget, pWorldRef, pGate);
}

// sub_4188E0 (0x3C92): {BYTE 1 open / other close, WORD instance of floor 5, WORD instance of
// floor 6}: the gate between the floors 5 and 6 of Chin's tomb; the notice 0xC10 / 0xC11
// (0x300C) goes to every player.
void GameMsg_3C92_ChinsTombGate(CMsg* pMsg)
{
    CMsg* pOut = g_pBSNet->AllocMsg(FALSE);
    pOut->SetOpcode(0x300C);
    BYTE byOpen = 1;
    WORD wInstance5 = 0;
    WORD wInstance6 = 0;
    pMsg->Read(byOpen);
    pMsg->Read(wInstance5);
    pMsg->Read(wInstance6);

    const BYTE* pFloor5 = GameReferenceData_FindWorldByCodeName(std::string("INS_QINSHI_FLOOR_5"),
                                                                GetSingleton_CGameReferenceData());
    const BYTE* pFloor6 = GameReferenceData_FindWorldByCodeName(std::string("INS_QINSHI_FLOOR_6"),
                                                                GetSingleton_CGameReferenceData());
    if (!pFloor5 || !pFloor6)
    {
        // BUG(GS-061): the notice is not released on this path either.
        LogPrintf(0x2000000, "Can't open chin's tomb instance!! reference data is not exists!!");
        BSAssertFail();
        return;
    }
    if (*(const WORD*)pFloor5 == 0xFFFF)
        BSAssertFail();
    DWORD dwKey5 = MAKELONG(*(const WORD*)pFloor5, wInstance5);
    if (*(const WORD*)pFloor6 == 0xFFFF)
        BSAssertFail();
    DWORD dwKey6 = MAKELONG(*(const WORD*)pFloor6, wInstance6);

    if (byOpen == 1)
    {
        if (!g_pGameWorldInstanceMgr)
            BSAssertFail();
        CGameWorldInstance* pInst5 = GameWorldInstanceMgr_Find(g_pGameWorldInstanceMgr, &dwKey5);
        if (!pInst5)
        {
            BSAssertFail();
            return;
        }
        if (pInst5 != GameWorldInstanceMgr_FindByKey(GetSingleton_CGameWorldInstanceMgr(),
                                                      dwKey5))
            BSAssertFail();

        GOBJ_SPAWN_INFO info;
        GAME_POINT aPoint[5];
        for (int i = 0; i < 5; ++i)
            GamePoint_InitTarget(&aPoint[i]);
        info.x.nKind = GOBJ_SPAWN_NOT_IN_SET;
        aPoint[0].dw00 = 2;
        aPoint[0].dw08 = *(const DWORD*)((const BYTE*)pInst5 + 0x34);
        aPoint[0].wRegionID = 0x8003;
        aPoint[0].x = -1335.0f;
        aPoint[0].y = -42.0f;
        aPoint[0].z = 642.0f;
        info.vecPoint.push_back(aPoint[0]);

        BOOL bCreated = GameStructure_Create(1, std::string("STORE_TQ_SNAKEGATE"), info);
        CGameWorldInstance* pInst6 = NULL;
        if (!bCreated ||
            (pInst6 = GameWorldInstanceMgr_Find(GetSingleton_CGameWorldInstanceMgr(), &dwKey6))
                == NULL)
        {
            BSAssertFail();
            return;
        }
        if (pInst6 != GameWorldInstanceMgr_FindByKey(GetSingleton_CGameWorldInstanceMgr(),
                                                      dwKey6))
            BSAssertFail();
        GameWorldInstance_Link(pInst5, pInst6);
        if (GameWorldInstance_GetObj(pInst5))
            GameWorldInstanceObj_Slot47(GameWorldInstance_GetObj(pInst5), &dwKey5);
        if (GameWorldInstance_GetObj(pInst6))
            GameWorldInstanceObj_Slot47(GameWorldInstance_GetObj(pInst6), &dwKey6);
        LogPrintf(0, "Chin's tomb gate is now opened!!");
        WORD wNotice = 0xC10;
        pOut->WriteBytes(&wNotice, 2);
    }
    else
    {
        if (!g_pGameWorldInstanceMgr)
            BSAssertFail();
        if (GameWorldInstanceMgr_Find(g_pGameWorldInstanceMgr, &dwKey5))
        {
            GameStructure_Remove(1, std::string("STORE_TQ_SNAKEGATE"));
            GameWorldInstanceMgr_Close(GetSingleton_CGameWorldInstanceMgr(), dwKey5);
        }
        if (!g_pGameWorldInstanceMgr)
            BSAssertFail();
        if (GameWorldInstanceMgr_Find(g_pGameWorldInstanceMgr, &dwKey6))
            GameWorldInstanceMgr_Close(GetSingleton_CGameWorldInstanceMgr(), dwKey6);
        WORD wNotice = 0xC11;
        pOut->WriteBytes(&wNotice, 2);
        LogPrintf(0, "Chin's tomb gate is now closed!!");
    }
    // BUG(GS-061): the notice is never released.
    GameWorldMgr_Broadcast(GetSingleton_CGameWorldMgr(), pOut);
}

// sub_4190C0 (0x34BB, packet in edi): {string code name, WORD region, float x, y, z}: a monster
// (flags +0x80 of the reference object: bit 1, kind 4 in bits 2..4, 0x40 in bits 5..6) in the
// default instance world (1 / 1).
void GameMsg_34BB_SpawnMonster(CMsg* pMsg)
{
    CGameWorld* pTemplate = GameWorldMgr_FindByCodeName(std::string("INS_DEFAULT"),
                                                        GetSingleton_CGameWorldMgr());
    if (!pTemplate)
        return;
    std::string strCodeName;
    DWORD dwWorldRegion = MAKELONG(1, 1);
    WORD wRegionID;
    float x;
    float y;
    float z;
    *pMsg >> strCodeName;
    pMsg->Read(wRegionID);
    pMsg->Read(x);
    pMsg->Read(y);
    pMsg->Read(z);
    const BYTE* pRefObj = GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(),
                                                              strCodeName);
    WORD wFlags = pRefObj ? *(const WORD*)(pRefObj + 0x80) : 0;
    if (!pRefObj || !(wFlags & 2) || (wFlags & 0x1C) != 4 || (wFlags & 0x60) != 0x40)
    {
        BSAssertFail();
        return;
    }
    GOBJ_PLACE place;
    place.x = x;
    place.dw00 = 0;
    place.y = y;
    place.dw04 = 0;
    place.wRegionID = wRegionID;
    place.z = z;
    void* pRegions = *(void**)((BYTE*)pTemplate + 8);
    if (!pRegions)
        return;
    const BYTE* pRegion = GameWorld_FindRegion(pRegions, wRegionID);
    if (!pRegion || !*(const DWORD*)(pRegion + 0x0C))
        return;
    if (!place.dw00)
    {
        GameObjIDAllocator_Assign(g_pCC387C, &place, 0);
        if (!place.dw00)
            return;
    }
    GameWorldMgr_SpawnMonster(&place, GetSingleton_CGameWorldMgr(), dwWorldRegion, 0, pRefObj, 0,
                              0, 0.0f, 60.0f, 3, 0, 0, 0.0f, 1);
}

// sub_41A9C0 (0xBCE6): {BYTE 2: WORD world, WORD instance, WORD target world, WORD target
// instance}: the teleports between a temple instance and its target (enter and leave gates of
// the target's reference); {BYTE 5: BYTE result, DWORD JID}: the teleport answer of a player.
void GameMsg_BCE6_TempleTeleport(CMsg* pMsg)
{
    BYTE byType = 0;
    pMsg->Read(byType);
    CGameWorld* pTemplate = GameWorldMgr_FindByCodeName(std::string("INS_TEMPLE_DEFAULT"),
                                                        GetSingleton_CGameWorldMgr());
    if (!pTemplate)
        return;
    const BYTE* pTemplateRef = GameWorld_GetRef(pTemplate);
    if (!pTemplateRef)
        return;
    WORD wTemplateWorld = *(const WORD*)pTemplateRef;

    if (byType == 2)
    {
        WORD wWorldID;
        WORD wInstanceID;
        WORD wTargetWorld;
        WORD wTargetInstance;
        pMsg->Read(wWorldID);
        pMsg->Read(wInstanceID);
        pMsg->Read(wTargetWorld);
        pMsg->Read(wTargetInstance);
        if (wWorldID == 0xFFFF)
            BSAssertFail();
        if (wTargetWorld == 0xFFFF)
            BSAssertFail();
        DWORD dwTargetKey = MAKELONG(wTargetWorld, wTargetInstance);
        const BYTE* pWorldRef = GameReferenceData_FindWorldRef(GetSingleton_CGameReferenceData(),
                                                               wWorldID);
        const BYTE* pTargetRef = GameReferenceData_FindWorldRef(GetSingleton_CGameReferenceData(),
                                                                wTargetWorld);
        GAME_GATE aGate[2];
        GAME_POINT aTarget[2];
        for (int i = 0; i < 2; ++i)
            GamePoint_InitTarget(&aTarget[i]);
        if (!pWorldRef || !pTargetRef)
        {
            BSAssertFail();
            return;
        }
        aGate[0].info.x.nKind = GOBJ_SPAWN_NOT_IN_SET;
        aGate[1].info.x.nKind = GOBJ_SPAWN_NOT_IN_SET;

        if (!GameGate_ReadEnterGate(&aTarget[0], pTargetRef, &aGate[0].point))
        {
            BSAssertFail();
            return;
        }
        aGate[0].point.dw00 = GameWorld_MakeKey(wWorldID, wInstanceID);
        aTarget[0].dw00 = 2;
        aTarget[0].dw08 = GameWorld_MakeKey(wTargetWorld, wTargetInstance);
        aGate[0].info.vecPoint.push_back(aTarget[0]);

        if (!GameGate_ReadLeaveGate(&aTarget[1], pTargetRef, &aGate[1].point))
        {
            BSAssertFail();
            return;
        }
        aGate[1].point.dw00 = GameWorld_MakeKey(wTargetWorld, wTargetInstance);
        aTarget[1].dw00 = 2;
        aTarget[1].dw08 = GameWorld_MakeKey(wTemplateWorld, 1);
        aGate[1].info.vecPoint.push_back(aTarget[1]);

        CGameWorld* pWorld = GameWorldMgr_FindWorld(GetSingleton_CGameWorldMgr(), wWorldID);
        if (!pWorld)
        {
            BSAssertFail();
            return;
        }
        if (!GameWorld_GetInstance(pWorld, wInstanceID))
        {
            BSAssertFail();
            return;
        }
        CGameWorldInstance* pTarget = GameWorldInstanceMgr_Find(
            GetSingleton_CGameWorldInstanceMgr(), &dwTargetKey);
        if (!pTarget)
        {
            BSAssertFail();
            return;
        }
        if (GameWorldInstance_GetObj(pTarget))
        {
            GetSingleton_CGameWorldMgr();
            GameWorldMgr_CreateTeleport("INS_TEMPLE_SETH_TELEPORT", &aGate[0]);
            GetSingleton_CGameWorldMgr();
            GameWorldMgr_CreateTeleport("INS_TEMPLE_TELEPORT", &aGate[1]);
            GameWorldInstanceObj_Slot47(GameWorldInstance_GetObj(pTarget), &dwTargetKey);
        }
    }
    else if (byType == 5)
    {
        BYTE byResult;
        DWORD dwJID;
        pMsg->Read(byResult);
        pMsg->Read(dwJID);
        CGObjPC* pPC = MapFindValue(GetSingleton_CGame()->m_mapPCByJID, dwJID);
        if (!pPC)
            return;
        if (byResult != 1)
        {
            pMsg->m_wReadPos = pMsg->m_wWritePos;
            DWORD dwResult = byResult;
            GetSingleton_CGameWorldMgr();
            WORD wError;
            GameWorldMgr_ToErrorCode(&wError, &dwResult);
            GObjPC_SendError(pPC, 0xB05A, wError);
        }
        GObjPC_OnInstanceTeleport(pPC, pMsg);
    }
    else
    {
        BSAssertFail();
    }
}
