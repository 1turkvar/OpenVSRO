#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GObjMob.h"

#include <deque>
#include <map>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/EventArg.h"

// EventHandlers.cpp: the leaf functions of the game event handlers (GS88): the handler object
// CEVENTHandler (GObjMob.h) and the handler table CEventHandlers (GObj.h). The rest of both
// classes comes with a later chunk.

// 0xD6A9F0: the event handlers of the game (provided by GS88).
extern CEventHandlers* g_pGlobalEventHandlers;


// GetTickCount_wrap_8 (handler in esi; the constructors of the derived handlers)
CEVENTHandler::CEVENTHandler()
{
    m_dwKind = 3;
    m_dwEvent = 32;
    m_pList = NULL;
    m_pHandlers = NULL;
    m_byActive = 1;
    m_dwTick = GetTickCount();
    m_dwNextTick = 0;
    m_dwInterval = 0;
}

// GetTickCount_wrap_9
DWORD CEVENTHandler::SetTimer(DWORD dwDelay, DWORD dwInterval)
{
    DWORD dwTick = GetTickCount();
    m_dwTick = dwTick;
    m_dwNextTick = dwDelay + dwTick;
    m_dwInterval = dwInterval;
    return m_dwNextTick;
}

// GetTickCount_wrap_10: the callers test al only.
DWORD CEVENTHandler::CheckTimer()
{
    DWORD dwTick = GetTickCount();
    DWORD dwNext = m_dwNextTick;
    m_dwTick = dwTick;
    if (!dwNext)
        return (dwTick & ~0xFFu) | 1;
    if (dwTick < dwNext)
        return dwTick & ~0xFFu;
    DWORD dwInterval = m_dwInterval;
    if (!dwInterval)
        return 1;
    m_dwNextTick = dwInterval + dwNext;
    return (m_dwNextTick & ~0xFFu) | 1;
}

// sub_63D450. The binary returns al; the upper bits of eax are the address of the kind's map
// (empty map) or of a local iterator, which no caller reads.
BOOL CEventHandlers::HasNoHandler(int nKind, int nEvent)
{
    CEventHandlers::HandlerMap& handlers = m_amapHandler[nKind];
    if (handlers.size() == 0)
        return TRUE;
    return handlers.find(nEvent) == handlers.end();
}

// sub_63D070: the handler's list defaults to the table's own links.
int CEventHandlers::AddHandler(int nKind, int nEvent, CEVENTHandler* pHandler, LinkMap* pList)
{
    pHandler->m_dwKind = nKind;
    pHandler->m_dwEvent = nEvent;
    pHandler->m_pHandlers = this;
    m_amapHandler[nKind].insert(std::make_pair(nEvent, pHandler));
    if (pList)
        pHandler->m_pList = pList;
    else
        pHandler->m_pList = &m_mapLink;
    pHandler->m_pList->insert(std::make_pair(this, pHandler));
    return 0;
}

// sub_63D0D0: the checked tree iterators are walked as plain iterators.
int CEventHandlers::RemoveHandler(CEVENTHandler* pHandler, BYTE bUnlink)
{
    if (bUnlink == 1 && pHandler->m_pList)
        pHandler->m_pList->Unlink(pHandler, 0);
    for (int i = 0; i < 3; ++i)
    {
        HandlerMap& handlers = m_amapHandler[i];
        if (!handlers.size())
            continue;
        for (HandlerMap::iterator it = handlers.begin(); it != handlers.end(); ++it)
        {
            CEVENTHandler* pEntry = it->second;
            if (pEntry && pHandler == pEntry)
            {
                pEntry->m_byActive = 0;
                return 0;
            }
        }
    }
    return 2;
}

