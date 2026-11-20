#include "GameServer/Observer.h"

// sub_429F00
void CObservable::RemoveObserver(CObserver* pObserver)
{
    ObserverSet::iterator it = m_setObservers.find(pObserver);
    if (it != m_setObservers.end())
        m_setObservers.erase(it);
}

// CObserver::vf01 (0x429F50)
void CObserver::Detach(DWORD /*dwUnused*/)
{
    if (m_pObservable)
    {
        m_pObservable->RemoveObserver(this);
        m_pObservable = NULL;
    }
}
