#include "SR_GameServer/UsedItemLimit.h"

#include <time.h>
#include "SR_GameServer/TJ_CharParamKeeper.h"
#include "SR_GameServer/TJ_CompositeItemKeeper.h"   // COMPOSITE_WORK_*
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/GObjPC.h"

// ---------------------------------------------------------------------------------------------
// CUsedItemLimit (chunk 81)

// CUsedItemLimit::ctor (m_awOpcode[1] is the message of CUsedObjectLimit::Slot04)
CUsedItemLimit::CUsedItemLimit()
{
    m_awOpcode[0] = 0x3159;
    m_awOpcode[1] = 0x315B;
    m_awOpcode[2] = 0x315A;
    m_awOpcode[3] = 0x3161;
}

// 0x654030
CUsedItemLimit::~CUsedItemLimit()
{
}

// CUsedItemLimit::vf07 (asm; the decompiler lost the message argument). The remaining count
// is read as a BYTE.
WORD CUsedItemLimit::Use(CMsg* pMsg)
{
    WORD wResult = 2;
    CGObj* pOwner = (CGObj*)m_pJob->m_pOwner;
    if (!pOwner->IsPC())
    {
        BSAssertFail();
        return 2;
    }
    CGObjPC* pPC = static_cast<CGObjPC*>(pOwner);
    int nRefItemID = m_pJob->GetRecord()->GetData2();
    const RefObjItem* pRef = (const RefObjItem*)GetSingleton_CGameReferenceData()->FindRefObj(nRefItemID);
    if (!pRef)
    {
        BSAssertFail();
        return 2;
    }
    WORD wTypeID = pRef->GetTypeID();
    if (!RefTypeID_Is(wTypeID, 0, 3, 3))
        return 2;
    if (pPC->GetLifeState() == 2 &&
        ((pRef->GetTypeID() & 0x780) != 0x680 || (pRef->GetTypeID() & 0xF800) != 0x3000))
        return 0x1889;
    wTypeID = pRef->GetTypeID();
    switch ((wTypeID >> 7) & 0x0F)
    {
    case 1:
        if ((wTypeID & 0xF800) != 0x4000)
            return wResult;
        wResult = CGItemExpendable::CheckHwanItem((CGObjChar*)pPC);
        if (wResult != 1)
            return wResult;
        {
            ITimedJobCommonData* pRecord = m_pJob->GetRecord();
            if (!pRecord)
            {
                BSAssertFail();
                return 2;
            }
            if ((int)(BYTE)GetRemainCount() - 1 <= 0)
            {
                if (pPC->HasCompositeItemJob(COMPOSITE_WORK_USED_ITEM_LIMIT, pRecord->GetData2()))
                    pRecord->SetTimeToKeep((int)time(NULL));
                if (pPC->HasCharParamJob(CHAR_PARAM_CODE_THP))
                {
                    // The kind 10 service is a timed job (its slot 11).
                    CTimedJob* pJob = reinterpret_cast<CTimedJob*>(pPC->FindKind10Service());
                    if (!pJob)
                    {
                        LogPrintf(0x2000001, "pTimedJob has NULL Pointer!");
                        BSAssertFail();
                        return 2;
                    }
                    if (!pJob->Slot11())
                    {
                        BSAssertFail();
                        return 2;
                    }
                }
                if ((DWORD)pRef->CoolTime)
                    pPC->m_Block1F40.StartItemCoolTime((DWORD)pRef->ID, pRef->CoolTimeID,
                                                       pRef->CoolTime, 0);
            }
        }
        wResult = CGItemExpendable::UseHwanItem((CGObjChar*)pPC, (BYTE)pRef->Params[0].Param);
        break;
    case 3:
        if ((wTypeID >> 11) == 1)
        {
            wResult = CGItemExpendable::UseResurrectScroll(pPC, pRef->Params[0].Param,
                                                           pRef->Params[1].Param,
                                                           &pRef->Params[2].Desc,
                                                           &pRef->Params[3].Desc);
        }
        else if ((wTypeID >> 11) == 3)
        {
            wResult = CGItemExpendable::UseReturnScroll(pMsg, pPC, pRef->Params[0].Param,
                                                        pRef->Params[1].Param);
        }
        else
        {
            return wResult;
        }
        break;
    case 13:
        if ((wTypeID & 0xF800) != 0x3000)
            return wResult;
        wResult = CGItemExpendable::UseResurrection((DWORD)pRef->Params[0].Param,
                                                    (CGObjChar*)pPC,
                                                    (DWORD)pRef->Params[2].Param,
                                                    (DWORD)pRef->Params[1].Param);
        break;
    default:
        return wResult;
    }
    if (wResult == 1)
    {
        ITimedJobCommonData* pRecord = m_pJob->GetRecord();
        int nData2 = pRecord->GetData2();
        int nData1 = m_pJob->GetRecord()->GetData1();
        int nJobID = m_pJob->GetRecord()->GetJobID();
        LogUse(1, (BYTE)(GetRemainCount() - 1), nJobID, nData1, nData2, pRecord);
    }
    return wResult;
}
