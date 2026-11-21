#include "GameServer/GObjPC.h"

#include <string>

#include "BSLib/BSDebug.h"
#include "BSLib/Util/DateTimeUtil.h"
#include "BSLib/Util/TimeSpan.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/TrainingCampCommon.h"
#include "GameServer/AQGameJobs.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/MainProcess.h"
#include "GameServer/GObjPC_Calls.h"

// GObjPC_TrainingCampBuff.cpp: the remaining time of the training camp buffs of a player (sub_4EB860
// / sub_4EBA60; CGObjPC::vf366 every minute, sub_4DEF90). A buff lasts 1440 minutes; the time
// left is sent with the force flag, every ten minutes and in the last ten minutes, and a changed
// buff record is saved with an AQ_TrainingCampQuery.

namespace
{

// The full day of a training camp buff in minutes.
const LONG TRAINING_CAMP_BUFF_MINUTES = 1440;

// The minutes left of a buff that started nElapsed minutes ago.
inline LONG TrainingCamp_RemainMinutes(LONG nElapsed)
{
    return nElapsed < TRAINING_CAMP_BUFF_MINUTES ? TRAINING_CAMP_BUFF_MINUTES - nElapsed : 0;
}

// The time left is sent with the force flag, on a full ten minutes and in the last ten.
inline BOOL TrainingCamp_IsNotifyTime(int bForce, LONG nRemain)
{
    return bForce || !(nRemain % 10) || nRemain <= 10;
}

} // namespace

// sub_4EB860 (__thiscall; CGObjPC::vf366, sub_4DEF90): buff slot 0 (the experience save-up) of
// the member unless its buff type is 2: 0x3C86 with the minutes left, sub_4E4410 (7) when none
// are left; a changed record is saved (kind 1). The job is released and the failure logged
// when the post fails (asserted when the job or the task is missing).
void GObjPC_NotifyTrainingCampExpBuff(CGObjPC* pPC, int bForce)
{
    if (!pPC->m_pTrainingCamp)
        return;
    TrainingCampMember* pMember =
        pPC->m_pTrainingCamp->FindMember((DWORD)pPC->GetID64());
    if (!pMember || !pMember->m_dwBuffType12)
        return;
    TrainingCampMemberBuffData* pBuff = pMember->m_vecBuff[0];
    if (!pBuff)
        return;
    CInstanceTrainingCampBuffStatus* pRecord = pBuff->m_pRecord;
    if (!pRecord || pRecord->BuffType == 2)
        return;

    TIMESTAMP_STRUCT start = pRecord->StartingTime;
    LONG nRemain = TrainingCamp_RemainMinutes(Timestamp_GetSpanToNow(2, &start));
    if (!TrainingCamp_IsNotifyTime(bForce, nRemain))
        return;
    if (nRemain > 0)
    {
        CMsg* pMsg = pPC->AllocMsgForPeer(0x3C86);
        pMsg->WriteBytes(&nRemain, 4);
        pPC->SendMsgToPeer(pMsg);
    }
    else
    {
        GObjPC_Sub4E4410(pPC, 7);
    }

    if (!pBuff->m_pRecord->m_qwDirty)
        return;
    AQ_TrainingCampQuery* pJob = AQ_TrainingCampQuery::Alloc();
    BOOL bInitFailed;
    {
        std::string str("");
        bInitFailed = !pJob->Init(1, (DWORD)pPC->GetID64(), 0, 10, &str, -1);
    }
    if (bInitFailed)
    {
        BSAssertFail();
    }
    else
    {
        CTask* pTask = GetSingleton_CMainProcess()->m_apOverlapTask[1];
        if (!pTask)
            BSAssertFail();
        else if (GetSingleton_CMainProcess()->PostJobToTask(pJob, pTask))
            return;
    }
    if (pJob)
        pJob->ReturnToPool();
    LogPrintf(0x1000000, "Failed TO Post AQ_TrainingCamp!");
}

// sub_4EBA60 (__stdcall; CGObjPC::vf366, sub_4DEF90): the buff slots 1 .. of the member (after
// sub_5E3A20) that are in use: 0x3C87 with the minutes left and the donor, the 0x7C85 notice
// (sub_4E4580 kind 5) when none are left; a changed record is saved (kind 2, the donor). Every
// failure of the save is asserted, the job released and logged.
void __stdcall GObjPC_NotifyTrainingCampBuffs(CGObjPC* pPC, int bForce)
{
    if (!pPC->m_pTrainingCamp)
        return;
    TrainingCampMember* pMember =
        pPC->m_pTrainingCamp->FindMember((DWORD)pPC->GetID64());
    if (!pMember)
        return;
    TrainingCampMember_CountDonorBuffs(pMember);
    int nSlotCount = pMember->GetBuffSlotCount();
    for (unsigned int i = 1; i < (unsigned int)nSlotCount; ++i)
    {
        TrainingCampMemberBuffData* pBuff = pMember->m_vecBuff[i];
        if (!pBuff || pBuff->m_bInUse != 1)
            continue;
        CInstanceTrainingCampBuffStatus* pRecord = pBuff->m_pRecord;
        if (!pRecord)
            continue;

        TIMESTAMP_STRUCT start = pRecord->StartingTime;
        TIMESTAMP_STRUCT now;
        GM_GetLocalTimestamp(&now);
        CDateTime dtStart(start.year, start.month, start.day, start.hour, start.minute,
                          start.second);
        CDateTime dtNow(now.year, now.month, now.day, now.hour, now.minute, now.second);
        LONG nRemain = TrainingCamp_RemainMinutes((dtNow - dtStart).GetTotalMinutes());
        if (!TrainingCamp_IsNotifyTime(bForce, nRemain))
            continue;
        if (nRemain > 0)
        {
            CMsg* pMsg = pPC->AllocMsgForPeer(0x3C87);
            pMsg->WriteBytes(&nRemain, 4);
            pMsg->WriteBytes(&pBuff->m_pRecord->DonorCharID, 4);
            pPC->SendMsgToPeer(pMsg);
        }
        else
        {
            GObjPC_4E4580(pPC, 5, 0, pBuff->m_pRecord->DonorCharID);
        }

        if (!pBuff->m_pRecord->m_qwDirty)
            continue;
        AQ_TrainingCampQuery* pJob = AQ_TrainingCampQuery::Alloc();
        BOOL bInitFailed;
        {
            std::string str("");
            bInitFailed = !pJob->Init(2, (DWORD)pPC->GetID64(), pBuff->m_pRecord->DonorCharID,
                                      10, &str, -1);
        }
        if (!bInitFailed)
        {
            CTask* pTask = GetSingleton_CMainProcess()->m_apOverlapTask[1];
            if (pTask && GetSingleton_CMainProcess()->PostJobToTask(pJob, pTask))
                continue;
        }
        BSAssertFail();
        if (pJob)
            pJob->ReturnToPool();
        LogPrintf(0x1000000, "Failed TO Post AQ_TrainingCamp!");
    }
}
