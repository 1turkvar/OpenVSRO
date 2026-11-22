#include "GameServer/GObjPC.h"

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RecordT.h"
#include "ServerCommon/TrainingCampCommon.h"
#include "GameServer/AQGameJobs.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/GItemExpendable.h"
#include "GameServer/GObj.h"
#include "GameServer/GObjPCProvidedB.h"
#include "GameServer/GObjPCRecord.h"        // Timestamp_GetSpanToNow
#include "GameServer/GObjPCState.h"
#include "GameServer/GObjPC_Social.h"       // GObjPC_GetTrainingCampID
#include "GameServer/OpenMarket.h"
#include "GameServer/TrainingCamp.h"

// GObjPC_TrainingCamp.cpp: the training camp (academy) of a player: the buffs of his member
// (0x3C82, 0xB483), the experience save-up buff, and the checks of the camp requests (the error
// codes 0x6806 .. 0x6824).

namespace
{

// The member of the player in his camp, NULL without a camp or member.
TrainingCampMember* FindOwnMember(CGObjPC* pPC)
{
    if (!pPC->m_pTrainingCamp)
        return NULL;
    return pPC->m_pTrainingCamp->FindMember((DWORD)pPC->GetID64());
}

// The minutes left of the 1440 of a buff started at the stamp (0 when they are over).
int MinutesLeft(const TIMESTAMP_STRUCT& stamp)
{
    TIMESTAMP_STRUCT start = stamp;
    LONG nMinutes = Timestamp_GetSpanToNow(2, &start);
    if (nMinutes < 1440)
        return 1440 - nMinutes;
    return 0;
}

inline GOBJ_SERVICE_SET* ServiceSet(CGObjPC* pPC)
{
    return (GOBJ_SERVICE_SET*)&pPC->m_TimedJobMgr;
}

} // namespace

// ---------------------------------------------------------------------------------------------
// The buffs

// sub_4E4410 (player in esi, kind pushed; CGObjPC::vf391, sub_4E4170, sub_4E4340): the manager
// takes the buff kind for the player (sub_5E1870); a buff without donor (5, 8, 9) sends 0x3C82
// with the kind, any other kind also the minutes left and the points of the save-up buff (slot
// 0 of his member; nothing without one).
void GObjPC_Sub4E4410(CGObjPC* pPC, BYTE byKind)
{
    if (!g_pTrainingCampManager)
        BSAssertFail();
    CTrainingCampManager* pMgr = g_pTrainingCampManager;
    if (!pMgr->OnSaveUpBuffChanged((DWORD)pPC->GetID64(), byKind))
        return;
    if (TrainingCamp_IsBuffWithoutDonor(byKind) == 1)
    {
        CMsg* pMsg = pPC->AllocMsgForPeer(0x3C82);
        pMsg->WriteBytes(&byKind, 1);
        pPC->SendMsgToPeer(pMsg);
        return;
    }
    if (!pPC->m_pTrainingCamp)
        return;
    TrainingCampMember* pMember = pPC->m_pTrainingCamp->FindMember((DWORD)pPC->GetID64());
    if (!pMember)
        return;
    TrainingCampMemberBuffData* pBuff = TrainingCampMember_GetSaveUpBuff(pMember);
    if (!pBuff || !pBuff->m_pRecord)
        return;
    int nLeft = MinutesLeft(pBuff->m_pRecord->StartingTime);
    CMsg* pMsg = pPC->AllocMsgForPeer(0x3C82);
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&nLeft, 4);
    pMsg->WriteBytes(&pBuff->m_pRecord->RemainBuffPoint, 4);
    pPC->SendMsgToPeer(pMsg);
}

// sub_4E4580 (player in eax; kind, value, donor pushed; CGObjPC::vf391, sub_4E4170, the 0x7C85
// packet): the manager handles the buff of the donor (sub_5E1E50); when it did, 0xB483 with the
// kind, 1, its result, the donor and the value.
void GObjPC_4E4580(CGObjPC* pPC, int nKind, DWORD dwValue, DWORD dwDonor)
{
    DWORD dwResult = 0;
    if (!g_pTrainingCampManager)
        BSAssertFail();
    if (!TrainingCampManager_Sub5E1E50(g_pTrainingCampManager, nKind, dwValue, dwDonor,
                                       &dwResult))
        return;
    CMsg* pMsg = pPC->AllocMsgForPeer(0xB483);
    BYTE byKind = (BYTE)nKind;
    BYTE byOne = 1;
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&byOne, 1);
    pMsg->WriteBytes(&dwResult, 4);
    pMsg->WriteBytes(&dwDonor, 4);
    pMsg->WriteBytes(&dwValue, 4);
    pPC->SendMsgToPeer(pMsg);
}

