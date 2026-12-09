#include "SR_GameServer/BuffCharacterStatusForPet.h"

#include "SR_GameServer/GObjPC.h"

// ---------------------------------------------------------------------------------------------
// CBuffCharacterStatusForPet (chunk 76)

namespace
{

const WORD MSG_PET_INVENTORY_SIZE   = 0x30C9;

inline ITimedJobCommonData* BuffJobRecord(CTimedJob* pJob)
{
    return (ITimedJobCommonData*)pJob->m_pRecord;
}

} // namespace

// CBuffCharacterStatusForPet::vf01. The old size (the int at the storage's +0x20) is read
// before Data3; the slots from it to the new size follow the header through g_PCDataStream.
int CBuffCharacterStatusForPet::Slot01()
{
    int nResult = CBuffCharacterStatus::Slot01();
    nResult = BuffJobRecord(m_pJob)->GetData2() - 1;
    if (nResult)
        return nResult;
    CGObjChar* pPet = static_cast<CGObjChar*>(m_pJob->m_pOwner);
    CGStorage* pInventory = &pPet->m_Inventory;
    int nOldSize = pInventory->m_nSize;
    BYTE byAdd = (BYTE)BuffJobRecord(m_pJob)->GetData3();
    pInventory->SetSize((BYTE)(nOldSize + byAdd));
    CTimedJobManager* pMgr =
        reinterpret_cast<CTimedJobManager*>(static_cast<CGObjChar*>(m_pJob->m_pOwner)->vf374());
    CMsg* pMsg = pMgr->AllocMsg(MSG_PET_INVENTORY_SIZE);
    if (!pMsg)
        return 0;
    BYTE bySize = (BYTE)pInventory->m_nSize;
    BYTE byKind = 2;
    DWORD dwGameID = static_cast<CGObj*>(m_pJob->m_pOwner)->GetGameID();
    pMsg->WriteBytes(&dwGameID, 4);
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&bySize, 1);
    CMsgStream& stream = g_PCDataStream;
    new (&stream) CMsgStream(pMsg);
    pInventory->WriteRangeToPCData(nOldSize, pInventory->m_nSize);
    stream.Detach(pMsg);
    pMgr->SendMsg(pMsg);
    return 0;
}

// CBuffCharacterStatusForPet::vf04. The difference is a BYTE; the size compare is signed.
int CBuffCharacterStatusForPet::Slot04()
{
    CBuffCharacterStatus::Slot04();
    if (BuffJobRecord(m_pJob)->GetData2() != 1)
        return 0;
    CGObjChar* pPet = static_cast<CGObjChar*>(m_pJob->m_pOwner);
    CGStorage* pInventory = &pPet->m_Inventory;
    BYTE bySize = (BYTE)pInventory->m_nSize;
    BYTE bySub = (BYTE)BuffJobRecord(m_pJob)->GetData3();
    if (bySize <= bySub)
    {
        BSAssertFail();
        return 0;
    }
    BYTE byDiff = (BYTE)(bySize - bySub);
    if (pInventory->m_nSize >= (int)byDiff)
        pInventory->m_nSize -= byDiff;
    else
        pInventory->m_nSize = 0;
    return 0;
}

// CBuffCharacterStatusForPet::vf05
BOOL CBuffCharacterStatusForPet::BuildInsertQuery(std::string* pstrQuery)
{
    return CTimedJob::BuildPetInsertQuery(m_pJob, pstrQuery);
}

// CBuffCharacterStatusForPet::vf06 (chunk 110): CTimedJob::BuildPetDeleteQuery of the job.
BOOL CBuffCharacterStatusForPet::BuildDeleteQuery(std::string* pstrQuery)
{
    return CTimedJob::BuildPetDeleteQuery(m_pJob, pstrQuery);
}
