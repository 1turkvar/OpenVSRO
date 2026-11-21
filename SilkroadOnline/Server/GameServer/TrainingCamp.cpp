#include "GameServer/TrainingCamp.h"

#include <map>

#include "BSNet/Msg.h"
#include "GameServer/GObjPC.h"

namespace
{

const WORD MSG_CAMP_B478_ACK = 0xB478;

// The map +0x20 of the camp manager: CharID -> camp.
typedef std::map<DWORD, CTrainingCampCommon*> TrainingCampCharMap;

inline TrainingCampCharMap& TrainingCampManager_CharMap(CTrainingCampManager* pMgr)
{
    return *(TrainingCampCharMap*)((BYTE*)pMgr + 0x20);
}

// The packet +0x2C of the camp manager (the 0xB478 payload).
inline CMsg* TrainingCampManager_Msg2C(CTrainingCampManager* pMgr)
{
    return *(CMsg**)((BYTE*)pMgr + 0x2C);
}

} // namespace

TrainingCampMember* TrainingCamp_FindMemberByName(CTrainingCampCommon* pCamp,
                                                  const char* pszName)
{
    if (!pszName || lstrlenA(pszName) < 2)
        return NULL;

    for (TrainingCampMemberMap::iterator it = pCamp->m_mapMember.begin();
         it != pCamp->m_mapMember.end(); ++it)
    {
        TrainingCampMember* pMember = it->second;
        const char* pszMember = pMember->m_pRecord->CharName.c_str();
        int nLen = lstrlenA(pszName);
        if (CompareStringA(LOCALE_USER_DEFAULT, NORM_IGNORECASE | NORM_IGNOREKANATYPE, pszMember,
                           lstrlenA(pszMember), pszName, nLen) == CSTR_EQUAL)
            return pMember;
    }
    return NULL;
}

void GObjPC_TrainingCampSub5DEE80(CGObjPC* pPC)
{
    if (!pPC)
        return;
    CTrainingCampCommon* pCamp = pPC->m_pTrainingCamp;
    if (!pCamp)
        return;
    // Slot 224 (GetID64): its low DWORD is the CharID.
    TrainingCampMember* pMember = pCamp->FindMember((DWORD)pPC->GetID64());
    if (pMember)
        pMember->m_pUser = NULL;
}

CTrainingCampCommon* TrainingCampManager_FindCampByChar(CTrainingCampManager* pMgr,
                                                        DWORD dwCharID)
{
    TrainingCampCharMap& map = TrainingCampManager_CharMap(pMgr);
    TrainingCampCharMap::iterator it = map.find(dwCharID);
    if (it == map.end())
        return NULL;
    return it->second;
}

WORD TrainingCampManager_Sub5DF010(CGObjPC* pPC, CTrainingCampManager* pMgr)
{
    CMsg* pMsg = pPC->AllocMsgForPeer(MSG_CAMP_B478_ACK);
    BYTE byResult = 1;
    pMsg->WriteBytes(&byResult, 1);
    pMsg->CopyPayloadFrom(TrainingCampManager_Msg2C(pMgr), 0);
    pPC->SendMsgToPeer(pMsg);
    return 1;
}

// sub_5E1110, sub_5E10B0, sub_5E10E0, sub_5E12A0, sub_5E12D0, sub_5E1300, sub_5E1330, sub_5E1360
template void WaitResponse_SendError<0xB471>(trs_wait_response* pJob, WORD wError);
template void WaitResponse_SendErrorByParam2<0xB474, 0xB473>(trs_wait_response* pJob,
                                                             WORD wError);
template void WaitResponse_SendErrorByParam2<0xB475, 0xB476>(trs_wait_response* pJob,
                                                             WORD wError);
template void WaitResponse_SendError<0xB477>(trs_wait_response* pJob, WORD wError);
template void WaitResponse_SendError<0xB47A>(trs_wait_response* pJob, WORD wError);
template void WaitResponse_SendError<0xB47B>(trs_wait_response* pJob, WORD wError);
template void WaitResponse_SendError<0xB47C>(trs_wait_response* pJob, WORD wError);
template void WaitResponse_SendError<0xB47D>(trs_wait_response* pJob, WORD wError);
