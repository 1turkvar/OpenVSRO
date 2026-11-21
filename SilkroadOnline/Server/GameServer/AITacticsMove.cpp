#include "GameServer/AITactics.h"

#include <math.h>
#include <stdlib.h>
#include <strsafe.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/ReferenceData.h"         // RefTacticsRow, RefNestRow
#include "GameServer/GameAI.h"
#include "GameServer/GameExtern.h"              // GetSingleton_CGameAI
#include "GameServer/GameMath.h"
#include "GameServer/GameServerExtern.h"        // Game_FindObjectByID, g_pMap
#include "GameServer/GameWorldExtern.h"         // GObj_Place, g_pCC387C
#include "GameServer/GObjChar.h"
#include "GameServer/GObjMover.h"               // GOBJ_MOVE_INFO
#include "GameServer/GObjMobile.h"              // MoveInfo_Write
#include "GameServer/WorldMap.h"                // g_pManager_D6A974

// AITacticsMove.cpp: the move, turn and warp commands of AI::CTactics and the checks of the
// places it moves to (the free steps, the home and the pursuit range).

// ---------------------------------------------------------------------------------------------
// Provided by GS52 and the owner of the navigation data (0xCC387C): the dungeon blocks and
// their portals, as MoveInDungeon calls them.

// sub_5564F0 (region in ax, manager in ecx): the reference dungeon of the region (the map +4
// of the manager; asserts without one).
void* RefDungeon_Find(WORD wRegionID, CManager_D6A974* pManager);
// The block count (the vector +8, STL_vector_size_4546E0) and the region ID (+4).
DWORD RefDungeon_GetBlockCount(void* pRefDungeon);
WORD RefDungeon_GetRegionID(void* pRefDungeon);
// vf04 (+0x10): the block; vf05 (+0x14): the portal cell of the block on the fastest way to
// the destination block, -1 when there is none.
void* RefDungeon_GetBlock(void* pRefDungeon, DWORD dwBlockID);
int RefDungeon_GetFastestCell(void* pRefDungeon, DWORD dwCurBlockID, DWORD dwDestBlockID);
// Block vf07 (+0x1C): the portal of the cell (cell ID, block, point), NULL without one;
// vf06 (+0x18): the two portal points between two cells (HIWORD first, LOWORD second), -1.
const WORD* RefDungeonBlock_GetPortal(void* pBlock, int nCellID);
DWORD RefDungeonBlock_GetPortalPoints(void* pBlock, DWORD dwCurCellID, DWORD dwDestCellID);
// Region vf13 (+0x34): the position of the point of the block, NULL without one.
const float* DungeonRegion_GetPoint(void* pRegion, DWORD dwBlockID, DWORD dwPointID);
// The navigation cell of a place (+0): vf00 its ID, vf05 (+0x14) the block of the place's +4.
DWORD NavCell_GetID(void* pCell);
DWORD NavCell_GetBlockID(void* pCell, DWORD dw04);

namespace
{

// The navigation check of a move from pCur to pNew (slot 12 of 0xCC387C) with the flag of a
// player or COS owner, as the callers compute it.
inline DWORD AI_ResolveMove(CGObjChar* pOwner, const GOBJ_PLACE* pCur, GOBJ_PLACE* pNew)
{
    int nPCorCOS = (pOwner->IsPC() || pOwner->IsCOS()) ? 1 : 0;
    return GameObjIDAllocator_ResolveMove(g_pCC387C, nPCorCOS, 1, (GOBJ_PLACE*)pCur, pNew, 0,
                                          NULL);
}

inline bool AI_IsBlocked(DWORD dwResult)
{
    return (dwResult & 0x10000000) || (dwResult & 1);
}

} // namespace

// ---------------------------------------------------------------------------------------------
// AI::CTactics: the commands

