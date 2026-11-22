#include "SR_GameServer/GObjPC.h"

#include <math.h>
#include <stdlib.h>
#include <map>

#include "BSLib/BSDebug.h"
#include "BSNet/NetEngineLog.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "SR_GameServer/AsyncJobMgr.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameConfig.h"
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GObjExtern.h"
#include "SR_GameServer/GParamKeeper.h"
#include "SR_GameServer/GCharAbnormalStatusMgr.h"
#include "SR_GameServer/GObjPCState.h"
#include "NavMesh_new/RegionManagerBody.h"

// GObjPC_Params.cpp: the parameters of a player (slot 346), the regeneration tick (slot 362)
// and the place after the creation (slot 215, a town point or a teleport point moves the player
// a random distance away).

namespace
{

const char s_szGObjPCFile[] =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\GObjPC.cpp";

// CLAMP(nValue, 0, nMax) of GObjPC.cpp: a negative maximum is logged and taken.
int ClampToMax(int nValue, int nMax, int nLine)
{
    if (nMax < 0)
    {
        NetEngineLog(0x2000001,
                     "CLAMP() ==> min(%.3f) exceeded max(%.3f) value), File: %s, Line: %d",
                     0.0, (double)nMax, s_szGObjPCFile, nLine);
        nValue = 0;
    }
    else if (nValue < 0)
    {
        return 0;
    }
    if (nValue >= nMax)
        nValue = nMax;
    return nValue;
}

// The regeneration of one value: the parameter (25 HP / 26 MP) percent of the maximum, at least
// 1, at most half the maximum (line nLine of the CLAMP).
int CalcRegen(CParamKeeper* pParam, WORD wParam, int nMax, int nLine)
{
    float fMax = (float)(DWORD)nMax;
    int nValue = (int)(pParam->GetValue(wParam) * fMax / 100.0);
    if (nValue < 1)
        nValue = 1;
    return ClampToMax(nValue, (int)(fMax * 0.5), nLine);
}

// The map +0xB8 of the game reference data (the teleport points, CReferenceData::m_mapTeleport).
typedef std::map<DWORD, void*> TeleportMapView;

} // namespace

// The resistance rates of the six elements (0xC640D0; pairs of the parameters 38 + i / 44 + i).
float g_afPCResistRate[6][2] =
{
    { 0.032f, 0.052f },
    { 0.027f, 0.043f },
    { 0.042f, 0.067f },
    { 0.034f, 0.055f },
    { 0.025f, 0.039f },
    { 0.03f,  0.049f },
};

// ---------------------------------------------------------------------------------------------
// The parameters

