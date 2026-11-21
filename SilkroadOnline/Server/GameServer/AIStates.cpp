#include "GameServer/AIState.h"

// The constructors of the AI states (0x53DB90 .. 0x53E980): the base, the state ID (CAIStateT),
// then the members of the kind. The destructors and their deleting forms (0x53DBF0,
// 0x53DC50 .. 0x53E9F0, CAISTATE_CUSTOM_SPAWN_SUMMON_SHYTAN 0x53DCC0) only store the vtables:
// they are the implicit ones.

#define AI_STATE_CTOR(CLASS, ID)                                            \
    CLASS::CLASS(AI::CTactics* pTactics)                                    \
        : CAIStateT<ID>(pTactics)                                           \
    {                                                                       \
    }

AI_STATE_CTOR(CAIState_SPAWN,       AI_STATE_SPAWN)
AI_STATE_CTOR(CAIState_IDLE,        AI_STATE_IDLE)
AI_STATE_CTOR(CAIState_WANDER,      AI_STATE_WANDER)
AI_STATE_CTOR(CAIState_BATTLE,      AI_STATE_BATTLE)
AI_STATE_CTOR(CAIState_FLEE,        AI_STATE_FLEE)
AI_STATE_CTOR(CAIState_HOMING,      AI_STATE_HOMING)        // +1C left as it is
AI_STATE_CTOR(CAIState_MOVING,      AI_STATE_MOVING)
AI_STATE_CTOR(CAIState_EMOTION,     AI_STATE_EMOTION)
AI_STATE_CTOR(CAIState_HOLDON,      AI_STATE_HOLDON)
AI_STATE_CTOR(CAIState_FOLLOW,      AI_STATE_FOLLOW)
AI_STATE_CTOR(CAIState_PENDING,     AI_STATE_PENDING)
AI_STATE_CTOR(CAIState_PICKITEM,    AI_STATE_PICKITEM)      // +1C left as it is
AI_STATE_CTOR(CAIState_AUTOCOMMAND, AI_STATE_AUTOCOMMAND)   // +1C / +20 left as they are
AI_STATE_CTOR(CAIState_DEAD,        AI_STATE_DEAD)          // +1C left as it is

#undef AI_STATE_CTOR

// CAIState_WATCHOUT::ctor (0x53E4F0)
CAIState_WATCHOUT::CAIState_WATCHOUT(AI::CTactics* pTactics)
    : CAIStateT<AI_STATE_WATCHOUT>(pTactics)
{
    AIPlace_Clear(&m_Place);
}

// CAIState_PATROL::ctor (0x53E5E0)
CAIState_PATROL::CAIState_PATROL(AI::CTactics* pTactics)
    : CAIStateT<AI_STATE_PATROL>(pTactics)
{
    AIPlace_Clear(&m_Place1);
    AIPlace_Clear(&m_Place2);
}
