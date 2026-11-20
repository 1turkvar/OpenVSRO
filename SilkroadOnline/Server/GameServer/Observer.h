#pragma once

#include <windows.h>
#include <set>

#include "BSLib/BSDebug.h"

class CObserver;

// The object the observers are registered with (the relation manager of CGObjRelation; its own
// part, GS7, fixes the members before +08 and the registration).
class CObservable
{
public:
    typedef std::set<CObserver*> ObserverSet;

    // sub_429F00 (object in eax, observer pushed): removes the observer when it is registered.
    void RemoveObserver(CObserver* pObserver);

public:
    DWORD           m_adw00[2];     // +00 provided by GS7
    ObserverSet     m_setObservers; // +08
};

C_ASSERT(FIELD_OFFSET(CObservable, m_setObservers) == 0x08);

// The base of the observers (vftable 0xAE0BE0; CGObjRelation derives from it).
class CObserver
{
public:
    // CObserver::scalar_deleting_dtor (0x432940, GS7)
    virtual ~CObserver();                                                   // 0
    // CObserver::vf01 (0x429F50): leaves the object it observes; the argument is not used.
    virtual void Detach(DWORD dwUnused);                                    // 1
    virtual void OnNotify() = 0;                                            // 2 (name open)

public:
    DWORD           m_dw04;         // +04 provided by GS7
    CObservable*    m_pObservable;  // +08
};

C_ASSERT(FIELD_OFFSET(CObserver, m_pObservable) == 0x08);
