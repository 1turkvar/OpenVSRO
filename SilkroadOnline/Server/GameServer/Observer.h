#pragma once

#include <windows.h>
#include <set>

#include "BSLib/BSDebug.h"

class CObserver;
class CGObjChar;

// The object the observers are registered with (RTTI CPublisher, vftable 0xAE0BD8, 0x14 bytes):
// a member of the relation manager of a character (CGObjRelationMgr + 0x18).
class CPublisher
{
public:
    typedef std::set<CObserver*> ObserverSet;

    // sub_432960 (__stdcall)
    CPublisher()
    {
        m_pOwner = NULL;
    }
    // sub_4329C0 (deleting destructor vf00 0x432a80): only the set is destroyed.
    virtual ~CPublisher() {}                                                // 0

    // sub_429F00 (object in eax, observer pushed): removes the observer when it is registered.
    void RemoveObserver(CObserver* pObserver);
    // sub_432A10 (object in eax, argument in ebx): every observer leaves (slot 1 with the
    // argument; that removes it from the set), then the set is emptied.
    void DetachAll(DWORD dwArg);
    // sub_4F9A30 (publisher in edi, observer pushed; sub_4F9A90, sub_4FBAE0): an observer that
    // is not registered yet observes the publisher.
    void AddObserver(CObserver* pObserver);

public:
    CGObjChar*      m_pOwner;       // +04 the character of the relation manager
    ObserverSet     m_setObservers; // +08
};

C_ASSERT(FIELD_OFFSET(CPublisher, m_pOwner) == 0x04);
C_ASSERT(FIELD_OFFSET(CPublisher, m_setObservers) == 0x08);
C_ASSERT(sizeof(CPublisher) == 0x14);

// The base of the observers (vftable 0xAE0BE0; CGObjRelation derives from it).
class CObserver
{
public:
    // Inlined in CGObjRelation::ctor (0x432ca0).
    CObserver()
    {
        m_pOwner = NULL;
        m_pPublisher = NULL;
    }
    // CObserver::scalar_deleting_dtor (0x432940): stores the vtable only (no detach).
    virtual ~CObserver() {}                                                 // 0
    // CObserver::vf01 (0x429F50): leaves the publisher it observes; the argument is not used.
    virtual void Detach(DWORD dwArg);                                       // 1
    // Slot 2 (pure): the publisher's character notifies the observer.
    virtual void OnNotify(CGObjChar* pSource, DWORD dwFlags) = 0;           // 2

public:
    CGObjChar*      m_pOwner;       // +04 the character the observer belongs to
    CPublisher*     m_pPublisher;   // +08
};

C_ASSERT(FIELD_OFFSET(CObserver, m_pOwner) == 0x04);
C_ASSERT(FIELD_OFFSET(CObserver, m_pPublisher) == 0x08);
