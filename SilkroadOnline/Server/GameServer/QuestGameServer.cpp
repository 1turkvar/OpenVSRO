#include "GameServer/QuestGameServer.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>

#include "BSLib/BSDebug.h"
#include "ServerCommon/PoolObject.h"
#include "ServerCommon/ReferenceData.h"         // CReferenceData::m_mapQuest
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "GameServer/Game.h"
#include "GameServer/GameConfig.h"              // g_fExpRatio
#include "GameServer/GameExtern.h"              // GameReferenceData_FindObj(ByCodeName)
#include "GameServer/GameMath.h"                // Region_GetOffset
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"         // GameWorld_FindRegion, GameWorldMgr_SpawnMonster
#include "GameServer/GObjChar.h"
#include "GameServer/GObjPC_Query.h"            // QuestManager_OnQuestDataJob

// ---------------------------------------------------------------------------------------------
// Defined elsewhere

// sub_44B4B0 (GItemExpendable.h): the TypeID of a summonable COS.
BOOL TypeID_Is44B4B0(const WORD* pwTypeID);
// sub_501AC0 (GObjPC_COSManager.h): the row of the key in the map (here the tactics +0x238 of
// the game reference data), NULL without one.
void* RefDataMap238_Find(void* pMap, DWORD dwKey);

// ---------------------------------------------------------------------------------------------
// Provided by GS59: the quest reference manager (g_pQuestManager).

// sub_580900 (code name in ecx, manager pushed): the quest of the code name (ID +04, level
// +24), NULL without one.
const BYTE* QuestManager_FindQuestByCodeName(const char* pszCodeName, Quest::CQuestManager* pMgr);
// sub_57FFE0 (__stdcall manager, the two arguments).
int __stdcall QuestManager_Sub57FFE0(Quest::CQuestManager* pMgr, DWORD dwArg1, DWORD dwArg2);
// sub_580130 (argument in eax, manager pushed).
int QuestManager_Sub580130(DWORD dwArg1, Quest::CQuestManager* pMgr);
// sub_580150 (manager in eax, the two arguments pushed).
int QuestManager_Sub580150(Quest::CQuestManager* pMgr, DWORD dwArg1, DWORD dwArg2);
// sub_5801E0 (manager in eax, argument pushed).
int QuestManager_Sub5801E0(Quest::CQuestManager* pMgr, DWORD dwArg1);
// sub_580240 (manager in eax, the second argument in ebx, the first pushed).
int QuestManager_Sub580240(Quest::CQuestManager* pMgr, DWORD dwArg2, DWORD dwArg1);
// sub_5802D0 (manager in ecx, argument in edi).
int QuestManager_Sub5802D0(Quest::CQuestManager* pMgr, DWORD dwArg1);

