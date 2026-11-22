#include "SR_GameServer/Game.h"

#include <algorithm>
#include <direct.h>
#include <stdio.h>
#include <string.h>

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerBody.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/ShardDB.h"
#include "ServerCommon/ShardInfo.h"
#include "SR_GameServer/TrijobMgr.h"            // GameInit_60C6C0
#include "SR_GameServer/FlagWorld.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameWorld.h"
#include "SR_GameServer/ServerEvent_Middleman.h"
#include "SR_GameServer/WorldMap.h"
#include "SR_GameServer/GObjExtern.h"
#include "ServerCommon/Guild.h"               // CGuildManager::Load
#include "SR_GameServer/TrainingCamp.h"        // CTrainingCampManager::Load / Clear
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/GPackageItem.h"

// 0xD6A8E8
CGame* g_pGame = NULL;

// 0xCC3FD4
std::map<WORD, int> g_mapShardGameServerIndex;

// The elapsed time of the main loop not yet given to the timer jobs and to the slow pass.
float g_fGameUpdateElapsed = 0.0f;              // 0xD6A8EC
float g_fGameSlowElapsed = 0.0f;                // 0xD6A8F0
// The 1 s job: milliseconds towards the next second, the query counts (0xCC3F90 / 0xCC3F94).
DWORD g_dwGameSecondElapsed = 0;                // 0xD6A8F4
DWORD g_dwQueryCountSum = 0;                    // 0xCC3F90
DWORD g_dwQueryCountSeconds = 0;                // 0xCC3F94
// The query counts of the last ten 10 s periods (Game_StoreQueryCounts).
DWORD g_dwQueryCountShown = 0;                  // 0xCC3F98
int   g_nQueryCountSlot = 0;                    // 0xCC3F9C
DWORD g_adwQueryCountHistory[10] = { 0 };       // 0xCC3FA0

// The timings of the object update (the "Game Update" / "Msg Dispatch" monitors).
GAME_TICK_STAT g_SlowPassStat = { 0 };          // 0xC669AC (average +10: 0xC669BC)
DWORD g_dwUpdateC669C8 = 0;                     // 0xC669C8
DWORD g_dwUpdateStartTick = 0;                  // 0xC669CC
DWORD g_dwUpdateTickSum = 0;                    // 0xC669D0
DWORD g_dwUpdateCount = 0;                      // 0xC669D4
DWORD g_dwUpdateAverage = 0;                    // 0xC669D8
DWORD g_dwUpdateAveragePeriod = 0;              // 0xC669DC (set by the settings)
DWORD g_dwUpdateAverageCopy = 0;                // 0xC669E0
DWORD g_dwMsgC669E4 = 0;                        // 0xC669E4
DWORD g_dwMsgStartTick = 0;                     // 0xC669E8
DWORD g_dwMsgTickSum = 0;                       // 0xC669EC
DWORD g_dwMsgCount = 0;                         // 0xC669F0
DWORD g_dwMsgAverage = 0;                       // 0xC669F4
DWORD g_dwMsgAveragePeriod = 0;                 // 0xC669F8 (set by the settings)
DWORD g_dwMsgAverageCopy = 0;                   // 0xC669FC

