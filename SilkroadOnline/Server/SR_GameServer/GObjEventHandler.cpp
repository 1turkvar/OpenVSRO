#include "SR_GameServer/GObjEventHandler.h"

#include "BSLib/BSDebug.h"
#include "ServerCommon/PoolObject.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPC_Query.h"

// The pools, in the order of their dynamic initializers (0xACBE20, 0xACBE40, 0xACBE60).
CChunkAllocatorST<sEventHandler> sEventHandler::s_Pool(NULL, 0, 500, "sEventHandler");
CChunkAllocatorST<CGObjEventHandler> CGObjEventHandler::s_Pool(NULL, 0, 500,
                                                               "CGObjEventHandler");
CChunkAllocatorST<CEventHandlerList> CEventHandlerList::s_Pool(NULL, 0, 500,
                                                               "CEventHandlerList");

// ---------------------------------------------------------------------------------------------
// Provided by GS59: sub_5800D0 / sub_5800E0 / sub_5800F0 (manager in eax) jump to slot 0 /
// slot 2 / slot 3 of the object +0x3C of the quest manager with the arguments of the caller
// (the event checks of EventHandler_CanRaise).
int QuestManager_CheckEventSlot0(Quest::CQuestManager* pMgr, DWORD dwID, DWORD dwArg);
int QuestManager_CheckEventSlot2(Quest::CQuestManager* pMgr, DWORD dwID, CGObj* pObj);
int QuestManager_CheckEventSlot3(Quest::CQuestManager* pMgr, DWORD dwID, int nEvent,
                                 DWORD dwArg);

// sub_5804B0 is QuestManager_OnQuestDataJob (GObjPC_Query.h): ID in ecx, the argument of the
// raise in edi, the filter / third argument in ebx; object, event, 0 pushed (0: only the quest
// or event of the ID). Its eax is passed on.
static int RaiseToQuestManager(DWORD dwID, DWORD dwArg, DWORD dwArgEbx, CGObj* pObj,
                               int nEvent)
{
    return QuestManager_OnQuestDataJob(GetSingleton_CQuestManager(), dwID, (CGObjPC*)dwArg,
                                (int)dwArgEbx, static_cast<CGObjPC*>(pObj), nEvent, 0);
}

// ---------------------------------------------------------------------------------------------
// sEventHandler

void sEventHandler::Release()
{
    PoolObject_Release(this, "sEventHandler");
}

sEventHandler* EventHandler_New()
{
    return PoolObject_Alloc<sEventHandler>();
}

void EventHandler_Delete(sEventHandler** ppHandler)
{
    PoolObject_FreePtr(*ppHandler);
}

int EventHandler_CanRaise(int nEvent, CGObj* pObj, DWORD dwID, DWORD dwArg)
{
    if (nEvent != 1 && dwArg != 1 && pObj->IsPC() &&
        1.0f != static_cast<CGObjPC*>(pObj)->m_fDropRate)
    {
        return 0;
    }
    if (dwID >= 10000)
        return 1;

    switch (nEvent)
    {
    case 1:
    case 10:
    case 11:
        return QuestManager_CheckEventSlot2(GetSingleton_CQuestManager(), dwID, pObj);

    case 4:
        for (std::vector<DWORD>::iterator it = g_vecGlobalEventID.begin();
             it != g_vecGlobalEventID.end(); ++it)
        {
            if (*it == dwID)
                return 1;
        }
        return QuestManager_CheckEventSlot0(GetSingleton_CQuestManager(), dwID, dwArg);

    case 6:
        for (std::vector<DWORD>::iterator it = g_vecGlobalEventID.begin();
             it != g_vecGlobalEventID.end(); ++it)
        {
            if (*it == dwID)
                return 1;
        }
        // The object, not the argument, goes to the check of event 6.
        return QuestManager_CheckEventSlot0(GetSingleton_CQuestManager(), dwID, (DWORD)pObj);

    case 9:
    case 15:
    case 21:
        // The raw range of the vector (one first <= last check, then a bounds check per step).
        for (size_t i = 0; i < g_vecGlobalEventID.size(); ++i)
        {
            if (g_vecGlobalEventID[i] == dwID)
                return 1;
        }
        return QuestManager_CheckEventSlot3(GetSingleton_CQuestManager(), dwID, nEvent, dwArg);

    default:
        return 1;
    }
}

