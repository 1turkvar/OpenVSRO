#include "LuaScript/EventScriptLua.h"

#include <math.h>
#include <stdlib.h>

#include "EngineCommon/EngineMath.h"                // Region_Normalize
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/Quest/QuestScriptData.h"
#include "BSLib/thread/ScriptState.h"            // g_EventScriptState

// sub_931BE0
int LuaTerminateMenu(lua_State* L)
{
    g_pEventScriptData->m_pPlayer->TerminateMenu();
    return 0;
}

// sub_9322A0
int LuaDeleteObject(lua_State* L)
{
    IGObj* pObj = g_pEventScriptData->m_pObject;
    pObj->SetLifeState(3, 255, 0.0f);
    pObj->UnregisterEventHandler(0);
    return 0;
}

// sub_9322E0
int LuaNpcSpownCount(lua_State* L)
{
    ++g_pEventScriptData->m_nNpcSpawnCount;
    return 0;
}

// sub_9330D0
CQuestScriptData* EventScriptData_ResetListCounts()
{
    CQuestScriptData* pData = g_pEventScriptData;
    pData->m_ListA.m_nCount = 0;
    pData->m_ListB.m_nCount = 0;
    return pData;
}

// sub_9330F0 (x87: the intermediate values are kept as floats where the original stores them).
void EventScript_RandomizeSpawnPos(float* pPos, float fRange, WORD* pRegion, float fMinDist)
{
    if (fRange <= 0.000001f)
        return;
    if (!(1.0f < fRange))
        fRange = 1.0f;
    float fThird = (float)(fRange / 3.0);
    double dBase = fThird;
    int nRoll = rand() % 101;
    if (nRoll < 70)
        dBase = dBase + dBase;
    else if (nRoll >= 90)
        dBase = 0.0;
    float fDist = (float)dBase;
    float fRand = (float)((double)rand() / 32767.0);
    fRand = fRand * fThird;
    fDist = fRand + fDist;
    if (fMinDist > fDist)
        fDist = fMinDist;
    float fAngleRand = (float)((double)rand() / 32767.0);
    float fAngle = (float)(fAngleRand * 6.283185482025146 + 0.0);
    pPos[0] = (float)(cos((double)fAngle) * fDist + pPos[0]);
    pPos[2] = (float)(sin((double)fAngle) * fDist + pPos[2]);
    Region_Normalize(pPos, pRegion);
}

namespace
{

// 0x559C70 (ReturnConst_0_6, folded: xor eax, eax / ret): LuaHisilkroadUpdate and LuaChkRevItem.
int LuaReturnZero(lua_State* L)
{
    return 0;
}

struct sScriptFunction
{
    lua_CFunction   fn;
    const char*     pszName;
};

// The registration order of sub_933210.
const sScriptFunction s_aEventScriptFunction[] =
{
    { SetEventOne,                   "SetEventOne" },
    { SetEventTwo,                   "SetEventTwo" },
    { InsertPayItemCodeName,         "InsertPayItemCodeName" },
    { InsertPayItemRatio,            "InsertPayItemRatio" },
    { InsertMenuStringList,          "InsertMenuStringList" },
    { LuaInquirSameItem,             "LuaInquirSameItem" },
    { LuaShowMenu,                   "LuaShowMenu" },
    { LuaSetCurPage,                 "LuaSetCurPage" },
    { LuaFindEmptySlotNum,           "LuaFindEmptySlotNum" },
    { LuaAddItem_EXT,                "LuaAddItem_EXT" },
    { LuaDelItem_EXT,                "LuaDelItem_EXT" },
    { LuaDeleteObject,               "LuaDeleteObject" },
    { LuaGetEventID,                 "LuaGetEventID" },
    { LuaGetDropItemCount,           "LuaGetDropItemCount" },
    { LuaTerminateMenu,              "LuaTerminateMenu" },
    { LuaRanged_rand_f,              "LuaRanged_rand_f" },
    { LuaGetPayItemRatio,            "LuaGetPayItemRatio" },
    { LuaGetPayItemCount,            "LuaGetPayItemCount" },
    { LuaNpcHandlerNum,              "LuaNpcHandlerNum" },
    { LuaSpawnObject,                "LuaSpawnObject" },
    { LuaRangedRand,                 "LuaRangedRand" },
    { LuaRangedRandMinMax,           "LuaRangedRandMinMax" },
    { LuaSetEventMultiNpc,           "LuaSetEventMultiNpc" },
    { LuaNpcMethodCanAchieveEvent,   "LuaNpcMethodCanAchieveEvent" },
    { LuaCompareGold,                "LuaCompareGold" },
    { LuaOffGold,                    "LuaOffGold" },
    { LuaInsertNpc,                  "LuaInsertNpc" },
    { LuaInsertDropItem,             "LuaInsertDropItem" },
    { LuaGetPlayerLevel,             "LuaGetPlayerLevel" },
    { LuaGetCurPage,                 "LuaGetCurPage" },
    { LuaOtherEventFlag,             "LuaOtherEventFlag" },
    { LuaNpcSpownCount,              "LuaNpcSpownCount" },
    { LuaInsertEvent,                "LuaInsertEvent" },
    { LuaInsertFunctionStringList,   "LuaInsertFunctionStringList" },
    { LuabChkHiSilkEvent,            "LuabChkHiSilkEvent" },
    { LuaGetCountEmptyInventory,     "LuaGetCountEmptyInventory" },
    { LuaGetEventMenuResponse,       "LuaGetEventMenuResponse" },
    { LuaGetItemSize,                "LuaGetItemSize" },
    { LuaSetNpcTalkMenu,             "LuaSetNpcTalkMenu" },
    { LuaDeleteNpc,                  "LuaDeleteNpc" },
    { LuaSetEventTimer,              "LuaSetEventTimer" },
    { LuaReturnZero,                 "LuaHisilkroadUpdate" },
    { LuabChkHiSilkEvent,            "LuaChkCurTimeEventItem" },
    { LuaReturnZero,                 "LuaChkRevItem" },
    { LuaDisPlayEnableTalkMenuItem,  "LuaDisPlayEnableTalkMenuItem" },
    { LuabChkHiSilkEvent,            "LuabEnableTalkMenu" },
    { LuaGiveEventPoint_EXP_Gold,    "LuaGiveEventPoint_EXP_Gold" },
    { LuaEventInQuireSameItem,       "LuaEventInQuireSameItem" },
    { LuaShowEventRewardWindow,      "LuaShowEventRewardWindow" },
    { LuabSetPayEvent,               "LuabSetPayEvent" },
    { LuaEngageBuffSkill,            "LuaEngageBuffSkill" },
    { LuaIsActiveBuff,               "LuaIsActiveBuff" },
    { LuaRanged_rand_n,              "LuaRanged_rand_n" },
    { LuaShowMenuCommon,             "LuaShowMenuCommon" },
    { LuaGetPlayerGender,            "LuaGetPlayerGender" },
};

}   // namespace

// sub_933210
bool EventScript_RegisterFunctions()
{
    bool bResult = false;
    for (size_t i = 0; i < _countof(s_aEventScriptFunction); ++i)
    {
        bResult = g_EventScriptState.Register(s_aEventScriptFunction[i].fn,
                                              s_aEventScriptFunction[i].pszName);
    }
    return bResult;
}