namespace
{

const char* const GAME_FATAL_LOG_FILE = "very_fatal_log.txt";

void WriteFatalLogPumpNetMsg()
{
    FILE* pFile = NULL;
    if (fopen_s(&pFile, GAME_FATAL_LOG_FILE, "a") == 0)
    {
        SYSTEMTIME st;
        GetLocalTime(&st);
        fprintf(pFile, "[PumpNetMsg] %04d-%02d-%02d %02d:%02d:%02d Latest Updated TID (%d) / "
                       "Latest Processed Msg ID: %x \r\n",
                st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond,
                g_dwLatestUpdatedTID, g_dwLatestProcessedMsgID);
        fclose(pFile);
    }
}

void WriteFatalLogUpdate()
{
    FILE* pFile = NULL;
    if (fopen_s(&pFile, GAME_FATAL_LOG_FILE, "a") == 0)
    {
        SYSTEMTIME st;
        GetLocalTime(&st);
        fprintf(pFile, "[Update] %04d-%02d-%02d %02d:%02d:%02d Latest Updated TID (%d), "
                       "Codename(%s) \r\n",
                st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond,
                g_dwLatestUpdatedTID, g_pszLatestCodename ? g_pszLatestCodename : "");
        fclose(pFile);
    }
}

// The start-up buffers: at least nSize bytes, both positions 0.
void ReserveGameBuffer(GAME_BUFFER* pBuffer, int nSize)
{
    if (pBuffer->nCapacity < nSize)
    {
        if (pBuffer->pData)
        {
            operator delete(pBuffer->pData);
            pBuffer->pData = NULL;
        }
        pBuffer->pData = (BYTE*)operator new(nSize);
        pBuffer->nCapacity = nSize;
    }
    if (!pBuffer->pData)
        BSAssertFail();
    pBuffer->nPos08 = 0;
    pBuffer->nPos04 = 0;
}

// The monitor callbacks (__cdecl): the value to the float +8 of the record.
// sub_4122E0
BYTE ReadObjectCount(GAME_MONITOR* pMonitor)
{
    *(float*)&pMonitor->adw[2] = (float)(int)GetSingleton_CGame()->m_mapObject.size();
    return 1;
}

// 0x412340
BYTE ReadUpdateAverage(GAME_MONITOR* pMonitor)
{
    *(float*)&pMonitor->adw[2] = (float)(int)g_dwUpdateAverage;
    return 1;
}

// 0x412350
BYTE ReadMsgAverage(GAME_MONITOR* pMonitor)
{
    *(float*)&pMonitor->adw[2] = (float)(int)g_dwMsgAverage;
    return 1;
}

GAME_MONITOR* NewMonitor(BYTE (*pfnRead)(GAME_MONITOR*))
{
    GAME_MONITOR* pMonitor = new GAME_MONITOR;
    for (int i = 0; i < 6; ++i)
        pMonitor->adw[i] = 0;
    pMonitor->pfnRead = pfnRead;
    return pMonitor;
}

// sub_4119E0 (entry in eax): the children of the entry.
void SilkmallItem_Build(const BYTE* pRef, CSilkmallItem* pItem)
{
    SILKMALL_ITEM_VIEW* pView = (SILKMALL_ITEM_VIEW*)pItem;
    pView->pRef = pRef;
    const std::vector<DWORD>& vecID = *(const std::vector<DWORD>*)(pRef + 0xAC);
    for (std::vector<DWORD>::const_iterator it = vecID.begin(); it != vecID.end(); ++it)
    {
        CSilkmallChild* pChild = SilkmallItem_CreateChild(pItem);
        if (!pChild)
            BSAssertFail();
        pView->vecChild.push_back(pChild);
        SilkmallChild_Init(pChild, pItem, *it);
    }
}

// sub_411A80 (entry in eax)
void SilkmallItem_OnBuilt(CSilkmallItem* pItem)
{
    SILKMALL_ITEM_VIEW* pView = (SILKMALL_ITEM_VIEW*)pItem;
    for (std::vector<CSilkmallChild*>::iterator it = pView->vecChild.begin();
         it != pView->vecChild.end(); ++it)
        SilkmallChild_OnBuilt(*it);
}

// sub_411BC0 (silkmall in eax): the entry of the reference entry; NULL when it cannot be made.
CSilkmallItem* Silkmall_AddItem(CSilkmall* pMall, const BYTE* pRef)
{
    SILKMALL_VIEW* pView = (SILKMALL_VIEW*)pMall;
    DWORD dwKey = *(const WORD*)(pRef + 8);
    if (pView->mapItem.find(dwKey) != pView->mapItem.end())
        BSAssertFail();
    CSilkmallItem* pItem = Silkmall_CreateItem(pMall);
    if (!pItem)
        return NULL;
    SilkmallItem_Build(pRef, pItem);
    SilkmallItem_OnBuilt(pItem);
    pView->mapItem.insert(std::make_pair((DWORD)*(const WORD*)(pRef + 8), pItem));
    return pItem;
}

// sub_411B30 (silkmall in ebx): every reference entry without the DWORD +0x28; the build stops
// (after an assert) at the first entry that cannot be made.
void Silkmall_Build(CSilkmall* pMall)
{
    const std::map<DWORD, const BYTE*>& mapEntry =
        GameReferenceData_GetSilkmallEntries(GetSingleton_CGameReferenceData());
    for (std::map<DWORD, const BYTE*>::const_iterator it = mapEntry.begin();
         it != mapEntry.end(); ++it)
    {
        const BYTE* pRef = it->second;
        if (!*(const DWORD*)(pRef + 0x28) && !Silkmall_AddItem(pMall, pRef))
        {
            BSAssertFail();
            return;
        }
    }
}

} // namespace

