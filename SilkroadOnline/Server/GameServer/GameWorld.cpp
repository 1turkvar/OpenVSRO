#include "GameServer/Game.h"

#include <list>
#include <string.h>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/ShardDB.h"
#include "GameServer/EventArg.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/Lobby.h"
#include "GameServer/LogBuilder.h"
#include "GameServer/MapFind.h"

// The objects of the game world: the entry of a player, the removal of an object, the items on
// the ground and the save queries of the shutdown.

namespace
{

// The argument of the removal event (on the stack of CGame::RemoveObject, 0x94 bytes): the
// values are packed into a 0x80-byte buffer. A write past the capacity or into a locked
// argument asserts and is done anyway.
class CGameEventArg : public CEventArg
{
public:
    CGameEventArg()
        : m_bWritten(0), m_bLocked(0), m_dwPos(0), m_dwCapacity(0x80), m_dwSize(0)
    {
        memset(m_abData, 0, sizeof(m_abData));
    }

    void WriteDWORD(DWORD dwValue)
    {
        if (m_dwPos + 4 > m_dwCapacity)
            BSAssertFail();
        if (m_bLocked == 1)
            BSAssertFail();
        m_bWritten = 1;
        *(DWORD*)(m_abData + m_dwPos) = dwValue;
        m_dwPos += 4;
        m_dwSize += 4;
    }

    BYTE    m_bWritten;             // +04
    BYTE    m_bLocked;              // +05
    BYTE    m_abData[0x80];         // +06
    DWORD   m_dwPos;                // +88
    DWORD   m_dwCapacity;           // +8C
    DWORD   m_dwSize;               // +90
};

C_ASSERT(FIELD_OFFSET(CGameEventArg, m_abData) == 0x06);
C_ASSERT(FIELD_OFFSET(CGameEventArg, m_dwPos) == 0x88);
C_ASSERT(sizeof(CGameEventArg) == 0x94);

} // namespace

// CGame::EnterWorld (0x417240, ecx: game, edx: entry)
BOOL CGame::EnterWorld(LobbyEntry* pEntry)
{
    CGObjPC* pPC = pEntry->m_pPC;
    std::string strName(GObjPC_GetName(pPC));

    // The player may be in none of the maps yet: 1 + 2 + 4.
    int nIntegrity = 0;
    if (m_mapPCByName.find(strName) == m_mapPCByName.end())
        nIntegrity = 1;
    if (!MapFindValue(m_mapPCByJID, pEntry->m_Info.dwJID))
        nIntegrity += 2;
    if (!FindObject(*(DWORD*)((BYTE*)pPC + 8)))
        nIntegrity += 4;
    if (nIntegrity != 7)
    {
        LogPrintf(0x2000000,
                  "CGame::EnterWorld() failed! (incorrect integrity counter[expected: 0x07, but: "
                  "0x%x]) [JID: %d]",
                  nIntegrity, pEntry->m_Info.dwJID);
        BSAssertFail();
        return FALSE;
    }

    float fEntry = GObjPC_PrepareWorldEntry(pPC);
    GOBJ_PLACE place = GObj_Place((CGObj*)pPC);

    DWORD dwWorldRegion;
    GOBJ_POSITION pos;
    CGameWorldMgr* pWorldMgr = GetSingleton_CGameWorldMgr();
    if (GameWorldMgr_CanReturnTo(pWorldMgr, GObjPC_GetPosition(pPC, &pos)->wGameWorldID))
    {
        // The world of the player's data (+0x34, WORD +0xEC), sub-ID 1.
        WORD wWorldID = *(WORD*)(*(BYTE**)((BYTE*)pPC + 0x34) + 0xEC);
        dwWorldRegion = MAKELONG(wWorldID, 1);
    }
    else
    {
        GOBJ_POSITION pos2;
        dwWorldRegion = *(const DWORD*)GObjPC_GetPosition(pPC, &pos2);
    }

    if (pEntry->m_byMode == 2 || pEntry->m_byMode == 3)
        PartyManager_RejoinParty(GetSingleton_CPartyManager(), pEntry->m_dwPartyID, pPC);
    *(DWORD*)((BYTE*)pPC + 0x1CD0) = pEntry->m_dw14C;

    BYTE byFlag = pEntry->GetEnterFlag();
    if (!GObj_EnterWorld((CGObj*)pPC, dwWorldRegion, place, place, fEntry, byFlag))
    {
        LogPrintf(0x2000001,
                  "CGame::EnterWorld() => CGObj::EnterWorld() Failed!!!\t%s\t[JID:%d, "
                  "CharID:%d][rid: 0x%x(x:%d, y:%d)][worldid : %d, pos: %.3f, %.3f, %.3f]",
                  strName.c_str(), GObjPC_GetJID(pPC), GObjPC_GetCharID(pPC), place.wRegionID,
                  place.wRegionID & 0xFF, place.wRegionID >> 8, LOWORD(dwWorldRegion),
                  (double)place.x, (double)place.y, (double)place.z);
        return FALSE;
    }
    if (!GObjPC_Activate(pPC))
    {
        LogPrintf(0x2000000, "CGame::EnterWorld() -> ActivatePC() Failed!! [JID: %d]",
                  pEntry->m_Info.dwJID);
        return FALSE;
    }

    MapInsertIfAbsent(m_map229C, GObjPC_GetCharID(pPC), pPC);
    MapInsertIfAbsent(m_mapPCByJID, pEntry->m_Info.dwJID, pPC);
    AddObject((CGObj*)pPC, *(DWORD*)((BYTE*)pPC + 8));
    m_mapPCByName.insert(GamePCNameMap::value_type(strName, pPC));
    if (lstrlenA(GObjPC_GetName2(pPC)) > 0)
    {
        std::string strName2(GObjPC_GetName2(pPC));
        m_mapPCByName2.insert(GamePCNameMap::value_type(strName2, pPC));
    }
    if (GObjPC_Slot335(pPC) == 1)
    {
        MapInsertIfAbsent(m_map22A8, *(DWORD*)((BYTE*)pPC + 8), pPC);
        GObjPC_59AC40((BYTE*)pPC + 0xA30);
    }
    GObjPC_OnEnteredWorld(pPC);
    pEntry->m_pPC = NULL;
    GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 9, 0, 0);
    return TRUE;
}