// CGObjPC::vf346 (0x4E3200): the parameters of the player from his record and reference object
// (speeds scaled by PCSpeedRatio, level, strength, intellect, the fixed rates, the level factor
// 1.02 ^ (level - 1)); with dwArg1 1 the keeper is updated and slot 314 called.
void CGObjPC::LoadRefParams(DWORD dwArg1)
{
    CParamKeeper* pParam = &m_Param;
    RefObjChar* pRef = (RefObjChar*)m_pRecord->m_pRefObj;
    WORD wSpeed = pRef ? pRef->Speed1 : 0;
    pParam->Set(0x17, 0, 0, (float)(g_fPCSpeedRatio * (int)wSpeed));
    pRef = (RefObjChar*)m_pRecord->m_pRefObj;
    wSpeed = pRef ? pRef->Speed2 : 0;
    pParam->Set(0x18, 0, 0, (float)(g_fPCSpeedRatio * (int)wSpeed));

    pParam->Link(0x36, 3, 0);
    pParam->Link(0x37, 4, 0);
    pParam->Link(0x34, 0x36, 0);
    pParam->Link(0x35, 0x37, 0);
    pParam->Set(52, 3, 0, 1000.0f);
    pParam->Set(53, 3, 0, 1000.0f);
    pParam->Link(1, 0x34, 0);
    pParam->Link(2, 0x35, 0);
    pParam->Link(0x15, 5, 0);
    pParam->Link(0x16, 6, 0);
    pParam->Link(1, 0x15, 0);
    pParam->Link(2, 0x16, 0);
    pParam->Link(0x11, 0x0D, 0);
    pParam->Link(0x12, 0x0E, 0);
    pParam->Link(0x13, 0x0F, 0);
    pParam->Link(0x14, 0x10, 0);
    pParam->Link(1, 0x11, 0);
    pParam->Link(1, 0x12, 0);
    pParam->Link(2, 0x13, 0);
    pParam->Link(2, 0x14, 0);
    pParam->Link(0x22, 0x11, 3);
    pParam->Link(0x24, 0x12, 3);
    pParam->Link(0x23, 0x13, 3);
    pParam->Link(0x25, 0x14, 3);
    pParam->Link(0x32, 0x15, 3);
    pParam->Link(0x33, 0x16, 3);
    pParam->Link(0x3A, 0x32, 0);
    pParam->Link(0x3B, 0x33, 0);
    pParam->Set(58, 0, 0, 0.0f);
    pParam->Set(59, 0, 0, 0.0f);
    for (int i = 0; i < 6; ++i)
    {
        pParam->Link((WORD)(i + 38), 0x32, 0);
        pParam->Link((WORD)(i + 44), 0x33, 0);
        pParam->Set((WORD)(i + 38), 0, 0, (float)(g_afPCResistRate[i][0] * 100.0));
        pParam->Set((WORD)(i + 44), 0, 0, (float)(g_afPCResistRate[i][1] * 100.0));
    }
    pParam->Set(34, 0, 0, 30.599998f);     // flt_B462A8 0x41F4CCCC (not 30.6f)
    pParam->Set(36, 0, 0, 34.2f);
    pParam->Set(35, 0, 0, 49.0f);
    pParam->Set(37, 0, 0, 54.8f);
    pParam->Set(33, 0, 0, 15.0f);
    pParam->Set(11, 0, 0, 10.0f);
    pParam->Set(9, 0, 0, 10.0f);
    pParam->Link(0, 0x0B, 0);
    pParam->Link(0, 9, 0);

    CInstancePC* pRecord = (CInstancePC*)m_pRecord;
    pParam->Set(0, 0, 0, (float)(int)pRecord->CurLevel);
    pRecord = (CInstancePC*)m_pRecord;
    pParam->Set(1, 0, 0, (float)(int)(WORD)pRecord->Strength);
    pRecord = (CInstancePC*)m_pRecord;
    pParam->Set(2, 0, 0, (float)(int)(WORD)pRecord->Intellect);

    float fFactor = (float)pow(1.02, (int)GetLevel() - 1);
    float fRate = (float)(fFactor * 100.0);
    pParam->Set(54, 3, 0, fRate);
    pParam->Set(55, 3, 0, fRate);
    if (dwArg1 == 1)
    {
        pParam->Update();
        UpdateSpeed();
    }
    pParam->Set(140, 0, 0, 100.0f);
    pParam->Set(141, 0, 0, 100.0f);
    pParam->Set(60, 0, 0, 60.0f);
    pParam->Set(194, 0, 0, 0.0f);
    pParam->Set(196, 0, 0, 0.0f);
    pParam->Set(197, 0, 0, 0.0f);
    pParam->Set(195, 0, 0, 0.0f);
    pParam->Set(198, 0, 0, 0.0f);
    pParam->Set(199, 0, 0, 0.0f);
    pParam->Set(200, 0, 0, 0.0f);
}

// ---------------------------------------------------------------------------------------------
// The regeneration

// CGObjPC::vf362 (0x4E2990): a living player with penalty points outside a safe region loses 2%
// of slot 68 to the town guard (slot 319, 0x400); else, without the abnormal state 0x20 and
// with something to fill, standing (motion 0 or 4) he regenerates by the parameters 25 / 26
// (the flags +0xA2D / +0xA2C) through Recover (0x10).
void CGObjPC::RegenerateHPMP()
{
    if (GetLifeState() != 1)
        return;
    CInstancePC* pRecord = (CInstancePC*)m_pRecord;
    if (pRecord->PKPenaltyPoint > 0 &&
        !(*(const BYTE* const*)((const BYTE*)m_pRegion + 0x10))[2])
    {
        int nDamage = (int)(GetMaxHP() * 0.019999999552965164);   // dbl_B45EC8, (float)0.02
        if (GetSingleton_CGame()->m_pTownGuard)
            TakeDamage((int)GetSingleton_CGame()->m_pTownGuard, nDamage, 0, 0x400, 0);
        return;
    }
    if (m_AbnormalStatus.m_dwMask & 0x20)
        return;
    int nMaxHP = GetMaxHP();
    int nMaxMP = GetMaxMP();
    int nCurHP = GetCurHP();
    int nCurMP = GetCurMP();
    if (nMaxHP == nCurHP && nMaxMP == nCurMP)
        return;
    if (GetMotionState() && GetMotionState() != 4)
        return;
    int nHP = 0;
    int nMP = 0;
    if (m_byRegenHP)
        nHP = CalcRegen(&m_Param, 25, nMaxHP, 3577);
    if (m_byRegenMP)
        nMP = CalcRegen(&m_Param, 26, nMaxMP, 3586);
    Recover(nHP, nMP, 0x10);
}

// ---------------------------------------------------------------------------------------------
// The place after the creation

