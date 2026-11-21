#include "GameServer/TimedJob.h"

#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "GameServer/GameWorldExtern.h"     // GObjPC_Disconnect
#include "GameServer/GObjPC.h"

namespace
{

// The answer 0x3206 of sub_653560: {category, 2, result WORD, job ID}.
const WORD MSG_SERVICE_ENTRY_ACK = 0x3206;

void SendServiceEntryAck(ITimedJobPeer* pPeer, CMsg* pMsg, BYTE byCategory, WORD wResult,
                         int nJobID)
{
    BYTE byTwo = 2;
    pMsg->WriteBytes(&byCategory, 1);
    pMsg->WriteBytes(&byTwo, 1);
    pMsg->WriteBytes(&wResult, 2);
    pMsg->WriteBytes(&nJobID, 4);
    pPeer->SendMsg(pMsg);
}

} // namespace

// sub_650930: the float first, then the vftable and the other fields.
CTimedJob::CTimedJob()
{
    m_f0C = 0.0f;
    m_pOwner = NULL;
    m_pRecord = NULL;
    m_pPeer = NULL;
}

// sub_656060: the set iterator is incremented after the slot call (a job that leaves the set in
// slot 12 invalidates it, as in the binary).
std::set<CTimedJob*>* CTimedJobManager::Start()
{
    for (std::set<CTimedJob*>::iterator it = m_setJobs.begin(); it != m_setJobs.end(); ++it)
        (*it)->Start();
    return &m_setJobs;
}

// sub_656500: the vector of kind 7 (+0x84), bound-checked by index like the binary.
void CTimedJobManagerForPC::OnPKStateChanged(int nState)
{
    std::vector<CTimedJob*>& vecJobs = m_avecJobsByKind[7];
    for (size_t i = 0; i < vecJobs.size(); ++i)
        vecJobs[i]->OnOwnerStateChanged(7, nState);
}

// sub_653560: the record's slots 27 (job ID) then 26 (category) are read before the writes.
int CTJ_PremiumKeeper::OnServiceEntryReq(BYTE byValue)
{
    ITimedJobCommonData* pRecord = (ITimedJobCommonData*)m_pRecord;
    BYTE byCurrent = (BYTE)pRecord->GetData4();
    if (pRecord->GetData2() == 0)
    {
        m_f1C = 0.0f;
        m_dw20 = 0;
        CMsg* pMsg = m_pPeer->AllocMsg(MSG_SERVICE_ENTRY_ACK);
        if (!pMsg)
            return 0;
        int nJobID = pRecord->GetJobID();
        BYTE byCategory = pRecord->GetCategory();
        SendServiceEntryAck(m_pPeer, pMsg, byCategory, 0, nJobID);
        return 0;
    }

    if (byValue > 1 || byValue == byCurrent)
    {
        GObjPC_Disconnect((CGObjPC*)m_pOwner, 4);
        return 0;
    }

    WORD wResult;
    if (((CGObjPC*)m_pOwner)->GetTeleportState() == 1)
        wResult = 0x18FC;
    else if (byValue == 0 && Slot15())
        wResult = 0x18FB;
    else
    {
        m_dw20 = 1;
        return 1;
    }

    m_dw20 = 0;
    CMsg* pMsg = m_pPeer->AllocMsg(MSG_SERVICE_ENTRY_ACK);
    if (!pMsg)
        return 0;
    int nJobID = pRecord->GetJobID();
    BYTE byCategory = pRecord->GetCategory();
    SendServiceEntryAck(m_pPeer, pMsg, byCategory, wResult, nJobID);
    return 0;
}