// sub_4E4170 (player in eax; sub_4E4D90, the level change): a trainee ends his save-up buff
// (kind 8 for a member with buff 1 / 2) and, once per buff slot, the first donor buff of type 4
// (sub_4E4580 kind 8). The camp and the member are not checked.
void GObjPC_Sub4E4170(CGObjPC* pPC)
{
    TrainingCampMember* pMember = pPC->m_pTrainingCamp->FindMember((DWORD)pPC->GetID64());
    if (pMember->IsTrainee() != 1)
        return;
    if (pMember->m_dwBuffType12 == 1)
        GObjPC_Sub4E4410(pPC, 8);
    for (DWORD i = 0; i < (DWORD)Vector3C_Size(pMember); ++i)
    {
        TrainingCampMemberBuffData* pBuff = TrainingCampMember_FindDonorBuff(pMember);
        if (pBuff)
            GObjPC_4E4580(pPC, 8, 0, pBuff->m_pRecord->DonorCharID);
    }
}

// sub_4E4250 (player in eax, experience in edi; sub_4E41F0): a trainee's save-up buff takes the
// experience into its points (group 4); *pnExp becomes the new points.
void GObjPC_SaveUpExp(CGObjPC* pPC, int* pnExp)
{
    if (!pPC->m_pTrainingCamp)
        return;
    TrainingCampMember* pMember = pPC->m_pTrainingCamp->FindMember((DWORD)pPC->GetID64());
    if (!pMember)
        return;
    if (!pMember->IsTrainee())
        return;
    TrainingCampMemberBuffData* pBuff = TrainingCampMember_GetSaveUpBuff(pMember);
    if (!pBuff)
        return;
    CInstanceTrainingCampBuffStatus* pRec = pBuff->m_pRecord;
    DBRecord_SetColumn(pRec, CInstanceTrainingCampBuffStatus::s_TableInfo, pRec->RemainBuffPoint,
                       pRec->RemainBuffPoint + *pnExp, 4);
    *pnExp = pBuff->m_pRecord->RemainBuffPoint;
}

// sub_4E42B0 (player in eax, three outs pushed; sub_4E41F0): the first donor buff of a leader or
// trainee gives up to 10 points (the record keeps the rest, group 4): *pnLeft the points left,
// *pnTaken the points taken, *pdwDonor the donor.
void GObjPC_TakeDonorBuffPoints(CGObjPC* pPC, int* pnLeft, int* pnTaken, DWORD* pdwDonor)
{
    if (!pPC->m_pTrainingCamp)
        return;
    TrainingCampMember* pMember = pPC->m_pTrainingCamp->FindMember((DWORD)pPC->GetID64());
    if (!pMember)
        return;
    if (!pMember->IsLeader() && !pMember->IsTrainee())
        return;
    TrainingCampMemberBuffData* pBuff = TrainingCampMember_FindDonorBuff(pMember);
    if (!pBuff)
        return;
    CInstanceTrainingCampBuffStatus* pRec = pBuff->m_pRecord;
    int nPoints = pRec->RemainBuffPoint;
    int nOld = pRec->RemainBuffPoint;
    int nRest = nPoints - 10 < 0 ? 0 : nPoints - 10;
    DBRecord_SetColumn(pRec, CInstanceTrainingCampBuffStatus::s_TableInfo, pRec->RemainBuffPoint,
                       nRest, 4);
    int nNew = pBuff->m_pRecord->RemainBuffPoint;
    *pnLeft = nNew;
    *pnTaken = nOld - nNew;
    *pdwDonor = pBuff->m_pRecord->DonorCharID;
}

// sub_4E4340 (player in eax; sub_4E41F0): a camp member sends the buff state 0 (sub_4E4410).
void GObjPC_Sub4E4340(CGObjPC* pPC)
{
    if (pPC->m_pTrainingCamp)
        GObjPC_Sub4E4410(pPC, 0);
}

// sub_4E4360 (player in esi; CGObjPC::vf92, sub_4E41F0): the donor buffs of the member
// (sub_5E3A20), 0 without a camp or member.
int GObjPC_Sub4E4360(CGObjPC* pPC)
{
    TrainingCampMember* pMember = FindOwnMember(pPC);
    if (!pMember)
        return 0;
    return TrainingCampMember_CountDonorBuffs(pMember);
}

// sub_4E43A0 (player in esi; CGObjPC::vf92, sub_4E41F0): the save-up buff of the member is of
// type 2 (NoOp_7, IDA's name of 0x5E3AB0), 0 without a camp or member.
int GObjPC_Sub4E43A0(CGObjPC* pPC)
{
    TrainingCampMember* pMember = FindOwnMember(pPC);
    if (!pMember)
        return 0;
    return TrainingCampMember_IsSaveUpBuffType2(pMember);
}