namespace
{

typedef CClassLink<CGObjChar> CharLink;

inline CGObjChar* CharFromLink(CharLink* pLink)
{
    return (CGObjChar*)((BYTE*)pLink - FIELD_OFFSET(CGObjChar, m_Link));
}

// An NPC (slot 9) whose code name equals the name (CompareStringA, case-insensitive).
BOOL IsNPCOfCodeName(CGObjChar* pChar, const char* pszCodeName)
{
    if (!pChar->IsNPCNPC())
        return FALSE;
    const char* pszName = pChar->GetCodeName();
    int nLength = lstrlenA(pszCodeName);
    return CompareStringA(0x400, NORM_IGNORECASE | SORT_STRINGSORT, pszName, lstrlenA(pszName),
                          pszCodeName, nLength) == CSTR_EQUAL;
}

// The stack counts of the item on the object (slot 137): kind 2 all of them, kind 1 the count of
// the stack from the slot on (-1: the first), kind 0 the slot of that stack.
inline int InquireItem(IGObj* pObj, DWORD dwItem, int nKind, int nSlot)
{
    return pObj->InquireSameItem(0, dwItem, nKind, nSlot, 1);
}

// Slot 140: the count removed from the stack of the slot; the result (a WORD 1 on success) goes
// to the out parameter, the last argument 1 for the check pass.
inline BOOL DelItem(IGObj* pObj, int nSlot, int nCount, DWORD* pdwResult, int nCheck)
{
    pObj->DelItem_EXT(0, nSlot, nCount, (DWORD)(DWORD_PTR)pdwResult, 0, nCheck);
    return (WORD)*pdwResult == 1;
}

// One pass of slot 47: the count from the stacks of the item in turn.
BOOL DelItemsMode0Pass(IGObj* pObj, DWORD dwItem, int nCount, DWORD* pdwResult, int nCheck)
{
    while (nCount > 0)
    {
        int nStack = InquireItem(pObj, dwItem, 1, -1);
        if (!nStack)
            return FALSE;
        int nSlot = InquireItem(pObj, dwItem, 0, -1);
        if (nStack >= nCount)
            return DelItem(pObj, nSlot, nCount, pdwResult, nCheck);
        if (!DelItem(pObj, nSlot, nStack, pdwResult, nCheck))
            return FALSE;
        nCount -= nStack;
    }
    return TRUE;
}

// One pass of slot 50: the count from the items in turn, each up to what it has, slot by slot.
BOOL DelItemsMode3Pass(IGObj* pObj, const DWORD* pdwItem, int nItemCount, int nCount,
                       DWORD* pdwResult, int nCheck)
{
    for (int i = 0; i < nItemCount; ++i, ++pdwItem)
    {
        if (nCount <= 0)
            break;
        int nHave = InquireItem(pObj, *pdwItem, 2, -1);
        if (!nHave)
            continue;
        int nTake = nCount;
        if (nCount >= nHave)
            nTake = nHave;
        int nSlot = 0;
        while (nTake > 0)
        {
            int nStack = InquireItem(pObj, *pdwItem, 1, nSlot);
            if (!nStack)
                break;
            nSlot = InquireItem(pObj, *pdwItem, 0, nSlot);
            if (nTake > nStack)
            {
                if (!DelItem(pObj, nSlot, nStack, pdwResult, nCheck))
                    return FALSE;
                nTake -= nStack;
            }
            else
            {
                if (!DelItem(pObj, nSlot, nTake, pdwResult, nCheck))
                    return FALSE;
                nTake = 0;
            }
        }
        if (nCount > nHave)
            nCount -= nHave;
        else
            nCount = 0;
    }
    return TRUE;
}

}   // namespace

// ---------------------------------------------------------------------------------------------
// Quest::sTimer

void Quest::sTimer::Release()
{
    PoolObject_Release(this, "sTimer");
}

Quest::sTimer* Quest::Timer_New()
{
    return PoolObject_Alloc<sTimer>();
}

void Quest::Timer_Delete(sTimer** pp)
{
    PoolObject_FreePtr(*pp);
}

// ---------------------------------------------------------------------------------------------
// Quest::CGameServer

Quest::CGameServer::CGameServer()
{
    g_pQuestGameServer = this;
}

int Quest::CGameServer::UpdateTimers()
{
    for (TimerList::iterator it = m_listTimer.begin(); it != m_listTimer.end(); ++it)
    {
        sTimer* pTimer = *it;
        if (GetTick() - pTimer->m_dwLastTick > pTimer->m_dwInterval)
        {
            QuestManager_OnQuestDataJob(GetSingleton_CQuestManager(), pTimer->m_dwQuestID, NULL,
                                        0, NULL, 2, 0);
            pTimer->m_dwLastTick = GetTick();
        }
    }
    return (int)(INT_PTR)&m_listTimer;
}

int Quest::CGameServer::Log(DWORD dwFlags, const char* pszFormat, ...)
{
    char szText[0x400];
    va_list args;
    va_start(args, pszFormat);
    int nLength = _vsnprintf_s(szText, 0x400, 0x3FF, pszFormat, args);
    va_end(args);
    if ((unsigned int)nLength >= 0x400)
    {
        szText[0x3FF] = 0;
        BSAssertFail();
    }
    else if (nLength == 0x3FF)
    {
        szText[0x3FF] = 0;
    }
    // BUG(GS-1151): the formatted text is passed as the format of LogPrintf.
    return LogPrintf(dwFlags, szText);
}