// sub_4E2C30 (__cdecl, place in edi; race, out, flag): *pOut is the place moved by 0 .. 30 in a
// random direction (TRUE) when the place is near a town point of the race or (flag set) within
// 1.0 of a teleport point of its region; FALSE with *pOut the place when neither, when the cell
// cannot be resolved or the move is refused.
BOOL GObjPC_RandomizeSpawnPlace(GOBJ_PLACE* pPlace, BYTE byRace, GOBJ_PLACE* pOut, int nFlag)
{
    *pOut = *pPlace;
    if (TownPoint_IsNear(byRace, &pPlace->x, pPlace->wRegionID) != 1 && nFlag)
    {
        if (!g_pGameReferenceData)
            BSAssertFail();
        TeleportMapView& map = *(TeleportMapView*)((BYTE*)g_pGameReferenceData + 0xB8);
        DWORD dwCount = (DWORD)map.size();
        if (!dwCount)
            return FALSE;
        TeleportMapView::iterator it = map.begin();
        DWORD i = 0;
        for (;;)
        {
            float afPos[3];
            WORD wRegion;
            WORD w48;
            AJPointRecord_Get48((const AJ_POINT_RECORD*)it->second, afPos, &wRegion, &w48);
            if (wRegion && wRegion == pPlace->wRegionID && w48 >= 1)
            {
                float dx = afPos[0] - pPlace->x;
                float dy = afPos[1] - pPlace->y;
                float dz = afPos[2] - pPlace->z;
                float fDist2 = dy * dy + dx * dx + dz * dz;
                if (sqrt((double)fDist2) <= 1.0f)
                    break;
            }
            ++i;
            ++it;
            if (i >= dwCount)
                return FALSE;
        }
    }

    if (!g_pRegionManager->ResolveCell(pPlace, 0))
        return FALSE;
    int nRoll = rand() % 101;
    float fBase;
    if (nRoll < 50)
        fBase = 20.0f;
    else if (nRoll < 80)
        fBase = 10.0f;
    else
        fBase = 0.0f;
    float fRand = (float)(rand() / 32767.0);
    fRand = (float)(fRand * 10.0);
    float fDist = fRand + fBase;
    float fAngle = (float)(rand() / 32767.0);
    fAngle = (float)(fAngle * 6.2831854820251465 + 0.0);    // dbl_B45C18 (float)(2 pi)
    pOut->x = (float)(cos((double)fAngle) * fDist + pOut->x);
    pOut->z = (float)(sin((double)fAngle) * fDist + pOut->z);
    if (g_pRegionManager->ResolveMove(1, 1, pPlace, pOut, 0, NULL))
    {
        *pOut = *pPlace;
        return FALSE;
    }
    return TRUE;
}

// CGObjPC::vf215 (0x4E2EC0): after CGObjChar's slot 215 the place: in a world one returns to,
// the randomized place (teleport points checked) or else the latest position and world of the
// record (layer 1); elsewhere the randomized place without the teleport check. With
// PCSpeedRatio above 1 the speeds come from the parameters 23 / 24 (slot 303 with 1). +0x1CB0 is
// the level record of the level (0 out of range; the lookup is inlined).
void CGObjPC::PostInitialize()
{
    CGObjChar::PostInitialize();
    GOBJ_PLACE place;
    place.dw00 = 0;
    place.dw04 = 0;
    place.wRegionID = 0;
    place.x = 0.0f;
    place.y = 0.0f;
    place.z = 0.0f;
    if (!g_pGameWorldMgr)
        BSAssertFail();
    GOBJ_PLACE* pPlace = &GObj_Place(this);
    if (g_pGameWorldMgr->CanReturnTo(m_WorldContext.m_wWorldID) == 1)
    {
        BYTE byRace = m_pRecord->m_pRefObj->Country;
        if (GObjPC_RandomizeSpawnPlace(pPlace, byRace, &place, 1) == 1)
        {
            *pPlace = place;
        }
        else
        {
            CInstancePC* pRecord = (CInstancePC*)m_pRecord;
            pPlace->wRegionID = pRecord->LatestRegion;
            pPlace->x = pRecord->PosX;
            pPlace->y = pRecord->PosY;
            pPlace->z = pRecord->PosZ;
            m_WorldContext.m_wWorldID = pRecord->WorldID;
            m_WorldContext.m_wLayerID = 1;
        }
    }
    else
    {
        BYTE byRace = m_pRecord->m_pRefObj->Country;
        if (GObjPC_RandomizeSpawnPlace(pPlace, byRace, &place, 0) == 1)
            *pPlace = place;
    }

    if (1.0f < g_fPCSpeedRatio)
    {
        m_fWalkSpeed = GetParam(23);
        m_fRunSpeed = GetParam(24);
        SetSpeedMode(1);
    }
    CGameReferenceData* pRef = GetSingleton_CGameReferenceData();
    m_dw1CB0 = (DWORD)GameReferenceData_GetLevelData(pRef, GetLevel());
}