// sub_56AFB0 (list in eax; object, event, filter ID, argument pushed): every handler of the list
// whose ID passes the filter (events 4, 6 and 0x35 only for the filter ID, filter 0 for all).
// eax is the address of the list member at the end.
static int EventHandlerList_RaiseAll(CEventHandlerList* pList, CGObj* pObj, int nEvent,
                                     DWORD dwFilterID, DWORD dwArg)
{
    std::list<sEventHandler*>::iterator it = pList->m_listHandler.begin();
    while (it != pList->m_listHandler.end())
    {
        sEventHandler* pHandler = *it;
        if (pHandler->m_dwType != 1)
            BSAssertFail();
        ++it;
        if ((nEvent != 4 && nEvent != 6 && nEvent != 0x35) || dwFilterID == pHandler->m_dwID ||
            dwFilterID == 0)
        {
            if (EventHandler_CanRaise(nEvent, pObj, pHandler->m_dwID, dwArg))
                RaiseToQuestManager(pHandler->m_dwID, dwArg, dwFilterID, pObj, nEvent);
        }
    }
    return (int)(INT_PTR)&pList->m_listHandler;
}

// sub_56B0D0 (object in eax; list, handler, argument 2, argument 3 pushed): the one handler, the
// first time it is found in the list and passes the check. eax: the raise's result; else the
// list's head node (eax before the walk), 0 once the handler was found but failed the check.
static int EventHandlerList_RaiseOne(CEventHandlerList* pList, CGObj* pObj,
                                     sEventHandler* pTarget, DWORD dwArg2, DWORD dwArg3)
{
    int nEax = (int)(INT_PTR)pList->m_listHandler.end()._Mynode();
    for (std::list<sEventHandler*>::iterator it = pList->m_listHandler.begin();
         it != pList->m_listHandler.end(); ++it)
    {
        sEventHandler* pHandler = *it;
        if (pHandler != pTarget)
            continue;
        if (pHandler->m_dwType != 1)
            BSAssertFail();
        nEax = EventHandler_CanRaise((int)pHandler->m_dwEvent, pObj, pHandler->m_dwID, dwArg3);
        if (nEax)
        {
            return RaiseToQuestManager(pHandler->m_dwID, dwArg3, dwArg2, pObj,
                                       (int)pHandler->m_dwEvent);
        }
    }
    return nEax;
}

// ---------------------------------------------------------------------------------------------
// CEventHandlerList

void CEventHandlerList::Release()
{
    PoolObject_Release(this, "CEventHandlerList");
}

BYTE CEventHandlerList::Add(sEventHandler* pHandler)
{
    for (std::list<sEventHandler*>::iterator it = m_listHandler.begin();
         it != m_listHandler.end(); ++it)
    {
        if ((*it)->m_dwID == pHandler->m_dwID)
            return 0;
    }
    m_listHandler.push_back(pHandler);
    return 1;
}

BYTE CEventHandlerList::Remove(sEventHandler* pHandler)
{
    for (std::list<sEventHandler*>::iterator it = m_listHandler.begin();
         it != m_listHandler.end(); ++it)
    {
        if (*it == pHandler)
        {
            m_listHandler.erase(it);
            return 1;
        }
    }
    return 0;
}

CEventHandlerList* EventHandlerList_New()
{
    return PoolObject_Alloc<CEventHandlerList>();
}

void EventHandlerList_Delete(CEventHandlerList** ppList)
{
    PoolObject_FreePtr(*ppList);
}

// ---------------------------------------------------------------------------------------------
// CGObjEventHandler

CGObjEventHandler::CGObjEventHandler()
{
}

CGObjEventHandler::~CGObjEventHandler()
{
}

void CGObjEventHandler::Release()
{
    PoolObject_Release(this, "CGObjEventHandler");
}

void CGObjEventHandler::ClearHandlers()
{
    for (ListMap::iterator it = m_mapList.begin(); it != m_mapList.end(); ++it)
        EventHandlerList_Delete(&it->second);
    m_mapList.clear();

    for (HandlerSet::iterator it = m_setHandler.begin(); it != m_setHandler.end(); ++it)
    {
        sEventHandler* pHandler = *it;
        EventHandler_Delete(&pHandler);
    }
    m_setHandler.clear();
}

CEventHandlerList* CGObjEventHandler::GetList(DWORD dwEvent)
{
    ListMap::iterator it = m_mapList.find(dwEvent);
    if (it != m_mapList.end())
        return it->second;

    CEventHandlerList* pList = EventHandlerList_New();
    if (pList->m_listHandler.size() != 0)
        BSAssertFail();
    m_mapList.insert(ListMap::value_type(dwEvent, pList));
    return pList;
}