BOOL Game_EnterWorld(CGame* pGame, LobbyEntry* pEntry)
{
    return pGame->EnterWorld(pEntry);
}

// sub_417090 (object in esi): the removal event (object, 0), then the object goes back to the
// factory and leaves the object map.
void CGame::RemoveObject(CGObj* pObj)
{
    CGameEventArg arg;
    arg.WriteDWORD((DWORD)pObj);
    arg.WriteDWORD(0);
    GObjEventHandler_Fire(GObj_GetEventHandler(pObj), 0, 1, &arg);
    DWORD dwID = GObjFactory_Release(GetSingleton_CGObjFactory(), pObj);
    if (dwID > 0)
        MapDetachValue(m_mapObject, dwID);
}

// sub_4177D0
int CGame::OnPCDisconnected(CGObjPC* pPC)
{
    if (!pPC)
        return 0;
    DWORD dwJID = GObjPC_GetJID(pPC);
    DWORD dwID = *(DWORD*)((BYTE*)pPC + 8);
    std::string strName(GObjPC_GetName(pPC));

    // The player must have left the lobby.
    if (GetSingleton_CLobby()->Find(dwJID))
        BSAssertFail();
    GetSingleton_CGameWorldMgr();
    GameWorldMgr_OnPCLeave(pPC);

    MapDetachValue(m_map229C, GObjPC_GetCharID(pPC));
    MapDetachValue(m_mapPCByJID, dwJID);
    MapDetachValue(m_mapObject, dwID);
    MapDetachValue(m_map22A8, dwID);
    GamePCNameMap::iterator it = m_mapPCByName.find(strName);
    if (it != m_mapPCByName.end())
        m_mapPCByName.erase(it);
    if (lstrlenA(GObjPC_GetName2(pPC)) > 0)
    {
        GamePCNameMap::iterator it2 = m_mapPCByName2.find(std::string(GObjPC_GetName2(pPC)));
        if (it2 != m_mapPCByName2.end())
            m_mapPCByName2.erase(it2);
    }
    return GetSingleton_CLobby()->OnPCLeftWorld(pPC);
}

