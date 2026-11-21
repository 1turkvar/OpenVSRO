#include "GameServer/GObj.h"
#include "GameServer/GObjMob.h"

#include <map>

// EventHandlers.cpp: the leaf functions of the game event handlers (GS88): the handler object
// CEVENTHandler (GObjMob.h) and the handler table CEventHandlers (GObj.h). The rest of both
// classes comes with a later chunk.

// 0xD6A9F0: the event handlers of the game (provided by GS88).
extern CEventHandlers* g_pGlobalEventHandlers;

namespace
{

// The three handler maps of CEventHandlers (+0x04, +0x10, +0x1C), one per kind, keyed by the
// event. Only find and size are used here; the mapped type comes with the owner of the class
// (sub_63D070 adds the handlers).
typedef std::map<int, void*> EventHandlerMap;

inline EventHandlerMap& EventHandlers_Map(CEventHandlers* pHandlers, int nKind)
{
    return *(EventHandlerMap*)((BYTE*)pHandlers + 4 + 12 * nKind);
}

} // namespace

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
    EventHandlerMap& handlers = EventHandlers_Map(this, nKind);
    if (handlers.size() == 0)
        return TRUE;
    return handlers.find(nEvent) == handlers.end();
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