int Quest::CGameServer::AddTimer(DWORD dwQuestID, DWORD dwInterval)
{
    sTimer* pTimer = Timer_New();
    pTimer->m_dwQuestID = dwQuestID;
    pTimer->m_dwInterval = dwInterval;
    pTimer->m_dwLastTick = GetTick();
    int nEax;
    if (m_listTimer.empty())
        nEax = (int)(INT_PTR)m_listTimer.end()._Mynode();
    else
        nEax = (int)(INT_PTR)(--m_listTimer.end())._Mynode();
    m_listTimer.push_back(pTimer);
    return nEax;
}

int Quest::CGameServer::ClearTimers()
{
    for (TimerList::iterator it = m_listTimer.begin(); it != m_listTimer.end(); ++it)
        Timer_Delete(&*it);
    m_listTimer.clear();
    return (int)(INT_PTR)m_listTimer.end()._Mynode();
}

int Quest::CGameServer::Rand()
{
    return rand();
}

// The reference object must be a monster for kind 0 (TypeID 1-2-1-1 .. as the masks say),
// TypeID_Is1_2_1 for kind 1, a summonable COS with an owner for kind 2 (the owner must be a
// player: else an assert and 0); other kinds are not checked. The region of the place must be
// loaded; a place without a cell is resolved first. The angle is in degrees.
int Quest::CGameServer::SpawnMonster(const DWORD* pdwWorldInstance, BYTE byKind,
                                     DWORD dwRefObjID, DWORD dwTacticsID, GOBJ_PLACE place,
                                     DWORD dwAngle, float fRadius, IGObj* pOwner, BYTE byFlags)
{
    const BYTE* pRefObj = GameReferenceData_FindObj(GetSingleton_CGameReferenceData(),
                                                    dwRefObjID);
    if (!pRefObj)
        return 0;
    WORD wTypeID = *(const WORD*)(pRefObj + 0x80);
    if (byKind == 0)
    {
        if (!(wTypeID & 0x02) || (wTypeID & 0x1C) != 0x04 || (wTypeID & 0x60) != 0x40 ||
            (wTypeID & 0x780) != 0x100)
            return 0;
    }
    else if (byKind == 1)
    {
        BOOL bResult = TypeID_Is1_2_1(&wTypeID);
        if (!bResult)
            return bResult;
    }
    else if (byKind == 2)
    {
        if (!TypeID_Is44B4B0(&wTypeID) || !pOwner)
            return 0;
    }

    CGameWorld* pWorld = GameWorldMgr_FindWorld(GetSingleton_CGameWorldMgr(),
                                                (WORD)*pdwWorldInstance);
    // BUG(GS-1150): the world is not checked; a world ID without a world crashes here.
    const BYTE* pRegion = GameWorld_FindRegion(*(void**)((BYTE*)pWorld + 8),
                                               place.wRegionID);
    if (!pRegion || !*(const DWORD*)(pRegion + 0x0C))
        return 0;
    if (!place.dw00)
    {
        GameObjIDAllocator_Assign(g_pCC387C, &place, 0);
        if (!place.dw00)
            return 0;
    }
    void* pTactics = RefDataMap238_Find((BYTE*)GetSingleton_CGameReferenceData() + 0x238,
                                        dwTacticsID);
    float fAngle = (float)((double)(WORD)dwAngle * 0.01745329238474369);
    IGObj* pSpawnOwner = NULL;
    if (byKind == 2)
    {
        pSpawnOwner = pOwner;
        if (!pOwner || !pOwner->IsPC())
        {
            BSAssertFail();
            return 0;
        }
    }
    // The BYTE argument goes out in a DWORD whose upper bytes are left from the TypeID (kinds
    // 0 .. 2) or from the stack.
    return (int)(INT_PTR)GameWorldMgr_SpawnMonster(
        &place, GetSingleton_CGameWorldMgr(), *pdwWorldInstance, (int)(INT_PTR)pSpawnOwner,
        pRefObj, 0, (int)(INT_PTR)pTactics, fAngle, fRadius, (BYTE)(byFlags & 0x0F), 0, 0, 0.0f,
        1);
}

CGObjChar* Quest::CGameServer::FindObject(DWORD dwID)
{
    return Game_FindObjectByID(dwID);
}