// sub_417D30 (item in edi): the item must be new and placed (+0x7C).
void CGame::AddItem(CGItem* pItem)
{
    if (!pItem)
        BSAssertFail();
    DWORD dwID = *(DWORD*)((BYTE*)pItem + 8);
    if (m_mapItem.find(dwID) != m_mapItem.end())
        BSAssertFail();
    if (!*(DWORD*)((BYTE*)pItem + 0x7C))
        BSAssertFail();
    m_mapItem.insert(GameItemMap::value_type(*(DWORD*)((BYTE*)pItem + 8), pItem));
}

// sub_417DB0 (item in eax, game in ecx)
void CGame::RemoveItem(CGItem* pItem)
{
    if (!pItem)
        return;
    GameItemMap::iterator it = m_mapItem.find(*(DWORD*)((BYTE*)pItem + 8));
    if (it != m_mapItem.end())
        m_mapItem.erase(it);
}

// sub_417E10 (list in edi): the save queries of every player of the player list.
void CGame::CollectCharDataQueries(std::list<std::string>* pList)
{
    for (BYTE* pLink = GObjList_Begin(&g_GObjListPC); pLink; pLink = GObjList_Next(&g_GObjListPC))
    {
        CGObj* pObj = (CGObj*)(pLink - 0x178);
        if (GObj_IsPC(pObj) == 1)
            GObjPC_CollectSaveQueries((CGObjPC*)pObj, pList, -1, 0);
    }
}

// sub_417E80 (list in ebx): runs the queries (a progress line every 1/100 of them, every 100
// for fewer than 100) and empties the list.
void CGame::RunCharDataQueries(std::list<std::string>* pList)
{
    DWORD dwCount = (DWORD)pList->size();
    int nStep = (int)(dwCount / 100);
    if (!nStep)
        nStep = 100;
    LogPrintf(0x2000000, "Start CharactorData Backup! [Query count: %d]", dwCount);

    int nSinceLog = 0;
    int nPercent = 0;
    int nDone = 0;
    for (std::list<std::string>::iterator it = pList->begin(); it != pList->end(); ++it)
    {
        if (it->size())
        {
            if (!g_pShardDB)
                BSAssertFail();
            DWORD dwResult = DBConn_ExecDirect(ShardDB_GetQueryConn(g_pShardDB), 0, it->c_str(),
                                               0, 0);
            if (dwResult & 0xFFFFFFFE)
                LogPrintf(0x2000000, "DB Query Error(%d): %s", dwResult, it->c_str());
            ++nDone;
            if (nSinceLog >= nStep)
            {
                // BUG(GS-060): "% p" of the format reads an argument the call does not pass.
                LogPrintf(0x2000000, "Saving CharData [%d % progress...]", ++nPercent);
                nSinceLog = 0;
            }
        }
        else
        {
            BSAssertFail();
        }
        ++nSinceLog;
    }
    LogPrintf(0x2000000, "CharData Backup completed!!! [Done/Total ==> %d/%d]", nDone,
              (DWORD)pList->size());
    pList->clear();
}

// sub_4181D0 (the world / region DWORD in ebx, game pushed): the players (3, 0xFF, 0), the
// items on the ground (2, 0xFF, the time of their data) and the objects of list B (3, 0xFF,
// 0) of the world are told to leave.
void CGame::ExpelObjectsOfWorld(const DWORD* pdwWorldRegion)
{
    GOBJ_POSITION pos;
    for (BYTE* pLink = GObjList_Begin(&g_GObjListPC); pLink; pLink = GObjList_Next(&g_GObjListPC))
    {
        CGObj* pObj = (CGObj*)(pLink - 0x178);
        GObjChar_GetPosition((CGObjChar*)pObj, &pos);
        if (*(DWORD*)&pos == *pdwWorldRegion)
            GObj_Slot124(pObj, 3, 0xFF, 0.0f);
    }
    for (GameItemMap::iterator it = m_mapItem.begin(); it != m_mapItem.end(); ++it)
    {
        CGObj* pObj = (CGObj*)it->second;
        if (*(const DWORD*)GObjChar_GetPosition((CGObjChar*)pObj, &pos) == *pdwWorldRegion)
        {
            const BYTE* pData = GObj_Field34_18(pObj);
            if (pData)
                GObj_Slot124(pObj, 2, 0xFF, *(const float*)(pData + 0x84));
        }
    }
    for (BYTE* pLink = GObjList_Begin(&g_GObjListB); pLink; pLink = GObjList_Next(&g_GObjListB))
    {
        CGObj* pObj = (CGObj*)(pLink - 0x14C);
        GObjChar_GetPosition((CGObjChar*)pObj, &pos);
        if (*(DWORD*)&pos == *pdwWorldRegion)
            GObj_Slot124(pObj, 3, 0xFF, 0.0f);
    }
}

