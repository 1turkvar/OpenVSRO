#include "GameServer/GObjPCRecord.h"

#include "BSLib/BSDebug.h"
#include "BSLib/Util/DateTimeUtil.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/ReferenceData.h"
#include "GameServer/GameItem.h"
#include "GameServer/GameTime.h"
#include "GameServer/GObjPC.h"

void ItemOptionBlock_Reset(ITEM_OPTION_BLOCK* pBlock)
{
    pBlock->dwMask |= 0xF;
    pBlock->by04 = 0;
    pBlock->dw08 = 0;
    pBlock->dw0C = 0;
    pBlock->dw10 = 0;
    pBlock->by14 = 0;
    for (int i = 0; i < 12; ++i)
    {
        pBlock->dwMask |= 2;
        pBlock->anParam[i] = 0;
    }
    pBlock->dwMask = 0;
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
