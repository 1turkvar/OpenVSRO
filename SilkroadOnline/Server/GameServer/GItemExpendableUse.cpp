#include "GameServer/GItemExpendableUse.h"

#include <stdlib.h>
#include <time.h>
#include <string>

#include "BSLib/Util/TimeSpan.h"
#include "ServerCommon/GameWorldCommon.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/TrainingCampCommon.h"
#include "GameServer/GCharAbnormalStatusMgr.h"
#include "GameServer/GObjExtern.h"
#include "GameServer/GameInstance.h"
#include "GameServer/GameRefDataLookup.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/LogBuilder.h"
#include "GameServer/Transaction.h"

namespace
{

inline CInstanceObj* GItem_GetRecordObj(CGItem* pItem)
{
    return GObj_Cast(pItem)->m_pRecord;
}

inline const RefObjItem* GItem_GetRefItem(CGItem* pItem)
{
    return (const RefObjItem*)GItem_GetRecordObj(pItem)->m_pRefObj;
}

// The owner of an item (+0x14C).
inline CGObjChar* GItem_GetOwner(CGItem* pItem)
{
    return *(CGObjChar**)((BYTE*)pItem + 0x14C);
}

// +0x1CE0 of a player: the experience lost by the last death.
inline int GObjPC_GetLostExp(CGObjChar* pPC)
{
    return *(int*)((BYTE*)pPC + 0x1CE0);
}

// +0x1CCC of a player: the training camp.
inline CTrainingCampCommon* GObjPC_GetTrainingCamp(CGObjChar* pPC)
{
    return *(CTrainingCampCommon**)((BYTE*)pPC + 0x1CCC);
}

// +0x1CB8 of a player: the party (+0xC the JID of the master).
inline const BYTE* GObjPC_GetParty(CGObjChar* pPC)
{
    return *(const BYTE**)((BYTE*)pPC + 0x1CB8);
}

}

// CGItemExpendable::vf325
BOOL GItemExpendable_IsFullStack(CGItem* pItem)
{
    CInstanceObj* pRecord = GItem_GetRecordObj(pItem);
    if (!pRecord->m_pRefObj)
        BSAssertFail();
    int nMaxStack = ((const RefObjItem*)pRecord->m_pRefObj)->MaxStack;
    if (!nMaxStack)
        BSAssertFail();
    return ((CInstanceItem*)GItem_GetRecordObj(pItem))->Data == nMaxStack;
}

// sub_49FF20
WORD GItemExpendable_UseResurrection(DWORD dwAmount, CGObjChar* pPC, DWORD dwExpRate,
                                     DWORD dwRecoverRate)
{
    if (GObj_Cast(pPC)->GetLifeState() != 2)
        return 6279;

    DWORD dwLostExp = (DWORD)abs(GObjPC_GetLostExp(pPC));
    GObjChar_ReturnToTown(pPC, 1);
    float fRate = (float)((double)dwExpRate / 100.0);
    if (GObj_Cast(pPC)->m_pLifeState[0x0C] == 2)
        fRate = (float)(fRate * 0.5);
    float fExp = (float)((double)dwLostExp * fRate);
    DWORD dwExp = (DWORD)(int)fExp;
    float fRest = (float)(fExp - (double)dwExp);
    if (fRest > 0.000001f)
        ++dwExp;
    if (dwExp)
        GObj_Cast(pPC)->OffsetExpPoint(0, dwExp, 0, 0, 0, 0);

    int nHP = 0;
    int nMP = 0;
    if (dwAmount)
    {
        nHP = (int)dwAmount;
        nMP = (int)dwAmount;
    }
    else if (dwRecoverRate)
    {
        float fRecover = (float)((double)dwRecoverRate / 100.0);
        nHP = (int)((double)GObj_Cast(pPC)->GetMaxHP() * fRecover);
        nMP = (int)((double)GObj_Cast(pPC)->GetMaxMP() * fRecover);
    }
    GObjChar_Recover(pPC, nHP, nMP, 8);

    CTrainingCampCommon* pCamp = GObjPC_GetTrainingCamp(pPC);
    if (pCamp && pCamp->IsMemberLeader((DWORD)GObj_Cast(pPC)->GetID64()) == 1)
        TrainingCamp_5DD8B0(pCamp);
    return 1;
}

// sub_4A05B0
WORD GItemExpendable_CheckHwanItem(CGObjChar* pPC)
{
    if (!pPC)
        return 2;
    if (GObj_Cast(pPC)->GetLifeState() == 2)
        return 6281;
    if (GObj_Cast(pPC)->GetBodyMode() == 1)
        return 6350;
    return ((CInstancePC*)GObj_Cast(pPC)->m_pRecord)->RemainHwanCount != 5 ? 1 : 6206;
}

// sub_4A0600
WORD GItemExpendable_UseHwanItem(CGObjChar* pPC, BYTE byValue)
{
    WORD wResult = GItemExpendable_CheckHwanItem(pPC);
    if (wResult == 1)
    {
        GObjChar_Slot300(pPC, GObjPC_PrepareWorldEntry((CGObjPC*)pPC), 1);
        GObjPC_4E4D00(pPC, byValue, 0);
    }
    return wResult;
}

