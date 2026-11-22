#include "SR_GameServer/UsedItemLimit.h"

#include "ServerCommon/InstanceRecords.h"        // ITimedJobCommonData
#include "SR_GameServer/TJ_PenaltyKeeper.h"
#include "SR_GameServer/TJ_PremiumKeeper.h"
#include "SR_GameServer/TJ_CharParamKeeper.h"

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

namespace
{

inline ITimedJobCommonData* WorkRecord(CTimedJob* pJob)
{
    return (ITimedJobCommonData*)pJob->m_pRecord;
}

} // namespace

// sub_653F70
DWORD CCompositeItemWork::GetRemainCount()
{
    return (DWORD)WorkRecord(m_pJob)->GetData5() >> 16;
}

// sub_653F90
DWORD CCompositeItemWork::GetMaxCount()
{
    return (DWORD)WorkRecord(m_pJob)->GetData5();
}

// sub_653F20
void CCompositeItemWork::UseOnce()
{
    ITimedJobCommonData* pRecord = WorkRecord(m_pJob);
    WORD wRemain = (WORD)((DWORD)pRecord->GetData5() >> 16);
    WORD wMax = (WORD)pRecord->GetData5();
    if (wRemain)
        --wRemain;
    pRecord->SetData5((int)(wMax | ((DWORD)wRemain << 16)));
}
