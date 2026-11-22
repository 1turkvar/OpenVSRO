#include "SR_GameServer/PCStaticAvatar.h"

#include <string>

#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/AsyncQuery.h"
#include "SR_GameServer/InstanceItem.h"

void PC_STATIC_AVATAR::Release()
{
    if (pRecord)
    {
        CDBTable* pTable = pRecord->GetOwner();
        if (!pTable)
        {
            LogPrintf(0x2000000, "Cant't find OwnerTable to delete(StaticAvatar is not NULL)!");
            pRecord = NULL;
            dwValue = 0;
            return;
        }
        pTable->FreeRecord(pRecord);
    }
    pRecord = NULL;
    dwValue = 0;
}

BOOL PC_STATIC_AVATAR::Take(CDBRecordList* pList, DWORD dwNewValue)
{
    dwValue = dwNewValue;
    if (!pList->size())
        BSAssertFail();
    pRecord = (CInstanceStaticAvatar*)pList->front();
    pList->erase(pList->begin());
    return TRUE;
}

int PC_STATIC_AVATAR::GetParam() const
{
    return pRecord->Param1;
}

BOOL PC_STATIC_AVATAR::SetParam(DWORD dwNewValue)
{
    std::string strQuery;
    int nOld = pRecord->Param1;
    pRecord->SetColumn(&InstanceStaticAvatarData::Param1, (int)dwNewValue);
    pRecord->BuildUpdate(strQuery, 2);

    AQ_BrutalQuery* pJob = AQ_BrutalQuery::Alloc();
    if (!pJob->Init(strQuery.c_str()))
    {
        pRecord->SetColumn(&InstanceStaticAvatarData::Param1, nOld);
        pJob->ReturnToPool();
        return FALSE;
    }
    if (!GameDBJob_Post(pJob, 1))
    {
        pRecord->SetColumn(&InstanceStaticAvatarData::Param1, nOld);
        return FALSE;
    }
    return TRUE;
}
