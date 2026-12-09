// The shard information of the main process, the configuration helpers and the data structures
// of the login sequence that go into packets.

#include "SR_ShardManager/ShardData.h"

#include "BSNet/Msg.h"
#include "ServerFramework/ServerConfig.h"
#include "SR_ShardManager/MainProcess.h"
#include "SR_ShardManager/User.h"

// ---------------------------------------------------------------------------------------------
// sShardInfo

void sShardInfo::Write(CMsg* pMsg) const
{
    pMsg->WriteBytes(&nLocale, 4);
    pMsg->WriteBytes(&bTeenage, 1);
    pMsg->WriteBytes(&b05, 1);
    Msg_WriteString(pMsg, strCrestFtpUrl.c_str());
    pMsg->WriteBytes(&bRequestPeriod, 1);
    pMsg->WriteBytes(&bSiegeRunning, 1);
    pMsg->WriteBytes(&bTaxPeriod, 1);
    pMsg->WriteBytes(&stPrevSiegeBegin, sizeof(SYSTEMTIME));
    pMsg->WriteBytes(&stSiegeBegin, sizeof(SYSTEMTIME));
    pMsg->WriteBytes(&stSiegeEnd, sizeof(SYSTEMTIME));
    pMsg->WriteBytes(&stPeriodBegin, sizeof(SYSTEMTIME));
    pMsg->WriteBytes(&stPeriodEnd, sizeof(SYSTEMTIME));
    Msg_WriteString(pMsg, strBillingServerUrl.c_str());
    pMsg->WriteBytes(&byMeterRateFirstHour, 1);
    pMsg->WriteBytes(&byMeterRateSecondHour, 1);
    pMsg->WriteBytes(&bFlagEvent, 4);
    pMsg->WriteBytes(&bBattleArenaRandom, 1);
    pMsg->WriteBytes(&bBattleArenaParty, 1);
    pMsg->WriteBytes(&bBattleArenaGuild, 1);
    pMsg->WriteBytes(&bBattleArenaJob, 1);
    pMsg->WriteBytes(&bArenaMatchOccupy, 1);
    pMsg->WriteBytes(&bArenaMatchPoint, 1);
    pMsg->WriteBytes(&bArenaMatchFlag, 1);
    pMsg->WriteBytes(&wBattleArenaFlags, 2);
    pMsg->WriteBytes(&bServerEventSystem, 1);
}

// ---------------------------------------------------------------------------------------------
// Configuration

// The same lookup as the framework's ServerConfig_FindExtraValue (SR_ShardManager has its own
// copy of the code).
const char* ServerConfig_GetValue(const char* pszKey)
{
    return ServerConfig_FindExtraValue(pszKey);
}

int Util_StrCmpNoCase(const char* psz1, const char* psz2)
{
    int nLen2 = lstrlenA(psz2);
    int nLen1 = lstrlenA(psz1);
    return CompareStringA(LOCALE_USER_DEFAULT, NORM_IGNORECASE | NORM_IGNOREKANATYPE, psz1, nLen1,
                          psz2, nLen2) - CSTR_EQUAL;
}

// ---------------------------------------------------------------------------------------------
// Login data

void sUserLoginInfo_Write(const sUserLoginInfo* pInfo, CMsg* pMsg)
{
    pMsg->WriteBytes(&pInfo->dwJID, 4);
    pMsg->WriteBytes(&pInfo->dwCharID, 4);
    pMsg->WriteBytes(&pInfo->wAgentBodyID, 2);
    pMsg->WriteBytes(&pInfo->dwClientSessionID, 4);
    pMsg->WriteBytes(&pInfo->b014, 1);
    pMsg->WriteBytes(&pInfo->b015, 1);
    pMsg->WriteBytes(&pInfo->b016, 1);
    pMsg->WriteBytes(pInfo->ab01C, sizeof(pInfo->ab01C));
    pMsg->WriteBytes(&pInfo->dw018, 4);
}

void sCharCreateData::Read(CMsg* pMsg)
{
    Msg_ReadString(pMsg, strName);
    pMsg->Read(dwRefObjID);
    pMsg->Read(byScale);
    for (int i = 0; i < 4; ++i)
        pMsg->Read(adwItem[i]);
}

// The accessors the character lobby of the main process uses.
sCharCreateData* sCharCreateData_New()
{
    return new sCharCreateData;
}

void sCharCreateData_Delete(sCharCreateData* pData)
{
    delete pData;
}

void sCharCreateData_Read(sCharCreateData* pData, CMsg* pMsg)
{
    pData->Read(pMsg);
}

const std::string& sCharCreateData_GetName(const sCharCreateData* pData)
{
    return pData->strName;
}

DWORD sCharCreateData_GetField30(const sCharCreateData* pData)
{
    return pData->adwItem[3];
}