// ---------------------------------------------------------------------------------------------
// The game server index table

// sub_412360
void Game_CollectGameServerIDs()
{
    g_mapShardGameServerIndex.clear();
    std::map<WORD, int> mapID;
    for (ServerBodyList::iterator it = g_pServerBodyList->begin();
         it != g_pServerBodyList->end(); ++it)
    {
        SERVER_BODY* pBody = *it;
        if (CompareNoCase(pBody->pModule->szName, "SR_GameServer") == CSTR_EQUAL)
            mapID.insert(std::make_pair(pBody->wID, 0));
    }
    int nIndex = 1;
    for (std::map<WORD, int>::iterator it = mapID.begin(); it != mapID.end(); ++it, ++nIndex)
        g_mapShardGameServerIndex.insert(std::make_pair(it->first, nIndex));
}

// sub_412530
BYTE Game_GetGameServerIndex(WORD wBodyID)
{
    std::map<WORD, int>::iterator it = g_mapShardGameServerIndex.find(wBodyID);
    if (it == g_mapShardGameServerIndex.end())
    {
        BSAssertFail();
        return 0xFF;
    }
    return (BYTE)it->second;
}

// sub_412590
WORD Game_GetGameServerIDByIndex(BYTE byIndex)
{
    BYTE n = 1;
    for (std::map<WORD, int>::iterator it = g_mapShardGameServerIndex.begin();
         it != g_mapShardGameServerIndex.end(); ++it, ++n)
    {
        if (n == byIndex)
            return it->first;
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Construction

CGame::CGame()
    : m_fFrameElapsed(0.0f)
    , m_fFrameTime(0.033333335f)
    , m_nFPS(30)
{
    m_bClosing = 0;
    m_pTownGuard = NULL;
}

CGame::~CGame()
{
    Shutdown();
}

// sub_4129F0
void CGame::Shutdown()
{
    m_bClosing = 1;
    m_mapItem.clear();

    std::list<std::string> lstQuery;
    CollectCharDataQueries(&lstQuery);

    for (BYTE* pLink = GObjList_Begin(&g_GObjListPC); pLink; pLink = GObjList_Next(&g_GObjListPC))
    {
        CGObj* pObj = (CGObj*)(pLink - 0x178);
        if (!pObj)
            BSAssertFail();
        RemoveObject(pObj);
    }

    // The objects left, one by one until the map is empty (or holds an empty slot).
    while (!m_mapObject.empty())
    {
        GameObjectMap::iterator it = m_mapObject.begin();
        CGObj* pObj = it->second;
        m_mapObject.erase(it);
        if (!pObj)
            break;
        RemoveObject(pObj);
    }

    RunCharDataQueries(&lstQuery);
    GameServer_ClearGlobalMap();
    GetSingleton_CMap()->Clear();
    if (!g_pTrainingCampManager)
        BSAssertFail();
    g_pTrainingCampManager->Clear();
}

// ---------------------------------------------------------------------------------------------
// Objects

// sub_4117E0
BOOL CGame::AddObject(CGObj* pObj, DWORD dwID)
{
    if (FindObject(dwID))
        BSAssertFail();
    if (GObj_IsNPCNPC(pObj) == 1)
        m_vecPC.push_back((CGObjPC*)pObj);
    if (FindObject(dwID))
        return FALSE;
    m_mapObject.insert(std::make_pair(dwID, pObj));
    return TRUE;
}

// sub_411780
BOOL CGame::IsGameServerOnline(DWORD dwBodyID)
{
    return std::find(m_vecGameServer.begin(), m_vecGameServer.end(), dwBodyID)
        != m_vecGameServer.end();
}

// sub_411870
CGObjPC* CGame::FindPCByName(const char* pszName)
{
    GamePCNameMap::iterator it = m_mapPCByName.find(std::string(pszName));
    if (it == m_mapPCByName.end())
        return NULL;
    return it->second;
}

// sub_51DD90 (part 43)
CGObjPC* CGame::FindPCByName2(const char* pszName)
{
    GamePCNameMap::iterator it = m_mapPCByName2.find(std::string(pszName));
    if (it == m_mapPCByName2.end())
        return NULL;
    return it->second;
}

// sub_412BE0
void CGame::SetHour(BYTE byHour)
{
    if (byHour >= 23)
        byHour = 23;
    BYTE byMinute = m_Time.GetMinute();
    WORD wDay = m_Time.GetDay();
    m_Time.SetHourField(byHour);
    m_Time.SetTime(wDay, byHour, byMinute);
    m_Map.OnTimeChanged(TRUE);
}

// sub_4116C0
int CGame::CountActiveRegions()
{
    if (!GetSingleton_CGameWorldMgr()->FindWorld(1))
        BSAssertFail();
    CGameWorld* pWorld = GetSingleton_CGameWorldMgr()->FindWorld(1);
    // The world map (+8) is checked; its region map is at +0xC.
    CWorldMap* pMap = pWorld->GetWorldMap();
    if (!pMap)
        BSAssertFail();
    int nCount = 0;
    if (pMap)
    {
        const std::map<DWORD, CRegion*>* pRegions = &pMap->m_mapRegion;
        for (std::map<DWORD, CRegion*>::const_iterator it = pRegions->begin();
             it != pRegions->end(); ++it)
        {
            if (Region_IsActive(it->second) == 1)
                ++nCount;
        }
    }
    return nCount;
}

// ---------------------------------------------------------------------------------------------
// Timer jobs

// sub_41D370: every 10 s of the 1 s job. The count of the period goes into the ring of ten;
// the shown value is always slot 0 of the ring, not the slot just written.
void Game_StoreQueryCounts()
{
    g_adwQueryCountHistory[g_nQueryCountSlot] = g_dwQueryCountSum;
    g_dwQueryCountSum = 0;
    g_dwQueryCountSeconds = 0;
    g_nQueryCountSlot = (g_nQueryCountSlot + 1) % 10;
    g_dwQueryCountShown = g_adwQueryCountHistory[0];
}

// GetTickCount_wrap_2 (0x41D3C0, the record in esi): the end of a timed pass. Adds the time
// since dwStartTick; after dwPeriod passes the average replaces both copies and the sums restart.
void GameTickStat_End(GAME_TICK_STAT* pStat)
{
    DWORD dwElapsed = GetTickCount() - pStat->dwStartTick;
    ++pStat->dwCount;
    pStat->dwSum += dwElapsed;
    if (pStat->dwCount >= pStat->dwPeriod)
    {
        DWORD dwAverage = pStat->dwSum / pStat->dwPeriod;
        pStat->dw00 = 0;
        pStat->dwAverageCopy = dwAverage;
        pStat->dwAverage = dwAverage;
        pStat->dwSum = 0;
        pStat->dwCount = 0;
    }
}

// sub_414140
void CGame::OnTimer_1s()
{
    static DWORD s_dwLastTick = GetTickCount();
    DWORD dwNow = GetTickCount();
    DWORD dwElapsed = dwNow - s_dwLastTick;
    if (!g_pLobby)
        BSAssertFail();
    float fElapsed = (float)((double)dwElapsed / 1000.0);
    Lobby_RemoveStalePlayers(g_pLobby, fElapsed);
    g_dwGameSecondElapsed += dwElapsed;
    if (g_dwGameSecondElapsed >= 1000)
    {
        g_dwQueryCountSum += InterlockedExchange(&g_lQueryCount, 0);
        if (++g_dwQueryCountSeconds >= 10)
            Game_StoreQueryCounts();
        g_dwGameSecondElapsed -= 1000;
    }
    s_dwLastTick = dwNow;
    m_OverlappedJobMgr.Update();
}

// 0x414100
void CGame::OnTimer_AI()
{
    if (!g_pGameAI)
        BSAssertFail();
    GameAI_Update(g_pGameAI);
}

// sub_413FB0
void CGame::OnTimer_10min()
{
    int nCount = (int)m_vecPC.size();
    for (int i = 0; i < nCount; ++i)
    {
        CGObjPC* pPC = m_vecPC[i];
        if (GObjPC_Field1CF0(pPC))
            GObjPC_OnTimer10Min(pPC);
    }

    SYSTEMTIME stPrevious = m_LocalTime;
    GetLocalTime(&m_LocalTime);
    if (stPrevious.wDay != m_LocalTime.wDay)
    {
        // As many steps as the map had players.
        GamePCMap::iterator it = m_mapPCByJID.begin();
        size_t nPlayers = m_mapPCByJID.size();
        for (size_t n = 0; n < nPlayers; ++n, ++it)
            GObjPC_OnDayChanged(it->second);
    }
}

// 0x414120
void CGame::OnTimer_GameWorld()
{
    GetSingleton_CGameWorldMgr()->Update();
}

// MainTimer_BroadcastGuildWarState (0x41af40)
void CGame::OnTimer_GuildWar()
{
    if (!g_pGuildWarManager)
        BSAssertFail();
    GuildWarManager_Broadcast();
}

// sub_414250
void CGame::OnTimer_Weather()
{
    m_Map.OnTimeChanged(FALSE);
}

// ---------------------------------------------------------------------------------------------
// The main loop

// sub_413840
void CGame::Update(float fElapsed)
{
    if (fElapsed == 0.0)
        return;
    if (fElapsed < 0.0)
        fElapsed = 0.0f;
    else if (!(1.0 > fElapsed))
        fElapsed = 1.0f;

    g_fGameUpdateElapsed = g_fGameUpdateElapsed + fElapsed;
    g_fGameSlowElapsed = g_fGameSlowElapsed + fElapsed;
    float fFrame = fElapsed + m_fFrameElapsed;
    m_fFrameElapsed = fFrame;
    if (!(m_fFrameTime > fFrame))
    {
        m_fFrameElapsed = fFrame - m_fFrameTime;
        UpdateObjects();
        Game_Update60C610();
        if (g_bDisplayWindowUpdate && g_pDisplayWindowGame)
            DisplayWindowGame_Update(GetSingleton_CDisplayWindowGame());
        m_Timer.Tick((DWORD)(int)(g_fGameUpdateElapsed * 1000.0));
        GameSchedule_TickAllJobs();
        g_fGameUpdateElapsed = 0.0f;
    }

    if ((int)(m_fFrameTime * 1000.0) >= (int)(g_dwUpdateAverage + g_SlowPassStat.dwAverage)
        || g_fGameSlowElapsed >= 3.0f)
    {
        g_SlowPassStat.dwStartTick = GetTickCount();
        UpdateSlow();
        GameTickStat_End(&g_SlowPassStat);
        g_fGameSlowElapsed = 0.0f;
    }
}

// sub_413B30
void CGame::UpdateObjects()
{
    float fElapsed = g_fGameUpdateElapsed;

    // The network messages of the players.
    g_dwMsgStartTick = GetTickCount();
    try
    {
        for (BYTE* pLink = GObjList_Begin(&g_GObjListPC); pLink; )
        {
            CGObj* pObj = (CGObj*)(pLink - 0x178);
            GObjPC_PumpNetMsg((CGObjPC*)pObj);
            if (GObj_GetState(pObj) == 3)
            {
                GObj_OnRemoveRequested(pObj);
                if (GObjChar_IsPC((CGObjChar*)pObj) == 1)
                {
                    OnPCDisconnected((CGObjPC*)pObj);
                    pLink = GObjList_Next(&g_GObjListPC);
                    continue;
                }
                RemoveObject(pObj);
            }
            pLink = GObjList_Next(&g_GObjListPC);
        }
    }
    catch (...)
    {
        WriteFatalLogPumpNetMsg();
    }
    g_dwMsgTickSum += GetTickCount() - g_dwMsgStartTick;
    if (++g_dwMsgCount >= g_dwMsgAveragePeriod)
    {
        g_dwMsgC669E4 = 0;
        g_dwMsgAverageCopy = g_dwMsgAverage = g_dwMsgTickSum / g_dwMsgAveragePeriod;
        g_dwMsgTickSum = 0;
        g_dwMsgCount = 0;
    }

    // The update of the players.
    g_dwUpdateStartTick = GetTickCount();
    try
    {
        for (BYTE* pLink = GObjList_Begin(&g_GObjListPC); pLink; )
        {
            CGObj* pObj = (CGObj*)(pLink - 0x178);
            if (pObj)
            {
                GObj_Update(pObj, fElapsed);
                if (GObj_GetState(pObj) == 3)
                {
                    GObj_OnRemoveRequested(pObj);
                    if (GObjChar_IsPC((CGObjChar*)pObj) == 1)
                    {
                        OnPCDisconnected((CGObjPC*)pObj);
                        pLink = GObjList_Next(&g_GObjListPC);
                        continue;
                    }
                    RemoveObject(pObj);
                }
            }
            pLink = GObjList_Next(&g_GObjListPC);
        }
    }
    catch (...)
    {
        WriteFatalLogUpdate();
    }

    // The other objects.
    GOBJ_LIST* apList[] = { &g_GObjListA, &g_GObjListC, &g_GObjListB };
    for (int i = 0; i < _countof(apList); ++i)
    {
        for (BYTE* pLink = GObjList_Begin(apList[i]); pLink; pLink = GObjList_Next(apList[i]))
        {
            CGObj* pObj = (CGObj*)(pLink - 0x14C);
            GObj_Update(pObj, fElapsed);
            if (GObj_GetState(pObj) == 3)
                RemoveObject(pObj);
        }
    }

    g_dwUpdateTickSum += GetTickCount() - g_dwUpdateStartTick;
    if (++g_dwUpdateCount >= g_dwUpdateAveragePeriod)
    {
        g_dwUpdateC669C8 = 0;
        g_dwUpdateAverage = g_dwUpdateAverageCopy = g_dwUpdateTickSum / g_dwUpdateAveragePeriod;
        g_dwUpdateTickSum = 0;
        g_dwUpdateCount = 0;
    }
}

// sub_4139B0
void CGame::UpdateItems(float fElapsed)
{
    GameItemMap::iterator it = m_mapItem.begin();
    while (it != m_mapItem.end())
    {
        GameItemMap::iterator itNext = it;
        ++itNext;
        CGItem* pItem = it->second;
        if (!pItem)
        {
            BSAssertFail();
            m_mapItem.erase(it);
            it = itNext;
            continue;
        }
        try
        {
            GObj_Update((CGObj*)pItem, fElapsed);
            BYTE byState = GObj_GetState((CGObj*)pItem);
            if (byState != 2 && byState != 3)
                BSAssertFail();
            if (byState == 3)
            {
                m_mapItem.erase(it);
                if (GItem_Field14C(pItem))
                    BSAssertFail();
                RemoveObject((CGObj*)pItem);
            }
        }
        catch (...)
        {
            m_mapItem.erase(it);
            LogPrintf(0x2000001, "exception occured while updating Item (now erased)");
        }
        it = itNext;
    }
}

// sub_4140B0
void CGame::UpdateSlow()
{
    float fElapsed = g_fGameSlowElapsed;
    m_Time.Restart();
    m_Time.Advance();
    UpdateItems(fElapsed);
    GetSingleton_CQuestManager();
    QuestManager_Update();
}

// ---------------------------------------------------------------------------------------------
// Initialisation

// sub_413590
void CGame::InitializeMonitors()
{
    ServerMonitor_Register(0x3020001, "Obj Count", NewMonitor(ReadObjectCount));
    ServerMonitor_Register(0x3020002, "DBQuery Count", NewMonitor(AgentServer_ReadUserCount));
    ServerMonitor_Register(0x3020003, "Game Update", NewMonitor(ReadUpdateAverage));
    ServerMonitor_Register(0x3020004, "Msg Dispatch", NewMonitor(ReadMsgAverage));
}

// sub_413670
BOOL CGame::LoadInitialResources()
{
    // The data path of the map.
    std::string strPath(g_szGameDataPath);
    strPath.append("\\");

    if (!m_Map.Initialize(strPath.c_str()))
    {
        LogPrintf(0x2000000, "Failed to initialize Map");
        return FALSE;
    }
    LogPrintf(0, "Successfully Map Initialized !!!");
    if (!m_Map.InitializeStructures())
    {
        LogPrintf(0x2000000, "Failed to initialize Buildings");
        return FALSE;
    }
    LogPrintf(0, "All Structures are Initialized !!!");
    if (!g_pGameAI)
        BSAssertFail();
    if (!GameAI_Initialize())
    {
        LogPrintf(0x2000000, "Failed to initialize Game AI");
        return FALSE;
    }
    LogPrintf(0, "Successfully A.I. System Initialized !!!");
    return TRUE;
}

// InitializeGame
BOOL CGame::Initialize()
{
    m_Time.Start();
    GetLocalTime(&m_LocalTime);

    const char* pszLocale = GameConfig_GetValue("LOCALE");
    int nLocale = 0;
    if (pszLocale)
    {
        if (CompareNoCase(pszLocale, "LOCALE_CHINA") == CSTR_EQUAL)
            nLocale = 1;
        else if (CompareNoCase(pszLocale, "LOCALE_KOREA") == CSTR_EQUAL)
            nLocale = 0;
        else if (CompareNoCase(pszLocale, "LOCALE_TAIWAN") == CSTR_EQUAL)
            nLocale = 2;
        else if (!StrCmpI_Locale(pszLocale, "LOCALE_JAPAN"))
            nLocale = 3;
        else if (!StrCmpI_Locale(pszLocale, "LOCALE_ENGLISH"))
            nLocale = 4;
        else if (!StrCmpI_Locale(pszLocale, "LOCALE_VIETNAM"))
            nLocale = 5;
        else
        {
            BSMessageBoxPrintf("Unknown Locale Info!!! [%s]", pszLocale);
            return FALSE;
        }
    }
    m_NameFilter.m_nLanguage = nLocale;

    char szDir[1024] = { 0 };
    _getcwd(szDir, 512);
    std::string strFilter(szDir);
    strFilter.append("\\AbuseFilter.txt", 16);
    if (!m_NameFilter.LoadFromFile(strFilter.c_str()))
    {
        BSMessageBoxPrintf("Can't find AbuseFilter.txt !!!");
        return FALSE;
    }

    Game_CollectGameServerIDs();
    g_wGameServerIndex = Game_GetGameServerIndex(g_pSelfBody->wID);
    GameInit_ParamDefs();
    GameConfig_LoadRates();
    if (g_pC82794 && g_bGObjCountEnabled == 1)
        *(DWORD*)(g_pC82794 + 0xC4) |= 4;

    if (g_GameBufferLarge.pData)
        BSAssertFail();
    ReserveGameBuffer(&g_GameBufferLarge, 10000000);
    ReserveGameBuffer(&g_GameBufferSmall, 10000);

    m_fFrameTime = 0.033333335f;
    m_nFPS = 30;
    if (!g_pManager_D6A9B4)
        BSAssertFail();
    g_pManager_D6A9B4->Initialize();

    if (!m_GObjFactory.Create())
    {
        LogPrintf(0x2000000, "Failed To Create Obj Factory");
        return FALSE;
    }
    if (!GetSingleton_CSiegeFortressMgr()->Initialize())
    {
        LogPrintf(0x1000000, "Initialize Siege Fortress Manager Failed");
        return FALSE;
    }
    LogPrintf(0, "Siege Fortress Manager is successfully initialized");
    if (!GetSingleton_CGameWorldMgr()->Initialize())
    {
        LogPrintf(0x2000000, "Initialize GameWorld Failed!!");
        return FALSE;
    }
    LogPrintf(0, "GameWorld Instance Manager initialized");
    if (!LoadInitialResources())
    {
        LogPrintf(0x2000000, "Failed To Load Initial Resource");
        return FALSE;
    }
    LogPrintf(0, "Initial Resources are successfully loaded");
    if (!OverlappedMsgManager_Create())
    {
        LogPrintf(0x2000000, "Failed To Create Overlapped Msg Manager");
        return FALSE;
    }

    // The weather (time) job: 600000 ms shared by the active regions, 1 .. 120 s.
    int nRegions = CountActiveRegions();
    if (nRegions > 0)
    {
        DWORD dwInterval = 600000 / nRegions;
        if (dwInterval < 1000)
            dwInterval = 1000;
        else if (dwInterval >= 120000)
            dwInterval = 120000;
        m_Timer.Register(dwInterval, this, &CGame::OnTimer_Weather);
    }
    else
    {
        LogPrintf(0x2000000, "there is no region loaded!!!!");
    }

    static const struct
    {
        DWORD           dwInterval;
        GAME_TIMER_FN   pfn;
    }
    s_aJob[] =
    {
        { 1000,     &CGame::OnTimer_1s },
        { 300,      &CGame::OnTimer_AI },
        { 600000,   &CGame::OnTimer_10min },
        { 300,      &CGame::OnTimer_GameWorld },
        { 10000,    &CGame::OnTimer_GuildWar },
    };
    for (int i = 0; i < _countof(s_aJob); ++i)
    {
        GAME_TIMER_JOB job;
        job.dwElapsed = 0;
        job.dwInterval = s_aJob[i].dwInterval;
        job.pObject = this;
        job.pfn = s_aJob[i].pfn;
        m_Timer.AddJob(job);
    }
    LogPrintf(0, "Scheduled Jobs are successfully registered");

    SkillSystem_Initialize();
    LogPrintf(0, "Skill System is successfully initialized");
    GetSingleton_CGMLevelManager();
    SecurityManager_Initialize();
    LogPrintf(0, "Security Manager is successfully initialized");
    GetSingleton_CPartyManager();
    LogPrintf(0, "Party Manager is successfully created");
    GetSingleton_CFMarketManager();
    LogPrintf(0, "FMarket Manager is successfully created");
    GetSingleton_CGuildManager()->Load();
    LogPrintf(0, "Guild Manager is successfully created");
    GetSingleton_CTrainingCampManager()->Load();
    LogPrintf(0, "Training Camp Manager is successfully created");
    Silkmall_Build(GetSingleton_CSilkmall());
    LogPrintf(0, "Silkmall is successfully initialized");
    InitializeMonitors();
    LogPrintf(0, "Server Monitors are successfully initialized");
    QuestManager_Initialize(GetSingleton_CQuestManager());
    LogPrintf(0, "Quest Manager Successfully initialized");
    GetSingleton_CSiegeFortressMgr()->OnGameWorldsCreated();
    LogPrintf(0, "Siege Fortress Manager initialized After CreateGameWorld");

    // The other game servers of the farm that are up already.
    for (ServerBodyList::iterator it = g_pServerBodyList->begin();
         it != g_pServerBodyList->end(); ++it)
    {
        SERVER_BODY* pBody = *it;
        if (pBody->pShard == g_pSelfBody->pShard && pBody->nState == 5 && pBody != g_pSelfBody)
        {
            WORD wBodyID = pBody->wID;
            GetSingleton_CGame()->OnGameServerUp(wBodyID);
            GetSingleton_CMap();
            Map_SetGameServerOnline(pBody->wID, TRUE);
        }
    }

    // The town guard.
    const BYTE* pRefObj;
    {
        std::string strCodeName("NPC_CH_SOLDIER_EM1");
        pRefObj = GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(),
                                                      strCodeName);
    }
    CharData charData;
    CInstanceCOS* pCOS = static_cast<CInstanceCOS*>(
        DBTable_CreateBoundHelper(ShardDB_GetConnAt(GetSingleton_CShardDB(), 7)));
    pCOS->InitData();
    pCOS->SetColumn(&InstanceCOSData::RefCharID, *(const int*)(pRefObj + 0x08));
    pCOS->SetColumn(&InstanceCOSData::HP, *(const int*)(pRefObj + 0x19C));
    pCOS->SetColumn(&InstanceCOSData::MP, *(const int*)(pRefObj + 0x1A0));
    m_pTownGuard = GObjFactory_CreateNPC(1, pCOS, 0, &charData, 1);
    if (!m_pTownGuard)
        LogPrintf(0x2000000, "Can't instantiate town guard [NPC_CH_SOLDIER_MOVE_EM1]");
    // BUG(GS-043): the guard is used after the log even when it could not be made.
    GObj_OnTownGuardCreated((CGObj*)m_pTownGuard);
    charData.Clear();

    g_dwD16208 = g_bEnableScheduleJobLogFatal;
    GameInit_9757C0(g_D161F4);
    GameInit_676490(g_D161F4);

    if (GetSingleton_CMainProcess()->GetShardInfo().bFlagEvent == 1
        && !GetSingleton_CFlagWorldManager()->Initialize())
    {
        LogPrintf(0x2000001, "Check!! Failed to initialize flag world manager");
        return FALSE;
    }
    if (ShardInfo_IsBattleArenaEnabled(&GetSingleton_CMainProcess()->GetShardInfo()) == 1
        && !BattleArenaManager_Initialize(GetSingleton_CBattleArenaManager()))
    {
        LogPrintf(0x2000000, "Check!! Failed to initialize Battle Arena manager");
        return FALSE;
    }

    LogPrintf(0, "InitializeGame() Succeeded!");
    GameInit_60C6C0();
    if (GetSingleton_CMainProcess()->GetShardInfo().bServerEventSystem == 1
        && !GetSingleton_CServerEventMiddleman()->Initialize())
    {
        LogPrintf(0x2000001, "Failed to Initialize ServerEventMiddleman");
        return FALSE;
    }
    return TRUE;
}
