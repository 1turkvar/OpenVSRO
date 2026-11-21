#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>

#include "BSLib/ChunkAllocator.h"

class CGObj;

// GObjEventHandler.cpp: the pooled event handlers of a game object (CGObj +0x144, slots
// 78 .. 83): sEventHandler (one registration), CEventHandlerList (the handlers of one event) and
// CGObjEventHandler (the lists of an object, GObj.h calls it CGObjEventHandlerList). This part
// has the pool getters / releases and the list edits; the registration and the raise of the
// events, the maps of CGObjEventHandler and the pools themselves are GS56's.

// sEventHandler (vftable 0xAFA610, 1 slot, 0x14 bytes).
struct sEventHandler
{
    // sEventHandler::vf00 (0x56AB90): back to the pool; logged and asserted when it is there
    // already.
    virtual void Release();                                                 // 0

    // Nothing is reset when a handler goes back to the pool.
    void ResetForPool()
    {
    }

    BYTE        m_bInUse;           // +04
    BYTE        m_ab05[3];          // +05
    DWORD       m_dw08;             // +08 Provided by GS56
    DWORD       m_dwID;             // +0C a list holds one handler of an ID
    DWORD       m_dw10;             // +10 Provided by GS56

    // Provided by GS56 (0xCE2268 "sEventHandler", the block constructor sEventHandler::ctor
    // 0x56D430).
    static CChunkAllocatorST<sEventHandler> s_Pool;
};

C_ASSERT(FIELD_OFFSET(sEventHandler, m_dwID) == 0x0C);
C_ASSERT(sizeof(sEventHandler) == 0x14);

// CEventHandlerList (vftable 0xAFA618, 1 slot): the handlers of one event.
class CEventHandlerList
{
public:
    // CEventHandlerList::vf00 (0x56ACA0): the list emptied, back to the pool; logged and
    // asserted when it is there already.
    virtual void Release();                                                 // 0

    // The reset of Release before the list goes back to the pool.
    void ResetForPool()
    {
        m_listHandler.clear();
    }

    // sub_56ACE0 (list in eax): appends the handler; 0 when the list has one of its ID.
    BYTE Add(sEventHandler* pHandler);
    // sub_56AD50 (list in eax, handler in edx): removes the handler; 0 when it is not there.
    BYTE Remove(sEventHandler* pHandler);

    std::list<sEventHandler*>   m_listHandler;  // +04
    BYTE                        m_bInUse;       // +10

    // Provided by GS56 ("CEventHandlerList", the pool's constructor sub_56C190).
    static CChunkAllocatorST<CEventHandlerList> s_Pool;
};

C_ASSERT(FIELD_OFFSET(CEventHandlerList, m_bInUse) == 0x10);

// CGObjEventHandler (vftable 0xAFA620, 2 slots): the event handler lists of a game object.
class CGObjEventHandler
{
public:
    // CGObjEventHandler::vf00 (0x56AC00): the handlers released (ClearHandlers), back to the
    // pool; logged and asserted when it is there already.
    virtual void Release();                                                 // 0
    // Provided by GS56 (CGObjEventHandler::vector_deleting_dtor 0x56DD70).
    virtual ~CGObjEventHandler();                                           // 1

    // The reset of Release before the object goes back to the pool.
    void ResetForPool()
    {
        ClearHandlers();
    }

    // Provided by GS56 (sub_56B2F0, __stdcall): every list of the maps released, the maps
    // emptied.
    void ClearHandlers();

    BYTE        m_bInUse;           // +04
    BYTE        m_ab05[3];          // +05
    CGObj*      m_pOwner;           // +08 (GObjEventHandlerList_SetOwner)
    // +0C, +18: the maps of the lists, Provided by GS56.

    // Provided by GS56 ("CGObjEventHandler", the pool's constructor sub_56BF10).
    static CChunkAllocatorST<CGObjEventHandler> s_Pool;
};

C_ASSERT(FIELD_OFFSET(CGObjEventHandler, m_pOwner) == 0x08);

// sub_56AB60 (__thiscall, this unused): a handler of the pool, marked in use.
sEventHandler* EventHandler_New();
// sub_56AB70 (the pointer in esi): a handler in use goes back to the pool; *ppHandler = NULL.
void EventHandler_Delete(sEventHandler** ppHandler);
// sub_56AC40: a list of the pool (the pool's Alloc inlined), marked in use.
CEventHandlerList* EventHandlerList_New();
// sub_56AC70 (the pointer in edi): a list in use is emptied and goes back to the pool;
// *ppList = NULL.
void EventHandlerList_Delete(CEventHandlerList** ppList);
