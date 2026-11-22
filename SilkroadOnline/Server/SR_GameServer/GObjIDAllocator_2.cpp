#include "SR_GameServer/GObjMoverByDest.h"

#include <math.h>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GObjMoverByCmd.h"
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GameWorldExtern.h"

#include "SR_GameServer/GSkillObject.h"
#include "ServerFramework/ServerDataExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjFactory.h"
#include "SR_GameServer/GObjPoolT.h"
#include "SR_GameServer/ZoeZoeRnd.h"
#include "SR_GameServer/SkillData.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/ReferenceData.h"

CChunkAllocatorST<CGSkillObject> g_SkillObjectPool(NULL, 0, 500, "CGSkillObject");

void Vec3_ToInt(Vector3i* pOut, const Vector3* pPos)
{
    pOut->x = (int)pPos->x;
    pOut->y = (int)pPos->y;
    pOut->z = (int)pPos->z;
}

// sub_48C950 (sub_489DE0, TypeID 5-2): a skill object from the pool, Reset (slot 0) and taken
// (+0x140).
CGObj* GObjPool_New5_2()
{
    return GObjPool_New(g_SkillObjectPool);
}