CGObjChar* Quest::CGameServer::FindNPCByCodeName(const char* pszCodeName)
{
    for (CharLink* pLink = CharLink::IterFirst(); pLink; pLink = CharLink::IterNext())
    {
        CGObjChar* pChar = CharFromLink(pLink);
        if (IsNPCOfCodeName(pChar, pszCodeName))
            return pChar;
    }
    return NULL;
}

int Quest::CGameServer::FindNPCsByCodeName(const char* pszCodeName,
                                           std::vector<CGObjChar*>* pvecNPC)
{
    pvecNPC->erase(pvecNPC->begin(), pvecNPC->end());
    for (CharLink* pLink = CharLink::IterFirst(); pLink; pLink = CharLink::IterNext())
    {
        CGObjChar* pChar = CharFromLink(pLink);
        if (IsNPCOfCodeName(pChar, pszCodeName))
            pvecNPC->push_back(pChar);
    }
    return (int)pvecNPC->size();
}

DWORD Quest::CGameServer::GetRefObjIDByCodeName(const char* pszCodeName)
{
    std::string strCodeName(pszCodeName);
    const BYTE* pRefObj = GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(),
                                                              strCodeName);
    if (!pRefObj)
        return 0;
    return *(const DWORD*)(pRefObj + 8);
}

DWORD Quest::CGameServer::GetTick()
{
    return ::GetTickCount();
}

int Quest::CGameServer::CompareText(const char* psz1, const char* psz2)
{
    int nLength2 = lstrlenA(psz2);
    return CompareStringA(0x400, 0, psz1, lstrlenA(psz1), psz2, nLength2) - 2;
}

DWORD Quest::CGameServer::GetQuestIDByCodeName(const char* pszCodeName)
{
    const BYTE* pQuest = QuestManager_FindQuestByCodeName(pszCodeName,
                                                          GetSingleton_CQuestManager());
    if (!pQuest)
        return 0;
    return *(const DWORD*)(pQuest + 4);
}

// sub_5793B0 (map in eax, ID pushed) is the find of the map with the value, NULL without one.
const char* Quest::CGameServer::GetQuestName(DWORD dwQuestID)
{
    CReferenceData::RefQuestMap& map =
        ((CReferenceData*)GetSingleton_CGameReferenceData())->m_mapQuest;
    CReferenceData::RefQuestMap::iterator it = map.find(dwQuestID);
    const RefQuest* pQuest = it == map.end() ? NULL : it->second;
    if (!pQuest)
        return "NULL";
    return pQuest->NameString.c_str();
}

// eax: the level in the low byte over the quest pointer, 0 without the quest.
int Quest::CGameServer::GetQuestLevelByCodeName(const char* pszCodeName)
{
    const BYTE* pQuest = QuestManager_FindQuestByCodeName(pszCodeName,
                                                          GetSingleton_CQuestManager());
    if (!pQuest)
        return 0;
    return (int)(((DWORD)(DWORD_PTR)pQuest & ~0xFFu) | pQuest[0x24]);
}

int Quest::CGameServer::FindText(const char* pszText, const char* pszPart)
{
    return (strstr(pszText, pszPart) != NULL) - 1;
}

int Quest::CGameServer::GetGameHour()
{
    return GetSingleton_CGame()->m_Time.m_byHour;
}

// eax: the day in the low WORD over the game pointer.
int Quest::CGameServer::GetGameDay()
{
    CGame* pGame = GetSingleton_CGame();
    return (int)(((DWORD)(DWORD_PTR)pGame & 0xFFFF0000u) | pGame->m_Time.m_wDay);
}

int Quest::CGameServer::DelItems(IGObj* pObj, const DWORD* pdwItem, int nItemCount,
                                 int* pnCount, int nMode, int* pnOut1, int* pnOut2,
                                 BOOL bCheckOnly)
{
    switch (nMode)
    {
    case 0:
        return DelItemsMode0(pObj, pdwItem, nItemCount, pnCount, 0, pnOut1, pnOut2, bCheckOnly);
    case 1:
        return DelItemsMode1(pObj, pdwItem, nItemCount, pnCount, 1, pnOut1, pnOut2, bCheckOnly);
    case 2:
        return DelItemsMode2(pObj, pdwItem, nItemCount, pnCount, 2, pnOut1, pnOut2, bCheckOnly);
    case 3:
        return DelItemsMode3(pObj, pdwItem, nItemCount, pnCount, 3, pnOut1, pnOut2, bCheckOnly);
    default:
        return 0;
    }
}

