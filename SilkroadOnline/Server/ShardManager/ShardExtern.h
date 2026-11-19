#pragma once

#include <winsock2.h>
#include <windows.h>

#include "ServerCommon/PartyInfo.h"
#include "ServerCommon/ShardDB.h"
#include "ShardManager/MainProcess.h"
#include "ShardManager/PackedDateTime.h"
#include "ShardManager/ShardDBQueries.h"

// The classes every SR_ShardManager group shares: the main process (CMainProcess,
// g_pMainProcess), the users (CUser, CCharacter, CClientManager), the shard DB and the packed
// local time. Group specific declarations stay in SocialExtern.h, GuildExtern.h,
// ShardWorldExtern.h and the other *Extern.h files.
