#include "SR_GameServer/GObjPCTokenMap.h"

#include "BSLib/BSDebug.h"
#include "BSLib/Util/DateTimeUtil.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/ReferenceData.h"
#include "SR_GameServer/GameItem.h"
#include "SR_GameServer/GameTime.h"
#include "SR_GameServer/GObjPC.h"

void ItemOptionBlock_Reset(ITEM_OPTION_BLOCK* pBlock)
{
    pBlock->dwFlags |= 0xF;
    pBlock->byOptLevel = 0;
    pBlock->nVariance = 0;
    pBlock->dwData = 0;
    pBlock->byMagParamNum = 0;
    for (int i = 0; i < 12; ++i)
    {
        pBlock->dwFlags |= 2;
        pBlock->anMagParam[i] = 0;
    }
    pBlock->dwFlags = 0;
}

void InstanceItem_CopyColumns(CInstanceItem* pDest, const CInstanceItem* pSrc)
{
    pDest->m_pRefObj = pSrc->m_pRefObj;
    pDest->SetColumn(&InstanceItemData::ID64, pSrc->ID64);
    pDest->SetColumn(&InstanceItemData::RefItemID, pSrc->RefItemID);
    pDest->SetColumn(&InstanceItemData::OptLevel, pSrc->OptLevel);
    pDest->SetColumn(&InstanceItemData::Variance, pSrc->Variance);
    pDest->SetColumn(&InstanceItemData::Data, pSrc->Data);
    pDest->SetColumn(&InstanceItemData::CreaterName, std::string(pSrc->CreaterName));  // sub_42FC40
    pDest->SetColumn(&InstanceItemData::MagParamNum, pSrc->MagParamNum);
    if (pSrc->MagParamNum)
    {
        unsigned int i = 0;
        do
        {
            InstanceItem_SetMagParam(pDest, i, pSrc->MagParam[i]);
            ++i;
        } while (i < pSrc->MagParamNum);
    }
    pDest->SetColumn(&InstanceItemData::Serial64, pSrc->Serial64);
}

DWORD GameRefData_FindQuestID(CGameReferenceData* pRef, const std::string* pstrCodeName)
{
    CReferenceData::RefQuestMap& map = ((CReferenceData*)pRef)->m_mapQuest;
    for (CReferenceData::RefQuestMap::iterator it = map.begin(); it != map.end(); ++it)
    {
        const RefQuest* pQuest = it->second;
        if (pQuest->CodeName == *pstrCodeName)
            return pQuest->ID;
    }
    return 0;
}

LONG Timestamp_GetSpanToNow(int nUnit, const TIMESTAMP_STRUCT* pFrom)
{
    TIMESTAMP_STRUCT now;
    GM_GetLocalTimestamp(&now);
    return Timestamp_GetSpan(pFrom, nUnit, &now);
}

void InstancePC_SetPosition(CInstancePC* pRecord, const float* pPos)
{
    pRecord->SetColumn(&InstancePCData::PosX, pPos[0]);
    pRecord->SetColumn(&InstancePCData::PosY, pPos[1]);
    pRecord->SetColumn(&InstancePCData::PosZ, pPos[2]);
}

// sub_4F9980 (GObjPC.h; sub_4DDBC0)
void Record_Sub4F9980(CInstanceObj* pRecord, std::string strText)
{
    static_cast<CInstancePC*>(pRecord)->SetColumn(&InstancePCData::NickName16, strText);
}
