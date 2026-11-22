#include "SR_GameServer/GameAI.h"

#include <math.h>

#include <list>
#include <stdlib.h>

#include "BSLib/BSDebug.h"
#include "ServerCommon/RefDataObj.h"            // RefObjCommon
#include "ServerCommon/ReferenceData.h"         // RefTacticsRow, RefHiveRow
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/AINavDataManager.h"
#include "SR_GameServer/AIStateManager.h"
#include "SR_GameServer/GameExtern.h"              // g_pGameAI
#include "EngineCommon/EngineMath.h"                // Region_GetOffset, Vec3_Normalize
#include "SR_GameServer/GameServerExtern.h"        // GetSingleton_CGameWorldMgr
#include "SR_GameServer/GameWorld.h"
#include "SR_GameServer/GameWorldExtern.h"         // GObj_Place
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameEventArg.h"

// ---------------------------------------------------------------------------------------------
// AI::CSquad

namespace
{

// ---------------------------------------------------------------------------------------------
// The direction tables


// Inlined by sub_54A990 / sub_54AB10: +X turned by nDegree around Y ((cos, 0, -sin) as the
// rotation of (1, 0, 0) about the origin), normalised. The factor is the float of pi / 180.
void MakeYawDirection(int nDegree, float* pvOut)
{
    float fOne = 1.0f - 0.0f;
    float fZero = 0.0f - 0.0f;
    float fRadian = (float)((double)nDegree * 0.01745329238474369);
    float fSin = (float)sin((double)fRadian);
    float fCos = (float)cos((double)fRadian);
    float v[3];
    v[0] = fOne * fCos + fZero * fSin + 0.0f;
    v[2] = fCos * fZero - fSin * fOne + 0.0f;
    v[0] = v[0] - 0.0f;
    v[2] = v[2] - 0.0f;
    v[1] = 0.0f;
    Vec3_Normalize(v);
    pvOut[0] = v[0];
    pvOut[1] = v[1];
    pvOut[2] = v[2];
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// AI::CSquadManager: construction

// The pool's constructor is sub_54D2A0 (CChunkAllocatorST<CSquad> with every argument folded in:
// no init function, 5000 squads per block, the name).
AI::CSquadManager::CSquadManager()
    : m_SquadAlloc(NULL, 0, 5000, "AI::CSquad")
{
}

AI::CSquadManager::~CSquadManager()
{
    m_mapSquad.clear();
}

DWORD AI::CSquadManager::InitPlaceDirections()
{
    DWORD dwResult = 0;
    for (int nDegree = 22; nDegree < 382; nDegree += 45)
    {
        float* pvDir = m_avPlaceDir[(nDegree - 22) / 45];
        MakeYawDirection(nDegree, pvDir);
        dwResult = *(DWORD*)&pvDir[0];
    }
    return dwResult;
}