// sub_4A0650
void GItemExpendable_UseTimedJobItem(CGItem* pItem, WORD* pwResult)
{
    *pwResult = 2;
    const RefObjItem* pRef = GItem_GetRefItem(pItem);
    int nSeconds = pRef->Params[0].Param;
    int nJobID = pRef->Params[1].Param;
    int nValue = pRef->Params[2].Param;
    CDateTime dtEnd((__time32_t)time(NULL));
    dtEnd += CTimeSpan(nSeconds);

    CGObjChar* pOwner = GItem_GetOwner(pItem);
    if (GObjPC_GetTimedJobMgr(pOwner) &&
        TimedJobMgr_HasItemJob(GObjPC_GetTimedJobMgr(pOwner), nJobID))
    {
        *pwResult = 6292;
        return;
    }
    __int64 nItemID = GItem_Slot319(pItem);
    if (GObjPC_RegisterTimedJob(GItem_GetOwner(pItem), 10, pRef->ID, dtEnd.GetTime(), nJobID,
                                nValue, 0, 0, 0, nItemID, 0) == 1)
    {
        *pwResult = 1;
    }
}

// sub_4A0780
void GItemExpendable_RegisterCollectionBook(CGObjChar* pPC, CGItem* pItem, WORD* pwResult)
{
    if (!pPC || !GObj_Cast(pPC)->IsPC())
    {
        *pwResult = 6206;
        return;
    }
    if (GObj_Cast(pPC)->IsRegisteredCollectionBook_Item2(
            (DWORD)GObj_Cast(pItem)->GetCodeName()) == 1)
    {
        *pwResult = 6168;
        return;
    }
    if (!GObjPC_RegisterCollectionBookItem(pPC, GObj_Cast(pItem)->GetCodeName()))
    {
        *pwResult = 2;
        return;
    }
    *pwResult = 1;

    std::string strCodeName(GObj_Cast(pItem)->GetCodeName());
    const BYTE* pQuest =
        GameReferenceData_FindQuestByName(GetSingleton_CGameReferenceData(), strCodeName);
    if (pQuest)
    {
        GetSingleton_CLogBuilder()->LogChar(GObj_Cast(pItem)->GetCodeName(), (CGObjPC*)pPC, 243,
                                            *(const DWORD*)(pQuest + 0x94),
                                            *(const DWORD*)(pQuest + 0x58));
    }
}

// sub_4A08E0
void __stdcall GItemExpendable_EnterInstanceWorld(CGItem* pItem, CGObjChar* pPC,
                                                  WORD* pwResult)
{
    if (!pPC || !GObj_Cast(pPC)->IsPC())
    {
        *pwResult = 6206;
        return;
    }
    const BYTE* pRegion = (const BYTE*)GObj_Cast(pPC)->m_pRegion;
    if (pRegion && (*(const BYTE* const*)(pRegion + 0x10))[2] == 1)
    {
        *pwResult = 6219;
        return;
    }

    const RefObjItem* pRef = GItem_GetRefItem(pItem);
    const BYTE* pWorld =
        GameReferenceData_FindWorldByCodeName(pRef->Params[1].Desc,
                                              GetSingleton_CGameReferenceData());
    if (!pWorld || !pRef)
    {
        *pwResult = 6206;
        return;
    }
    BYTE byMaxLevel = (BYTE)pRef->Params[3].Param;
    BYTE byMinLevel = (BYTE)pRef->Params[2].Param;
    if (byMinLevel > GObj_Cast(pPC)->GetLevel() || GObj_Cast(pPC)->GetLevel() > byMaxLevel)
    {
        *pwResult = 6225;
        return;
    }
    if ((BYTE)pRef->Params[5].Param == 7)
    {
        const BYTE* pParty = GObjPC_GetParty(pPC);
        if (!pParty || GObj_Cast(pPC)->GetJID() != *(const DWORD*)(pParty + 0x0C))
        {
            *pwResult = 6223;
            return;
        }
    }

    sGameWorldCreateParam param;
    param.m_dw0 = GObj_Cast(pPC)->GetJID();
    param.m_b4 = 9;
    param.m_dw8 = pRef->ID;
    param.m_b12 = 5;
    param.m_b13 = 0;
    param.m_dwDuration = *(const DWORD*)(pWorld + 0x2C);
    param.m_dwEmptyRemainTime = *(const DWORD*)(pWorld + 0x30);
    param.m_b24 = 0;
    DWORD dwKey = GameWorld_MakeKey(*(const DWORD*)pWorld, 1);
    WORD wResult = GameWorldMgr_CreateInstanceWorld(pPC, GetSingleton_CGameWorldMgr(), &dwKey,
                                                    &param);
    if (wResult == 1)
    {
        *pwResult = 1;
    }
    else
    {
        *pwResult = 6206;
        if (wResult == 7)
            *pwResult = 6226;
    }
}
