#include "GameServer/EventScriptLua.h"

#include <math.h>
#include <stdlib.h>

#include "GameServer/GameMath.h"                // Region_Normalize
#include "GameServer/GObj.h"
#include "GameServer/QuestScriptData.h"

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