int Quest::CGameServer::QuestMgrSub57FFE0(DWORD dwArg1, DWORD dwArg2)
{
    return QuestManager_Sub57FFE0(GetSingleton_CQuestManager(), dwArg1, dwArg2);
}

// Region_GetOffset from the first place to the second; the squared length as a float.
BOOL Quest::CGameServer::IsInRange(const GOBJ_PLACE* pPlace1, const GOBJ_PLACE* pPlace2,
                                   DWORD dwDistance)
{
    float afOffset[3];
    Region_GetOffset(afOffset, &pPlace2->x, &pPlace1->x, &pPlace1->wRegionID,
                     &pPlace2->wRegionID);
    float fLengthSq = afOffset[1] * afOffset[1] + afOffset[0] * afOffset[0] +
                      afOffset[2] * afOffset[2];
    return (double)dwDistance >= sqrt(fLengthSq);
}

int Quest::CGameServer::QuestMgrSub580130(DWORD dwArg1)
{
    return QuestManager_Sub580130(dwArg1, GetSingleton_CQuestManager());
}

int Quest::CGameServer::QuestMgrSub580150(DWORD dwArg1, DWORD dwArg2)
{
    return QuestManager_Sub580150(GetSingleton_CQuestManager(), dwArg1, dwArg2);
}

int Quest::CGameServer::QuestMgrSub5801E0(DWORD dwArg1)
{
    return QuestManager_Sub5801E0(GetSingleton_CQuestManager(), dwArg1);
}

// The arguments go to sub_580240 the other way round.
int Quest::CGameServer::QuestMgrSub580240(DWORD dwArg1, DWORD dwArg2)
{
    return QuestManager_Sub580240(GetSingleton_CQuestManager(), dwArg2, dwArg1);
}

int Quest::CGameServer::QuestMgrSub5802D0(DWORD dwArg1)
{
    return QuestManager_Sub5802D0(GetSingleton_CQuestManager(), dwArg1);
}

float* Quest::CGameServer::GetExpRatio()
{
    return &g_fExpRatio;
}

// Only one item (another count is asserted, then the first item is used).
int Quest::CGameServer::DelItemsMode0(IGObj* pObj, const DWORD* pdwItem, int nItemCount,
                                      int* pnCount, int nMode, int* pnOut1, int* pnOut2,
                                      BOOL bCheckOnly)
{
    *pnOut1 = 0;
    *pnOut2 = 0;
    if (!nItemCount)
        return 1;
    if (nItemCount != 1)
        BSAssertFail();
    // The result of slot 140 goes to the stack slot of pnOut2.
    DWORD dwResult = (DWORD)(DWORD_PTR)pnOut2;
    if (!DelItemsMode0Pass(pObj, *pdwItem, *pnCount, &dwResult, 1))
        return 0;
    if (bCheckOnly)
        return 1;
    if (!DelItemsMode0Pass(pObj, *pdwItem, *pnCount, &dwResult, 0))
        return 0;
    *pnOut1 = *pnCount;
    return 1;
}

