#include "GameServer/GItem.h"

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/RefDataObj.h"
#include "GameServer/AQStorageUpdater.h"
#include "GameServer/GameServerExtern.h"

const char* GItem_GetCreaterName(CGItem* pItem)
{
    return GItem_GetRecord(pItem)->CreaterName.c_str();
}

BYTE GItem_GetOptLevel(CGItem* pItem, BOOL bTotal, BYTE byExtra)
{
    if (!bTotal)
        return GItem_GetRecord(pItem)->OptLevel;
    BYTE byOptLevel = GItem_GetRecord(pItem)->OptLevel;
    BYTE byLevel = (BYTE)(GItem_SumBindingOptionValues2(pItem) + byOptLevel + byExtra);
    DWORD dwOut = 0;
    DWORD dwOutEdi = 0;
    const BYTE* pParam = NULL;
    if (GItem_FindMagParam(pItem, 0x7265696E, &byExtra, &dwOut, &pParam, &dwOutEdi) == -1)
        return byLevel;
    return (BYTE)(byLevel + pParam[0x10]);
}

BYTE GItem_SumBindingOptionValues2(CGItem* pItem)
{
    BYTE bySum = 0;
    CInstanceItem::BindingOptionList* pList = GItem_FindBindingOptions(pItem, 2);
    if (pList)
    {
        for (CInstanceItem::BindingOptionList::iterator it = pList->begin();
             it != pList->end(); ++it)
        {
            if (*it)
                bySum = (BYTE)(bySum + (*it)->nOptValue);
        }
    }
    return bySum;
}

BYTE GItem_GetMagParamNum(CGItem* pItem)
{
    BYTE byNum = GItem_GetRecord(pItem)->MagParamNum;
    if (byNum > 12)
    {
        LogPrintf(0x2000001, "Item's MagParamNum(%d) is out of range", byNum);
        BSAssertFail();
    }
    return byNum;
}

BOOL GItem_HasID64(CGItem* pItem)
{
    return GItem_GetRecord(pItem)->ID64 != 0;
}

int GItem_GetMaxStack(CGItem* pItem)
{
    CInstanceItem* pRecord = GItem_GetRecord(pItem);
    if (!pRecord->m_pRefObj)
        BSAssertFail();
    return static_cast<RefObjItem*>(pRecord->m_pRefObj)->MaxStack;
}

BYTE GItem_GetReqLevel(CGItem* pItem, BYTE byIndex)
{
    CInstanceItem* pRecord = GItem_GetRecord(pItem);
    if (byIndex >= 4)
        BSAssertFail();
    const RefObjReqLevel& req = pRecord->m_pRefObj->ReqLevel[byIndex];
    if (req.Type < 0)
        return 0;
    return req.Level;
}

int GItem_GetDegree(CGItem* pItem)
{
    BYTE byClass = static_cast<RefObjItem*>(GItem_GetRecord(pItem)->m_pRefObj)->ItemClass;
    if (!byClass)
        return 0;
    if (GItem_Slot33(pItem))
        return (byClass - 1) / 3 + 1;
    return byClass;
}
