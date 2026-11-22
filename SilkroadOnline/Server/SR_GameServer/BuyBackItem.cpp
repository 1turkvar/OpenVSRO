#include "SR_GameServer/Observer.h"

// sub_429F00
void CPublisher::RemoveObserver(CObserver* pObserver)
{
    ObserverSet::iterator it = m_setObservers.find(pObserver);
    if (it != m_setObservers.end())
        m_setObservers.erase(it);
}

// sub_432A10: the first observer is taken again after every call, so the loop ends only when
// the observers remove themselves.
void CPublisher::DetachAll(DWORD dwArg)
{
    for (;;)
    {
        ObserverSet::iterator it = m_setObservers.begin();
        if (it == m_setObservers.end())
            break;
        (*it)->Detach(dwArg);
    }
    m_setObservers.clear();
}

// CObserver::vf01 (0x429F50)
void CObserver::Detach(DWORD /*dwArg*/)
{
    if (m_pPublisher)
    {
        m_pPublisher->RemoveObserver(this);
        m_pPublisher = NULL;
    }
}

// sub_4F9A30
void CPublisher::AddObserver(CObserver* pObserver)
{
    if (m_setObservers.find(pObserver) == m_setObservers.end())
    {
        pObserver->m_pPublisher = this;
        m_setObservers.insert(pObserver);                           // sub_4FDD00
    }
}