int Quest::CGameServer::DelItemsMode1(IGObj* pObj, const DWORD* pdwItem, int nItemCount,
                                      int* pnCount, int nMode, int* pnOut1, int* pnOut2,
                                      BOOL bCheckOnly)
{
    *pnOut1 = 0;
    *pnOut2 = 0;
    if (!nItemCount)
        return 1;
    // The result of slot 140 goes to the stack slot of pnOut2.
    DWORD dwResult = (DWORD)(DWORD_PTR)pnOut2;
    for (int i = 0; i < nItemCount; ++i)
    {
        int nHave = InquireItem(pObj, pdwItem[i], 2, -1);
        while (nHave > 0)
        {
            int nStack = InquireItem(pObj, pdwItem[i], 1, -1);
            if (!nStack)
                break;
            int nSlot = InquireItem(pObj, pdwItem[i], 0, -1);
            if (!DelItem(pObj, nSlot, nStack, &dwResult, 1))
                return 0;
            nHave -= nStack;
        }
    }
    if (bCheckOnly)
        return 1;
    for (int i = 0; i < nItemCount; ++i)
    {
        for (;;)
        {
            int nStack = InquireItem(pObj, pdwItem[i], 1, -1);
            if (!nStack)
                break;
            int nSlot = InquireItem(pObj, pdwItem[i], 0, -1);
            if (!DelItem(pObj, nSlot, nStack, &dwResult, 0))
                return 0;
            *pnOut1 += nStack;
        }
    }
    return 1;
}

int Quest::CGameServer::DelItemsMode2(IGObj* pObj, const DWORD* pdwItem, int nItemCount,
                                      int* pnCount, int nMode, int* pnOut1, int* pnOut2,
                                      BOOL bCheckOnly)
{
    *pnOut1 = 0;
    *pnOut2 = 0;
    if (!nItemCount)
        return 1;
    int nMin = 1000;
    int anRemoved[10];
    memset(anRemoved, 0, sizeof(anRemoved));
    // The result of slot 140 goes to the stack slot of pObj.
    DWORD dwResult = (DWORD)(DWORD_PTR)pObj;
    for (int i = 0; i < nItemCount; ++i)
    {
        int nHave = InquireItem(pObj, pdwItem[i], 2, -1);
        int nRemoved = 0;
        while (nHave > 0)
        {
            int nStack = InquireItem(pObj, pdwItem[i], 1, -1);
            if (!nStack)
                break;
            int nSlot = InquireItem(pObj, pdwItem[i], 0, -1);
            if (!DelItem(pObj, nSlot, nStack, &dwResult, 1))
                return 0;
            // BUG(GS-1152): more than 10 items write past the array on the stack.
            anRemoved[i] += nStack;
            nRemoved += nStack;
            nHave -= nStack;
        }
        if (nRemoved < nMin)
            nMin = nRemoved;
    }
    if (bCheckOnly)
        return 1;
    for (int i = 0; i < nItemCount; ++i)
    {
        for (;;)
        {
            int nStack = InquireItem(pObj, pdwItem[i], 1, -1);
            if (!nStack)
                break;
            int nSlot = InquireItem(pObj, pdwItem[i], 0, -1);
            if (!DelItem(pObj, nSlot, nStack, &dwResult, 0))
                return 0;
        }
    }
    if (nMin > 1)
        nMin = 1;
    *pnOut2 = nMin;
    for (int i = 0; i < nItemCount; ++i)
    {
        if (anRemoved[i] > nMin)
            *pnOut1 += anRemoved[i] - nMin;
    }
    return 1;
}

int Quest::CGameServer::DelItemsMode3(IGObj* pObj, const DWORD* pdwItem, int nItemCount,
                                      int* pnCount, int nMode, int* pnOut1, int* pnOut2,
                                      BOOL bCheckOnly)
{
    *pnOut1 = 0;
    *pnOut2 = 0;
    if (!nItemCount)
        return 1;
    // The result of slot 140 goes to the stack slot of pnOut1.
    DWORD dwResult = (DWORD)(DWORD_PTR)pnOut1;
    if (!DelItemsMode3Pass(pObj, pdwItem, nItemCount, *pnCount, &dwResult, 1))
        return 0;
    if (!bCheckOnly && !DelItemsMode3Pass(pObj, pdwItem, nItemCount, *pnCount, &dwResult, 0))
        return 0;
    return 1;
}

// ---------------------------------------------------------------------------------------------
// The objects, in the order of their dynamic initializers (0x57C370 the timer pool, 0x57A9B0
// the game server; atexit 0x57C430 / 0x57AA30).

CChunkAllocatorST<Quest::sTimer> Quest::sTimer::s_Pool(NULL, 0, 500, "sTimer");

Quest::CGameServer* g_pQuestGameServer;
Quest::CGameServer  g_QuestGameServer;