CGObjEventHandler* GObjEventHandlerList_New()
{
    return PoolObject_Alloc<CGObjEventHandler>();
}

void GObjEventHandlerList_Delete(CGObjEventHandler** ppList)
{
    PoolObject_FreePtr(*ppList);
}

// sub_56B440 (event in edi; list, type, ID pushed): the handler from the pool goes into the list
// of its event and the set; NULL (handler back to the pool) when the list has one of its ID.
void* GObjEventHandlerList_Register(CGObjEventHandler* pList, DWORD dwType, DWORD dwID,
                                    DWORD dwEvent)
{
    CEventHandlerList* pEventList = pList->GetList(dwEvent);
    sEventHandler* pHandler = EventHandler_New();
    pHandler->m_dwEvent = dwEvent;
    pHandler->m_dwType = dwType;
    pHandler->m_dwID = dwID;
    if (!pEventList->Add(pHandler))
    {
        EventHandler_Delete(&pHandler);
        return NULL;
    }
    pList->m_setHandler.insert(pHandler);
    return pHandler;
}

// sub_56B4B0 (handler in eax, list pushed): the registered handler out of its list and the set,
// back to the pool. eax: 0 for a NULL handler or list, the set's head node when it is not
// registered; after the release the handler when it was not in use, else the pool's Free
// result (the free queue's push or the pool's limit: library internals, 1 here).
int GObjEventHandlerList_Unregister(CGObjEventHandler* pList, DWORD dwHandler)
{
    sEventHandler* pHandler = (sEventHandler*)dwHandler;
    if (!pHandler)
        return 0;
    CGObjEventHandler::HandlerSet::iterator it = pList->m_setHandler.find(pHandler);
    if (it == pList->m_setHandler.end())
        return (int)(INT_PTR)it._Mynode();
    pHandler = *it;
    CEventHandlerList* pEventList = pList->GetList(pHandler->m_dwEvent);
    if (!pEventList)
        return 0;
    pEventList->Remove(pHandler);
    pList->m_setHandler.erase(it);
    int nEax = pHandler->m_bInUse ? 1 : (int)(INT_PTR)pHandler;
    EventHandler_Delete(&pHandler);
    return nEax;
}

// sub_56B570 (event in eax, list in edi; ID, argument 3, argument 4 pushed) -> sub_56B080: the
// list of the event is looked up (made) but not walked: only the ID of the call is raised.
// eax: 0 without a list, the check's 0, else the raise's result (sub_5804B0's eax).
int GObjEventHandlerList_RaiseEvent(CGObjEventHandler* pList, DWORD dwID, DWORD dwEvent,
                                    DWORD dwArg3, DWORD dwArg4)
{
    if (!pList->GetList(dwEvent))
        return 0;
    CGObj* pObj = pList->m_pOwner;
    int nResult = EventHandler_CanRaise((int)dwEvent, pObj, dwID, dwArg4);
    if (nResult)
        return RaiseToQuestManager(dwID, dwArg4, dwArg3, pObj, (int)dwEvent);
    return nResult;
}

// sub_56B540 (list in edi, event in esi; filter ID, argument pushed): every handler of the event.
int GObjEventHandlerList_RaiseEvent2(CGObjEventHandler* pList, int nEvent, int nArg2,
                                     void* pParam)
{
    CEventHandlerList* pEventList = pList->GetList((DWORD)nEvent);
    if (!pEventList)
        return 0;
    return EventHandlerList_RaiseAll(pEventList, pList->m_pOwner, nEvent, (DWORD)nArg2,
                                     (DWORD)pParam);
}

// sub_56B5A0 (list in edi; handler, argument 2, argument 3 pushed): the one registered handler.
// eax: NULL for a NULL handler or list, the set's head node when it is not registered, else
// the result of the walk (EventHandlerList_RaiseOne).
void* GObjEventHandlerList_RaiseEventSingle(CGObjEventHandler* pList, DWORD dwHandler,
                                            DWORD dwArg2, DWORD dwArg3)
{
    sEventHandler* pHandler = (sEventHandler*)dwHandler;
    if (!pHandler)
        return NULL;
    CGObjEventHandler::HandlerSet::iterator it = pList->m_setHandler.find(pHandler);
    if (it == pList->m_setHandler.end())
        return it._Mynode();
    CEventHandlerList* pEventList = pList->GetList((*it)->m_dwEvent);
    if (!pEventList)
        return NULL;
    return (void*)(INT_PTR)EventHandlerList_RaiseOne(pEventList, pList->m_pOwner, pHandler,
                                                     dwArg2, dwArg3);
}
