#pragma once

#include <winsock2.h>
#include <windows.h>

#include <string>
#include <vector>

#include "BSLib/DB/Database.h"
#include "ServerFramework/ServerBody.h"
#include "ServerCommon/StringUtil.h"
#include "ShardManager/ShardDBQueries.h"
#include "ShardManager/ShardExtern.h"

class CMsg;

// What the shard schedule jobs use from other parts of SR_ShardManager. Only the calls made
// here are declared.

// Provided by SM_main (CMainProcess, g_pMainProcess, the siege schedule state):
// ShardWorldExtern.h.

