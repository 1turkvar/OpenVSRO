#include "SR_GameServer/AITactics.h"

#include "BSLib/BSDebug.h"
#include "SR_GameServer/RefClassFactory.h"

#include "SR_GameServer/GameAI.h"
#include <math.h>
#include <list>
#include <stdlib.h>
#include "ServerCommon/RefDataObj.h"            // RefObjCommon
#include "ServerCommon/ReferenceData.h"         // RefTacticsRow, RefHiveRow
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/AINavDataManager.h"
#include "SR_GameServer/AIStateManager.h"
#include "SR_GameServer/GameExtern.h"              // g_pGameAI
#include "EngineCommon/EngineMath.h"                // RegionID::GetOffset, Vector3::Normalize
#include "SR_GameServer/GameServerExtern.h"        // GetSingleton_CGameWorldMgr
#include "SR_GameServer/GameWorld.h"
#include "SR_GameServer/GameWorldExtern.h"         // CGObj::GetPlace
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameEventArg.h"
#include "SR_GameServer/AIFactoryObj.h"

// AIMsg.cpp: AI::CFactoryObj and AI::CAIMsg, the reference counted messages the monsters send
// each other (CGameAI's factory +9C hands them out, AI::CTactics::SetMsg / ProcessMsg read them).

// ---------------------------------------------------------------------------------------------
// AI::CSquad

Vector3* Vector3::Cross(Vector3* pOut, const Vector3* pA, const Vector3* pB)
{
    pOut->x = pB->z * pA->y - pB->y * pA->z;
    pOut->y = pA->z * pB->x - pA->x * pB->z;
    pOut->z = pB->y * pA->x - pB->x * pA->y;
    return pOut;
}

int AI::CFactoryObj::Init()
{
    m_dw04 = 0;
    m_nRefCount = 0;
    m_pFactory = NULL;
    return 0;
}

LONG AI::CFactoryObj::Release()
{
    LONG nRefCount = m_nRefCount;
    if (!nRefCount)
    {
        BSAssertFail();
        return m_nRefCount;
    }
    m_nRefCount = nRefCount - 1;
    if (nRefCount == 1)
    {
        if (!m_pFactory)
        {
            BSAssertFail();
            return m_nRefCount;
        }
        // sub_54CB30: the factory of the messages (the only kind of factory object).
        static_cast<CRefClassFactory<CAIMsg>*>(m_pFactory)->Free(static_cast<CAIMsg*>(this));
        m_pFactory = NULL;
    }
    return m_nRefCount;
}