BOOL AI::CTactics::SendTurnCmd(const float* pvDir)
{
    CMsg* pMsg = AllocCmdMsg(0x7023);
    float fRadian = (float)atan2((double)pvDir[2], (double)pvDir[0]);
    float fDegree = (float)((double)fRadian * (double)57.29578f);
    DWORD dwAngle = (WORD)(int)(fDegree / 360.0 * 65535.0);
    pMsg->WriteBytes(&dwAngle, 2);
    return PushCmd(pMsg);
}

BOOL AI::CTactics::SendMoveCmd(const float* pvDir, float fDist)
{
    // Only the type, the region and the destination are set (the rest is the stack's).
    GOBJ_MOVE_INFO move;
    move.byType = GOBJ_MOVE_BY_DEST;
    WORD wRegionID;
    m_pOwner->GetRegionID(&wRegionID);
    if (!g_pMap)
        BSAssertFail();
    GOBJ_POSITION pos;
    if (!Map_FindRegion((DWORD*)m_pOwner->GetWorldID(&pos), wRegionID))
        BSAssertFail();
    float fX = pvDir[0] * fDist;
    if (wRegionID & 0x8000)
    {
        // A dungeon: no region steps.
        float fY = pvDir[1] * fDist;
        float fZ = fDist * pvDir[2];
        const GOBJ_PLACE& place = GObj_Place(m_pOwner);
        move.wRegionID = wRegionID;
        float fDestX = place.x + fX;
        float fDestY = place.y + fY;
        float fDestZ = place.z + fZ;
        move.x = (int)fDestX;
        move.y = (int)fDestY;
        move.z = (int)fDestZ;
    }
    else
    {
        float fY = pvDir[1] * fDist;
        float fZ = fDist * pvDir[2];
        GOBJ_PLACE dest = GObj_Place(m_pOwner);
        float afPos[3];
        afPos[0] = fX + dest.x;
        afPos[1] = dest.y + fY;
        afPos[2] = dest.z + fZ;
        Region_Normalize(afPos, &dest.wRegionID);
        move.wRegionID = dest.wRegionID;
        move.x = (int)afPos[0];
        move.y = (int)afPos[1];
        move.z = (int)afPos[2];
    }
    CMsg* pMsg = AllocCmdMsg(0x7021);
    MoveInfo_Write(&move, pMsg, FALSE);
    return PushCmd(pMsg);
}

BYTE AI::CTactics::SendWarpCmd(GOBJ_PLACE place)
{
    if (m_pOwner->IsMoving() == 1)
        SendTurnCmd(m_pOwner->m_vDir);
    if (!(GObj_Place(m_pOwner).wRegionID & 0x8000) && (place.wRegionID & 0x8000))
        return (BYTE)LogPrintf(0x2000001, "Trying to warp to dungeon!!!");
    CMsg* pMsg = AllocCmdMsg(0x7022);
    pMsg->WriteBytes(&place, sizeof(place));
    return (BYTE)PushCmd(pMsg);
}

BOOL AI::CTactics::SendSkillCmd(DWORD dwTarget, DWORD dwSkillID)
{
    CMsg* pMsg = AllocCmdMsg(0x7070);
    BYTE byOne = 1;
    pMsg->WriteBytes(&dwTarget, 4);
    pMsg->WriteBytes(&byOne, 1);
    pMsg->WriteBytes(&dwSkillID, 4);
    return PushCmd(pMsg);
}

int AI::CTactics::UpdateRunMode(BYTE byParam)
{
    BYTE byRunMode = 0;
    (this->*m_apfnAction[10])((DWORD)(DWORD_PTR)&byParam, (DWORD)(DWORD_PTR)&byRunMode);
    if (m_pOwner->m_Move.bySpeedMode != byRunMode)
    {
        BYTE byKind = (BYTE)((byRunMode == 1) + 2);
        CMsg* pMsg = AllocCmdMsg(0x704F);
        pMsg->WriteBytes(&byKind, 1);
        PushCmd(pMsg);
    }
    return 0;
}