// sub_4E43E0 (player in esi; CGObjPC::vf92, sub_4E41F0): the buff flag +0x18 of the member, 0
// without a camp or member.
int GObjPC_Sub4E43E0(CGObjPC* pPC)
{
    TrainingCampMember* pMember = FindOwnMember(pPC);
    if (!pMember)
        return 0;
    return (int)pMember->m_dwBuffType12;
}

// sub_4E41F0 (__thiscall on the player, experience in eax; three outs and the kind pushed;
// CGObjPC::vf420): outside kind 2 from level 40 (byte +0x66 of the record): a member with buff
// type 1 / 2 saves the experience up unless that buff is of type 2, others end the buff state
// (sub_4E4340) and save up; with donor buffs the points of the first one are taken.
void GObjPC_OnGainExpInCamp(CGObjPC* pPC, int* pnExp, int* pnLeft, int* pnTaken,
                            DWORD* pdwDonor, BYTE byKind)
{
    if (byKind == 2 && ((const BYTE*)pPC->m_pRecord)[0x66] >= 40)
        return;
    if (GObjPC_Sub4E43E0(pPC) == 1)
    {
        if (!GObjPC_Sub4E43A0(pPC))
            GObjPC_SaveUpExp(pPC, pnExp);
    }
    else
    {
        GObjPC_Sub4E4340(pPC);
        GObjPC_SaveUpExp(pPC, pnExp);
    }
    if (GObjPC_Sub4E4360(pPC) > 0)
        GObjPC_TakeDonorBuffPoints(pPC, pnLeft, pnTaken, pdwDonor);
}

// ---------------------------------------------------------------------------------------------
// The checks of the camp requests (0 / 1: allowed)

// sub_4E4680 (player in eax, out pushed; sub_518FD0, the creation of a camp): busy (0x6808),
// not alive (0x6807), below level 60 (0x6809), below 100000 gold (0x680A), in a camp (0x6812);
// a running penalty (timed job kind 2 / 7) gives 0x681C with its seconds left in *pdwOut.
WORD GObjPC_CheckCreateCamp(CGObjPC* pPC, DWORD* pdwOut)
{
    if (pPC->m_pLifeState[4] == 1)
        return 0x6808;
    if (pPC->GetLifeState() != 1)
        return 0x6807;
    if (pPC->GetLevel() < 60)
        return 0x6809;
    if (((CInstancePC*)pPC->m_pRecord)->RemainGold < 100000)
        return 0x680A;
    if (pPC->m_pTrainingCamp)
        return 0x6812;
    CGObjCharEntry* pEntry = GObjServiceSet_FindEntry(ServiceSet(pPC), 2, 7);
    if (!pEntry)
        return 1;
    GS_DATETIME now;
    DateTime_GetCurrent(&now);
    GS_DATETIME end;
    DateTime_FromTime(&end, GObjCharEntry_GetTime(pEntry));
    int nSpan;
    DateTime_Diff(&nSpan, &end, &now);
    *pdwOut = nSpan < 0 ? 0 : nSpan;
    return 0x681C;
}

// sub_4E4780 (player in esi, out pushed; sub_519120): busy / not alive, no camp (3), not its
// leader (0x6816); *pdwOut gets sub_5DD350 of the camp, 0x681D when it is set, else 1.
WORD GObjPC_CheckCampLeaderRequest(CGObjPC* pPC, DWORD* pdwOut)
{
    if (pPC->m_pLifeState[4] == 1)
        return 0x6808;
    if (pPC->GetLifeState() != 1)
        return 0x6807;
    if (!pPC->m_pTrainingCamp)
        return 3;
    if (!pPC->m_pTrainingCamp->IsMemberLeader((DWORD)pPC->GetID64()))
        return 0x6816;
    DWORD dwValue = TrainingCamp_Sub5DD350(pPC->m_pTrainingCamp);
    *pdwOut = dwValue;
    return dwValue ? 0x681D : 1;
}

// sub_4E4800 (player in esi, game ID pushed; sub_519230): busy / not alive, no camp or the own
// game ID (3), not its leader (0x6816); 0x681F while the timed job kind 2 / 8 runs, else 1.
WORD GObjPC_CheckCampInvite(CGObjPC* pPC, DWORD dwGameID)
{
    if (pPC->m_pLifeState[4] == 1)
        return 0x6808;
    if (pPC->GetLifeState() != 1)
        return 0x6807;
    if (!pPC->m_pTrainingCamp)
        return 3;
    if (!pPC->m_pTrainingCamp->IsMemberLeader((DWORD)pPC->GetID64()))
        return 0x6816;
    if (dwGameID == pPC->m_dwGameID)
        return 3;
    return GObjServiceSet_HasEntry(ServiceSet(pPC), 2, 8) == 1 ? 0x681F : 1;
}

