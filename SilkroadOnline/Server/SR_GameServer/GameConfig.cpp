#include "SR_GameServer/GameConfig.h"

#include <stdlib.h>

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/ShardInfo.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/OpenMarketAgent.h"

GameConfigMap   g_mapGameConfig;

float   g_fExpRatio = 0.0f;
float   g_fExpRatio2 = 0.0f;
float   g_fDropItemRatio = 0.0f;
float   g_fDropGoldAmountCoef = 0.0f;
float   g_fHwanGainFactor = 0.0f;
float   g_fMonsterAggroLinkDecreaseRatio = 0.0f;
int     g_bFormulaDebugMessage = 0;
int     g_bDisplayWindowUpdate = 0;
WORD    g_wGiantMonsterSpawnRatio = 0;
float   g_fPCSpeedRatio = 0.0f;
int     g_bGObjCountEnabled = 0;
DWORD   g_dwC82544 = 0;
int     g_bWinterEvent2009 = 0;
float   g_fServerEventExpBonus = 0.0f;
float   g_fServerEventSPBonus = 0.0f;
DWORD   g_bEnableScheduleJobLogFatal = 0;

// sub_426B00
const char* GameConfig_GetValue(const char* pszName)
{
    std::string strName(pszName);
    GameConfigMap::iterator it = g_mapGameConfig.find(strName);
    if (it == g_mapGameConfig.end())
        return NULL;
    return it->second.c_str();
}

namespace
{

// The percent value of a setting as a rate (the int is divided as a double).
inline void ReadPercent(const char* pszName, float& fValue)
{
    const char* pszValue = GameConfig_GetValue(pszName);
    if (pszValue)
        fValue = (float)((double)atol(pszValue) / 100.0);
}

// The rates that are logged: below 1.0 they become 1.0 ("system default"), from the limit on
// the limit; exactly 1.0 is logged as the default too.
void LoadLoggedRate(const char* pszName, float& fValue, float fLimit, const char* pszLog,
                    const char* pszDefaultLog)
{
    ReadPercent(pszName, fValue);
    if (fValue < 1.0f)
    {
        fValue = 1.0f;
        LogPrintf(0x1000000, pszDefaultLog);
        return;
    }
    if (fValue >= fLimit)
        fValue = fLimit;
    else if (fValue == 1.0f)
    {
        LogPrintf(0x1000000, pszDefaultLog);
        return;
    }
    LogPrintf(0x1000000, pszLog, (int)(fValue * 100.0));
}

// The rates that are only clamped to 1.0 .. fLimit.
void LoadClampedRate(const char* pszName, float& fValue, float fLimit)
{
    ReadPercent(pszName, fValue);
    if (fValue < 1.0f)
        fValue = 1.0f;
    else if (fValue >= fLimit)
        fValue = fLimit;
}

} // namespace

// sub_427050
void GameConfig_LoadRates()
{
    g_fExpRatio = 1.0f;
    g_fExpRatio2 = 1.0f;
    g_fDropItemRatio = 1.0f;
    g_fDropGoldAmountCoef = 1.0f;
    g_fHwanGainFactor = 100.0f;
    g_bGObjCountEnabled = 1;
    g_bDisplayWindowUpdate = 0;
    g_wGiantMonsterSpawnRatio = 14;
    g_fPCSpeedRatio = 1.0f;
    g_dwC82544 = 0;
    g_bWinterEvent2009 = 0;
    g_fMonsterAggroLinkDecreaseRatio = 0.5f;
    SYSTEMTIME time;
    GetLocalTime(&time);

    ReadPercent("MONSTER_AGGRO_LINK_DECREASE_RATIO", g_fMonsterAggroLinkDecreaseRatio);
    LoadLoggedRate("ExpRatio", g_fExpRatio, 2.5f, "Individual Exp Gain Ratio: %d",
                   "Individual Exp Gain Ratio: system default");
    LoadLoggedRate("ExpRatioParty", g_fExpRatio2, 2.5f, "Party Exp Gain Ratio: %d",
                   "Party Exp Gain Ratio: system default");
    LoadLoggedRate("DropItemRatio", g_fDropItemRatio, 3.0f, "Item Drop Ratio: %d",
                   "Item Drop Ratio: system default");
    LoadLoggedRate("DropGoldAmountCoef", g_fDropGoldAmountCoef, 2.5f,
                   "Gold Drop Amount Factor: %d", "Gold Drop Amount Factor: system default");
    LoadClampedRate("HwanGainFactor", g_fHwanGainFactor, 10.0f);

    const char* pszValue = GameConfig_GetValue("ShowFormulaDetail");
    if (pszValue)
        g_bFormulaDebugMessage = atol(pszValue) == 1;
    pszValue = GameConfig_GetValue("ShowGameServerDisplay");
    if (pszValue)
        g_bDisplayWindowUpdate = atol(pszValue) == 1;
    LoadClampedRate("PCSpeedRatio", g_fPCSpeedRatio, 3.0f);
    pszValue = GameConfig_GetValue("GiantMonster_SpawnRatio");
    if (pszValue)
        g_wGiantMonsterSpawnRatio = (WORD)(int)((double)atol(pszValue) / 100.0);
    if (!g_wGiantMonsterSpawnRatio)
        g_wGiantMonsterSpawnRatio = 14;

    pszValue = GameConfig_GetValue("WINTER_EVENT_2009");
    if (pszValue)
    {
        if (CompareNoCase(pszValue, "EVENT_ON") == CSTR_EQUAL)
        {
            g_bWinterEvent2009 = 1;
            LogPrintf(0x2000000, "WINTER EVENT 2009 START");
        }
        else
        {
            LogPrintf(0x2000000, "WINTER EVENT 2009 STOP");
        }
    }
    else
    {
        LogPrintf(0x2000000, "There is no %s info !!! is it ok?", "WINTER_EVENT_2009");
    }

    g_fServerEventSPBonus = 0.0f;
    g_fServerEventExpBonus = 0.0f;
    pszValue = GameConfig_GetValue("EnableScheduleJobLogFatal");
    if (pszValue)
        g_bEnableScheduleJobLogFatal = atol(pszValue) >= 1;
    char* pszFee = (char*)GameConfig_GetValue("SET_FEE_RATE");
    if (pszFee)
    {
        if (!g_pOpenMarketMgr)
            BSAssertFail();
        g_pOpenMarketMgr->SetSetFeeRates(pszFee);
    }
    pszFee = (char*)GameConfig_GetValue("SELL_FEE_RATE");
    if (pszFee)
    {
        if (!g_pOpenMarketMgr)
            BSAssertFail();
        g_pOpenMarketMgr->SetSellFeeRates(pszFee);
    }
}

// sub_426410
int ShardInfo_IsBattleArenaEnabled(const sShardInfo* pInfo)
{
    return pInfo->bBattleArenaRandom || pInfo->bBattleArenaParty || pInfo->bBattleArenaGuild ||
           pInfo->bBattleArenaJob;
}