// sub_418380 (world / region in ebx, value in edi): the first object of list B in the world
// whose slot 256 is 1 and slot 233 the value; NULL for a zero value or none.
CGObj* Game_FindListBObject(const DWORD* pdwWorldRegion, int nValue)
{
    if (!nValue)
        return NULL;
    GOBJ_POSITION pos;
    for (BYTE* pLink = GObjList_Begin(&g_GObjListB); pLink; pLink = GObjList_Next(&g_GObjListB))
    {
        CGObj* pObj = (CGObj*)(pLink - 0x14C);
        GObjChar_GetPosition((CGObjChar*)pObj, &pos);
        if (*(DWORD*)&pos == *pdwWorldRegion && GObj_Slot256(pObj) == 1 &&
            GObj_Slot233(pObj) == nValue)
        {
            return pObj;
        }
    }
    return NULL;
}

// sub_418110 (character in esi): slot 6 of the character (no argument; ecx is the object),
// then slot 309 with the reference entry (+0xD0 map of the reference data); 0 when one of them
// is missing.
int Game_ApplyRef0D0(CGObjChar* pChar, DWORD dwRefID, DWORD dwArg)
{
    if (!pChar || !GObj_IsChar((CGObj*)pChar))
        return 0;
    const BYTE* pRef = GameReferenceData_Find0D0(GetSingleton_CGameReferenceData(), dwRefID);
    if (!pRef)
        return 0;
    return GObjChar_Slot309(pChar, pRef, dwArg);
}

// sub_418170 (__stdcall): TRUE for a reference entry of kind 3 (+0x3C) whose fortress (+0) the
// siege manager reports 0 for.
BOOL Game_IsRef0D0FortressFree(DWORD dwRefID)
{
    const BYTE* pRef = GameReferenceData_Find0D0(GetSingleton_CGameReferenceData(), dwRefID);
    if (!pRef || *(const DWORD*)(pRef + 0x3C) != 3)
        return FALSE;
    if (SiegeFortressMgr_62EDF0(GetSingleton_CSiegeFortressMgr(), *(const DWORD*)pRef))
        return FALSE;
    return TRUE;
}

// sub_418410 (text in eax): the notice 0xC07 (0x300C) through the shard manager (0x7808).
void Game_SendNoticeToShard(const std::string& strText, BYTE byValue)
{
    CMsg* pOut = g_pBSNet->AllocMsg(FALSE);
    pOut->SetOpcode(0x7808);
    WORD wOpcode = 0x300C;
    WORD wType = 0xC07;
    pOut->WriteBytes(&wOpcode, 2);
    pOut->WriteBytes(&wType, 2);
    pOut->WriteBytes(&byValue, 1);
    *pOut << strText.c_str();
    MainProcess_SendToShardManager(pOut);
}

// sub_4184A0
BYTE CGame::IsValidCharName(const std::string& strName)
{
    if (strName.find(" ", 0, 1) != std::string::npos)
        return 0;
    std::string strResult;
    if (!g_pShardDB)
        BSAssertFail();
    if (ShardDB_IsNameTaken(&strName, g_pShardDB, &strResult) == 1)
        return 0;
    return m_NameFilter.IsAllowedName(strName);
}

// sub_41B330 (code name in eax, game pushed): the objects in the order of the object map.
CGObj* CGame::FindObjectByCodeName(const std::string& strCodeName)
{
    for (GameObjectMap::iterator it = m_mapObject.begin(); it != m_mapObject.end(); ++it)
    {
        CGObj* pObj = it->second;
        if (pObj && GObj_GetCodeName(pObj))
        {
            if (!strCodeName.compare(GObj_GetCodeName(pObj)))
                return pObj;
        }
    }
    return NULL;
}