// sub_63D190: the active handlers of the event are copied into a local deque first, so a
// handler may change the map. Each one runs (slot 1) when its timer is due, with the argument
// rewound (+0x88); 1 stops the loop (0), 3 returns 3, 4 unlinks the handler and returns 4,
// others than 0 / 2 assert.
int CEventHandlers::Fire(int nKind, int nEvent, CEventArg* pArg)
{
    HandlerMap& handlers = m_amapHandler[nKind];
    if (!handlers.size())
        return 2;
    if (handlers.find(nEvent) == handlers.end())
        return 2;
    std::deque<CEVENTHandler*> queue;
    HandlerMap::iterator itEnd = handlers.upper_bound(nEvent);
    for (HandlerMap::iterator it = handlers.lower_bound(nEvent); it != itEnd; ++it)
    {
        CEVENTHandler* pHandler = it->second;
        if (!pHandler)
            BSAssertFail();
        if (pHandler->m_byActive == 1)
            queue.push_back(it->second);
    }
    while (!queue.empty())
    {
        CEVENTHandler* pHandler = queue.front();
        queue.pop_front();
        ((CGameEventArg*)pArg)->m_dwPos = 0;
        if (!pHandler->m_byActive)
            continue;
        int nResult = 2;
        if ((BYTE)pHandler->CheckTimer() == 1)
            nResult = pHandler->Handle((CGameEventArg*)pArg);
        switch (nResult)
        {
        case 0:
        case 2:
            break;
        case 1:
            return 0;
        case 3:
            return 3;
        case 4:
            pHandler->Unlink();
            return 4;
        default:
            BSAssertFail();
            break;
        }
    }
    return 0;
}

// sub_63C360
void CEventHandlerLinks::Unlink(CEVENTHandler* pHandler, BYTE bRemove)
{
    for (iterator it = begin(); it != end(); ++it)
    {
        CEventHandlers* pHandlers = it->first;
        CEVENTHandler* pEntry = it->second;
        if (!pHandlers || !pEntry)
        {
            BSAssertFail();
            continue;
        }
        if (pEntry == pHandler)
        {
            if (bRemove == 1)
                pHandlers->RemoveHandler(pEntry, 0);
            erase(it);
            return;
        }
    }
}

// sub_63C400
void CEventHandlerLinks::UnlinkEvent12()
{
    for (iterator it = begin(); it != end(); ++it)
    {
        CEventHandlers* pHandlers = it->first;
        CEVENTHandler* pEntry = it->second;
        if (!pHandlers || !pEntry)
        {
            BSAssertFail();
            continue;
        }
        if (!pEntry->m_dwKind && pEntry->m_dwEvent == 12)
        {
            pHandlers->RemoveHandler(pEntry, 0);
            erase(it);
            return;
        }
    }
}

// sub_63E5D0: push eax (the event), eax = the pushed kind, call sub_63D450.
BOOL CEventHandlers::HasNoHandlerOfEvent(int nEvent, int nKind)
{
    return HasNoHandler(nKind, nEvent);
}

// sub_63D4A0: the global handlers (sub_63E5D0, the pointer is not checked), then the own ones
// (the check of sub_63D450 inlined). al as in HasNoHandler.
BOOL CEventHandlers::IsEventBlocked(int nKind, int nEvent)
{
    BOOL bResult = g_pGlobalEventHandlers->HasNoHandlerOfEvent(nEvent, nKind);
    if (!bResult)
        return bResult;
    return HasNoHandler(nKind, nEvent);
}

// sub_63C4A0. The links are walked with checked iterators; erase returns the next one. The
// final clear finds an empty tree (it frees the nodes the loop left, none).
void CEventHandlerLinks::RemoveAll()
{
    iterator it = begin();
    while (it != end())
    {
        CEventHandlers* pHandlers = it->first;
        CEVENTHandler* pEntry = it->second;
        if (!pHandlers)
            BSAssertFail();
        else if (!pEntry)
            BSAssertFail();
        else
            pHandlers->RemoveHandler(pEntry, 0);
        it = erase(it);
    }
    clear();
}

// sub_63CD60: RemoveAll, then the multimap destructor (sub_63CDC0).
CEventHandlerLinks::~CEventHandlerLinks()
{
    RemoveAll();
}

// sub_63E560. 0..2 and 3 come back unchanged; a higher result asserts and is returned too.
int CEventHandlers::FireChecked(int nKind, int nEvent, CEventArg* pArg)
{
    unsigned int nResult = (unsigned int)Fire(nKind, nEvent, pArg);
    if (nResult > 2 && nResult != 3)
        BSAssertFail();
    return (int)nResult;
}
