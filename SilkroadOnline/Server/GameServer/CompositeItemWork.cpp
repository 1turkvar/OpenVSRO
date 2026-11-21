#include "GameServer/CompositeItemWork.h"

#include "GameServer/TimedJob.h"

// 0x653890: the derived constructors call it with the work in eax.
CCompositeItemWork::CCompositeItemWork()
{
    CCompositeItemWork::Reset();
}

// sub_653920
CMsg* CCompositeItemWork::AllocMsg(WORD wOpcode)
{
    return m_pJob->m_pPeer->AllocMsg(wOpcode);
}

// sub_653930
void CCompositeItemWork::SendMsg(CMsg* pMsg)
{
    m_pJob->m_pPeer->SendMsg(pMsg);
}