int AI::CTactics::MoveTo(float* pvDir, float fDist)
{
    CGObjChar* pOwner = m_pOwner;
    if (pOwner->m_fRunSpeed > 0.0f && (double)fDist > (double)0.01f)
    {
        m_Place19C = GObj_Place(pOwner);
        if (!pOwner->IsMoving())
            m_SpawnPlace = m_Place19C;
        SendMoveCmd(pvDir, fDist);
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------
// AI::CTactics: the free steps

int AI::CTactics::FindFreeStep(float* pvDir, const GOBJ_PLACE* pPlace, const BYTE* pbTries)
{
    float fStep = (float)((double)m_pOwner->m_fSpeed * 300.0 / 1000.0);
    float afDir[3];
    afDir[0] = pvDir[0];
    afDir[1] = pvDir[1];
    afDir[2] = pvDir[2];
    float fAngle = (float)atan2((double)pvDir[2], (double)pvDir[0]);
    GOBJ_PLACE dest;
    AIPlace_Clear(&dest);
    DWORD dwTries = 0;
    BOOL bTurned = FALSE;
    float fLength = fStep;
    for (;;)
    {
        dest.wRegionID = pPlace->wRegionID;
        float fX = afDir[0] * fLength;
        float fY = afDir[1] * fLength;
        float fZ = fLength * afDir[2];
        dest.x = pPlace->x + fX;
        dest.y = pPlace->y + fY;
        dest.z = pPlace->z + fZ;
        Region_Normalize(&dest.x, &dest.wRegionID);
        DWORD dwResult = GameObjIDAllocator_ResolveMove(g_pCC387C, 0, 1, (GOBJ_PLACE*)pPlace,
                                                        &dest, 0, NULL);
        if (!AI_IsBlocked(dwResult))
            break;
        ++dwTries;
        bTurned = TRUE;
        int nSign = m_nTurnSign;
        if (nSign != 1 && nSign != -1)
            BSAssertFail();
        // 30 degrees further to the side of the tactics.
        fAngle = (float)((double)m_nTurnSign * (double)0.5235988f + fAngle);
        float fCos = (float)cos(fAngle);
        float fSin = (float)sin(fAngle);
        afDir[0] = fCos;
        afDir[1] = 0.0f;
        afDir[2] = fSin;
        if (fStep >= 5.0f)
        {
            fLength = fStep;
        }
        else
        {
            fStep = 5.0f;
            fLength = 5.0f;
        }
        if (dwTries > *pbTries)
        {
            pvDir[0] = fCos;
            pvDir[1] = 0.0f;
            pvDir[2] = fSin;
            return 1;
        }
    }
    if (bTurned == TRUE)
    {
        pvDir[0] = afDir[0];
        pvDir[1] = afDir[1];
        pvDir[2] = afDir[2];
    }
    return 0;
}

int AI::CTactics::CheckDetour(float* pvDir, const GOBJ_PLACE* pPlace, float* pfDist)
{
    if (m_pOwner->IsMoving() == 1)
        return 2;
    return FindDetour(pvDir, pPlace, pfDist);
}

int AI::CTactics::FindDetour(float* pvDir, const GOBJ_PLACE* pPlace, float* pfDist)
{
    float fDist = *pfDist;
    GOBJ_PLACE dest;
    dest.wRegionID = pPlace->wRegionID;
    dest.dw00 = 0;
    dest.dw04 = 0;
    float fX = pvDir[0] * fDist;
    float fY = pvDir[1] * fDist;
    float fZ = fDist * pvDir[2];
    dest.x = pPlace->x + fX;
    dest.y = pPlace->y + fY;
    dest.z = pPlace->z + fZ;
    Region_Normalize(&dest.x, &dest.wRegionID);
    DWORD dwResult = GameObjIDAllocator_ResolveMove(g_pCC387C, 0, 1, (GOBJ_PLACE*)pPlace, &dest,
                                                    0, NULL);
    if (!AI_IsBlocked(dwResult))
        return 0;

    float fRadius = *pfDist;
    if (fRadius >= 15.0f)
    {
        if (fRadius >= 20.0f)
            fRadius = 20.0f;
    }
    else
    {
        fRadius = 15.0f;
    }
    int nIndex = GetSingleton_CGameAI()->GetDirectionIndex(pvDir);
    dest = *pPlace;
    float fDirX;
    float fDirY;
    float fDirZ;
    for (int i = 1; ; )
    {
        dest.wRegionID = pPlace->wRegionID;
        const float* pDir = g_afAIDirection[(i + nIndex) % 36];
        fDirX = pDir[0];
        fDirY = pDir[1];
        fDirZ = pDir[2];
        float fStepX = fDirX * fRadius;
        float fStepY = fDirY * fRadius;
        float fStepZ = fRadius * fDirZ;
        dest.x = pPlace->x + fStepX;
        dest.y = pPlace->y + fStepY;
        dest.z = pPlace->z + fStepZ;
        Region_Normalize(&dest.x, &dest.wRegionID);
        if (!AI_IsBlocked(AI_ResolveMove(m_pOwner, pPlace, &dest)))
            break;
        if (++i >= 36)
        {
            *pfDist = 20.0f;
            return 1;
        }
    }
    pvDir[0] = fDirX;
    *pfDist = 20.0f;
    pvDir[1] = fDirY;
    pvDir[2] = fDirZ;
    return 0;
}

// ---------------------------------------------------------------------------------------------
// AI::CTactics: the place checks

bool AI::CTactics::IsAhead(const GOBJ_PLACE* pPlace)
{
    const GOBJ_PLACE& owner = GObj_Place(m_pOwner);
    float afToPlace[3];
    Region_GetOffsetChecked(afToPlace, &pPlace->x, &owner.x, &owner.wRegionID,
                            &pPlace->wRegionID);
    float afToLast[3];
    Region_GetOffsetChecked(afToLast, &m_Place19C.x, &owner.x, &owner.wRegionID,
                            &m_Place19C.wRegionID);
    float fDot = afToLast[2] * afToPlace[2] + afToLast[0] * afToPlace[0];
    return fDot > 0.0;
}

bool AI::CTactics::IsNear(const GOBJ_PLACE* pPlace)
{
    const GOBJ_PLACE& owner = GObj_Place(m_pOwner);
    float afOffset[3];
    Region_GetOffsetChecked(afOffset, &pPlace->x, &owner.x, &owner.wRegionID,
                            &pPlace->wRegionID);
    float fSquare = afOffset[1] * afOffset[1] + afOffset[0] * afOffset[0]
                  + afOffset[2] * afOffset[2];
    return (float)sqrt((double)fSquare) < 5.0;
}

BYTE AI::CTactics::GetWanderDirection(float* pvDir, float* pfDist)
{
    CGObjChar* pOwner = m_pOwner;
    if (pOwner->m_fRunSpeed <= 0.000001 || !GObj_Place(pOwner).dw00)
        return 0;
    GOBJ_PLACE place = GObj_Place(pOwner);

    int nSign = rand() % 2;
    int nDistance = rand() % 40;
    *pfDist = (float)((double)((nSign != 0 ? 1 : -1) * nDistance) + 85.0);
    // BUG(GS-971): the Z component of the owner's direction (+2C) is taken as its angle.
    float fBase = m_pOwner->m_vDir[2];
    int nDegree = abs(rand()) % 91 + 45;
    int nTurn = (rand() % 2 != 0) ? 1 : -1;
    float fTurn = (float)((double)(nDegree * nTurn) * (double)0.017453292f);
    const float* pvOwnerDir = m_pOwner->m_vDir;
    float fAngle = fBase + fTurn;
    float fCos = (float)cos(fAngle);
    float fSin = (float)sin(fAngle);
    pvDir[0] = pvOwnerDir[0] + fCos;
    pvDir[1] = (float)(pvOwnerDir[1] + 0.0);
    pvDir[2] = pvOwnerDir[2] + fSin;
    Vec3_Normalize(pvDir);
    if (m_dw14C)
    {
        CGObjChar* pLeader = Game_FindObjectByID(m_dw14C);
        if (pLeader)
        {
            // Towards the leader.
            float afOffset[3];
            Region_GetOffsetXZ(afOffset, &place.x, &GObj_Place(pLeader).x, &place.wRegionID,
                               &GObj_Place(pLeader).wRegionID);
            Vec3_Normalize(afOffset);
            pvDir[0] = pvDir[0] + afOffset[0];
            pvDir[1] = pvDir[1] + afOffset[1];
            pvDir[2] = pvDir[2] + afOffset[2];
        }
    }
    Vec3_Normalize(pvDir);

    GOBJ_PLACE dest;
    dest.wRegionID = place.wRegionID;
    dest.dw00 = 0;
    dest.dw04 = 0;
    float fX = pvDir[0] * 30.0f;
    float fY = pvDir[1] * 30.0f;
    float fZ = 30.0f * pvDir[2];
    dest.x = fX + place.x;
    dest.y = place.y + fY;
    dest.z = place.z + fZ;
    Region_Normalize(&dest.x, &dest.wRegionID);
    if (AI_IsBlocked(AI_ResolveMove(m_pOwner, &place, &dest)))
    {
        pvDir[0] = (float)(pvDir[0] * -1.0);
        pvDir[1] = (float)(pvDir[1] * -1.0);
        pvDir[2] = (float)(-1.0 * pvDir[2]);
    }
    return 1;
}

DWORD AI::CTactics::SetHomingPlace(const GOBJ_PLACE* pPlace)
{
    CNest* pNest = m_pNest;
    const GOBJ_PLACE* pHome = pNest ? &pNest->m_Place : &m_HomePlace;
    GOBJ_PLACE home = *pHome;
    WORD wPlaceRegion = pPlace->wRegionID;
    float afPlace[3];
    afPlace[0] = pPlace->x;
    afPlace[1] = pPlace->y;
    afPlace[2] = pPlace->z;
    float afOffset[3];
    Region_GetOffsetXZ(afOffset, &home.x, afPlace, &home.wRegionID, &wPlaceRegion);
    Vec3_Normalize(afOffset);
    float fRadius;
    if (pNest)
        fRadius = (float)(double)(int)pNest->m_pRef->Radius;
    else
        fRadius = m_fHomeRadius;
    int nRandom = rand() % (1 - (int)(fRadius / -3.0));
    // The original copies the region as a DWORD whose high WORD is the stack's.
    m_Place16C = home;
    float fStep = (float)((double)nRandom + (double)(float)(fRadius / 3.0));
    if (!m_pOwner->IsSiegeObjectType4())
    {
        float fX = afOffset[0] * fStep;
        float fY = afOffset[1] * fStep;
        float fZ = fStep * afOffset[2];
        m_Place16C.x = m_Place16C.x + fX;
        m_Place16C.y = m_Place16C.y + fY;
        m_Place16C.z = fZ + m_Place16C.z;
    }
    Region_Normalize(&m_Place16C.x, &m_Place16C.wRegionID);
    return AI_ResolveMove(m_pOwner, &home, &m_Place16C);
}

bool AI::CTactics::IsInPursuitRange(float fDist)
{
    float fRange = (float)(int)m_pRef->dw7C;
    if (!m_pRef->b79 || m_pRef->b79 == 2)
        return true;
    if (fRange == 0.0f)
        return true;
    if (!m_pNest)
        return fDist < fRange;
    GOBJ_PLACE home = m_HomePlace;
    const GOBJ_PLACE& owner = GObj_Place(m_pOwner);
    if (!Region_IsNear(&owner.wRegionID, &home.wRegionID))
        return false;
    float afOffset[3];
    Region_GetOffsetXZ(afOffset, &owner.x, &home.x, &owner.wRegionID, &home.wRegionID);
    float fHomeDist = Vec3_Length(afOffset);
    float fLimit = (float)(m_fHomeRadius * 1.5);
    float fOver = fHomeDist - fLimit;
    if (fOver > 0.0f)
        fRange = fRange - fOver;
    return !(fRange < fDist);
}

bool AI::CTactics::IsInHomeRadius(const GOBJ_PLACE* pPlace)
{
    GOBJ_PLACE home;
    float fRadius;
    bool bNest = false;
    if (!m_pOwner->IsSiegeObjectType1() && !m_pOwner->IsSiegeObjectType4())
    {
        if (m_pNest)
        {
            home = m_pNest->m_Place;
            fRadius = (float)(double)(int)m_pNest->m_pRef->Radius;
            bNest = true;
        }
        else if ((int)m_pRef->dw84 <= 0)
        {
            return true;
        }
    }
    if (!bNest)
    {
        fRadius = m_fHomeRadius;
        home = m_HomePlace;
    }
    float fLimit;
    BYTE byKind = m_pRef->b80;
    if (byKind == 0)
        fLimit = fRadius;
    else if (byKind == 1)
        fLimit = (float)(fRadius * 1.5);
    else
        return true;
    float afOffset[3];
    Region_GetOffsetXZ(afOffset, &pPlace->x, &home.x, &pPlace->wRegionID, &home.wRegionID);
    float fSquare = afOffset[1] * afOffset[1] + afOffset[0] * afOffset[0]
                  + afOffset[2] * afOffset[2];
    return (float)sqrt((double)fSquare) < fLimit;
}

// ---------------------------------------------------------------------------------------------
// AI::CTactics: the dungeon path

namespace
{

// The step length of MoveInDungeon: 5 .. 4294967296.
inline float DungeonStep_Clamp(float fLength)
{
    if (fLength < 5.0f)
        return 5.0f;
    if (fLength >= 4294967296.0f)
        return 4294967296.0f;
    return fLength;
}

// The two path logs of MoveInDungeon: the blocks, the places, the world, the reference object
// and the tactics (pdwFastest: the portal cell, only in the second format).
void DungeonPath_Log(AI::CTactics* pTactics, void* pRefDungeon, const char* pszFormat,
                     const char* pszLog, DWORD dwCurBlock, DWORD dwDestBlock,
                     const DWORD* pdwFastest, const GOBJ_PLACE* pPlace,
                     const GOBJ_PLACE* pDest)
{
    WORD wWorldID = 0;
    DWORD dwRefObjID = 0;
    DWORD dwTacticsID = 0;
    if (pTactics->m_pOwner)
    {
        GOBJ_POSITION pos;
        wWorldID = pTactics->m_pOwner->GetWorldID(&pos)->wGameWorldID;
    }
    if (pTactics->m_pRef)
    {
        dwRefObjID = pTactics->m_pRef->dw04;
        dwTacticsID = pTactics->m_pRef->TacticsID;
    }
    char szArg[0x400];
    DWORD dwBlocks = RefDungeon_GetBlockCount(pRefDungeon);
    const BYTE* pbPlaceRegion = (const BYTE*)&pPlace->wRegionID;
    const BYTE* pbDestRegion = (const BYTE*)&pDest->wRegionID;
    if (pdwFastest)
    {
        StringCchPrintfA(szArg, 0x400, pszFormat, dwBlocks, dwCurBlock, dwDestBlock,
                         *pdwFastest, (DWORD)pPlace->wRegionID, (DWORD)pbPlaceRegion[0],
                         (DWORD)pbPlaceRegion[1], (double)pPlace->x, (double)pPlace->y,
                         (double)pPlace->z, (DWORD)pDest->wRegionID, (DWORD)pbDestRegion[0],
                         (DWORD)pbDestRegion[1], (double)pDest->x, (double)pDest->y,
                         (double)pDest->z, (DWORD)wWorldID, dwRefObjID, dwTacticsID);
    }
    else
    {
        StringCchPrintfA(szArg, 0x400, pszFormat, dwBlocks, dwCurBlock, dwDestBlock,
                         (DWORD)pPlace->wRegionID, (DWORD)pbPlaceRegion[0],
                         (DWORD)pbPlaceRegion[1], (double)pPlace->x, (double)pPlace->y,
                         (double)pPlace->z, (DWORD)pDest->wRegionID, (DWORD)pbDestRegion[0],
                         (DWORD)pbDestRegion[1], (double)pDest->x, (double)pDest->y,
                         (double)pDest->z, (DWORD)wWorldID, dwRefObjID, dwTacticsID);
    }
    LogPrintf(0x2000001, pszLog, szArg);
}

const char* const DUNGEON_PATH_FORMAT =
    "Total Block Size : %d, CurBlockID : %d, DestBlockID : %d, CurPosRegionID : %d, "
    "CurPosRegion X : %d, CurPosRegion Z : %d, CurPosX : %f, CurPosY : %f, CurPosZ : %f, "
    "DestPosRegionID : %d, DestPosRegion X : %d, DestPosRegion Z : %d, DestPosX : %f, "
    "DestPosY : %f, DestPosZ : %f, WorldID : %d, RefObjID : %d, TacticsID : %d";
const char* const DUNGEON_PORTAL_FORMAT =
    "Total Block Size : %d, CurBlockID : %d, DestBlockID : %d, FastestCurBlockCellID : %d, "
    "CurPosRegionID : %d, CurPosRegion X : %d, CurPosRegion Z : %d, CurPosX : %f, CurPosY : "
    "%f, CurPosZ : %f, DestPosRegionID : %d, DestPosRegion X : %d, DestPosRegion Z : %d, "
    "DestPosX : %f, DestPosY : %f, DestPosZ : %f, WorldID : %d, RefObjID : %d, TacticsID : %d";

} // namespace

int AI::CTactics::MoveInDungeon(GOBJ_PLACE* pDest, GOBJ_PLACE* pPlace)
{
    if (!(pPlace->wRegionID & 0x8000))
    {
        BSAssertFail();
        return 1;
    }
    if (!g_pMap)
        BSAssertFail();
    GOBJ_POSITION pos;
    void* pRegion = Map_FindRegion((DWORD*)m_pOwner->GetWorldID(&pos), pPlace->wRegionID);
    if (!g_pManager_D6A974)
        BSAssertFail();
    void* pRefDungeon = RefDungeon_Find(pPlace->wRegionID, g_pManager_D6A974);
    if (!pRegion)
    {
        BSAssertFail();
        DWORD dwWorldID = 0;
        if (m_pOwner)
            dwWorldID = m_pOwner->GetWorldID(&pos)->wGameWorldID;
        LogPrintf(0x2000001, "pRegion == NULL. WorldID : %d, RegionID : %d", dwWorldID,
                  (DWORD)pPlace->wRegionID);
        return 1;
    }
    if (!pRefDungeon)
    {
        BSAssertFail();
        LogPrintf(0x2000001, "pRefDungeon == NULL. RegionID : %d", (DWORD)pPlace->wRegionID);
        return 1;
    }
    if (!(pPlace->wRegionID & 0x8000))
        BSAssertFail();
    DWORD dwCurBlock = NavCell_GetBlockID((void*)(DWORD_PTR)pPlace->dw00, pPlace->dw04);
    if (!(pDest->wRegionID & 0x8000))
        BSAssertFail();
    DWORD dwDestBlock = NavCell_GetBlockID((void*)(DWORD_PTR)pDest->dw00, pDest->dw04);
    DWORD dwCurCell = 0;
    DWORD dwDestCell = 0;
    if (pPlace->dw00)
        dwCurCell = NavCell_GetID((void*)(DWORD_PTR)pPlace->dw00);
    if (pDest->dw00)
        dwDestCell = NavCell_GetID((void*)(DWORD_PTR)pDest->dw00);

    if (dwCurBlock != dwDestBlock)
    {
        int nFastest = RefDungeon_GetFastestCell(pRefDungeon, dwCurBlock, dwDestBlock);
        if (nFastest == -1)
        {
            DungeonPath_Log(this, pRefDungeon, DUNGEON_PATH_FORMAT,
                            "Abnormal value is dwFastestCurBlockCellID!! %s", dwCurBlock,
                            dwDestBlock, NULL, pPlace, pDest);
            return 1;
        }
        void* pBlock = RefDungeon_GetBlock(pRefDungeon, dwCurBlock);
        if (!pBlock)
        {
            BSAssertFail();
            LogPrintf(0x2000001, "pRefBlock == NULL. RegionID : %d, BlockID : %d",
                      (DWORD)RefDungeon_GetRegionID(pRefDungeon), dwCurBlock);
            return 1;
        }
        const WORD* pPortal = RefDungeonBlock_GetPortal(pBlock, nFastest);
        if (!pPortal)
        {
            DWORD dwFastest = (DWORD)nFastest;
            DungeonPath_Log(this, pRefDungeon, DUNGEON_PORTAL_FORMAT, "pPortalInfo == NULL %s",
                            dwCurBlock, dwDestBlock, &dwFastest, pPlace, pDest);
            return 1;
        }
        if (dwCurCell == pPortal[0])
        {
            // In the portal cell: straight to the portal point.
            const float* pPoint = DungeonRegion_GetPoint(pRegion, pPortal[1], pPortal[2]);
            // BUG(GS-970): a missing portal point is asserted, then read through NULL.
            if (!pPoint)
                BSAssertFail();
            pDest->x = pPoint[0];
            pDest->y = pPoint[1];
            pDest->z = pPoint[2];
            float afOffset[3];
            Region_GetOffsetXZ(afOffset, &pPlace->x, &pDest->x, &pPlace->wRegionID,
                               &pDest->wRegionID);
            float fLength = Vec3_Length(afOffset);
            Vec3_Normalize(afOffset);
            fLength = DungeonStep_Clamp(fLength);
            MoveTo(afOffset, fLength);
            m_pSkill->Slot09(1);
            return 0;
        }
        // Towards the portal cell inside the current block.
        dwDestBlock = dwCurBlock;
        dwDestCell = pPortal[0];
    }

    void* pBlock = RefDungeon_GetBlock(pRefDungeon, dwCurBlock);
    if (!pBlock)
    {
        BSAssertFail();
        LogPrintf(0x2000001, "pRefBlock == NULL. RegionID : %d, BlockID : %d",
                  (DWORD)RefDungeon_GetRegionID(pRefDungeon), dwCurBlock);
        return 1;
    }
    DWORD dwPoints = RefDungeonBlock_GetPortalPoints(pBlock, dwCurCell, dwDestCell);
    if (dwPoints != 0xFFFFFFFF)
    {
        const float* pPoint = DungeonRegion_GetPoint(pRegion, dwDestBlock, dwPoints >> 16);
        if (pPoint)
        {
            pDest->x = pPoint[0];
            pDest->y = pPoint[1];
            pDest->z = pPoint[2];
            int nTwo = 2;
            GOBJ_PLACE dest = *pDest;
            int nPCorCOS = (m_pOwner->IsPC() || m_pOwner->IsCOS()) ? 1 : 0;
            DWORD dwResult = GameObjIDAllocator_ResolveMove(g_pCC387C, nPCorCOS, 1, pPlace,
                                                            &dest, (int)(INT_PTR)&nTwo, NULL);
            bool bMove = true;
            if (dwResult & 1)
            {
                // The first point is blocked: the second one.
                pPoint = DungeonRegion_GetPoint(pRegion, dwDestBlock, (WORD)dwPoints);
                if (pPoint)
                {
                    pDest->x = pPoint[0];
                    pDest->y = pPoint[1];
                    pDest->z = pPoint[2];
                }
                else
                {
                    bMove = false;
                }
            }
            if (bMove)
            {
                float afOffset[3];
                Region_GetOffsetXZ(afOffset, &pPlace->x, &pDest->x, &pPlace->wRegionID,
                                   &pDest->wRegionID);
                float fLength = Vec3_Length(afOffset);
                fLength = DungeonStep_Clamp(fLength);
                Vec3_Normalize(afOffset);
                m_pSkill->Slot09(1);
                MoveTo(afOffset, fLength);
                return 0;
            }
        }
    }
    BSAssertFail();
    return 1;
}
