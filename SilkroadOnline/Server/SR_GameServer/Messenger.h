#pragma once

#include <winsock2.h>
#include <windows.h>

#include <map>
#include <string>
#include <vector>

#include "BSLib/ChunkAllocator.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/PoolObject.h"

// Messenger.h: the game server's messenger data (the friends and memos of a character; manager
// 0xD6A998, GetSingleton_CMessengerMgr). The classes mirror SR_ShardManager's (SR_ShardManager\
// Messenger.h) with the player instead of the user; the memo carries one more DWORD. The pools
// (s_Pool, their dynamic initializers) come with chunk 25, the block allocations with chunk 86,
// the Release slots with chunk 46.

class CGObjPC;

// sub_5D75C0 (player in edi; sub_5D7D20): 0x7B06 {6, the player's JID} to the shard manager.
// The caller ignores al (the send result).
void Messenger_SendShardRequest6(CGObjPC* pPC);

// sub_5D7CC0 (player in eax, name pushed; sub_5D7620): asserts the overlapped job manager, then
// 0x7C00 (the player's JID, 0x7302) {the name, the player's name} to the shard manager.
// Returns 1 (al).
BYTE Messenger_SendFriendRequest(CGObjPC* pPC, const char* pszName);

// sub_5D7620 (player in ecx, name in ebx; the friend request 0x7302 of CGObjPC::OnMessengerReqB302,
// which asserts the messenger manager 0xD6A998 without passing it): 2 without a player or for a
// name of 0 or more than 32 characters, 0x6407 without a messenger, 3 for the player's own name
// or a name CheckSqlInjection refuses, 0x6409 for a friend's name, 0x6408 with 20 friends,
// 0x640E when the request fails, else 1 after Messenger_SendFriendRequest. The binary returns
// ax (the upper half of eax is left over).
WORD Messenger_RequestAddFriend(CGObjPC* pPC, const std::string& strName);
