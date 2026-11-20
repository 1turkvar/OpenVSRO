#pragma once

#include <windows.h>
#include <map>
#include <string>

// The settings of the game server (name -> value strings, 0xD6780C) and the rates InitializeGame
// takes from them. The map is filled by the settings loader of the start-up.
typedef std::map<std::string, std::string> GameConfigMap;
extern GameConfigMap g_mapGameConfig;                   // 0xD6780C

// sub_426B00 (name in ecx): the value of the setting, NULL without one.
const char* GameConfig_GetValue(const char* pszName);
// sub_427050 (InitializeGame): the rates, the switches and the fees of the settings.
void GameConfig_LoadRates();

// The values sub_427050 sets (the rates are percent values / 100).
extern float    g_fExpRatio;                    // 0xC82518 ExpRatio, 1.0 .. 2.5
extern float    g_fExpRatio2;                   // 0xC8251C ExpRatioParty, 1.0 .. 2.5
extern float    g_fDropItemRatio;               // 0xC82520 DropItemRatio, 1.0 .. 3.0
extern float    g_fDropGoldAmountCoef;          // 0xC82524 DropGoldAmountCoef, 1.0 .. 2.5
extern float    g_fHwanGainFactor;              // 0xC82528 HwanGainFactor, 1.0 .. 10.0
extern float    g_fMonsterAggroLinkDecreaseRatio;   // 0xC8252C (default 0.5)
extern int      g_bFormulaDebugMessage;         // 0xC82530 ShowFormulaDetail == 1
extern int      g_bDisplayWindowUpdate;         // 0xC82534 ShowGameServerDisplay == 1
extern WORD     g_wGiantMonsterSpawnRatio;      // 0xC82538 (default 14)
extern float    g_fPCSpeedRatio;                // 0xC8253C PCSpeedRatio, 1.0 .. 3.0
extern int      g_nC82540;                      // 0xC82540 (1)
extern DWORD    g_dwC82544;                     // 0xC82544 (0)
extern int      g_bWinterEvent2009;             // 0xC82564 WINTER_EVENT_2009 == EVENT_ON
extern float    g_fC82568;                      // 0xC82568 (0)
extern float    g_fC8256C;                      // 0xC8256C (0)
extern DWORD    g_dwC82570;                     // 0xC82570 EnableScheduleJobLogFatal >= 1

// sub_426410 (shard info in eax): TRUE when a battle arena kind (random, party, guild, job) is
// enabled.
struct sShardInfo;
int ShardInfo_IsBattleArenaEnabled(const sShardInfo* pInfo);

// ---------------------------------------------------------------------------------------------
// Provided by GS17 (COpenMarketMgr, 0xD6A958): sub_47BFC0 / sub_47C0D0 take the SET_FEE_RATE /
// SELL_FEE_RATE strings.
class COpenMarketMgr;
void OpenMarketMgr_SetFeeRate(COpenMarketMgr* pMgr, char* pszValue);
void OpenMarketMgr_SetSellFeeRate(COpenMarketMgr* pMgr, char* pszValue);
