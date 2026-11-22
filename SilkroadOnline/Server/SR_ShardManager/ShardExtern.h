#pragma once

#include <winsock2.h>
#include <windows.h>

#include "ServerCommon/PartyInfo.h"
#include "ServerCommon/ShardDB.h"
#include "SR_ShardManager/MainProcess.h"
#include "SR_ShardManager/PackedDateTime.h"
#include "SR_ShardManager/ShardDBQueries.h"

// The classes every SR_ShardManager group shares: the main process (CMainProcess,
// g_pMainProcess), the users (CUser, CCharacter, CClientManager), the shard DB and the packed
// local time.
