#include "GameServer/GItemExpendableUse.h"

#include <stdlib.h>
#include <time.h>
#include <string>
#include <strsafe.h>

#include "BSLib/Util/TimeSpan.h"
#include "BSNet/Msg.h"
#include "ServerCommon/GameWorldCommon.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataMisc.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/TrainingCampCommon.h"
#include "GameServer/GCharAbnormalStatusMgr.h"
#include "GameServer/GItem.h"
#include "GameServer/GItemExpendable.h"
#include "GameServer/GItemMonsterCapsule.h"
#include "GameServer/GStorageOP.h"
#include "GameServer/GObjExtern.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameInstance.h"
#include "GameServer/GameRefDataLookup.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/LogBuilder.h"
#include "GameServer/OpenMarket.h"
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

// The owner of an item (+0x14C, CGItem::m_pOwner).
inline CGObjChar* GItem_GetOwner(CGItem* pItem)
{
    return (CGObjChar*)pItem->m_pOwner;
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

namespace
{

// The tags of the data streams (sDataStream::m_dw04, RefObjItem_ParseDataStreams).
enum
{
    DATA_STREAM_BCS1 = 0x42435331,      // BUF_CHARACTER_STATUS
    DATA_STREAM_BFI1 = 0x42464931,      // BUFF_ITEM
    DATA_STREAM_PSU1 = 0x50535531,      // PSU
    DATA_STREAM_UIL1 = 0x55494C31,      // UIL
    DATA_STREAM_UIU1 = 0x55495531,      // UIU
    DATA_STREAM_UQL1 = 0x55514C31,      // UQL
    DATA_STREAM_USU1 = 0x55535531,      // USU
};

// The ID of a skill (+4).
inline DWORD RefSkill_GetID(const RefSkill* pSkill)
{
    return *(const DWORD*)((const BYTE*)pSkill + 4);
}

// The duration of a skill in seconds: the DWORD (ms) its +0x280 points to, / 1000.
inline DWORD RefSkill_GetDurationSec(const RefSkill* pSkill)
{
    return **(const DWORD* const*)((const BYTE*)pSkill + 0x280) / 1000;
}

// The TypeID test of the time limited items of sub_49F590: 3-3-13-15 and the flag of Params[5].
inline BOOL GItem_IsTimeLimitItem(CGItem* pItem, const RefObjItem* pRef, BYTE byFlag)
{
    WORD wTypeID;
    return TypeID_Is3_3_13_15(GObj_Cast(pItem)->GetTID(&wTypeID)) &&
           ((BYTE)pRef->Params[5].Param & byFlag);
}

// sub_49A390 with the 64-bit ID of the item (CGItem slot 319) and 0 as the last argument.
inline int GItem_RegisterTimedJob(CGObjPC* pPC, CGItem* pItem, int nKind, DWORD dwRefID,
                                  DWORD dwEndTime, int nArg5, int nArg6, int nArg7, int nArg8,
                                  int nArg9)
{
    __int64 nItemID = pItem->GetSerial();
    return GObjPC_RegisterTimedJob(pPC, nKind, dwRefID, dwEndTime, nArg5, nArg6, nArg7, nArg8,
                                   nArg9, nItemID, 0);
}

// The notice of a tag to the timed job manager: the reference object ID of the item, its
// inventory slot (from 13 on), then slot 5 of the manager.
inline void GItem_NotifyTimedJob(CGObjPC* pPC, CGItem* pItem, DWORD dwOp, DWORD dwTag,
                                 BYTE byValue, DWORD dwID)
{
    void* pMgr = GObjPC_GetServiceSet(pPC);
    DWORD dwRefObjID = GObj_Cast(pItem)->GetRefObjID();
    BYTE bySlot = GStorage_FindItemSlotFrom((CGStorage*)((BYTE*)pPC + 0x1C10), pItem, 13);
    TimedJobMgr_NotifyItemJob(pMgr, dwOp, bySlot, byValue, dwRefObjID, dwTag, 0, dwID, 0);
}

}

// sub_49F590
WORD GItemExpendable_UseDataStreams(CGObjPC* pPC, CGItem* pItem, int* pnMinutes)
{
    WORD wResult = GItemExpendable_CheckDataStreams((CGItemExpendable*)pItem, GObj_Cast(pPC));
    if (wResult != 1)
        return wResult;
    if (!pPC)
    {
        pPC = (CGObjPC*)GItem_GetOwner(pItem);
        if (!pPC)
            return 2;
    }

    const RefObjItem* pRef = GItem_GetRefItem(pItem);
    CDateTime dtBase((__time32_t)time(NULL));
    dtBase += CTimeSpan(pRef->Params[0].Param);

    const RefObjItemLinkTables::DataStreamMap& mapStreams = pRef->pLinkTables->mapAll;
    CDateTime dtEnd;
    for (RefObjItemLinkTables::DataStreamMap::const_iterator it = mapStreams.begin();
         it != mapStreams.end(); ++it)
    {
        const sDataStream* pStream = it->second;
        DWORD dwTag = pStream->m_dw04;
        DWORD dwID = 0;
        switch (dwTag)
        {
        case DATA_STREAM_PSU1:
        {
            const RefSkill* pSkill;
            if (((const PSU*)pStream)->m_nValue)
            {
                // The skill of the level: "<name>_<level>".
                char szName[256];
                const char* pszName = pStream->m_strName.c_str();
                if (StringCchPrintfA(szName, 0xFF, "%s_%03d", pszName,
                                     GObj_Cast(pPC)->GetLevel()))
                {
                    BSAssertFail();
                    return 5;
                }
                std::string strName(szName);
                pSkill = GameReferenceData_FindSkillByCodeName(GetSingleton_CGameReferenceData(),
                                                               strName);
            }
            else
            {
                pSkill = GameReferenceData_FindSkillByCodeName(GetSingleton_CGameReferenceData(),
                                                               pStream->m_strName);
            }
            if (!pSkill)
            {
                BSAssertFail();
                return 2;
            }
            dwID = RefSkill_GetID(pSkill);
            dtEnd = (__time32_t)time(NULL);
            if (GItem_IsTimeLimitItem(pItem, pRef, 2))
            {
                GItemExpendable_GetRentExtension(GObj_Cast(pPC), pItem, pnMinutes, &dtEnd);
            }
            else
            {
                if (!GItem_IsTimeLimitItem(pItem, pRef, 1))
                {
                    BSAssertFail();
                    return 2;
                }
                dtEnd += CTimeSpan((LONG)RefSkill_GetDurationSec(pSkill));
            }
            if (!GItem_RegisterTimedJob(pPC, pItem, 0, RefSkill_GetID(pSkill), dtEnd.GetTime(),
                                        0, 1, 0, 0, 0))
            {
                BSAssertFail();
                return 2;
            }
            break;
        }
        case DATA_STREAM_USU1:
        {
            const RefSkill* pSkill =
                GameReferenceData_FindSkillByCodeName(GetSingleton_CGameReferenceData(),
                                                      pStream->m_strName);
            if (!pSkill)
            {
                BSAssertFail();
                return 2;
            }
            dwID = RefSkill_GetID(pSkill);
            dtEnd = (__time32_t)time(NULL);
            dtEnd += CTimeSpan((LONG)RefSkill_GetDurationSec(pSkill));
            if (!GItem_RegisterTimedJob(pPC, pItem, 0, RefSkill_GetID(pSkill), dtEnd.GetTime(),
                                        0, 1, 0, 0, 0))
            {
                BSAssertFail();
                return 2;
            }
            break;
        }
        case DATA_STREAM_BFI1:
        {
            const RefObjCommon* pObj = (const RefObjCommon*)GameReferenceData_FindObjByCodeName(
                GetSingleton_CGameReferenceData(), pStream->m_strName);
            if (!pObj)
            {
                BSAssertFail();
                return 2;
            }
            WORD wTypeID = pObj->TypeID;
            dwID = pObj->ID;
            // Only a 3-3-3 object of TypeID4 4 gets a timed job; the notice is sent anyway.
            if (TypeID_Is3_3_3(&wTypeID) && (wTypeID & 0xF800) == 0x2000)
            {
                dtEnd = (__time32_t)time(NULL);
                dtEnd += CTimeSpan(((const BUFF_ITEM*)pStream)->m_nValue);
                if (!GItem_RegisterTimedJob(pPC, pItem, 5, pRef->ID, dtEnd.GetTime(),
                                            DATA_STREAM_BFI1, pObj->ID, 0, 0, 0))
                {
                    BSAssertFail();
                    return 2;
                }
            }
            break;
        }
        case DATA_STREAM_BCS1:
        {
            const BUF_CHARACTER_STATUS* pStatus = (const BUF_CHARACTER_STATUS*)pStream;
            BYTE byKind = BufCharacterStatus_GetKind(pStream);
            dwID = byKind;
            if (!byKind)
                return 2;
            dtEnd = (__time32_t)time(NULL);
            if (!GItem_IsTimeLimitItem(pItem, pRef, 2))
            {
                BSAssertFail();
                return 2;
            }
            GItemExpendable_GetRentExtension(GObj_Cast(pPC), pItem, pnMinutes, &dtEnd);
            int nValue = pStatus->m_vecStatus.at(0);
            // A failed registration returns 2 without an assert here.
            if (!GItem_RegisterTimedJob(pPC, pItem, 5, pRef->ID, dtEnd.GetTime(),
                                        DATA_STREAM_BCS1, byKind, nValue, 0, 0))
            {
                return 2;
            }
            break;
        }
        case DATA_STREAM_UIL1:
        {
            const UsedObjectLimit* pLimit = (const UsedObjectLimit*)pStream;
            const RefObjCommon* pObj = (const RefObjCommon*)GameReferenceData_FindObjByCodeName(
                GetSingleton_CGameReferenceData(), pStream->m_strName);
            if (!pObj)
            {
                BSAssertFail();
                return 2;
            }
            dwID = pObj->ID;
            // The remaining count: one less for the target P.
            DWORD dwRemain = (WORD)pLimit->m_nValue2;
            if (pLimit->m_nTarget == sDataStream::TARGET_P)
            {
                if ((WORD)dwRemain)
                    dwRemain += 0xFFFF;
                else
                    BSAssertFail();
            }
            dtEnd = (__time32_t)time(NULL);
            dtEnd += CTimeSpan(pLimit->m_nValue1);
            DWORD dwCounts = ((DWORD)(WORD)dwRemain << 16) | (WORD)pLimit->m_nValue2;
            if (!GItem_RegisterTimedJob(pPC, pItem, 5, pRef->ID, dtBase.GetTime(),
                                        DATA_STREAM_UIL1, pObj->ID, pLimit->m_nValue1,
                                        dtEnd.GetTime(), dwCounts))
            {
                BSAssertFail();
                return 2;
            }
            break;
        }
        case DATA_STREAM_UQL1:
        {
            const UsedObjectLimit* pLimit = (const UsedObjectLimit*)pStream;
            const char* pszName = pStream->m_strName.c_str();
            const BYTE* pQuest =
                QuestManager_FindQuestByName(pszName, GetSingleton_CQuestManager());
            if (!pQuest)
            {
                BSAssertFail();
                return 2;
            }
            WORD wCount = (WORD)pLimit->m_nValue2;
            dwID = *(const DWORD*)(pQuest + 4);
            dtEnd = (__time32_t)time(NULL);
            dtEnd += CTimeSpan(pLimit->m_nValue1);
            __time32_t tEnd = dtEnd.GetTime();
            DWORD dwCounts = ((DWORD)wCount << 16) | (WORD)pLimit->m_nValue2;
            if (!GItem_RegisterTimedJob(pPC, pItem, 5, pRef->ID, tEnd, DATA_STREAM_UQL1,
                                        *(const DWORD*)(pQuest + 4), pLimit->m_nValue1, tEnd,
                                        dwCounts))
            {
                BSAssertFail();
                return 2;
            }
            break;
        }
        case DATA_STREAM_UIU1:
        {
            const RefObjItem* pObj = (const RefObjItem*)GameReferenceData_FindObjByCodeName(
                GetSingleton_CGameReferenceData(), pStream->m_strName);
            if (!pObj)
            {
                BSAssertFail();
                return 2;
            }
            WORD wTypeID = pObj->TypeID;
            dwID = pObj->ID;
            if (TypeID_Is3_3_13(&wTypeID) && (wTypeID & 0xF800) == 0x2000)
            {
                // Kind 3: Params[0] of the object as the end time.
                if (!GItem_RegisterTimedJob(pPC, pItem, 3, pObj->ID, pObj->Params[0].Param, 0, 0,
                                            0, 0, 0))
                {
                    BSAssertFail();
                    return 2;
                }
            }
            else
            {
                if (!TypeID_Is3_3_3_10(&wTypeID))
                    break;
                const RefObjItem* pJobObj = (const RefObjItem*)GameReferenceData_FindObjByCodeName(
                    GetSingleton_CGameReferenceData(), pStream->m_strName);
                if (!pJobObj)
                {
                    BSAssertFail();
                    return 2;
                }
                int nJobID = pJobObj->Params[1].Param;
                int nValue = pJobObj->Params[2].Param;
                int nSeconds = pJobObj->Params[0].Param;
                dtEnd = (__time32_t)time(NULL);
                dtEnd += CTimeSpan(nSeconds);
                if (GObjChar_HasEntry((CGObjPC*)GItem_GetOwner(pItem), 10, nJobID))
                    return 6292;
                if (!GItem_RegisterTimedJob(pPC, pItem, 10, pJobObj->ID, dtEnd.GetTime(), nJobID,
                                            nValue, 0, 0, 0))
                {
                    BSAssertFail();
                    return 2;
                }
            }
            break;
        }
        default:
            BSAssertFail();
            return 2;
        }

        if (!dwID || !GObjPC_GetServiceSet(pPC))
        {
            BSAssertFail();
            return 2;
        }
        switch (dwTag)
        {
        case DATA_STREAM_BCS1:
            GItem_NotifyTimedJob(pPC, pItem, 0x79, dwTag, 0, dwID);
            break;
        case DATA_STREAM_PSU1:
        case DATA_STREAM_USU1:
            GItem_NotifyTimedJob(pPC, pItem, 0x6E, dwTag, 0, dwID);
            break;
        case DATA_STREAM_UIL1:
        case DATA_STREAM_BFI1:
        case DATA_STREAM_UQL1:
            // The low byte of UsedObjectLimit::m_nValue2 (+0x2C).
            // BUG(GS-473): a BFI1 tag is a BUFF_ITEM of 0x2C bytes; the byte is read past it.
            GItem_NotifyTimedJob(pPC, pItem, 0x79, dwTag, *((const BYTE*)pStream + 0x2C),
                                 dwID);
            break;
        }
    }
    return 1;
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

// sub_4A00C0
WORD GItemExpendable_UseReturnScroll(CMsg* pMsg, CGObjPC* pPC, int nParam0, int nParam1)
{
    GOBJ_POSITION pos;
    CGameWorldMgr* pMgr = GetSingleton_CGameWorldMgr();
    if (!GameWorldMgr_CanReturnTo(pMgr, GObjPC_GetPosition(pPC, &pos)->wGameWorldID))
        return 6389;
    pMgr = GetSingleton_CGameWorldMgr();
    if (GameWorldMgr_Sub5F6C90(pMgr, *(const DWORD*)GObjPC_GetPosition(pPC, &pos)))
        return 6266;
    if (GObjPC_QB_IsBlocked(pPC, 0x20000))
        return 6239;
    if (GObjPC_GetTeleportState(pPC))
        return 6237;
    if (GObjPC_StateBlock(pPC)[0x0C] == 2)
        return 6261;
    if (GObj_Cast(pPC)->IHaveCart())
        return 6238;

    const BYTE* pTeleport = NULL;
    BYTE byKind;
    *pMsg >> byKind;
    WORD wRegionID;
    float afPos[3];
    WORD wWorldID;
    switch (byKind)
    {
    case 2:
        if (!GObjChar_GetReturnPointA((CGObjChar*)pPC, &wRegionID, afPos, &wWorldID))
            return 6277;
        break;
    case 3:
        if (!GObjChar_GetReturnPointB((CGObjChar*)pPC, &wRegionID, afPos, &wWorldID))
            return 6278;
        break;
    case 7:
    {
        // An optional teleport of the reference data (+0xA8C) by the DWORD of the packet.
        DWORD dwTeleportID;
        *pMsg >> dwTeleportID;
        pTeleport = GameReferenceData_FindOptionalTeleport(GetSingleton_CGameReferenceData(),
                                                           dwTeleportID);
        if (!pTeleport || !**(const WORD* const*)(pTeleport + 0x20))
        {
            BSAssertFail();
            return 2;
        }
        if (!RefOptionalTeleport_IsLevelInRange(pTeleport, GObjPC_GetLevel(pPC)))
            return 6397;
        wWorldID = *(const WORD*)(pTeleport + 0x2C);
        break;
    }
    default:
        return 2;
    }

    // BUG(GS-472): the game world of the target is not checked for NULL before its slot 21.
    CGameWorld* pWorld = GameWorldMgr_FindWorld(GetSingleton_CGameWorldMgr(), wWorldID);
    DWORD dwResult = 0;
    if (!GameWorld_Slot21(pWorld, pPC, &dwResult))
        return (WORD)dwResult;
    if (GameWorldMgr_IsSiegeWorld(GetSingleton_CGameWorldMgr(), wWorldID) == 1)
    {
        if (GObj_Cast(pPC)->GetJobState() != 4)
            return 6377;
        if (SiegeFortressMgr_IsSiegeRunning(GetSingleton_CSiegeFortressMgr()) == 1)
            return 6386;
    }

    GObjChar_Slot300((CGObjChar*)pPC, GObjPC_PrepareWorldEntry(pPC), 1);
    GObjChar_4E0B50((CGObjChar*)pPC, (DWORD)pTeleport, (BYTE)((nParam1 == 0) + 1), 3,
                    (float)(DWORD)nParam0, byKind);
    GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 11, 4, byKind);
    return 1;
}

// sub_4A0380
WORD GItemExpendable_UseResurrectScroll(CGObjPC* pPC, int nParam0, int nParam1,
                                        const std::string* pDesc2, const std::string* pDesc3)
{
    if (GObjPC_QB_IsBlocked(pPC, 0x20000))
        return 6239;
    if (GObjPC_GetTeleportState(pPC))
        return 6237;
    if (GObjPC_StateBlock(pPC)[0x0C] == 2)
        return 6261;
    GOBJ_POSITION pos;
    if (SiegeFortressMgr_IsSiegeRunning(GetSingleton_CSiegeFortressMgr()) == 1)
    {
        WORD wWorldID = GObjPC_GetPosition(pPC, &pos)->wGameWorldID;
        if (GameWorldMgr_IsSiegeWorld(GetSingleton_CGameWorldMgr(), wWorldID) == 1)
            return 6379;
    }
    CGameWorldMgr* pMgr = GetSingleton_CGameWorldMgr();
    if (GameWorldMgr_Sub5F6C90(pMgr, *(const DWORD*)GObjPC_GetPosition(pPC, &pos)))
        return 6266;

    BYTE byState = (BYTE)((nParam1 == 0) + 1);
    if (Util_StrCmpNoCase(pDesc2->c_str(), "RESURRECT") &&
        Util_StrCmpNoCase(pDesc2->c_str(), "THIEFDEN"))
    {
        return 2;
    }

    DWORD dwTeleport;
    DWORD dwThiefDen;
    if (!Util_StrCmpNoCase(pDesc2->c_str(), "THIEFDEN"))
    {
        if (GObj_Cast(pPC)->GetJobState() != 2)
            return 6250;
        // The teleport (+0x190) of the reference object named by Params[3].
        const RefObjCommon* pObj = (const RefObjCommon*)GameReferenceData_FindObjByCodeName(
            GetSingleton_CGameReferenceData(), *pDesc3);
        if (!pObj || !pObj->pTeleport)
            return 2;
        dwThiefDen = 1;
        dwTeleport = (DWORD)pObj->pTeleport;
        GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 11, 2, 0);
    }
    else
    {
        if (GObj_Cast(pPC)->IHaveCart())
            return 6238;
        dwThiefDen = 0;
        dwTeleport = 0;
        GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 11, 1, 0);
    }
    GObj_Cast(pPC)->SaveCurPosAsLastTelPosition();
    GObjChar_Slot300((CGObjChar*)pPC, GObjPC_PrepareWorldEntry(pPC), 1);
    GObjChar_4E0B50((CGObjChar*)pPC, dwTeleport, byState, 3, (float)(DWORD)nParam0,
                    dwThiefDen);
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

    CGObjPC* pOwner = (CGObjPC*)GItem_GetOwner(pItem);
    if (GObjPC_GetServiceSet(pOwner) &&
        GObjServiceSet_HasKind10(GObjPC_GetServiceSet(pOwner), nJobID))
    {
        *pwResult = 6292;
        return;
    }
    __int64 nItemID = pItem->GetSerial();
    if (GObjPC_RegisterTimedJob(pOwner, 10, pRef->ID, dtEnd.GetTime(), nJobID, nValue, 0, 0, 0,
                                nItemID, 0) == 1)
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