// sub_4E4890 (player in eax, inviter pushed; sub_519230): busy or byte 6 set (0x6806), not alive
// (3), a timed job kind 2 / 9 or 10 (0x681E); in a camp 0x680F for the inviter's camp, else
// 0x6812; 1 without a camp. The inviter's camp is not checked.
WORD GObjPC_CheckCampJoin(CGObjPC* pPC, CGObjPC* pInviter)
{
    if (pPC->m_pLifeState[4] == 1 || pPC->m_pLifeState[6])
        return 0x6806;
    if (pPC->GetLifeState() != 1)
        return 3;
    if (GObjServiceSet_HasEntry(ServiceSet(pPC), 2, 9) == 1 ||
        GObjServiceSet_HasEntry(ServiceSet(pPC), 2, 10) == 1)
        return 0x681E;
    CTrainingCampCommon* pCamp = pPC->m_pTrainingCamp;
    if (!pCamp)
        return 1;
    DWORD dwOther = Guild_GetID((CGuild*)pInviter->m_pTrainingCamp);
    return Guild_GetID((CGuild*)pCamp) != dwOther ? 0x6812 : 0x680F;
}

// CQue_CGObjNPCNPC::vf01 (0x4E4950, IDA's name; player in esi): busy or not alive (0x6808), the
// state 0x13 (0x6823), no camp ID (0x6824), no camp of the ID (3, the lookup takes the lower
// bound), not its leader (0x6816); 0x681F while the timed job kind 2 / 8 runs, else 1.
WORD GObjPC_CheckCampLeaderAction(CGObjPC* pPC)
{
    if (pPC->m_pLifeState[4] == 1)
        return 0x6808;
    if (pPC->GetLifeState() != 1)
        return 0x6808;
    if (pPC->m_pLifeState[PC_STATE_13])
        return 0x6823;
    DWORD dwCampID = GObjPC_GetTrainingCampID(pPC);
    if (!dwCampID)
        return 0x6824;
    CTrainingCampCommon* pCamp =
        (CTrainingCampCommon*)Map14_GetAtLowerBound(GetSingleton_CTrainingCampManager(),
                                                    dwCampID);
    if (!pCamp)
        return 3;
    if (!pCamp->IsMemberLeader((DWORD)pPC->GetID64()))
        return 0x6816;
    return GObjServiceSet_HasEntry(ServiceSet(pPC), 2, 8) == 1 ? 0x681F : 1;
}

// sub_4E4A10 (player in edi; sub_4E4A90, sub_5DF1E0): busy or not alive (0x6808), no camp ID
// (0x6824), no camp of the ID (3), not its leader (0x6816), else 1.
WORD GObjPC_CheckCampLeader(CGObjPC* pPC)
{
    if (pPC->m_pLifeState[4] == 1)
        return 0x6808;
    if (pPC->GetLifeState() != 1)
        return 0x6808;
    DWORD dwCampID = GObjPC_GetTrainingCampID(pPC);
    if (!dwCampID)
        return 0x6824;
    if (!g_pTrainingCampManager)
        BSAssertFail();
    CTrainingCampCommon* pCamp =
        (CTrainingCampCommon*)Map14_GetAtLowerBound(g_pTrainingCampManager, dwCampID);
    if (!pCamp)
        return 3;
    return pCamp->IsMemberLeader((DWORD)pPC->GetID64()) ? 1 : 0x6816;
}

// sub_4E4A90 (player in edi; sub_5DF210): sub_4E4A10.
WORD GObjPC_CheckCampLeader2(CGObjPC* pPC)
{
    return GObjPC_CheckCampLeader(pPC);
}

// sub_4E4AA0 (player in esi; sub_5DF260): busy (0x6808), not alive or dead (3), a timed job
// kind 2 / 9 or 10 (0x681E); 0x6812 with a camp ID, else 1.
WORD GObjPC_CheckCampApply(CGObjPC* pPC)
{
    if (pPC->m_pLifeState[4] == 1)
        return 0x6808;
    if (pPC->GetLifeState() != 1 && pPC->GetLifeState() != 2)
        return 3;
    if (GObjServiceSet_HasEntry(ServiceSet(pPC), 2, 9) == 1 ||
        GObjServiceSet_HasEntry(ServiceSet(pPC), 2, 10) == 1)
        return 0x681E;
    return GObjPC_GetTrainingCampID(pPC) ? 0x6812 : 1;
}
