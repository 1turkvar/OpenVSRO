#include "SR_GameServer/CompositeItemWork.h"

#include "ServerCommon/InstanceRecords.h"        // ITimedJobCommonData
#include "SR_GameServer/TimedJobManager.h"

// 0x653890: the derived constructors call it with the work in eax.
CCompositeItemWork::CCompositeItemWork()
{
    CCompositeItemWork::Reset();
}

// CCompositeItemWork::vf02
void CCompositeItemWork::AddValue(float fValue)
{
    m_fValue = fValue + m_fValue;
}

// CCompositeItemWork::vf03
void CCompositeItemWork::Reset()
{
    m_pJob = NULL;
    m_fValue = 0.0f;
    m_dw0C = 1;
    m_f04 = 3600.0f;                                        // flt_B45BA8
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

// sub_653F70
DWORD CCompositeItemWork::GetRemainCount()
{
    return (DWORD)m_pJob->GetRecord()->GetData5() >> 16;
}

// sub_653F90
DWORD CCompositeItemWork::GetMaxCount()
{
    return (DWORD)m_pJob->GetRecord()->GetData5();
}

// sub_653F20
void CCompositeItemWork::UseOnce()
{
    ITimedJobCommonData* pRecord = m_pJob->GetRecord();
    WORD wRemain = (WORD)((DWORD)pRecord->GetData5() >> 16);
    WORD wMax = (WORD)pRecord->GetData5();
    if (wRemain)
        --wRemain;
    pRecord->SetData5((int)(wMax | ((DWORD)wRemain << 16)));
}

// CCompositeItemWork::vf05 (0x6505E0, TJ_PenaltyKeeper.obj by the address): the job is
// asserted, then tested again.
BOOL CCompositeItemWork::BuildInsertQuery(std::string* pstrQuery)
{
    if (m_pJob)
        return m_pJob->BuildInsertQuery(pstrQuery);
    BSAssertFail();
    if (m_pJob)
        return m_pJob->BuildInsertQuery(pstrQuery);
    return FALSE;
}

// CCompositeItemWork::vf06
BOOL CCompositeItemWork::BuildDeleteQuery(std::string* pstrQuery)
{
    if (m_pJob)
        return m_pJob->BuildDeleteQuery(pstrQuery);
    BSAssertFail();
    if (m_pJob)
        return m_pJob->BuildDeleteQuery(pstrQuery);
    return FALSE;
}
