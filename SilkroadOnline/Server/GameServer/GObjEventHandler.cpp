#include "GameServer/GObjEventHandler.h"

#include "ServerCommon/PoolObject.h"
#include "GameServer/GObj.h"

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

void CGObjEventHandler::Release()
{
    PoolObject_Release(this, "CGObjEventHandler");
}

CGObjEventHandlerList* GObjEventHandlerList_New()
{
    return PoolObject_Alloc<CGObjEventHandler>();
}

void GObjEventHandlerList_Delete(CGObjEventHandlerList** ppList)
{
    PoolObject_FreePtr(*ppList);
}
