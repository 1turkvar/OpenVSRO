#pragma once

#include <winsock2.h>
#include <windows.h>

#include "SR_ShardManager/ShardExtern.h"

class CMsg;

// The users of the shard: the CClientManager and CUser functions of SM_world1 (the life cycle of
// the users, the server shutdown handling, the play time). The classes and their layout are in
// ShardExtern.h.

// User states (LOWORD) and steps (HIWORD) of CUser::m_dwState.
enum
{
    USER_STATE_IN_GAME_WORLD1   = 2,
    USER_STEP_SWITCH_WORLD1     = MAKELONG(1, 4),   // 0x6207 sent to the agent
    USER_STEP_LOGOUT_WORLD1     = MAKELONG(3, 3),   // 0x7804 sent to the game server
    USER_STEP_SWITCHED_WORLD1   = MAKELONG(1, 2),   // 0x7803 sent
};

