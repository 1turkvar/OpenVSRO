#include "SR_GameServer/Object/GObjPC_MsgHandler.h"

#include <hash_map>
#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/GuildCommon.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/ShardDB.h"
#include "SR_ShardManager/Guild.h"             // GUILD_WAR_REQUEST, GuildWarRequest_ReadFromMsg
#include "SR_GameServer/AsyncQuery_CharDataLoader.h"          // GObjPC_GetGuildID
#include "SR_GameServer/FleaMarket.h"          // GObjPC_4F0A00
#include "SR_GameServer/FMarketManager.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GItemExpendable.h"     // GObjServiceSet_HasEntry, Guild_GetLevel, ...
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjNPCNPC.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPCProvidedB.h"     // GObjServiceSet_FindEntry, GS_DATETIME
#include "SR_GameServer/Vote.h"                // CVoteManager::Vote

#include "ServerFramework/ServerDataExtern.h"
#include "SR_GameServer/GObjCOS_Pet.h"
#include "SR_GameServer/GObjPC_Calls.h"
#include "SR_GameServer/GObjPC_COSManager.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/CmdSrcNet.h"
#include "SR_GameServer/Game.h"
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/PCClientConfig.h"
#include "SR_GameServer/AsyncQuery_ItemQuotation.h"
#include "SR_GameServer/OpenMarketAgent.h"          // GObjServiceSet_FindByKind
#include "SR_GameServer/OpenMarketMgr.h"
#include "BSNet/IBSNet.h"
#include "SR_GameServer/GObjPC_Party.h"
#include <windows.h>
#include "ServerCommon/PartyInfo.h"
#include "Common/Framework/MassiveMsg.h"
#include "SR_GameServer/BattleArena.h"
#include "SR_GameServer/BattleArenaInfoPoint.h"
#include "SR_GameServer/GObj.h"                // GObjPC_GetPartyID
#include "SR_GameServer/GObjPCProvidedA.h"
#include "SR_GameServer/Transaction.h"         // sPartyMember
#include <set>
#include "ServerCommon/TrainingCampCommon.h"
#include "SR_GameServer/AsyncQuery.h"
#include "SR_GameServer/GObjPCTokenMap.h"        // Timestamp_GetSpanToNow
#include "SR_GameServer/GObjPCState.h"         // GObjPC_CheckCreateCamp ..
#include "SR_GameServer/TrainingCamp.h"
#include "SR_GameServer/GStorageOP.h"
#include "SR_GameServer/GObjRelationMgr.h"     // GObjChar_GetPlacePos
#include <string.h>
#include "ServerCommon/ByteStream.h"
#include "SR_GameServer/AsyncQuery_Trijob.h"
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/GObjExtern.h"          // GObjChar_Sub5237A0
#include "SR_GameServer/Messenger.h"            // Messenger_RequestAddFriend
#include "SR_GameServer/WhisperManager.h"
#include "SR_GameServer/UserMsgDumpMgr.h"
#include <stdio.h>
#include "SR_GameServer/BuyBackItem.h"
#include "SR_GameServer/AsyncQuery_Storage.h"
#include "SR_GameServer/GameWorld.h"
#include "SR_GameServer/GameWorld_Siege.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GItemEquip.h"
#include "SR_GameServer/TJ_CompositeItemKeeperForPet.h"
#include "SR_GameServer/GStorageOPPool.h"
#include "SR_GameServer/TradeMgr.h"
#include <math.h>
#include "ServerCommon/RefDataQuest.h"
#include "ServerCommon/ReferenceData.h"
#include "SR_GameServer/Party.h"
#include <winsock2.h>
#include <stdlib.h>
#include <map>
#include "SR_GameServer/OverlappedJobMgr.h"
#include "SR_GameServer/GameEventArg.h"
#include "SR_GameServer/GCharAbnormalStatusMgr.h"
#include "SR_GameServer/GObjPC_2.h"
#include "SR_GameServer/GObjSiegeStruct.h"
#include "SR_GameServer/GParamKeeper.h"
#include "SR_GameServer/ParamKeeper.h"
#include "BSNet/NetEngineLog.h"
#include "SR_GameServer/Formulae.h"
#include "SR_GameServer/GameTime.h"
#include "SR_GameServer/GObjNPC.h"
#include "SR_GameServer/Guild.h"
#include "SR_GameServer/AsyncJobMgr.h"            // AJPointRecord_Get48
#include "SR_GameServer/GObjPC_Teleport.h"
#include <list>
#include "ServerCommon/RefDataObj.h"
#include <stdarg.h>
#include "BSLib/Util/TimeSpan.h"
#include "SR_GameServer/AsyncQuery_Siege.h"
#include "SR_GameServer/MapFind.h"
#include "NavMesh_new/RegionManagerBody.h"
#include <algorithm>
#include <direct.h>
#include "ServerFramework/ServerBody.h"
#include "ServerCommon/ShardInfo.h"
#include "SR_GameServer/TrijobMgr.h"            // GameInit_60C6C0
#include "SR_GameServer/TriggeredActor.h"
#include "SR_GameServer/ServerEvent_Middleman.h"
#include "SR_GameServer/WorldMap.h"
#include "SR_GameServer/GPackageItem.h"
#include "SR_GameServer/GStorage.h"
#include "SR_GameServer/TJ_PremiumKeeper.h"
#include "SR_GameServer/SiegeFortressMgr.h"

// GObjPC_Guild.cpp: the guild and union requests of a player (part 42). The requests are
// checked here and carried out by the guild manager (CGuildManager 0xD6A994); the guild of the
// player is m_pGuildMember (+0x1CBC).

// GObjPC_Requests.cpp: NPC and COS requests of a player (part 41) and the COS release.

// GObjPC_Party.cpp: the party requests of a player and the checks the party manager asks for
// (part 42). The party itself belongs to CPartyManager (0xD6A990); the party object of the
// player is m_pParty (+0x0C the JID of the master, BYTE +0x10 the flags, +0x1C the member
// count).

// GObjPC_TrainingCampReq.cpp: the training camp (academy) requests of a player (part 43,
// 0xB470 .. 0xB47E and the 0x7C84 notice).

// GObjPC_FMarket.cpp: the stall (flea market) of a player: its state on the player and the open,
// change, visit and leave requests (part 42). The stall itself is CFleaMarket (FleaMarket.cpp).

// GObjPC_Trijob.cpp: the job (trader / hunter / thief) requests of a player at the job NPCs
// (part 42, 0xB0E1 .. 0xB0E6). The database work goes through AQ_Trijob (AQTrijob.h), its
// answers through GObjPC_Query.cpp.

// GObjPC_Messenger.cpp: the messenger requests of a player (part 42): checked here and carried
// out by the messenger manager (CManager_D6A998, GetSingleton_CMessengerMgr).

// GObjPC_Msg.cpp: the message dispatch of a player (slot 376), slot 422 and the logout.

// GObjPC_NPCTalk.cpp: the talk with an NPC (the interaction request 0xB046, the close request
// and the menu end 0xB04B) and the menu end of the observers of a character.

// GObjPC_StorageOp.cpp: the storage operation request of a player (slot 386), the equipment
// changes after an operation and the post of the storage updater job.

// GObjPC_Trade.cpp: the trade requests of a player (part 42): the request to the other player
// and the confirm, exchange and cancel steps of CTradeMgr (TradeMgr.cpp).

// GObjPC_Quest.cpp: the quest, spot and catch slots of CGObjPC (0x4ECE50 .. 0x4ED660, 0x4ED100
// .. 0x4ED160, 0x4EF030, 0x4F03B0 .. 0x4F0400). Most of them hand their arguments to the quest
// manager (+0x1D98), the spot manager (+0x1DE8) or the COS of the player (+0x1CE8).

// The lookups of the game server's reference data (CGameReferenceData, GS121) that the game
// uses: the maps are reached by their offsets until the class is ported.

// GObjPC_CallUser.cpp: the party call requests of a player (part 43, 0xB518 .. 0xB51D).

// GObjPC_Select.cpp: the select requests of a player that answer 0xB045 (the target of another
// player, the select through the world controller, the select of the siege world controller)
// and the resurrection request.

// GObjPC_SkillReq.cpp: the skill block requests of a player (part 42): the mastery request, the
// berserk request and the two skill restoration item requests. The work is done by the skill
// block of the player (CGCharSkillBlock +0xA30, GS62 / GS63).

// The experience of a player: CGObjPC slot 92 (OffsetExpPoint: experience, level up / down,
// skill experience), the level change (sub_4E4D90) and the Hwan count (sub_4E4D00).

// GObjPC_OpenMarket.cpp: the open market search of a player (part 43). The search contexts
// belong to COpenMarketMgr (g_pOpenMarketMgr 0xD6A958, OpenMarket.h).

// GObjPC_Siege.cpp: the fortress war requests of a player (part 43): the siege NPC request
// (0xB05E), the jobs of the GM command 32 and the fortress teleport (0xB05D).

// GObjPC_StatPoints.cpp: the stat point requests of a player (strength 0xB050, intellect
// 0xB051) and the investment of stat points.

// ---------------------------------------------------------------------------------------------
// The lookups of the game world (CGame, g_pGame) and of the object factory

// GObjPC_Shard.cpp: the requests a player sends through the shard manager (0xBC00 relays
// sub_4EE090 / sub_4EE1D0, the temple reputation slots 201 / 202) and the silk of the player
// (the three amounts m_adw2188, 0xAA00 from the shard manager).

// GObjPC_NPCService.cpp: the repair and the designated teleport point requests of a player at an
// NPC (part 42).

// GObjPC_FreeBattle.cpp: the free battle team request of a player (part 43, 0xB516). Joining a
// team (1 .. 5) starts the state 0x13 job (GObjPC_StartState13Job); team 0 while the state runs
// ends it (GObjChar_4E0C60). The team itself is set when the job is done (GObjPC_Cmd.cpp).

// GObjPC_UseItem.cpp: the item use request of a player (part 41, "PC::UseItem").

namespace
{

const WORD MSG_GUILD_CREATE_ACK     = 0xB0F0;

const WORD MSG_GUILD_DISBAND_ACK    = 0xB0F1;

const WORD MSG_GUILD_LEAVE_ACK      = 0xB0F2;

const WORD MSG_GUILD_INVITE_ACK     = 0xB0F3;

const WORD MSG_GUILD_KICK_ACK       = 0xB0F4;

const WORD MSG_GUILD_B0F9_ACK       = 0xB0F9;

const WORD MSG_GUILD_B0FA_ACK       = 0xB0FA;

const WORD MSG_GUILD_B0FB_ACK       = 0xB0FB;

const WORD MSG_GUILD_B0FD_ACK       = 0xB0FD;

const WORD MSG_GUILD_B0FF_ACK       = 0xB0FF;

const WORD MSG_GUILD_B103_ACK       = 0xB103;

const WORD MSG_GUILD_B104_ACK       = 0xB104;

const WORD MSG_GUILD_B105_ACK       = 0xB105;

const WORD MSG_GUILD_VOTE_ACK       = 0xB107;

const WORD MSG_GUILD_WAR_ACK        = 0xB110;

const WORD MSG_GUILD_B113_ACK       = 0xB113;

const WORD MSG_GUILD_B114_ACK       = 0xB114;

const WORD MSG_GUILD_B250_ACK       = 0xB250;

const WORD MSG_GUILD_B251_ACK       = 0xB251;

const WORD MSG_GUILD_STORAGE_ACK    = 0xB252;

const WORD MSG_GUILD_B256_ACK       = 0xB256;

const WORD MSG_GUILD_B258_ACK       = 0xB258;

const WORD MSG_GUILD_B259_ACK       = 0xB259;

const WORD MSG_GUILD_INFO_ACK       = 0xB501;

const WORD GUILD_ERROR_INVALID      = 3;

const WORD GUILD_ERROR_BUSY         = 0x4C06;

const WORD GUILD_ERROR_DEAD         = 0x4C07;

const WORD GUILD_ERROR_STATE        = 0x4C09;

const WORD GUILD_ERROR_LEVEL        = 0x4C0A;

const WORD GUILD_ERROR_GOLD         = 0x4C0C;

const WORD GUILD_ERROR_NO_GUILD     = 0x4C0D;

const WORD GUILD_ERROR_SAME_GUILD   = 0x4C12;

const WORD GUILD_ERROR_FULL         = 0x4C13;

const WORD GUILD_ERROR_IN_GUILD     = 0x4C17;

const WORD GUILD_ERROR_NAME_LENGTH  = 0x4C18;

const WORD GUILD_ERROR_PERMISSION   = 0x4C1E;

const WORD GUILD_ERROR_PENALTY      = 0x4C3C;

const WORD GUILD_ERROR_JOIN_PENALTY = 0x4C3D;

const WORD GUILD_ERROR_NOT_LOCKER   = 0x4C49;

const WORD GUILD_ERROR_GUILD_LEVEL  = 0x4C4A;

const WORD GUILD_ERROR_TARGET_JOB   = 0x4C56;

const WORD GUILD_ERROR_JOB          = 0x4C57;

const WORD GUILD_ERROR_DISBAND      = 0x4C70;

const WORD GUILD_ERROR_SIEGE_INVITE = 0x4C71;

const WORD GUILD_ERROR_SIEGE_LEAVE  = 0x4C72;

const WORD GUILD_ERROR_SIEGE_KICK   = 0x4C73;

const WORD GUILD_ERROR_SIEGE_DISBAND = 0x4C74;

const WORD GUILD_ERROR_SIEGE_B0FB   = 0x4C75;

const WORD GUILD_ERROR_SIEGE_B0FD   = 0x4C77;

// The guild interaction of an NPC, the target filters, the founding costs.
const BYTE NPC_INTERACTION_GUILD    = 15;

const DWORD TARGET_FILTER_PLAYER    = 38;

const DWORD TARGET_FILTER_NPC       = 0x146;

const BYTE GUILD_MIN_LEVEL          = 20;

const __int64 GUILD_CREATE_GOLD     = 500000;

// The timed job of the guild penalty (kind 2, ID 1), the job state without a job.
const BYTE TIMED_JOB_PENALTY        = 2;

const int TIMED_JOB_GUILD_PENALTY   = 1;

const BYTE JOB_STATE_NONE           = 4;

// The member permissions of sub_5D0F80.
const DWORD GUILD_PERMISSION_INVITE = 1;

const DWORD GUILD_PERMISSION_KICK   = 2;

// The modes of GuildManager_RemoveMember.
const int GUILD_REMOVE_LEAVE        = 1;

const int GUILD_REMOVE_KICK         = 2;

inline CGuildCommon* PC_Guild(CGObjPC* pPC)
{
    return (CGuildCommon*)pPC->m_pGuildMember;
}

// The CharID of the player (slot 224).
inline DWORD PC_CharID(CGObjPC* pPC)
{
    return (DWORD)pPC->GetID64();
}

inline GOBJ_SERVICE_SET* PC_ServiceSet(CGObjPC* pPC)
{
    return (GOBJ_SERVICE_SET*)&pPC->m_TimedJobMgr;
}

// The NPC of the request's first DWORD for an interaction of the player and its interaction 15
// (the find of the set +0x1C78 is inlined in the handlers).
BOOL PC_FindGuildNPC(CGObjPC* pPC, CMsg* pMsg, CGObjChar** ppNPC)
{
    DWORD dwNPCID = pMsg->ReadForwardOnly<DWORD>();
    *ppNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, ppNPC, dwNPCID) != 1)
        return FALSE;
    const std::set<BYTE>& setInteraction = (*ppNPC)->m_setInteractionPerGObj;
    return setInteraction.find(NPC_INTERACTION_GUILD) != setInteraction.end();
}

// The siege test of the guild requests: while a siege runs the guild of the ID must pass
// sub_635470.
inline BOOL PC_PassesSiegeGuild(DWORD dwGuildID)
{
    CSiegeFortressMgr* pMgr = GetSingleton_CSiegeFortressMgr();
    if (!pMgr->IsSiegeRunning())
        return TRUE;
    return GetSingleton_CSiegeFortressMgr()->Sub635470(dwGuildID);
}

// The failure answer of a request whose rest is skipped first.
void SendRefused(CGObjPC* pPC, CMsg* pMsg, WORD wOpcode, WORD wError)
{
    pMsg->SkipRemaining();
    GObjPC_SendError(pPC, wOpcode, wError);
}

// The requests of one shape: the guild NPC of the request, then the job of the guild manager.
// An NPC that is not found or offers no guild interaction is answered with 3 (the rest of the
// request skipped when bSkipOnNPCError is set); a refusal of the manager with its error.
typedef WORD (*GUILD_NPC_JOB)(CGObjPC* pPC);

struct GUILD_NPC_REQUEST
{
    WORD            wAck;
    GUILD_NPC_JOB   pfnJob;
    BOOL            bSkipOnNPCError;
};

void PC_OnGuildNPCRequest(CGObjPC* pPC, CMsg* pMsg, const GUILD_NPC_REQUEST& request)
{
    CGObjChar* pNPC;
    if (!PC_FindGuildNPC(pPC, pMsg, &pNPC))
    {
        if (request.bSkipOnNPCError)
            pMsg->SkipRemaining();
        GObjPC_SendError(pPC, request.wAck, GUILD_ERROR_INVALID);
        return;
    }
    GetSingleton_CGuildManager();
    WORD wResult = request.pfnJob(pPC);
    if (wResult != 1)
        GObjPC_SendError(pPC, request.wAck, wResult);
}

const GUILD_NPC_REQUEST s_ReqB0FA = { MSG_GUILD_B0FA_ACK, GuildManager_Sub5C63D0, FALSE };

const GUILD_NPC_REQUEST s_ReqB105 = { MSG_GUILD_B105_ACK, GuildManager_Sub5C6AC0, TRUE };

const GUILD_NPC_REQUEST s_ReqB250 = { MSG_GUILD_B250_ACK, GuildManager_Sub5C7440, TRUE };

const GUILD_NPC_REQUEST s_ReqB251 = { MSG_GUILD_B251_ACK, GuildManager_Sub5C74D0, TRUE };

const GUILD_NPC_REQUEST s_ReqB114 = { MSG_GUILD_B114_ACK, GuildManager_Sub5C72A0, TRUE };

const GUILD_NPC_REQUEST s_ReqB113 = { MSG_GUILD_B113_ACK, GuildManager_Sub5C7330, TRUE };

}  // namespace

// Provided by GS1: sub_404B60 (string in eax, message in ecx): a string of the message (WORD
// length, characters).
void Msg_ReadString(std::string* pstrOut, CMsg* pMsg);

// Provided by GS82: the item mall (CSilkmall): 0x411C60 (mall in ecx, ID in eax; the map lookup
// whose code CGameWorldMgr::FindWorld shares) the shop of the ID, NULL without one; sub_6199A0
// (shop in eax, player pushed) the shop data to the player (0xB121), 0 on failure.
void* Silkmall_FindShop(CSilkmall* pMall, WORD wShopID);

int SilkmallShop_SendTo(void* pShop, CGObjPC* pPC);

// Provided by GS91 / GS92: the service objects of the service set of a player (+0x1DFC):
// sub_653F70 (object in eax) its count byte, sub_653F20 (object in eax) one use, slot 7 (+0x1C)
// the request with the message, sub_654790 (object in eax) the second request; 1 or the error.
BYTE ServiceObj_GetCount(void* pObj);

void ServiceObj_Use(void* pObj);

WORD ServiceObj_OnRequest(void* pObj, CMsg* pMsg);

WORD ServiceObj_OnRequest2(void* pObj);

// Provided by GS95: sub_669350 (manager in ebx, JID in ecx, BYTE in al, request in edi): the
// battle arena request of the player.
void BattleArenaManager_Sub669350(CBattleArenaManager* pMgr, DWORD dwJID, BYTE byValue,
                                  CMsg* pMsg);

namespace
{

const WORD MSG_MOUNT_ACK            = 0xB0CB;

const WORD MSG_GACHA_ACK            = 0xB118;

const WORD MSG_INTERACTION18_ACK    = 0xB119;

const WORD MSG_SERVICE_USE_ACK      = 0xB15F;

const WORD MSG_SERVICE_USE2_ACK     = 0xB160;

const WORD MSG_SILKMALL_SHOP_ACK    = 0xB121;

const WORD MSG_BUY_BACK_ACK         = 0xB168;

const WORD MSG_CHEST_ACK            = 0xB03C;

const WORD MSG_COS_STORE_ACK        = 0xB116;

const WORD MSG_COS_RENAME_ACK       = 0xB117;

const WORD MSG_PET_OPTION_ACK       = 0xB420;

const WORD MSG_COS_RELEASE_ACK      = 0xB0C6;

const WORD MSG_COS_SELL_ACK         = 0xB0C7;

// The slot 29 values of the services of kind 5 the two service requests look up.
const int  SERVICE_KIND_USE         = 0x55494C31;

const int  SERVICE_KIND_USE2        = 0x42464931;

// The longest COS name.
const size_t COS_NAME_MAX           = 12;

// The highest price of a sold cart.
const int  COS_SELL_PRICE_MAX       = 10000000;

const WORD MSG_PARTY_CREATE_ACK     = 0xB060;

const WORD MSG_PARTY_INVITE_ACK     = 0xB062;

const WORD MSG_PARTY_MATCHING_A_ACK = 0xB06C;

const WORD MSG_PARTY_MATCHING_B_ACK = 0xB06D;

const WORD PARTY_ERROR_INVALID      = 3;

const WORD PARTY_ERROR_BUSY         = 0x2C06;

const WORD PARTY_ERROR_STATE        = 0x2C09;

const WORD PARTY_ERROR_LEVEL        = 0x2C0A;

const WORD PARTY_ERROR_IN_PARTY     = 0x2C12;

const WORD PARTY_ERROR_FULL_EXP     = 0x2C13;

const WORD PARTY_ERROR_FULL         = 0x2C14;

const WORD PARTY_ERROR_OTHER_PARTY  = 0x2C18;

const WORD PARTY_ERROR_BLOCKED      = 0x2C19;

const WORD PARTY_ERROR_NO_MATCHING  = 0x2C1C;

const WORD PARTY_ERROR_NOT_MASTER   = 0x2C1D;

const WORD PARTY_ERROR_TRADE        = 0x2C1F;

const WORD PARTY_ERROR_JOB          = 0x2C24;

const WORD PARTY_ERROR_STALL        = 0x2C25;

const WORD PARTY_ERROR_STATE_13     = 0x2C26;

const WORD PARTY_ERROR_ARENA_TEAM   = 0x2C28;

const WORD PARTY_ERROR_WORLD        = 0x2C29;

// The job block of the party, the target filter, the lowest level of a party master.
const DWORD QB_BLOCK_PARTY          = 0x1000;

const DWORD TARGET_FILTER_PARTY     = 38;

const BYTE PARTY_MIN_LEVEL          = 5;

// The life state of a living player, the job state without a job.
const BYTE LIFE_STATE_ALIVE         = 1;

const BYTE LIFE_STATE_DEAD          = 2;

// The party flags: bit 0 the experience is shared (8 members, else 4), bit 2 every member may
// invite.
const BYTE PARTY_FLAG_SHARE_EXP     = 0x01;

const BYTE PARTY_FLAG_ANY_INVITES   = 0x04;

// The kick of a member by the master (CPartyManager's leave mode).
const int PARTY_LEAVE_KICKED        = 4;

inline DWORD Party_GetMasterJID(const void* pParty)
{
    return *(const DWORD*)((const BYTE*)pParty + 0x0C);
}

inline BYTE Party_GetFlags(const void* pParty)
{
    return *((const BYTE*)pParty + 0x10);
}

inline int Party_GetMemberCount(const void* pParty)
{
    return *(const int*)((const BYTE*)pParty + 0x1C);
}

// The world / layer DWORD of the player is one where the party manager refuses parties.
inline BOOL PC_IsInNoPartyWorld(CGObjPC* pPC)
{
    GOBJ_POSITION pos;
    DWORD dwWorld = *(const DWORD*)pPC->GetWorldID(&pos);
    return GetSingleton_CGameWorldMgr()->Sub5F6C90(dwWorld);
}

// The trade / stall states of the state block (+7 the trade kind, +6 the stall state) that
// keep a player from a party: 1 / 3 trading, 4 a stall, other values busy.
inline WORD PC_CheckTradeState(BYTE byTrade)
{
    if (byTrade == 1 || byTrade == 3)
        return PARTY_ERROR_TRADE;
    if (byTrade == 4)
        return PARTY_ERROR_STALL;
    return PARTY_ERROR_BUSY;
}

const WORD MSG_CAMP_CREATE_ACK      = 0xB470;

const WORD MSG_CAMP_B471_ACK        = 0xB471;

const WORD MSG_CAMP_INVITE_ACK      = 0xB472;

const WORD MSG_CAMP_KICK_ACK        = 0xB473;

const WORD MSG_CAMP_LEAVE_ACK       = 0xB474;

const WORD MSG_CAMP_GRADUATE_ACK    = 0xB475;

const WORD MSG_CAMP_GRADUATE2_ACK   = 0xB476;

const WORD MSG_CAMP_B477_ACK        = 0xB477;

const WORD MSG_CAMP_B478_ACK        = 0xB478;

const WORD MSG_CAMP_B47D_ACK        = 0xB47D;

const WORD MSG_CAMP_B47E_ACK        = 0xB47E;

const WORD CAMP_ERROR_INVALID       = 3;

const WORD CAMP_ERROR_STATE         = 5;

const WORD CAMP_ERROR_NO_CAMP       = 0x680B;

const WORD CAMP_ERROR_MENTOR_FULL   = 0x6810;

const WORD CAMP_ERROR_NO_MEMBER     = 0x6815;

const WORD CAMP_ERROR_NOT_LEADER    = 0x6816;

const WORD CAMP_ERROR_LEVEL         = 0x681A;

const WORD CAMP_ERROR_CREATE_WAIT   = 0x681C;

const WORD CAMP_ERROR_B471_WAIT     = 0x681D;

const WORD CAMP_ERROR_KICK          = 0x6820;

const WORD CAMP_ERROR_LEAVE         = 0x6821;

const WORD CAMP_ERROR_GRADUATE      = 0x6822;

const WORD CAMP_ERROR_TRAINEE_FULL  = 0x6828;

// The interaction of the camp NPC, the target filter of the invitation.
const BYTE NPC_INTERACTION_CAMP     = 3;

// The levels: a trainee up to 39 (graduates at 40), a mentor up to 59 (graduates at 60).
const BYTE CAMP_TRAINEE_MAX_LEVEL   = 0x27;

const BYTE CAMP_MENTOR_MAX_LEVEL    = 0x3B;

// dword_ADE9A4: the value of the rating a graduating trainee gives (index 0 .. 4).
const int s_anTraineeRating[5] = { -3, -1, 1, 3, 5 };

// The answer {2, error, DWORD} of the refusals that carry the DWORD of the check.
void SendRefusedWithValue(CGObjPC* pPC, WORD wOpcode, WORD wError, DWORD dwValue)
{
    CMsg* pAck = pPC->AllocMsgForPeer(wOpcode);
    BYTE byResult = 2;
    pAck->WriteBytes(&byResult, 1);
    pAck->WriteBytes(&wError, 2);
    pAck->WriteBytes(&dwValue, 4);
    pPC->SendMsgToPeer(pAck);
}

// The NPC of the request's first DWORD for an interaction of the player and its interaction 3
// (the find of the set +0x1C78 is inlined in the handlers).
BOOL PC_FindCampNPC(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwNPCID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwNPCID) != 1)
        return FALSE;
    const std::set<BYTE>& setInteraction = pNPC->m_setInteractionPerGObj;
    return setInteraction.find(NPC_INTERACTION_CAMP) != setInteraction.end();
}

inline void AssertCampManager()
{
    if (!g_pTrainingCampManager)
        BSAssertFail();
}

const WORD MSG_FMARKET_OPEN_ACK     = 0xB0B1;

const WORD MSG_FMARKET_ENTER_ACK    = 0xB0B3;

const WORD MSG_FMARKET_LEAVE_ACK    = 0xB0B5;

const WORD MSG_FMARKET_CHANGE_ACK   = 0xB0BA;

// The trade / stall state of the player (state block +6).
const BYTE FMARKET_STATE_NONE       = 0;

const BYTE FMARKET_STATE_VISITOR    = 2;

const BYTE FMARKET_STATE_OWNER      = 4;

const WORD FMARKET_ERROR_NOT_IN     = 0x3C0F;

const WORD FMARKET_ERROR_NOT_HERE   = 0x3C16;

const WORD FMARKET_ERROR_CLOSED     = 0x3C2A;

const WORD FMARKET_ERROR_BLOCKED    = 0x3C32;

const WORD FMARKET_ERROR_BLOCKED2   = 0x3C33;

const WORD FMARKET_ERROR_RIDING     = 0x3C34;

const WORD FMARKET_ERROR_STATE_C    = 0x3C39;

const WORD FMARKET_ERROR_JOB        = 0x3C3B;

// The reasons of a close with their own log kind.
const WORD FMARKET_CLOSE_LEAVE_WORLD = 0x3C15;

const WORD FMARKET_CLOSE_BY_OWNER   = 0x3C17;

const WORD FMARKET_CLOSE_SOLD_OUT   = 0x3C2F;

// The log operations of the stall.
const BYTE LOG_OP_FMARKET_OPEN      = 0x46;

const BYTE LOG_OP_FMARKET_CLOSE     = 0x47;

// The job block of the stall requests, the target filter, the visit distance.
const DWORD QB_BLOCK_FMARKET        = 0x200;

const DWORD TARGET_FILTER_FMARKET   = 38;

const double FMARKET_MAX_DISTANCE   = 100.0;

const BYTE MOTION_STATE_SIT         = 4;

inline CFleaMarket* PC_GetStall(CGObjPC* pPC)
{
    return (CFleaMarket*)pPC->m_pStall;
}

// The answer {1} of a request.
void SendOk(CGObjPC* pPC, WORD wOpcode)
{
    CMsg* pAck = pPC->AllocMsgForPeer(wOpcode);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pPC->SendMsgToPeer(pAck);
}

}  // namespace

// sub_572340 (quest manager in ebx; GObjPC_QuestManager.cpp): 1 refuses leaving the job (0x482E).
int QuestManager_Sub572340(CGObjPC_QuestManager* pMgr);

// sub_60E1E0 / sub_60E200: PC_TRIJOB_BLOCK::GetReward / ClearReward (GObjPC.h).
// Provided by GS80: sub_60E3D0 / sub_60E4D0 (block in eax): BYTE values of the trader's trijob
// record for the state 0x34D5 (sub_60E4D0 0: no safe trade running).
BYTE TrijobBlock_Sub60E3D0(void* pBlock);

BYTE TrijobBlock_Sub60E4D0(void* pBlock);

// sub_5B9750 (GuildWarManager.cpp; block in eax, index in dl, manager in ecx): the association
// reputation values of the index (0, 1); FALSE on failure.
BOOL GuildWarManager_GetReputation(ASSOCIATION_REPUTATION* pOut, BYTE byIndex,
                                   CGuildWarManager* pMgr);

namespace
{

const WORD MSG_TRIJOB_JOIN_ACK      = 0xB0E1;

const WORD MSG_TRIJOB_LEAVE_ACK     = 0xB0E2;

const WORD MSG_TRIJOB_NICKNAME_ACK  = 0xB0E3;

const WORD MSG_TRIJOB_RANKING_ACK   = 0xB0E4;

const WORD MSG_TRIJOB_REWARD_ACK    = 0xB0E5;

const WORD MSG_TRIJOB_OLD_DATA_ACK  = 0xB0E6;

// The interaction kinds of the job NPCs (GObjChar_HasInteraction): job types 1 .. 3.
const BYTE INTERACTION_TRIJOB_FIRST = 20;

const WORD TRIJOB_ERR_GOLD          = 0x4807;

const WORD TRIJOB_ERR_INTERACTION   = 0x480F;

const WORD TRIJOB_ERR_LEVEL         = 0x4819;

const WORD TRIJOB_ERR_HAS_JOB       = 0x4820;

const WORD TRIJOB_ERR_NO_JOB_STATE  = 0x4822;

const WORD TRIJOB_ERR_NAME          = 0x4823;

const WORD TRIJOB_ERR_SERVICE       = 0x4824;

const WORD TRIJOB_ERR_TYPE          = 0x4828;

const WORD TRIJOB_ERR_NO_REWARD     = 0x482A;

const WORD TRIJOB_ERR_QUEST         = 0x482E;

// The lowest level that may join a job; the fee is 5000 per level above it.
const BYTE TRIJOB_MIN_LEVEL         = 20;

const int  TRIJOB_JOIN_FEE          = 5000;

// A new nick name costs 50000 per level when the player has one.
const int  TRIJOB_RENAME_FEE        = 50000;

// The length of a nick name (2 .. 12).
const size_t TRIJOB_NAME_MIN        = 2;

const size_t TRIJOB_NAME_MAX        = 12;

// The job state slot 71 answers for a player in a job.
const BYTE TRIJOB_JOB_STATE         = 4;

// A player who leaves a hunter / thief job may not join for a week (timed job 2 / 2).
const DWORD TRIJOB_REJOIN_DELAY     = 604800;

// The ranking data of the reference data (CGameReferenceData +0x990 by job type for kind 0,
// +0x9A0 for kind 1): the packet bytes of one ranking.
struct TRIJOB_RANKING_DATA
{
    void*   pVtbl;          // +00
    BYTE*   pData;          // +04
    int     nPos;           // +08
    int     nSize;          // +0C
    int     nCapacity;      // +10
};

inline std::vector<TRIJOB_RANKING_DATA*>* RefData_TrijobRankings(CGameReferenceData* pRef,
                                                                 int nOffset)
{
    return (std::vector<TRIJOB_RANKING_DATA*>*)((BYTE*)pRef + nOffset);
}

// The answer of the job request with the job data, posted with the flag; 2 when the job cannot be
// built or posted.
BOOL PostTrijobJob(CGObjPC* pPC, int nKind, const TRIJOB_JOB_DATA& data, int nPostFlag)
{
    AQ_Trijob* pJob = AQ_Trijob::Alloc();
    if (!pJob->Init(pPC, nKind, data))
    {
        pJob->ReturnToPool();
        return FALSE;
    }
    return GameDBJob_Post(pJob, nPostFlag);
}

void SendNickNameError(CGObjPC* pPC, WORD wError, BYTE byKind, const std::string& strName)
{
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_TRIJOB_NICKNAME_ACK);
    BYTE byFlag = 2;
    pAck->WriteBytes(&byFlag, 1);
    pAck->WriteBytes(&wError, 2);
    pAck->WriteBytes(&byKind, 1);
    *pAck << strName.c_str();
    pPC->SendMsgToPeer(pAck);
}

void SendRankingError(CGObjPC* pPC, WORD wError, BYTE byType, BYTE byKind)
{
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_TRIJOB_RANKING_ACK);
    BYTE byFlag = 2;
    pAck->WriteBytes(&byFlag, 1);
    pAck->WriteBytes(&wError, 2);
    pAck->WriteBytes(&byType, 1);
    pAck->WriteBytes(&byKind, 1);
    pPC->SendMsgToPeer(pAck);
}

void SendRewardError(CGObjPC* pPC, WORD wError, BYTE byOp)
{
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_TRIJOB_REWARD_ACK);
    BYTE byFlag = 2;
    pAck->WriteBytes(&byFlag, 1);
    pAck->WriteBytes(&wError, 2);
    pAck->WriteBytes(&byOp, 1);
    pPC->SendMsgToPeer(pAck);
}

// ---------------------------------------------------------------------------------------------
// Part 43: the trijob state, the AP icon and the association reputation


const WORD MSG_TRIJOB_STATE         = 0x34D5;

const WORD MSG_AP_ICON_STATUS       = 0x34E1;

const WORD MSG_ASSOCIATION_INFO_ACK = 0xB4DF;

const WORD MSG_ASSOCIATION_REP_ACK  = 0xB4E0;

// The level from which the AP icon and the association data are shown.
const BYTE ASSOCIATION_MIN_LEVEL    = 0x69;

// The temples whose game world shows the AP icon (INS_TEMPLE_SELK is compared first, with
// CompareStringA inline).
const char* const s_apszTempleWorld[] =
{
    "INS_TEMPLE_NEIT", "INS_TEMPLE_ANUB", "INS_TEMPLE_ISIS", "INS_TEMPLE_HARO",
    "INS_TEMPLE_SETH", "INS_TEMPLE_DEFAULT",
};

void WriteReputation(CMsg* pMsg, const ASSOCIATION_REPUTATION& rep)
{
    for (int i = 0; i < 9; ++i)
        pMsg->WriteBytes(&rep.ab[i], 1);
    pMsg->WriteBytes(&rep.dw0C, 4);
    pMsg->WriteBytes(&rep.dw10, 4);
}

void SendAssociationFailure(CGObjPC* pPC, CMsg* pAck, BYTE byError)
{
    BYTE byFailed = 1;
    pAck->WriteBytes(&byFailed, 1);
    pAck->WriteBytes(&byError, 1);
    pPC->SendMsgToPeer(pAck);
}

const WORD MSG_MESSENGER_B302_ACK   = 0xB302;

const WORD MSG_MESSENGER_B304_ACK   = 0xB304;

const WORD MSG_MESSENGER_B308_ACK   = 0xB308;

const WORD MSG_MESSENGER_B309_ACK   = 0xB309;

const WORD MSG_MESSENGER_B30A_ACK   = 0xB30A;

const WORD MSG_MESSENGER_MAIL_ACK   = 0xB30C;

const WORD MESSENGER_ERROR_NAME     = 0x6410;

const WORD MESSENGER_ERROR_LEVEL    = 0x6415;

const WORD MESSENGER_ERROR_NO_GUILD = 0x6416;

// The kinds of the guild mail: 1 the listed guild members (guild level 3), 2 any names (guild
// level 4).
const BYTE GUILD_MAIL_MEMBERS       = 1;

const BYTE GUILD_MAIL_ANY           = 2;

}  // namespace

// The message handlers of a player, indexed by the low 11 bits of the opcode (0xCD3D08, 8-byte
// member pointers; zero in the image, filled at run time by code outside the dumps).
typedef int (CGObjPC::*PFN_PC_MSG_HANDLER)(CMsg* pMsg);

namespace
{

// The message of a suspected user (sub_527710): UserMsgDumpMgr.h.


const WORD MSG_LOGOUT_ACK           = 0xB005;

const WORD LOGOUT_ERR_STATE         = 0x801;

const WORD LOGOUT_ERR_TELEPORT      = 0x802;

}  // namespace

// sub_59EFF0 (buff in ecx, 0 pushed): the buff ends (Buff_End, GSkillObject.h).
void Buff_End(void* pBuff, int nReason);

// Provided by GS80: sub_60E800 (trijob block in eax, NPC in edi): the trijob part of the end of
// a talk with the NPC.
void TrijobBlock_OnTalkEnd(void* pBlock, CGObj* pNPC);

// Provided by GS82: sub_619C10 (__thiscall mall; RefObjID pushed): the shop of the NPC, NULL
// without one; sub_6199A0 (shop in eax, player pushed): the shop data to the player (0xB121), 0
// on failure.
void* Silkmall_FindShopByNPC(CSilkmall* pMall, DWORD dwRefObjID);

namespace
{

const WORD MSG_NPC_TALK_ACK         = 0xB046;

const WORD MSG_NPC_MENU_END         = 0xB04B;

const WORD NPC_TALK_ERR_BUSY        = 0x1C0B;

const WORD NPC_TALK_ERR_TARGET      = 3;

const WORD NPC_TALK_ERR_NO_INTERACT = 5;

const WORD NPC_TALK_ERR_TRIJOB      = 0x1C26;

const WORD NPC_MENU_ERR_NOT_TALKING = 0x1C0D;

// The talk states of a player (state block byte 6).
const BYTE PC_STATE_TALK            = 5;

const BYTE PC_STATE_MENU            = 6;

// The kind of the timed job registered again when a talk opens a stall or a trade.
const int  TIMED_JOB_KIND_TRADE     = 7;

// Util_StrCompareLocale (0x426F30, pszA in edi, pszB in esi): 0 when the strings are equal.
inline int Util_StrCompareLocale(const char* pszA, const char* pszB)
{
    int nLenB = lstrlenA(pszB);
    int nLenA = lstrlenA(pszA);
    return CompareStringA(0x400, 0, pszA, nLenA, pszB, nLenB) - 2;
}

// The buff of the skill block +0x1EC (+0xC1C of the player).
void* GObjPC_GetBuffC1C(CGObjPC* pPC)
{
    return pPC->m_SkillBlock.m_pHideBuff;
}

// The block of the trijob of a player (+0x1FB4); the original tests its address for NULL.
void* GObjPC_GetTrijobBlock(CGObjPC* pPC)
{
    return (BYTE*)pPC + 0x1FB4;
}

// The timed job of kind 7 of a player is registered again when it has one.
void RenewTradeTimedJob(CGObjPC* pPC)
{
    if (GObjChar_HasEntry(pPC, TIMED_JOB_KIND_TRADE, 0))
    {
        pPC->m_TimedJobMgr.RemoveTradeJob();
        if (!GObjPC_RegisterTimedJob(pPC, TIMED_JOB_KIND_TRADE, 1, 0, 0, 0, 0, 0, 0, 0, 0))
            BSAssertFail();
    }
}

void SendMenuEnd(CGObjChar* pChar)
{
    CMsg* pMsg = pChar->AllocMsgForPeer(MSG_NPC_MENU_END);
    BYTE byOk = 1;
    pMsg->WriteBytes(&byOk, 1);
    pChar->SendMsgToPeer(pMsg);
}

}  // namespace

// The storage operation handlers of a player, indexed by the operation byte (0xCD3B58, 0x36
// 8-byte member pointers; zero in the image, filled by the dynamic initializer below).
typedef WORD (CGObjPC::*PFN_PC_STORAGE_OP)(STORAGE_UPDATE* pUpdate);

namespace
{

// The empty static object (0xCD3B54, right before the table) whose constructor fills the table
// (CGObjPC::InitStorageOpTable 0x50CE80, reached from the dynamic initializer 0xACBC20; it
// returns the object). The operations 0x0E, 0x0F, 0x15, 0x16, 0x19, 0x1C, 0x22, 0x25, 0x26,
// 0x29 and 0x2C .. 0x35 keep a null handler (StorageOperation refuses 0x0E / 0x0F / 0x15 /
// 0x16 / 0x22 before the call). The order of the stores is the original's.
// BUG(GS-876): the other empty entries are called: operations 0x19, 0x1C, 0x25, 0x26, 0x29 and
// 0x2C .. 0x35 jump to address 0.
struct PC_STORAGE_OP_TABLE_INIT
{
    PC_STORAGE_OP_TABLE_INIT()
    {
        g_apfnPCStorageOp[0x00] = &CGObjPC::StorageOp_MoveItem;
        g_apfnPCStorageOp[0x01] = &CGObjPC::StorageOp_ChestMoveItem;
        g_apfnPCStorageOp[0x02] = &CGObjPC::StorageOp_InventoryToChest;
        g_apfnPCStorageOp[0x03] = &CGObjPC::StorageOp_ChestToInventory;
        g_apfnPCStorageOp[0x04] = &CGObjPC::StorageOp_TradeAddItem;
        g_apfnPCStorageOp[0x05] = &CGObjPC::StorageOp_TradeRemoveItem;
        g_apfnPCStorageOp[0x06] = &CGObjPC::StorageOp_PickItem;
        g_apfnPCStorageOp[0x07] = &CGObjPC::StorageOp_DropItem;
        g_apfnPCStorageOp[0x08] = &CGObjPC::StorageOp_BuyItem;
        g_apfnPCStorageOp[0x18] = &CGObjPC::StorageOp_BuySilkmallItem;
        g_apfnPCStorageOp[0x09] = &CGObjPC::StorageOp_SellItem;
        g_apfnPCStorageOp[0x0A] = &CGObjPC::StorageOp_DropGold;
        g_apfnPCStorageOp[0x0B] = &CGObjPC::StorageOp_ChestGold;
        g_apfnPCStorageOp[0x0C] = &CGObjPC::StorageOp_ChestGold;
        g_apfnPCStorageOp[0x0D] = &CGObjPC::StorageOp_TradeSetGold;
        g_apfnPCStorageOp[0x10] = &CGObjPC::StorageOp_MoveItem;
        g_apfnPCStorageOp[0x11] = &CGObjPC::StorageOp_PickItem;
        g_apfnPCStorageOp[0x12] = &CGObjPC::StorageOp_DropItem;
        g_apfnPCStorageOp[0x13] = &CGObjPC::StorageOp_BuyItem;
        g_apfnPCStorageOp[0x14] = &CGObjPC::StorageOp_SellItem;
        g_apfnPCStorageOp[0x17] = &CGObjPC::StorageOp_DropItem;
        g_apfnPCStorageOp[0x1A] = &CGObjPC::StorageOp_MoveAlliedStorage;
        g_apfnPCStorageOp[0x1B] = &CGObjPC::StorageOp_MoveAlliedStorage;
        g_apfnPCStorageOp[0x20] = &CGObjPC::StorageOp_GuildChestGold;
        g_apfnPCStorageOp[0x21] = &CGObjPC::StorageOp_GuildChestGold;
        g_apfnPCStorageOp[0x1E] = &CGObjPC::StorageOp_InventoryToGuildChest;
        g_apfnPCStorageOp[0x1F] = &CGObjPC::StorageOp_GuildChestToInventory;
        g_apfnPCStorageOp[0x1D] = &CGObjPC::StorageOp_GuildChestMoveItem;
        g_apfnPCStorageOp[0x23] = &CGObjPC::StorageOp_AvatarItem;
        g_apfnPCStorageOp[0x24] = &CGObjPC::StorageOp_AvatarItem;
        g_apfnPCStorageOp[0x27] = &CGObjPC::StorageOp_PushToLinkedStorage;
        g_apfnPCStorageOp[0x28] = &CGObjPC::StorageOp_PopFromLinkedStorage;
        g_apfnPCStorageOp[0x2A] = &CGObjPC::StorageOp_CheckItemData;
        g_apfnPCStorageOp[0x2B] = &CGObjPC::StorageOp_BuyItem;
    }
};

// 0xCD3B54. Defined after the table in the same file, so the table exists when it runs.
PC_STORAGE_OP_TABLE_INIT g_PCStorageOpTableInit;

// sub_59F0E0 (the passive skills after the equipment changed): CGCharSkillBlock::
// ReapplyItemBuffs (GCharSkillBlock.h).
// CGameWorld slot 18 (+0x48): CGameWorld::CheckEquipItem (GameWorld.h).


const WORD MSG_STORAGE_ACK          = 0xB034;

const WORD STORAGE_ERR_INVALID_OP   = 5;

const WORD STORAGE_ERR_DEAD         = 2;

const WORD STORAGE_ERR_POST_FAILED  = 0x1811;

const WORD STORAGE_ERR_BUSY         = 0x1834;

const WORD STORAGE_ERR_DENIED       = 0x180E;

const WORD STORAGE_RESULT_SILENT    = 0x189B;

// The equipment slots before the inventory slots.
const BYTE STORAGE_FIRST_INV_SLOT   = 13;

const BYTE STORAGE_OP_COUNT         = 0x36;

// The inlined tail of StorageUpdate_Post: a job that fails Init goes back to its pool (slot 3).
template <class T>
WORD PostUpdaterJob(T* pJob, STORAGE_UPDATE* pUpdate)
{
    if (!pJob->Init(pUpdate))
    {
        pJob->ReturnToPool();
        return STORAGE_ERR_POST_FAILED;
    }
    return GameDBJob_Post(pJob, 1) ? 1 : STORAGE_ERR_POST_FAILED;
}

const WORD MSG_TRADE_REQUEST_ACK    = 0xB081;

const WORD MSG_TRADE_CONFIRM_ACK    = 0xB082;

const WORD MSG_TRADE_EXCHANGE_ACK   = 0xB083;

const WORD MSG_TRADE_CANCEL_ACK     = 0xB084;

const WORD TRADE_ERROR_CANNOT       = 0x181D;

const WORD TRADE_ERROR_CANCELLED    = 0x182C;

const WORD TRADE_ERROR_STALL        = 0x1833;

const WORD TRADE_ERROR_BLOCKED      = 0x185F;

// The job block of the trade, the trade distance.
const DWORD QB_BLOCK_TRADE          = 0x100;

const float TRADE_MAX_DISTANCE      = 320.0f;

// The answer of a trade step; a result that ends the trade closes it.
void PC_FinishTradeStep(CGObjPC* pPC, CMsg* pMsg, WORD wAck, WORD wResult)
{
    if (wResult == 1)
        SendOk(pPC, wAck);
    else
        SendRefused(pPC, pMsg, wAck, wResult);
    if (GObjPC_IsTradeCloseError(wResult) == 1)
        GetSingleton_CTradeMgr()->CloseTradeSession(pPC->m_dwGameID, pPC->m_dwTradeID, wResult);
}

typedef std::map<DWORD, const BYTE*> RefByIDMap;

// The configuration values (+0xA98): name -> record with the same value / type strings.
typedef std::map<std::string, const BYTE*> RefConfigMap;

inline const std::string& RefParam_Value(const BYTE* pParam)
{
    return *(const std::string*)(pParam + 0x40);
}

inline const std::string& RefParam_Type(const BYTE* pParam)
{
    return *(const std::string*)(pParam + 0x5C);
}

// CompareStringA(0x400, 0) == CSTR_EQUAL, the length of psz2 taken first.
inline BOOL IsSameString(const char* psz1, const char* psz2)
{
    int n2 = lstrlenA(psz2);
    int n1 = lstrlenA(psz1);
    return CompareStringA(0x400, 0, psz1, n1, psz2, n2) == CSTR_EQUAL;
}

const WORD MSG_CALL_USER_NPC_ACK    = 0xB518;

const WORD MSG_PARTY_CALL_ACK       = 0xB519;

const WORD MSG_PARTY_CALL_MEMBER_ACK = 0xB51A;

const WORD MSG_RETURN_SAVED_ACK     = 0xB51D;

const WORD CALL_ERROR_FAILED        = 2;

const WORD CALL_ERROR_INVALID       = 3;

const WORD CALL_ERROR_CART          = 0x1C10;

const WORD CALL_ERROR_NO_PARTY      = 0x1C33;

const WORD CALL_ERROR_NOT_MASTER    = 0x1C34;

const WORD CALL_ERROR_SAME_WORLD    = 0x1C35;

const WORD CALL_ERROR_DEAD          = 0x1C36;

const BYTE NPC_INTERACTION_CALL_A   = 38;

const BYTE NPC_INTERACTION_CALL_B   = 39;

const BYTE NPC_INTERACTION_RETURN   = 41;

// The kind of the 0x7C00 transaction of the party call and the range it carries.
const WORD TRANSACTION_PARTY_CALL   = 0x7D1B;

const float PARTY_CALL_RANGE        = 15.0f;

// The block of the player's own requests (slot 145).
const DWORD QB_BLOCK_RETURN         = 0x20000;

inline DWORD PartyMember_GetJID(const void* pMember)
{
    return *(const DWORD*)((const BYTE*)pMember + 0x04);
}

inline DWORD PartyMember_GetWorldLayer(const void* pMember)
{
    return *(const DWORD*)((const BYTE*)pMember + 0x58);
}

inline BOOL NPC_HasInteraction(CGObjChar* pNPC, BYTE byKind)
{
    const std::set<BYTE>& setInteraction = pNPC->m_setInteractionPerGObj;
    return setInteraction.find(byKind) != setInteraction.end();
}

// The NPC of the request's DWORD as a target of the player (filter 0x146) that is an NPC and
// offers the interaction.
BOOL PC_FindCallNPC(CGObjPC* pPC, CMsg* pMsg, BYTE byInteraction)
{
    DWORD dwTargetID;
    *pMsg >> dwTargetID;
    CGObjChar* pNPC = NULL;
    if (GObjChar_FindTarget(dwTargetID, pPC, &pNPC, TARGET_FILTER_NPC) != 1 || !pNPC->IsNPCNPC())
        return FALSE;
    return NPC_HasInteraction(pNPC, byInteraction);
}

}  // namespace

// Provided by GS76 / GS77: slot 13 (+0x34) of the world context controller (GameWorldContextEX
// +0x64): the select of an object in the world.
int WorldContextController_Slot13(void* pController, CGObjChar* pChar, CGObjChar* pTarget);

namespace
{

const WORD MSG_SELECT_ACK           = 0xB045;

const WORD SELECT_ERR_TARGET        = 3;

// The abnormal state whose caster may not be selected (status 9, mask 0x200).
const int  SELECT_BLOCKING_STATUS   = 9;

const int  EVENT_KIND_PC            = 0;

const int  EVENT_RESURRECT          = 29;

// The maximum level that may resurrect at the place of death (option 2).
const BYTE RESURRECT_MAX_LEVEL      = 10;

void SendSelectError(CGObjPC* pPC, CMsg* pMsg)
{
    pMsg->SkipRemaining();
    GObjPC_SendError(pPC, MSG_SELECT_ACK, SELECT_ERR_TARGET);
}

// The common tail of both resurrections: back to town with 40% of the maximum HP / MP (the
// float products are truncated).
void ResurrectWithRecovery(CGObjPC* pPC)
{
    GObjChar_ReturnToTown(pPC, 1);
    int nHP = (int)(pPC->GetParam(3) * 0.4000000059604645);
    int nMP = (int)(pPC->GetParam(4) * 0.4000000059604645);
    pPC->Recover(nHP, nMP, 8);
}

const WORD MSG_BERSERK_ACK          = 0xB0A7;

const WORD MSG_SKILL_RESTORE_ACK    = 0xB202;

const WORD MSG_SKILL_RESTORE2_ACK   = 0xB203;

// The result of the skill block that posted the skill job (no answer here).
const WORD SKILL_RESULT_POSTED      = 0x7800;

// The body modes of slot 64.
const BYTE BODY_MODE_1              = 1;

const BYTE BODY_MODE_BERSERK        = 2;

const BYTE BODY_MODE_3              = 3;

const BYTE BODY_MODE_4              = 4;

const BYTE BODY_MODE_6              = 6;

const BYTE BODY_MODE_7              = 7;

// The berserk gauge needed (RemainHwanCount) and the parameters of the berserk time.
const BYTE BERSERK_GAUGE_FULL       = 5;

const WORD PARAM_BERSERK_TIME       = 60;

const WORD PARAM_BERSERK_TIME_BONUS = 195;

// The kinds of the restoration items for the skill block.
const int SKILL_RESTORE_KIND_QSP    = 3;

const int SKILL_RESTORE_KIND_MALL   = 6;

// The notice bit of slot 323 after a skill change.
const DWORD NOTIFY_SKILLS           = 0x20;

// CompareStringA with the flags of the restoration item checks (the item code name first).
inline BOOL CodeNameEquals(const char* pszCode, const char* pszName)
{
    int nLenName = lstrlenA(pszName);
    int nLenCode = lstrlenA(pszCode);
    return CompareStringA(0x400, NORM_IGNORECASE | NORM_IGNOREKANATYPE, pszCode, nLenCode,
                          pszName, nLenName) == CSTR_EQUAL;
}

// The kind of a restoration item for the skill block: 3 for the QSP potion, 6 for the skill
// restoration potion of the item mall and the quest item, 0 for other items.
int GetRestoreKind(const char* pszCode)
{
    if (CodeNameEquals(pszCode, "ITEM_QSP_ALL_POTION_1_01"))
        return SKILL_RESTORE_KIND_QSP;
    if (CodeNameEquals(pszCode, "ITEM_MALL_SKILL_RESTORATION_POTION") ||
        CodeNameEquals(pszCode, "ITEM_QNO_RM_OLDWOMAN_2_02"))
        return SKILL_RESTORE_KIND_MALL;
    return 0;
}

// The code name of a reference object (std::string +0x10).
inline const char* RefObj_GetCodeName(const BYTE* pRef)
{
    return ((const std::string*)(pRef + 0x10))->c_str();
}

// The answer {2, error} of a refused restoration.
void SendRestoreError(CGObjPC* pPC, WORD wOpcode, WORD wError)
{
    CMsg* pAck = pPC->AllocMsgForPeer(wOpcode);
    BYTE byResult = 2;
    pAck->WriteBytes(&byResult, 1);
    pAck->WriteBytes(&wError, 2);
    pPC->SendMsgToPeer(pAck);
}

// The type of the skill the skill block runs (+0x1F0 -> +0x18 -> +8 -> the reference skill
// +0x4A4 -> DWORD), 0 without one.
DWORD SkillBlock_GetRunningSkillType(CGCharSkillBlock* pBlock)
{
    BYTE* pRunning = *(BYTE**)((BYTE*)pBlock + 0x1F0);
    if (!pRunning)
        return 0;
    BYTE* pSkill = *(BYTE**)(pRunning + 0x18);
    if (!pSkill)
        return 0;
    BYTE* pRef = *(BYTE**)(pSkill + 8);
    return **(DWORD**)(pRef + 0x4A4);
}

inline CInstancePC* PCRecord(CGObjPC* pPC)
{
    return (CInstancePC*)pPC->m_pRecord;
}

const WORD MSG_OPEN_MARKET_SEARCH_END_ACK   = 0xB507;

const WORD OPEN_MARKET_ERROR_STATE          = 0x7016;

// State byte 6 of the state block: 9 while the player searches the open market.
const BYTE PC_STATE_OPEN_MARKET_SEARCH      = 9;

const BYTE PC_STATE_NONE                    = 0;

const WORD MSG_FORTRESS_TELEPORT_ACK    = 0xB05D;

const WORD MSG_SIEGE_NPC_ACK            = 0xB05E;

const WORD SIEGE_ERROR_INTERACTION      = 3;

const WORD SIEGE_ERROR_KIND             = 5;

const WORD FORTRESS_ERROR_STRUCT        = 2;

const WORD FORTRESS_ERROR_FORTRESS      = 3;

const WORD FORTRESS_ERROR_TIMED_JOB     = 0x7C08;

const WORD FORTRESS_ERROR_WORLD         = 0x7C09;

// The timed job of the fortress teleport: kind 2, ID 5, 600 seconds.
const int TIMED_JOB_KIND                = 2;

const DWORD TIMED_JOB_FORTRESS_TELEPORT = 5;

const DWORD FORTRESS_TELEPORT_TIME      = 600;

// The kinds the jump table of sub_519E60 handles outside the job table.
const BYTE SIEGE_KIND_CHECK_ONLY        = 9;

const BYTE SIEGE_KIND_BY_ID_A           = 22;

const BYTE SIEGE_KIND_BY_ID_B           = 23;

const BYTE SIEGE_KIND_COUNT             = 33;

// One case of the jump table: the interaction the NPC must offer and the job.
struct SIEGE_NPC_CASE
{
    BYTE            byInteraction;
    SIEGE_NPC_JOB   pfnJob;
};

const SIEGE_NPC_CASE s_aSiegeCase[SIEGE_KIND_COUNT] =
{
    { 23, &CSiegeFortressMgr::Sub62F4E0 },     // 0
    { 23, &CSiegeFortressMgr::Sub62F640 },     // 1
    { 23, &CSiegeFortressMgr::Sub62F7C0 },     // 2
    { 23, &CSiegeFortressMgr::Sub632020 },     // 3
    { 23, &CSiegeFortressMgr::Sub632100 },     // 4
    { 23, &CSiegeFortressMgr::Sub6322A0 },     // 5
    { 24, &CSiegeFortressMgr::Sub633610 },     // 6
    { 24, &CSiegeFortressMgr::Sub633910 },     // 7
    { 24, &CSiegeFortressMgr::Sub633C40 },     // 8
    { 25, NULL },                           // 9 (the interaction test only)
    { 25, &CSiegeFortressMgr::Sub6341B0 },     // 10
    { 25, &CSiegeFortressMgr::Sub634350 },     // 11
    { 25, &CSiegeFortressMgr::Sub634950 },     // 12
    { 26, &CSiegeFortressMgr::Sub6324A0 },     // 13
    { 26, &CSiegeFortressMgr::Sub632660 },     // 14
    { 26, &CSiegeFortressMgr::Sub632E50 },     // 15
    { 26, &CSiegeFortressMgr::Sub633170 },     // 16
    { 27, &CSiegeFortressMgr::Sub632580 },     // 17
    { 27, &CSiegeFortressMgr::Sub632A50 },     // 18
    { 27, &CSiegeFortressMgr::Sub632FE0 },     // 19
    { 27, &CSiegeFortressMgr::Sub6333C0 },     // 20
    { 31, &CSiegeFortressMgr::Sub634C90 },     // 21
    { 0, NULL },                            // 22 (by game ID)
    { 0, NULL },                            // 23 (by game ID)
    { 25, &CSiegeFortressMgr::Sub634850 },     // 24
    { 23, &CSiegeFortressMgr::Sub62F940 },     // 25
    { 23, &CSiegeFortressMgr::Sub62FA80 },     // 26
    { 23, &CSiegeFortressMgr::Sub62FD50 },     // 27
    { 23, &CSiegeFortressMgr::Sub62FE70 },     // 28
    { 23, &CSiegeFortressMgr::Sub6301A0 },     // 29
    { 23, &CSiegeFortressMgr::Sub630450 },     // 30
    { 23, &CSiegeFortressMgr::Sub630760 },     // 31
    { 40, &CSiegeFortressMgr::Sub630AC0 },     // 32
};

inline CSiegeFortressMgr* AssertedSiegeMgr()
{
    if (!g_pSiegeFortressMgr)
        BSAssertFail();
    return g_pSiegeFortressMgr;
}

const WORD MSG_STR_POINT_ACK        = 0xB050;

const WORD MSG_INT_POINT_ACK        = 0xB051;

const WORD STAT_POINT_ERR_NONE_LEFT = 0x7406;

// The parameter keeper entries of the two stats.
const int  PARAM_STRENGTH           = 1;

const int  PARAM_INTELLECT          = 2;

// The common body of both requests: one point into the stat, the log (operation 24 / 25 with
// the new stat and the points left) and {1}, or {2, 0x7406}; then the backup (0x80).
void InvestOnePoint(CGObjPC* pPC, WORD wAck, int nStr, int nInt, BYTE byLogOperation)
{
    CMsg* pAck = pPC->AllocMsgForPeer(wAck);
    BYTE byResult;
    if (GObjPC_InvestStatPoints(nStr, pPC, nInt) == 1)
    {
        CInstancePC* pRecord = PCRecord(pPC);
        WORD wStat = nStr ? (WORD)pRecord->Strength : (WORD)pRecord->Intellect;
        GetSingleton_CLogBuilder()->LogChar(NULL, pPC, byLogOperation, wStat,
                                            (WORD)pRecord->RemainStatPoint);
        byResult = 1;
        pAck->WriteBytes(&byResult, 1);
    }
    else
    {
        WORD wError = STAT_POINT_ERR_NONE_LEFT;
        byResult = 2;
        pAck->WriteBytes(&byResult, 1);
        pAck->WriteBytes(&wError, 2);
    }
    pPC->SendMsgToPeer(pAck);
    pPC->BackupData(0x80, 0);
}

const WORD MSG_TELEPORT_ANSWER = 0xB05A;

// The kinds of the request.
enum
{
    TELEPORT_KIND_TOWN      = 1,
    TELEPORT_KIND_LINK      = 2,
    TELEPORT_KIND_SPAWN     = 3,
    TELEPORT_KIND_RETURN    = 5
};

// The errors of the answer.
const WORD TELEPORT_ERROR_INVALID           = 2;

const WORD TELEPORT_ERROR_FAILED            = 3;

const WORD TELEPORT_ERROR_NO_GOLD           = 0x1C07;

const WORD TELEPORT_ERROR_UNKNOWN_KIND      = 0x1C0F;

const WORD TELEPORT_ERROR_HAS_CART          = 0x1C10;

const WORD TELEPORT_ERROR_TELEPORTING       = 0x1C14;

const WORD TELEPORT_ERROR_NO_RETURN_POINT   = 0x1C21;

const WORD TELEPORT_ERROR_WORLD_REFUSED     = 0x1C31;

// The interaction filters of the target (a NPC of the NPC kind / another object).
const DWORD TELEPORT_FILTER_NPCNPC = 0x146;

const DWORD TELEPORT_FILTER_OTHER = 0x30;

const BYTE TELEPORT_FREE_LEVEL = 20;

const BYTE TELEPORT_FREE_LEVEL2 = 10;

// The inventory slot of the job suit; the move mode of a teleport.
const int INVENTORY_SLOT_JOB_SUIT = 8;

// ---------------------------------------------------------------------------------------------
// Part 42: the restrictions of a link, the relayed teleport request and the teleport cancel


// The restrictions of a teleport link (RefTeleLinkRestrict::Restrict).
enum
{
    LINK_RESTRICT_LEVEL         = 1,    // Data1 .. Data2 the level range
    LINK_RESTRICT_NO_CART       = 2,
    LINK_RESTRICT_STATE         = 3,    // Data1 the refused bits of the state byte +0x0C
    LINK_RESTRICT_HAS_ITEM      = 4,    // Data1 the reference object of the item
    LINK_RESTRICT_TAKE_ITEM     = 5,    // the same, the item is taken
    LINK_RESTRICT_NO_JOB        = 6,    // Data1 / Data2 must be 0
    LINK_RESTRICT_JOB_SUIT_CART = 7
};

const WORD LINK_ERROR_LEVEL         = 0x1C15;

const WORD LINK_ERROR_STATE         = 0x1C19;

const WORD LINK_ERROR_NO_ITEM       = 0x1C23;

const WORD LINK_ERROR_JOB           = 0x1C24;

// The first inventory slot after the equipment.
const int INVENTORY_FIRST_BAG_SLOT  = 13;

const WORD MSG_TELEPORT_CANCEL_ANSWER = 0xB05B;

// The relayed teleport request to the shard manager and its kind.
const WORD MSG_SM_TELEPORT_RELAY    = 0x7CE6;

const BYTE SM_TELEPORT_RELAY_KIND   = 4;

inline BOOL TypeID_Is(WORD wTypeID, BOOL bBit1, int nTID1, int nTID2, int nTID3, int nTID4)
{
    if (((wTypeID & 2) != 0) != (bBit1 != FALSE))
        return FALSE;
    if (((wTypeID >> 2) & 7) != nTID1)
        return FALSE;
    if (nTID2 >= 0 && ((wTypeID >> 5) & 3) != nTID2)
        return FALSE;
    if (nTID3 >= 0 && ((wTypeID >> 7) & 0xF) != nTID3)
        return FALSE;
    if (nTID4 >= 0 && (wTypeID >> 11) != nTID4)
        return FALSE;
    return TRUE;
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// The TypeID tests (0x488DB0 .. 0x489440): bit 1, TypeID1 .. 4 (-1: any)

#define GOBJ_TYPEID_TEST(Name, bBit1, nTID1, nTID2, nTID3, nTID4)                           \
    BOOL Name(const WORD* pwTypeID)                                                         \
    {                                                                                       \
        return TypeID_Is(*pwTypeID, bBit1, nTID1, nTID2, nTID3, nTID4);                     \
    }

namespace
{

// The messages of the network engine (vf18 / vf19 of 0xC8258C).
inline CMsg* PC_AllocNetMsg()
{
    return g_pBSNet->AllocMsg(FALSE);
}

// The relayed request: the first DWORD of the request, the JID of the player, the rest of the
// request; the opcode stays.
CMsg* PC_BuildRelay(CGObjPC* pPC, CMsg* pMsg, DWORD dwFirst)
{
    CMsg* pRelay = PC_AllocNetMsg();
    *pRelay->m_pOpcode = *pMsg->m_pOpcode;
    DWORD dwJID = pPC->GetJID();
    pRelay->WriteBytes(&dwFirst, 4);
    pRelay->WriteBytes(&dwJID, 4);
    pRelay->CopyPayloadFrom(pMsg, 1);
    return pRelay;
}

const WORD MSG_REPAIR_REQ           = 0x703E;

const WORD MSG_REPAIR_ALL_REQ       = 0x703F;

const WORD MSG_REPAIR_ACK           = 0xB03E;

const WORD MSG_REPAIR_ALL_ACK       = 0xB03F;

const WORD MSG_DESIGNATE_ACK        = 0xB059;

// The target filters of GObjChar_FindTarget.
const DWORD TARGET_FILTER_REPAIR    = 70;

const DWORD TARGET_FILTER_DESIGNATE = 48;

// The teleport flag of the reference object that lets the NPC designate the return point.
const BYTE TELEPORT_FLAG_DESIGNATE  = 7;

// The log operation of the repair costs.
const BYTE LOG_OP_REPAIR            = 0x50;

// The 0x703F handler of the original is a stub that answers 5 (its code is shared with
// CAIState_HOMING::vf01, 0x53E0F0).
inline WORD RepairAllStub()
{
    return 5;
}

const WORD MSG_FREE_BATTLE_ACK          = 0xB516;

const WORD MSG_FREE_BATTLE_STATE        = 0x3041;

const WORD FREE_BATTLE_ERROR_JOIN       = 0x8006;

const WORD FREE_BATTLE_ERROR_JOB_SUIT   = 0x8007;

const WORD FREE_BATTLE_ERROR_LEAVE      = 0x8008;

const WORD FREE_BATTLE_ERROR_STATE      = 0x800A;

const BYTE FREE_BATTLE_MAX_TEAM         = 5;

// sub_51BA00 (player in eax): the player wears a job suit.
BOOL PC_WearsJobSuit(CGObjPC* pPC)
{
    CGItem* pItem = pPC->m_Inventory.GetItem(INVENTORY_SLOT_JOB_SUIT);
    return pItem && pItem->IsJobSuit();
}

// sub_51BA30 (team in al, player in ecx, current team pushed): the refusal of the request.
void PC_RefuseFreeBattle(BYTE byTeam, CGObjPC* pPC, BYTE byCurrentTeam)
{
    if (byCurrentTeam)
    {
        if (!byTeam)
        {
            GObjPC_SendError(pPC, MSG_FREE_BATTLE_ACK, FREE_BATTLE_ERROR_LEAVE);
            return;
        }
    }
    else if (byTeam)
    {
        GObjPC_SendError(pPC, MSG_FREE_BATTLE_ACK, FREE_BATTLE_ERROR_JOIN);
        return;
    }
    GObjPC_SendError(pPC, MSG_FREE_BATTLE_ACK, FREE_BATTLE_ERROR_STATE);
}

}  // namespace

// sub_51DC70 / sub_51DC30 (TypeID_Is3_3_12_1to3 / TypeID_Is3_3_1_8): GObj.h.
// Provided by GS59: sub_580380 (__stdcall): the use of the item raises the item event of the
// quests of the player; TRUE when a quest took it.
BOOL __stdcall QuestManager_RaiseUseItemEvent(Quest::CQuestManager* pMgr, CGObjPC* pPC,
                                              CGItem* pItem);

namespace
{

// DB_AddFlagEventParticipant (0x6480E0): CFlagWorldManager::AddEventParticipant (FlagWorld.h).
// The cool times of the block +0x1F40 (sub_64C040, sub_64C320): PC_BLOCK_1F40 (CoolTime.h).


const WORD MSG_USE_ITEM_ACK         = 0xB04C;

const WORD MSG_USE_ITEM_REGION      = 0x305C;

// The inventory slots an item may be used from (13 .. 111).
const BYTE USE_ITEM_FIRST_SLOT      = 13;

const BYTE USE_ITEM_SLOT_RANGE      = 0x62;

// The events of the player's event handlers fired around the use (kind 0 before, kind 2 after).
const int  EVENT_USE_ITEM           = 12;

// The query block of slot 145 that refuses the use.
const DWORD QB_USE_ITEM             = 8;

// The log operation of a used cash item.
const BYTE LOG_OP_USE_ITEM          = 0x10;

// RefObjCommon::SpecialFlag1 bits: 2 flag event item, 1 needs an owner.
const DWORD SPECIAL_FLAG_FLAG_EVENT = 2;

const DWORD SPECIAL_FLAG_OWNED      = 1;

const DWORD USE_ITEM_ERR_SLOT       = 0x1806;

const DWORD USE_ITEM_ERR_NO_ITEM    = 0x1809;

const DWORD USE_ITEM_ERR_COUNT      = 0x1814;

const DWORD USE_ITEM_ERR_DELETE     = 0x1811;

const DWORD USE_ITEM_ERR_STATE      = 0x1835;

const DWORD USE_ITEM_ERR_RENT       = 0x183D;

const DWORD USE_ITEM_ERR_CANT_USE   = 0x183E;

const DWORD USE_ITEM_ERR_COOL_TIME  = 0x185B;

const DWORD USE_ITEM_ERR_BLOCKED    = 0x185F;

const DWORD USE_ITEM_ERR_LIFE       = 0x1889;

const DWORD USE_ITEM_ERR_GUILD      = 0x18CB;

const DWORD USE_ITEM_ERR_SIEGE      = 0x18F3;

// The common error tail (loc_511150): the rest of the request is skipped and {2, WORD error}
// answered; a broken stack count or a failed delete disconnects the player.
void SendUseItemError(CGObjPC* pPC, CMsg* pMsg, DWORD dwResult)
{
    pMsg->SkipRemaining();
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_USE_ITEM_ACK);
    BYTE byFlag = 2;
    pAck->WriteBytes(&byFlag, 1);
    pAck->WriteBytes(&dwResult, 2);
    pPC->SendMsgToPeer(pAck);
    WORD wResult = (WORD)dwResult;
    if (wResult == USE_ITEM_ERR_COUNT || wResult == USE_ITEM_ERR_DELETE)
    {
        LogPrintf(0x1000000, "PC::UseItem error occurred!! [error_code: %d]", wResult);
        GObjPC_Disconnect(pPC, 4);
    }
}

// The use event with the player and the item; TRUE when a handler took it (3).
BOOL FireUseItemEvent(CGObjPC* pPC, int nKind, CGItem* pItem)
{
    CGameEventArg arg;
    arg.WriteDWORD((DWORD)pPC);
    arg.WriteDWORD((DWORD)pItem);
    return pPC->m_EventHandlers.Fire(nKind, EVENT_USE_ITEM, &arg) == 3;
}

}  // namespace

BOOL __stdcall GObjChar_HasInteraction(CGObjChar* pChar, BYTE byKind)
{
    if (!byKind)
        BSAssertFail();
    return pChar->m_setInteractionPerGObj.find(byKind) != pChar->m_setInteractionPerGObj.end();
}

void PCQuest_StoreQuestData(PC_QUEST_DATA_HEAD* pQuest)
{
    CInstanceQuest* pRecord = pQuest->pRecord;
    pRecord->SetColumn(&InstanceQuestData::QuestData1, pQuest->nQuestData1);
    pRecord = pQuest->pRecord;
    pRecord->SetColumn(&InstanceQuestData::QuestData2, pQuest->nQuestData2);
}

PFN_PC_MSG_HANDLER g_apfnPCMsgHandler[0x800];

// The index of the last message slot 376 of a player dispatched (word_D6DE18).
WORD g_wLastPCMsgIndex;

C_ASSERT(sizeof(PFN_PC_MSG_HANDLER) == 8);

// The message goes to the suspected user log first (the NULL test does not guard the opcode
// read); opcodes with bit 0x800 go to CGObjChar's dispatch (0x50EF60 is its thunk).
int CGObjPC::DispatchMsg(CMsg* pMsg)
{
    if (pMsg)
        SuspectUserManager_LogMsg(GetSingleton_CSuspectUserManager(), this, pMsg);
    WORD wOpcode = pMsg->GetOpcode();
    WORD wIndex = wOpcode & 0x7FF;
    g_wLastPCMsgIndex = wIndex;
    if ((wOpcode & 0xFFF) != wIndex)
        return CGObjChar::DispatchMsg(pMsg);
    return (this->*g_apfnPCMsgHandler[wIndex])(pMsg);
}

// The message is dropped (asserted unless this is a player in a region).
int CGObjPC::vf422(DWORD dwArg1)
{
    CMsg* pMsg = (CMsg*)dwArg1;
    if (IsPC() != 1)
        BSAssertFail();
    if (!m_pRegionLink)
        BSAssertFail();
    pMsg->SkipRemaining();
    return (int)pMsg;
}

// sub_50EF70 (player in esi): the countdown (+0x202C) is 5 s, 20 s when the player is not safe
// (bSave 0 only: an active state 1 / 2 or a job state other than 4) and 60 s with a trade item.
void GObjPC_Logout(CGObjPC* pPC, BOOL bSave)
{
    pPC->vf426();
    GObjChar_4E0C10(pPC, 4);
    pPC->m_adw2018[5] = 5;
    if (!bSave)
    {
        BYTE* pState = pPC->m_pLifeState;
        if (pState[13])
        {
            BYTE byState = pState[12];
            if (byState == 1 || byState == 2 || pPC->GetJobState() != 4)
                pPC->m_adw2018[5] = 20;
        }
    }
    if (pPC->IHaveTradeItem() == 1)
        pPC->m_adw2018[5] = 60;
    GObjPC_CloseTradeAndStall(pPC);
}

// sub_50EFF0 (player in ecx): the 0x7005 request: refused (0x801) in an active state 1 / 2, with
// a job state other than 4, in a free battle team, in a siege world during a siege or with a
// guild byte +0x44; refused (0x802) while teleporting. The answer echoes the request byte.
void GObjPC_OnLogoutReq(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE* pState = pPC->m_pLifeState;
    if (pState[13])
    {
        BYTE byState = pState[12];
        BOOL bRefused = byState == 1 || byState == 2 || pPC->GetJobState() != 4 ||
                        pPC->m_byFreeBattleTeam;
        if (!bRefused)
        {
            GOBJ_POSITION pos;
            DWORD dwWorld = *(DWORD*)pPC->GetWorldID(&pos);
            if (GetSingleton_CGameWorldMgr()->IsSiegeWorld((WORD)dwWorld) == 1 &&
                GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
            {
                bRefused = TRUE;
            }
            else if (GObjPC_GetGuildByte44(pPC))
            {
                bRefused = TRUE;
            }
        }
        if (bRefused)
        {
            GObjPC_SendError(pPC, MSG_LOGOUT_ACK, LOGOUT_ERR_STATE);
            pMsg->SkipRemaining();
            return;
        }
    }
    if (pPC->GetTeleportState())
    {
        GObjPC_SendError(pPC, MSG_LOGOUT_ACK, LOGOUT_ERR_TELEPORT);
        pMsg->SkipRemaining();
        return;
    }
    GObjPC_Logout(pPC, TRUE);
    BYTE byMode = pMsg->ReadForwardOnly<BYTE>();
    CMsg* pAns = pPC->AllocMsgForPeer(MSG_LOGOUT_ACK);
    BYTE byCountdown = (BYTE)pPC->m_adw2018[5];
    BYTE byResult = 1;
    pAns->WriteBytes(&byResult, 1);
    pAns->WriteBytes(&byCountdown, 1);
    pAns->WriteBytes(&byMode, 1);
    pPC->SendMsgToPeer(pAns);
}

PFN_PC_STORAGE_OP g_apfnPCStorageOp[0x36];

C_ASSERT(sizeof(PFN_PC_STORAGE_OP) == 8);

// The equipment moves of the update and its sub-updates are collected (the update first for an
// operation 0 into / out of an equipment slot or an operation 7 out of one, the sub-updates
// first for 0x23 / 0x24; other operations do nothing). The items taken off leave the parameter
// keeper and lose their plus / set abilities; the items put on are attached. Any change applies
// the passive skills again and sends the character stats (slot 334). IDA named it after its log
// string; it is not a CGItemEquip method.
void GObjPC_ApplyEquipChanges(STORAGE_UPDATE* pUpdate, CGObjPC* pPC, WORD* pwResult)
{
    std::vector<CGItem*> vecEquipped;
    std::vector<CGItem*> vecUnequipped;
    BYTE byOperation = pUpdate->m_byOperation;
    if ((byOperation == 0 && (pUpdate->m_bySrcSlot < STORAGE_FIRST_INV_SLOT
                              || pUpdate->m_bySlot < STORAGE_FIRST_INV_SLOT))
        || (byOperation == 7 && pUpdate->m_bySrcSlot < STORAGE_FIRST_INV_SLOT))
    {
        GObjPC_OnEquipMoved(pPC, pUpdate, &vecEquipped, &vecUnequipped);
        for (size_t i = 0; i < pUpdate->m_vecSub.size(); ++i)
            GObjPC_OnEquipMoved(pPC, &pUpdate->m_vecSub.at(i), &vecEquipped, &vecUnequipped);
    }
    else
    {
        if (byOperation != 0x23 && byOperation != 0x24)
            return;
        for (size_t i = 0; i < pUpdate->m_vecSub.size(); ++i)
            GObjPC_OnEquipMoved(pPC, &pUpdate->m_vecSub.at(i), &vecEquipped, &vecUnequipped);
        GObjPC_OnEquipMoved(pPC, pUpdate, &vecEquipped, &vecUnequipped);
    }

    for (size_t i = 0; i < vecUnequipped.size(); ++i)
    {
        CGItem* pItem = vecUnequipped[i];
        RemoveParamKeeperItemEntry_2(pItem, pPC, 0);
        if (pItem->IsDevilSpirit() == 1)
        {
            // The DWORD 2 is compared as a WORD.
            DWORD dwResult = 2;
            GItemEquip_DetachOptLevelBonus((CGItemEquip*)pItem, (WORD*)&dwResult);
            if (*(WORD*)&dwResult != 1)
                LogPrintf(0x2000000,
                          "CGItemEquip::DetachAbilityByItemOptLevel() - What the hell? -_-;");
        }
        // A set item taken off while nothing is put on loses its set ability first.
        if (pItem->IsSetItem() == 1 && vecEquipped.empty())
        {
            *pwResult = GItemEquip_ApplyItemAbility((CGItemEquip*)pItem, pPC, 2, 0);
            if (*pwResult != 1)
                return;
        }
        *pwResult = GItemEquip_ApplyItemAbility((CGItemEquip*)pItem, pPC, 3, 2);
        if (*pwResult != 1)
            return;
    }

    for (size_t i = 0; i < vecEquipped.size(); ++i)
        GItem_4E3760(vecEquipped[i], pPC);
    if (!vecEquipped.empty() || !vecUnequipped.empty())
    {
        pPC->m_SkillBlock.ReapplyItemBuffs();
        pPC->SendCharStats();
    }
}

// The storage updater job of the update: AQ_SlotUpdater for parameter 0 == 1, the package item
// updater for the operations 8, 0x13, 0x18 and 0x2B, AQ_StorageUpdater otherwise. 1 when it is
// posted, 0x1811 otherwise (an update without a player asserts).
WORD StorageUpdate_Post(STORAGE_UPDATE* pUpdate)
{
    if (!pUpdate->m_pPC)
    {
        BSAssertFail();
        return STORAGE_ERR_POST_FAILED;
    }
    if (pUpdate->m_adwParam[0] == 1)
        return PostUpdaterJob(AQ_SlotUpdater::Alloc(), pUpdate);
    BYTE byOperation = pUpdate->m_byOperation;
    if (byOperation == 8 || byOperation == 0x13 || byOperation == 0x2B || byOperation == 0x18)
        return PostUpdaterJob(AQ_StorageUpdaterForPacakageItem::Alloc(), pUpdate);
    return PostUpdaterJob(AQ_StorageUpdater::Alloc(), pUpdate);
}

// dwArg1: the storage request (CMsg*). The player stops, the update is read and checked, the
// handler of the operation runs and the result is answered with 0xB034. A post failure (0x1811)
// disconnects the player, a broken equipment / avatar set too (without an answer).
void CGObjPC::StorageOperation(DWORD dwArg1)
{
    CMsg* pMsg = (CMsg*)dwArg1;
    StopMove(GetMoveAngle(), 1);
    STORAGE_UPDATE update;
    Msg_ReadStorageUpdate(pMsg, &update);

    WORD wResult = 0;
    BYTE byOperation = update.m_byOperation;
    if ((GetMotionState() == 15 || m_SkillBlock.m_pStoneBuff) && byOperation == 0
        && (update.m_bySrcSlot < STORAGE_FIRST_INV_SLOT
            || update.m_bySlot < STORAGE_FIRST_INV_SLOT))
    {
        wResult = STORAGE_ERR_BUSY;
    }
    else if (GetLifeState() == 2 && byOperation != 0x18 && byOperation != 0x17)
    {
        wResult = STORAGE_ERR_DEAD;
    }
    else if (byOperation == 0x0E || byOperation == 0x0F || byOperation == 0x15
             || byOperation == 0x16 || byOperation == 0x22)
    {
        wResult = STORAGE_ERR_POST_FAILED;
    }
    else if (byOperation == 0x17)
    {
        // Only an operation 0x17 the server made itself (no session) passes, and it skips the
        // range check.
        if (pMsg->m_dwSessionID)
            wResult = STORAGE_ERR_POST_FAILED;
    }
    else
    {
        if (byOperation == 0 && IsCasting())
        {
            if (update.m_bySlot == 7)
            {
                CGItem* pItem = GetInventoryItem(update.m_bySrcSlot);
                if (pItem && pItem->IsShield())
                    wResult = STORAGE_ERR_BUSY;
            }
            else if (update.m_bySlot == 6)
            {
                wResult = STORAGE_ERR_BUSY;
            }
        }
        if (!wResult && update.m_byOperation >= STORAGE_OP_COUNT)
            wResult = STORAGE_ERR_INVALID_OP;
    }

    if (!wResult)
    {
        byOperation = update.m_byOperation;
        BYTE byState = m_pLifeState[6];
        if (byState == 4)
            wResult = STORAGE_ERR_BUSY;
        else if ((byState == 2 || byState == 7) && byOperation != 4 && byOperation != 5
                 && byOperation != 13)
            wResult = STORAGE_ERR_BUSY;
    }

    if (!wResult && update.m_byOperation == 0 && update.m_bySlot == 8)
    {
        CGItem* pItem = GetInventoryItem(update.m_bySrcSlot);
        if (pItem)
        {
            GOBJ_POSITION pos;
            GOBJ_POSITION* pPos = GetWorldID(&pos);
            CGameWorld* pWorld = GetSingleton_CGameWorldMgr()->FindWorld(pPos->wGameWorldID);
            if (pWorld && !pWorld->CheckEquipItem(pItem))
                wResult = STORAGE_ERR_DENIED;
        }
    }

    if (!wResult)
    {
        if (m_pLifeState[0x13])
        {
            GObjChar_4E0C60(this, 0);
            wResult = STORAGE_ERR_DENIED;
        }
        else
        {
            update.m_pPC = this;
            update.m_pPC2 = this;
            wResult = (this->*g_apfnPCStorageOp[update.m_byOperation])(&update);
            if (!GStorage_CheckEquipsetIntegrity(&m_Inventory)
                || !GStorage_CheckAvatarsetIntegrity(&m_AvatarInventory))
            {
                GObjPC_Disconnect(this, 4);
                return;
            }
            if (wResult == STORAGE_RESULT_SILENT)
                return;
            if (wResult == 1)
            {
                switch (update.m_byOperation)
                {
                case 4:
                case 5:
                case 10:
                case 13:
                    {
                        CMsg* pAck = AllocMsgForPeer(MSG_STORAGE_ACK);
                        BYTE byOk = 1;
                        pAck->WriteBytes(&byOk, 1);
                        Msg_WriteStorageUpdate(pAck, &update, 1);
                        SendMsgToPeer(pAck);
                    }
                    return;
                case 26:
                case 27:
                    return;
                default:
                    break;
                }

                GObjPC_ApplyEquipChanges(&update, this, &wResult);
                if (wResult != 1)
                    goto Error;
                wResult = StorageUpdate_Post(&update);
                if (wResult == 1)
                    return;
                // The gold moved between the chest and the inventory goes back.
                byOperation = update.m_byOperation;
                if (byOperation == 0x0B || byOperation == 0x0C)
                {
                    if (update.m_pPC != this)
                        BSAssertFail();
                    __int64 nAmount = update.m_List.anValue[0];
                    m_nChestGold += update.m_byOperation == 0x0C ? -nAmount : nAmount;
                    OffsetGold(update.m_byOperation == 0x0C ? nAmount : -nAmount, 0, 1, 0);
                }
                else if (byOperation == 0x21 || byOperation == 0x20)
                {
                    if (update.m_pPC != this)
                        BSAssertFail();
                    __int64 nAmount = update.m_List.anValue[0];
                    // BUG(GS-877): the guild chest gold goes back into the chest gold (+0x1CA8),
                    // not into the guild chest gold (+0x2000).
                    m_nChestGold += update.m_byOperation == 0x20 ? -nAmount : nAmount;
                    OffsetGold(update.m_byOperation == 0x20 ? nAmount : -nAmount, 0, 1, 0);
                }
            }
        }
    }

Error:
    pMsg->SkipRemaining();
    GObjPC_SendError(this, MSG_STORAGE_ACK, wResult);
    if (wResult == STORAGE_ERR_POST_FAILED)
    {
        LogPrintf(0x1000000,
                  "PC::StorageOperation posting AsyncQuery failed. will be disconnected!!! "
                  "[op: %d][MsgProcState: %d]",
                  update.m_byOperation, m_pLifeState[4]);
        GObjPC_Disconnect(this, 4);
    }
}

// The ID of a player is read; the first target of that player is selected for this one. A
// player in a state other than 0 (state 1 with a trade excepted) and the caster of the abnormal
// state 9 are refused. A target that is neither a character nor a structure gets {1, ID, 2, 1}.
void GObjPC_OnSelectTargetOfReq(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byState = pPC->m_pLifeState[6];
    if (byState && (byState != 1 || !pPC->m_dwTradeID))
    {
        SendSelectError(pPC, pMsg);
        return;
    }
    DWORD dwID;
    *pMsg >> dwID;
    if (pPC->m_AbnormalStatus.m_dwMask & (1 << SELECT_BLOCKING_STATUS))
    {
        Skill::sAbnormalStatus status(pPC->m_AbnormalStatus.m_aStatus[SELECT_BLOCKING_STATUS]);
        CGObjChar* pCaster = Game_FindObjectByID(status.dwCasterID);
        if (pCaster == Game_FindObjectByID(dwID))
        {
            SendSelectError(pPC, pMsg);
            return;
        }
    }
    CGObjChar* pOther = Game_FindObjectByID(dwID);
    if (!pOther || !pOther->IsPC() || !GObjChar_GetFirstTarget((CGObjPC*)pOther))
    {
        SendSelectError(pPC, pMsg);
        return;
    }
    DWORD dwTargetID = GObjChar_GetFirstTarget((CGObjPC*)pOther)->m_dwGameID;
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_SELECT_ACK);
    CGObjChar* pTarget = NULL;
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, &pTarget, 0);
    BYTE byResult;
    if (wResult == 1)
    {
        byResult = 1;
        pAck->WriteBytes(&byResult, 1);
        pAck->WriteBytes(&dwTargetID, 4);
        if (pTarget->IsChar() == 1 || pTarget->IsStruct())
        {
            pPC->m_RelationMgr.DetachFirst(0);
            if (pTarget != pPC)
            {
                pTarget->WriteAvailableInteractions((DWORD)pPC, pAck);
                if (pTarget->IsChar() && !pTarget->IsPet())
                {
                    // The index 0 is what the IsPet test leaves in eax.
                    pPC->m_RelationMgr.GetRelation(0)->Observe(pTarget, 2, 0x140);
                }
            }
            pPC->SendMsgToPeer(pAck);
            return;
        }
    }
    byResult = 2;
    pAck->WriteBytes(&byResult, 1);
    pAck->WriteBytes(&wResult, 2);
    pPC->SendMsgToPeer(pAck);
}

// The ID of an object is read; the world controller of the player selects it (an unknown ID
// answers 0xB045 error 3, a missing controller asserts).
void GObjPC_OnWorldSelectReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwID;
    *pMsg >> dwID;
    CGObjChar* pObj = Game_FindObjectByID(dwID);
    if (!pObj)
    {
        SendSelectError(pPC, pMsg);
        return;
    }
    void* pController = pPC->m_WorldContext.m_pController;
    if (!pController)
    {
        BSAssertFail();
        return;
    }
    WorldContextController_Slot13(pController, pPC, pObj);
}

// The resurrection option of a dead player (1: to town, 2: at the place of death up to level 10).
// An empty request disconnects; a handler of event 29 may take the request. During a siege a
// player in a siege world with the DWORD +0x1CD4 above 165 is ignored; the byte +0x1CB4 == 2
// resurrects at once.
void GObjPC_OnResurrectReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (pMsg->GetUnreadSize() == 0)
    {
        GObjPC_Disconnect(pPC, 4);
        return;
    }
    BYTE byOption = 0;
    *pMsg >> byOption;
    if (!pPC->m_EventHandlers.IsEventBlocked(EVENT_KIND_PC, EVENT_RESURRECT))
    {
        CGameEventArg arg;
        arg.WriteDWORD((DWORD)pPC);
        if (pPC->m_EventHandlers.Fire(EVENT_KIND_PC, EVENT_RESURRECT, &arg) == 3)
        {
            pMsg->SkipRemaining();
            return;
        }
    }
    if (pPC->GetLifeState() != 2)
        return;
    if (GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
    {
        CGameWorldMgr* pMgr = GetSingleton_CGameWorldMgr();
        GOBJ_POSITION pos;
        WORD wWorldID = pPC->GetWorldID(&pos)->wGameWorldID;
        if (pMgr->IsSiegeWorld(wWorldID) && (int)pPC->m_dw1CD4 > 165)
            return;
    }
    if (*(BYTE*)&pPC->m_dw1CB4 == 2)
    {
        ResurrectWithRecovery(pPC);
        return;
    }
    if (byOption == 2)
    {
        if (pPC->GetMaxLevel() <= RESURRECT_MAX_LEVEL)
            ResurrectWithRecovery(pPC);
    }
    else if (byOption == 1)
    {
        GObjChar_ReturnToTown(pPC, 0);
        GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 21, 2, 0);
    }
}

// The ID of an NPC and the interaction kind are read. Kind 1 opens the item mall shop of the
// NPC (and checks the trijob for the two job changers), kind 35 starts the open market search (sub_51B580). The
// answer is {1, kind} (kind 10 is sent as 2; kind 12 adds a byte of the main process); then
// the talk state: 5 for kinds 2 and 10, 6 for the others (12 only with quotations; 35 none).
void GObjPC_OnNPCTalkReq(CGObjPC* pPC, CMsg* pMsg)
{
    void* pBuff = GObjPC_GetBuffC1C(pPC);
    if (pBuff)
        Buff_End(pBuff, 0);
    if (pPC->IsMoving() == 1)
        pPC->StopMove(pPC->GetMoveAngle(), 1);
    if (pPC->m_pLifeState[6] || pPC->IsCasting())
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_NPC_TALK_ACK, NPC_TALK_ERR_BUSY);
        return;
    }

    CGObjChar* pNPC = NULL;
    DWORD dwTargetID;
    *pMsg >> dwTargetID;
    BYTE byKind;
    *pMsg >> byKind;
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, &pNPC, TARGET_FILTER_NPC);
    if (wResult == 1)
    {
        if (!pNPC->IsNPCNPC())
            wResult = NPC_TALK_ERR_TARGET;
        else if (!GObjChar_HasInteraction(pNPC, byKind))
            wResult = NPC_TALK_ERR_NO_INTERACT;
        else if (byKind == 1)
        {
            void* pShop = Silkmall_FindShopByNPC(GetSingleton_CSilkmall(), pNPC->GetRefObjID());
            if (pShop)
                SilkmallShop_SendTo(pShop, pPC);
            else
                wResult = NPC_TALK_ERR_TARGET;
            // The merchant changer refuses no job (0) and job 2, the thief agent changer every
            // job but 2.
            BOOL bChanger = FALSE;
            BOOL bRefused = FALSE;
            if (Util_StrCompareLocale(pNPC->GetCodeName(), "NPC_SD_MERCHANT_CHANGER") == 0)
            {
                bChanger = TRUE;
                if (GObjPC_GetTrijobBlock(pPC))
                {
                    BYTE byType = TrijobBlock_GetType(GObjPC_GetTrijobBlock(pPC));
                    bRefused = byType == 0 || byType == 2;
                }
            }
            else if (Util_StrCompareLocale(pNPC->GetCodeName(), "NPC_SD_THIEF_AGENT_CHANGER")
                     == 0)
            {
                bChanger = TRUE;
                if (GObjPC_GetTrijobBlock(pPC))
                {
                    BYTE byType = TrijobBlock_GetType(GObjPC_GetTrijobBlock(pPC));
                    bRefused = byType <= 1 || byType == 3;
                }
            }
            if (bChanger && !GObjPC_GetTrijobBlock(pPC))
            {
                BSAssertFail();
                wResult = NPC_TALK_ERR_TARGET;
            }
            else if (bRefused)
            {
                wResult = NPC_TALK_ERR_TRIJOB;
            }
        }
        else if (byKind == 35)
        {
            wResult = GObjPC_StartOpenMarketSearch(pPC);
        }
    }
    if (wResult != 1)
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_NPC_TALK_ACK, wResult);
        return;
    }

    BYTE byAnswerKind = byKind;
    if (byKind == 10)
        byAnswerKind = 2;
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_NPC_TALK_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pAck->WriteBytes(&byAnswerKind, 1);
    if (byKind == 12)
        pAck->WriteBytes((BYTE*)GetSingleton_CMainProcess() + 0x42405, 1);
    pPC->SendMsgToPeer(pAck);
    if (byKind == 12)
        RenewTradeTimedJob(pPC);

    switch (byKind)
    {
    case 2:
        pPC->m_pLifeState[6] = PC_STATE_TALK;
        if (pNPC->IsFirstTalkMenuEnable())
            pPC->ShowFirstTalkMenu();
        else
            pNPC->RaiseEvent2(1, 0, pPC);
        break;
    case 10:
        pPC->m_pLifeState[6] = PC_STATE_TALK;
        pNPC->RaiseEvent2(18, 0, pPC);
        break;
    case 12:
        if (!static_cast<CGObjNPCNPC*>(pNPC)->m_mapQuotation.empty())
        {
            static_cast<CGObjNPCNPC*>(pNPC)->SendQuotation(pPC, NULL);
            pPC->m_pLifeState[6] = PC_STATE_MENU;
        }
        break;
    case 35:
        break;
    default:
        pPC->m_pLifeState[6] = PC_STATE_MENU;
        break;
    }
}

// The close request: the NPC of a talk (state 5) gets event 1 (slot 81, or slot 83 with the
// DWORD +0x2028 when it is set); the menu ends in every case.
void GObjPC_OnCloseNPCReq(CGObjPC* pPC, CMsg* pMsg)
{
    pMsg->SkipRemaining();
    CGObj* pNPC = GObjChar_GetFirstTarget(pPC);
    if (pNPC && pPC->m_pLifeState[6] == PC_STATE_TALK)
    {
        DWORD dwEvent = pPC->m_adw2018[4];
        if (dwEvent)
            pNPC->RaiseEventSingle(dwEvent, 1, (DWORD)pPC);
        else
            pNPC->RaiseEvent2(1, 1, pPC);
    }
    GObjPC_TerminateMenu(pPC);
}

// Every player observing the character that is alive (life state other than 3) gets the menu
// end 0xB04B {1}; then every observer leaves the publisher (argument 2).
void GObjChar_EndObserverMenus(CGObjChar* pChar)
{
    CPublisher& publisher = pChar->m_RelationMgr.m_Publisher;
    for (CPublisher::ObserverSet::iterator it = publisher.m_setObservers.begin();
         it != publisher.m_setObservers.end(); ++it)
    {
        CGObjChar* pObserver = (*it)->m_pOwner;
        if (pObserver && pObserver->IsPC() && pObserver->GetLifeState() != 3)
            SendMenuEnd(pObserver);
    }
    publisher.DetachAll(2);
}

// The menu of a player ends: a talk or menu (states 5 / 6) ends with the NPC (a trader cart
// registers the trader and renews the timed job of kind 7; another NPC gets event 10), the state
// goes to 0 and the first relation leaves; a pending talk flag (+0x1CA0) in state 0 only clears.
// Both answer {1}; any other state answers error 0x1C0D. The talk menu is cleared at the end.
void GObjPC_TerminateMenu(CGObjPC* pPC)
{
    BYTE byState = pPC->m_pLifeState[6];
    if (byState == PC_STATE_MENU || byState == PC_STATE_TALK)
    {
        CGObj* pNPC = GObjChar_GetFirstTarget(pPC);
        if (pNPC)
        {
            TrijobBlock_OnTalkEnd(GObjPC_GetTrijobBlock(pPC), pNPC);
            if (pNPC->IsNPCNPC() && !((CGObjNPCNPC*)pNPC)->m_mapQuotation.empty()
                && pPC->IHaveTradeItem())
            {
                GetSingleton_CGame();
                Game_OnTraderCart(pPC->m_dwGameID);
                char szDesc[0x100];
                sprintf_s(szDesc, 0x100, "Trader Registered, TradeRisk: %d",
                          GObjPC_GetTrijobValue(pPC));
                GetSingleton_CLogBuilder()->LogChar(szDesc, pPC, 98, 0, 0);
                RenewTradeTimedJob(pPC);
            }
            else if (pNPC->IsNPCNPC())
            {
                pNPC->RaiseEvent2(10, 0, pPC);
            }
        }
        BYTE* pState = pPC->m_pLifeState;
        if (pState[6] == PC_STATE_TALK)
            pPC->m_bTalking = 0;
        pState[6] = 0;
        pPC->m_RelationMgr.DetachFirst(0);
        SendMenuEnd(pPC);
    }
    else if (byState == 0 && pPC->m_bTalking)
    {
        pPC->m_bTalking = 0;
        SendMenuEnd(pPC);
    }
    else
    {
        GObjPC_SendError(pPC, MSG_NPC_MENU_END, NPC_MENU_ERR_NOT_TALKING);
    }
    GObjPC_ClearTalkMenu(pPC);
}

// The slot byte and the TypeID WORD of the item are read; the item is used through its slot 306
// (DoJob) while it is locked. The answer is {1, slot, count left, TypeID}; 0x305C {player ID,
// RefObjID} goes to the region and the cool time of the item starts. A handler that takes one of
// the use events answers the error with the result so far (1 for the first event).
void GObjPC_OnUseItemReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (pPC->m_SkillBlock.m_pStoneBuff)
    {
        GObjPC_SendError(pPC, MSG_USE_ITEM_ACK, (WORD)USE_ITEM_ERR_CANT_USE);
        return;
    }
    // The request of an older client is logged; the player is disconnected and the item is
    // still used.
    if (!(*pMsg->m_pSize & 0x8000))
    {
        GObjPC_Disconnect(pPC, 4);
        LogPrintf(0x2000000, "Not Encoded Item Request (%s)", pPC->GetCharName());
    }
    if (pPC->QB_IsBlocked(QB_USE_ITEM))
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_USE_ITEM_ACK, (WORD)USE_ITEM_ERR_BLOCKED);
        return;
    }
    BYTE* pLifeState = pPC->m_pLifeState;
    if (pLifeState[6] != 0 && pLifeState[6] != 1)
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_USE_ITEM_ACK, (WORD)USE_ITEM_ERR_STATE);
        return;
    }
    if (pLifeState[4] == 1)
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_USE_ITEM_ACK, 2);
        return;
    }

    int nCount = 0;
    WORD wTypeID = 0;
    DWORD dwSourceID = pPC->m_dwGameID;
    BYTE bySlot;
    *pMsg >> bySlot;
    *pMsg >> wTypeID;
    DWORD dwResult = 1;
    if ((BYTE)(bySlot - USE_ITEM_FIRST_SLOT) > USE_ITEM_SLOT_RANGE)
    {
        SendUseItemError(pPC, pMsg, USE_ITEM_ERR_SLOT);
        return;
    }
    CGItem* pItem = pPC->m_Inventory.GetItem(bySlot);
    if (!pItem)
    {
        SendUseItemError(pPC, pMsg, USE_ITEM_ERR_NO_ITEM);
        return;
    }
    if (GItem_GetRentState(pItem) != 1)
    {
        SendUseItemError(pPC, pMsg, USE_ITEM_ERR_RENT);
        return;
    }
    if (!pPC->m_EventHandlers.IsEventBlocked(0, EVENT_USE_ITEM) &&
        FireUseItemEvent(pPC, 0, pItem))
    {
        SendUseItemError(pPC, pMsg, dwResult);
        return;
    }

    WORD wTID;
    BOOL bJobItem = TypeID_Is3_3_13(GObj_GetTID(pItem, &wTID)) &&
                    (*GObj_GetTID(pItem, &wTID) & 0xF800) == 0x3000;
    if (pPC->GetLifeState() != 1 && (pPC->GetLifeState() != 2 || !bJobItem))
    {
        pMsg->SkipRemaining();
        SendUseItemError(pPC, pMsg, USE_ITEM_ERR_LIFE);
        return;
    }
    if (!pItem->CanUse())
    {
        SendUseItemError(pPC, pMsg, USE_ITEM_ERR_CANT_USE);
        return;
    }
    if (*GObj_GetTID(pItem, &wTID) != wTypeID)
    {
        SendUseItemError(pPC, pMsg, 3);
        return;
    }
    if (!GItem_HasID64(pItem))
    {
        SendUseItemError(pPC, pMsg, 3);
        return;
    }
    if (pItem->IsExpendables() == 1 && pItem->GetStockCount() <= 0)
    {
        BSAssertFail();
        pItem->SetStockCount(1);
        SendUseItemError(pPC, pMsg, USE_ITEM_ERR_COUNT);
        return;
    }
    const RefObjItem* pRef = static_cast<const RefObjItem*>(GItem_GetRecord(pItem)->m_pRefObj);
    if ((DWORD)pRef->CoolTime > 0 &&
        !pPC->m_Block1F40.IsCoolTimeOver(pRef->CoolTimeID, pItem->GetRefObjID()))
    {
        SendUseItemError(pPC, pMsg, USE_ITEM_ERR_COOL_TIME);
        return;
    }
    if ((WORD)dwResult == 1 && (pItem->IsQuest_n_EventItem() || pItem->IsTypeID_3_3_15()))
    {
        pPC->StopMove(pPC->GetMoveAngle(), 1);
        GOBJ_POSITION pos;
        DWORD dwWorld = *(const DWORD*)pPC->GetWorldID(&pos);
        if (GetSingleton_CGameWorldMgr()->IsSiegeWorld((WORD)dwWorld))
        {
            SendUseItemError(pPC, pMsg, USE_ITEM_ERR_SIEGE);
            return;
        }
        if (pRef->SpecialFlag1 & SPECIAL_FLAG_FLAG_EVENT)
        {
            if (!pItem->m_pOwner)
            {
                BSAssertFail();
                SendUseItemError(pPC, pMsg, dwResult);
                return;
            }
            if (!GetSingleton_CFlagWorldManager()->AddEventParticipant(pPC))
            {
                SendUseItemError(pPC, pMsg, 2);
                return;
            }
        }
        else if (!QuestManager_RaiseUseItemEvent(GetSingleton_CQuestManager(), pPC, pItem))
        {
            SendUseItemError(pPC, pMsg, 2);
            return;
        }
    }
    if (!GItem_CheckReqLevel(pItem, pPC, (WORD*)&dwResult))
    {
        SendUseItemError(pPC, pMsg, dwResult);
        return;
    }
    if (pRef->GP > 0)
    {
        CGuildCommon* pGuild = (CGuildCommon*)pPC->m_pGuildMember;
        if (!pGuild || !pGuild->IsMemberMaster((DWORD)pPC->GetID64()))
        {
            SendUseItemError(pPC, pMsg, USE_ITEM_ERR_GUILD);
            return;
        }
    }
    if ((pRef->SpecialFlag1 & SPECIAL_FLAG_OWNED) && !pItem->m_pOwner)
    {
        BSAssertFail();
        SendUseItemError(pPC, pMsg, dwResult);
        return;
    }

    DWORD dwRefObjID = pItem->GetRefObjID();
    __int64 nSerial = pItem->GetSerial();
    DWORD dwTID = *GObj_GetTID(pItem, &wTID);
    wTypeID = (WORD)dwTID;
    pItem->SetItemLock(1);
    dwResult = pItem->DoJob(&nCount, pMsg, (DWORD)&dwSourceID);
    pItem->SetItemLock(0);
    if (!pPC->m_EventHandlers.IsEventBlocked(2, EVENT_USE_ITEM) &&
        FireUseItemEvent(pPC, 2, pItem))
    {
        SendUseItemError(pPC, pMsg, dwResult);
        return;
    }
    if ((WORD)dwResult == 1 &&
        (TypeID_IsCashItem(&wTypeID) || TypeID_Is3_3_12_1to3(&wTypeID) ||
         TypeID_Is3_3_1_8(&wTypeID)) &&
        !TypeID_Is3_3_1_1(&wTypeID) && !TypeID_Is3_3_1_2(&wTypeID))
    {
        GetSingleton_CLogBuilder()->LogItem(pPC, NULL, LOG_OP_USE_ITEM, bySlot, 0xFF, nCount,
                                            dwRefObjID, NULL, NULL, 0);
    }
    if (nCount)
    {
        if ((WORD)dwResult != 1)
        {
            SendUseItemError(pPC, pMsg, dwResult);
            return;
        }
        pItem->SetStockCount(nCount);
    }
    // The last item of the stack is deleted whatever slot 306 answered.
    else if (!pPC->DelItem_EXT(0, bySlot, (DWORD)-1, (DWORD)&dwResult, 2, 0))
    {
        SendUseItemError(pPC, pMsg, USE_ITEM_ERR_DELETE);
        return;
    }
    if ((WORD)dwResult != 1)
    {
        SendUseItemError(pPC, pMsg, dwResult);
        return;
    }

    CMsg* pAck = pPC->AllocMsgForPeer(MSG_USE_ITEM_ACK);
    DWORD dwCount = (WORD)nCount;
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pAck->WriteBytes(&bySlot, 1);
    pAck->WriteBytes(&dwCount, 2);
    pAck->WriteBytes(&dwTID, 2);
    pPC->SendMsgToPeer(pAck);
    CMsg* pRegion = GameMsg_Alloc(MSG_USE_ITEM_REGION);
    pRegion->WriteBytes(&dwSourceID, 4);
    pRegion->WriteBytes(&dwRefObjID, 4);
    GObj_SendToRegion(pPC, pRegion);
    if ((DWORD)pRef->CoolTime > 0)
        pPC->m_Block1F40.StartItemCoolTime(dwRefObjID, pRef->CoolTimeID, pRef->CoolTime, nSerial);
}

// The points come from RemainStatPoint (0 when there are none or too few; negative arguments
// assert); each stat is written to the record and to the parameter keeper, then the character
// stats are sent (slot 334). 1 on success.
int GObjPC_InvestStatPoints(int nStr, CGObjPC* pPC, int nInt)
{
    if (nStr < 0 || nInt < 0)
        BSAssertFail();
    short sPoints = PCRecord(pPC)->RemainStatPoint;
    if (!sPoints || sPoints < nStr + nInt)
        return 0;
    if (nStr)
    {
        sPoints = (short)(sPoints - nStr);
        if (sPoints < 0)
            BSAssertFail();
        PCRecord(pPC)->SetColumn(&InstancePCData::RemainStatPoint, sPoints);
        PCRecord(pPC)->SetColumn(&InstancePCData::Strength,
                                 (short)(nStr + PCRecord(pPC)->Strength));
        ParamKeeper_SetEntry(PARAM_STRENGTH, &pPC->m_Param, 0, NULL,
                             (float)(WORD)PCRecord(pPC)->Strength);
    }
    if (nInt)
    {
        sPoints = (short)(sPoints - nInt);
        if (sPoints < 0)
            BSAssertFail();
        PCRecord(pPC)->SetColumn(&InstancePCData::RemainStatPoint, sPoints);
        PCRecord(pPC)->SetColumn(&InstancePCData::Intellect,
                                 (short)(nInt + PCRecord(pPC)->Intellect));
        ParamKeeper_SetEntry(PARAM_INTELLECT, &pPC->m_Param, 0, NULL,
                             (float)(WORD)PCRecord(pPC)->Intellect);
    }
    pPC->SendCharStats();
    return 1;
}

void GObjPC_OnStrPointReq(CGObjPC* pPC, CMsg* /*pMsg*/)
{
    InvestOnePoint(pPC, MSG_STR_POINT_ACK, 1, 0, 24);
}

void GObjPC_OnIntPointReq(CGObjPC* pPC, CMsg* /*pMsg*/)
{
    InvestOnePoint(pPC, MSG_INT_POINT_ACK, 0, 1, 25);
}

void GObjPC_OnGachaReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pTarget = NULL;
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, &pTarget, TARGET_FILTER_NPC);
    if (wResult != 1)
    {
        GObjPC_SendError(pPC, MSG_GACHA_ACK, wResult);
        return;
    }
    wResult = static_cast<CGObjNPCNPC*>(pTarget)->OnGachaRequest(pPC, pMsg);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_GACHA_ACK, wResult);
}

void GObjPC_OnInteraction18Req(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pTarget = NULL;
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, &pTarget, TARGET_FILTER_NPC);
    if (wResult != 1)
    {
        GObjPC_SendError(pPC, MSG_INTERACTION18_ACK, wResult);
        return;
    }
    wResult = static_cast<CGObjNPCNPC*>(pTarget)->OnInteraction18Request(pPC);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_INTERACTION18_ACK, wResult);
}

// Byte 1 mounts the COS of the ID (refused with 5 in motion state, 11 in an active state), byte 0
// dismounts (refused with 5 unless the state byte 14 is 1); anything else answers 2.
void GObjPC_OnMountReq(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byMount = pMsg->ReadForwardOnly<BYTE>();
    DWORD dwGameID = pMsg->ReadForwardOnly<DWORD>();
    WORD wResult = 2;
    if (byMount == 1)
    {
        if (pPC->GetMotionState())
        {
            GObjPC_SendError(pPC, MSG_MOUNT_ACK, 5);
            return;
        }
        if (pPC->m_pLifeState[13])
        {
            GObjPC_SendError(pPC, MSG_MOUNT_ACK, 11);
            return;
        }
        if (GObjPC_MountCOS(&wResult, dwGameID, pPC))
            return;
    }
    else if (!byMount)
    {
        if (pPC->m_pLifeState[14] != 1)
        {
            GObjPC_SendError(pPC, MSG_MOUNT_ACK, 5);
            return;
        }
        if (GObjPC_DismountCOS(&wResult, pPC))
            return;
    }
    GObjPC_SendError(pPC, MSG_MOUNT_ACK, wResult);
}

WORD GObjPC_OnCOSCommandReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwGameID = pMsg->ReadForwardOnly<DWORD>();
    return pPC->m_COSManager.OnCOSCommand(dwGameID, pMsg);
}

BOOL GObjPC_AddPetData(CGObjPC* pPC, CharData* pData)
{
    return pPC->m_COSManager.AddPetData(pData);
}

// The reason block goes to the unused fourth argument of ReleaseCOSByID; a failure disconnects
// the player (4).
void PC_ReleaseCOS(DWORD* pdwReason, BYTE byFlag, DWORD dwArg, CGObjPC* pPC, DWORD dwCOSGameID)
{
    if (!pPC->m_COSManager.ReleaseCOSByID(dwCOSGameID, dwArg, byFlag, (DWORD)pdwReason))
    {
        LogPrintf(0x1000000, "PC::RelaseCOS() Failed!!!");
        GObjPC_Disconnect(pPC, 4);
    }
}

// The two DWORDs of the request are read; the service of kind 5 with the values
// (SERVICE_KIND_USE, the second DWORD) handles the message when it has a count left (0x18C6
// without one) and is used once; the answer is {1, both DWORDs}, an error 2 without a service.
void GObjPC_OnServiceUseReq(CGObjPC* pPC, CMsg* pMsg)
{
    WORD wResult = 2;
    DWORD dwArg1 = pMsg->ReadForwardOnly<DWORD>();
    DWORD dwArg2 = pMsg->ReadForwardOnly<DWORD>();
    GOBJ_SERVICE_ENTRY* pEntry = GObjServiceSet_FindKind5(
        (GOBJ_SERVICE_SET*)((BYTE*)pPC + 0x1DFC), SERVICE_KIND_USE, dwArg2);
    if (pEntry)
    {
        void* pObj = *(void**)((BYTE*)pEntry + 0x14);
        if (pObj)
        {
            if (ServiceObj_GetCount(pObj))
            {
                wResult = ServiceObj_OnRequest(pObj, pMsg);
                if (wResult == 1)
                {
                    ServiceObj_Use(pObj);
                    CMsg* pAck = pPC->AllocMsgForPeer(MSG_SERVICE_USE_ACK);
                    BYTE byOk = 1;
                    pAck->WriteBytes(&byOk, 1);
                    pAck->WriteBytes(&dwArg1, 4);
                    pAck->WriteBytes(&dwArg2, 4);
                    pPC->SendMsgToPeer(pAck);
                    return;
                }
            }
            else
            {
                wResult = 0x18C6;
            }
        }
    }
    GObjPC_SendError(pPC, MSG_SERVICE_USE_ACK, wResult);
}

// The same for the service SERVICE_KIND_USE2 through sub_654790; the answer is {result byte,
// both DWORDs}.
void GObjPC_OnServiceUse2Req(CGObjPC* pPC, CMsg* pMsg)
{
    WORD wResult = 2;
    DWORD dwArg1 = pMsg->ReadForwardOnly<DWORD>();
    DWORD dwArg2 = pMsg->ReadForwardOnly<DWORD>();
    GOBJ_SERVICE_ENTRY* pEntry = GObjServiceSet_FindKind5(
        (GOBJ_SERVICE_SET*)((BYTE*)pPC + 0x1DFC), SERVICE_KIND_USE2, dwArg2);
    if (!pEntry)
    {
        GObjPC_SendError(pPC, MSG_SERVICE_USE2_ACK, wResult);
        return;
    }
    void* pObj = *(void**)((BYTE*)pEntry + 0x14);
    if (!pObj)
    {
        GObjPC_SendError(pPC, MSG_SERVICE_USE2_ACK, wResult);
        return;
    }
    wResult = ServiceObj_OnRequest2(pObj);
    if (wResult != 1)
    {
        GObjPC_SendError(pPC, MSG_SERVICE_USE2_ACK, wResult);
        return;
    }
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_SERVICE_USE2_ACK);
    BYTE byResult = (BYTE)wResult;
    pAck->WriteBytes(&byResult, 1);
    pAck->WriteBytes(&dwArg1, 4);
    pAck->WriteBytes(&dwArg2, 4);
    pPC->SendMsgToPeer(pAck);
}

// The item mall shop of the WORD ID is sent (error 2 without a shop or when sending fails).
void GObjPC_OnSilkmallShopReq(CGObjPC* pPC, CMsg* pMsg)
{
    WORD wShopID = pMsg->ReadForwardOnly<WORD>();
    void* pShop = Silkmall_FindShop(GetSingleton_CSilkmall(), wShopID);
    if (!pShop || !SilkmallShop_SendTo(pShop, pPC))
        GObjPC_SendError(pPC, MSG_SILKMALL_SHOP_ACK, 2);
}

WORD GObjPC_FindTradeNPC(DWORD dwTargetID, CGObjPC* pPC)
{
    CGObjChar* pNPC = NULL;
    WORD wResult = GObjPC_FindInteractionNPC(pPC, &pNPC, dwTargetID);
    if (wResult != 1)
        return wResult;
    return GObjChar_HasInteraction(pNPC, 1) ? 1 : 3;
}

// The buy back from an NPC: the buy back list of the player handles the rest of the message.
void GObjPC_OnBuyBackReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    WORD wResult = GObjPC_FindTradeNPC(dwTargetID, pPC);
    if (wResult != 1)
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_BUY_BACK_ACK, wResult);
        return;
    }
    wResult = pPC->m_BuyBackList.BuyBack(pPC, pMsg);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_BUY_BACK_ACK, wResult);
}

// The chest of an NPC: a player whose chest is not loaded (+0x1D88 0 or +0x1D8C -1) asks the
// NPC (interaction 3); a loaded chest answers 0x1C0E unless the flag byte is 1.
void GObjPC_OnChestReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pNPC = NULL;
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, &pNPC, TARGET_FILTER_NPC);
    if (wResult == 1)
    {
        BYTE byFlag = pMsg->ReadForwardOnly<BYTE>();
        const DWORD* pdwChest = (const DWORD*)((BYTE*)&pPC->m_Chest + 0x14);
        if (pdwChest[0] && pdwChest[1] != 0xFFFFFFFF)
        {
            if (byFlag != 1)
                GObjPC_SendError(pPC, MSG_CHEST_ACK, 0x1C0E);
            return;
        }
        wResult = static_cast<CGObjNPCNPC*>(pNPC)->OnChestRequest(pPC);
        if (wResult == 1)
            return;
    }
    GObjPC_SendError(pPC, MSG_CHEST_ACK, wResult);
}

// A pet of the player goes back into its item: only a living player (life state 1) without the
// state bytes 13 / 19 (0x440D / 0x4420; else 0x4411), the pet within 100 units and its command
// source not busy (+0xBC; 0x440D); errors 3 (no pet), 4 (too far), 2 (no item object or the
// job failed).
void GObjPC_OnCOSStoreReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (pPC->m_pLifeState[13])
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_COS_STORE_ACK, 0x440D);
        return;
    }
    if (pPC->GetLifeState() != 1)
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_COS_STORE_ACK, 0x4411);
        return;
    }
    if (pPC->m_pLifeState[19] == 2)
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_COS_STORE_ACK, 0x4420);
        return;
    }
    DWORD dwGameID = pMsg->ReadForwardOnly<DWORD>();
    COSData* pData = pPC->m_COSManager.FindData(dwGameID);
    if (!pData)
    {
        GObjPC_SendError(pPC, MSG_COS_STORE_ACK, 3);
        return;
    }
    // BUG(GS-814): the COS of the entry is used without a NULL test.
    CGObjCOS* pCOS = pData->m_pCOS;
    GOBJ_PLACE& cosPlace = GObj_Place(pCOS);
    GOBJ_PLACE& pcPlace = GObj_Place(pPC);
    float afOffset[3];
    Region_GetOffsetXZ(afOffset, &cosPlace.x, &pcPlace.x, &cosPlace.wRegionID,
                       &pcPlace.wRegionID);
    if (Vec3_Length(afOffset) >= 100.0)
    {
        GObjPC_SendError(pPC, MSG_COS_STORE_ACK, 4);
        return;
    }
    if (*(DWORD*)((BYTE*)pCOS->m_pCmdSource + 0xBC))
    {
        GObjPC_SendError(pPC, MSG_COS_STORE_ACK, 0x440D);
        return;
    }
    if (!Game_FindObjectByID(pData->m_dwItemID) || !pPC->m_COSManager.StoreCOS(pData))
        GObjPC_SendError(pPC, MSG_COS_STORE_ACK, 2);
}

// The name of a COS without one: 1 .. 12 characters (else 5), a valid character name (else
// 0x440E), then the naming job (its error otherwise).
void GObjPC_OnCOSRenameReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwGameID = pMsg->ReadForwardOnly<DWORD>();
    std::string strName;
    Msg_ReadString(&strName, pMsg);
    if (strName.size() == 0 || strName.size() > COS_NAME_MAX)
    {
        GObjPC_SendError(pPC, MSG_COS_RENAME_ACK, 5);
        return;
    }
    if (!GetSingleton_CGame()->IsValidCharName(strName))
    {
        GObjPC_SendError(pPC, MSG_COS_RENAME_ACK, 0x440E);
        return;
    }
    WORD wError = 1;
    if (!pPC->m_COSManager.RequestRename(dwGameID, &strName, &wError))
        GObjPC_SendError(pPC, MSG_COS_RENAME_ACK, wError);
}

// The option of a gold / silk pet: {1, ID, kind, option} or the error of SetPetOption.
void GObjPC_OnPetOptionReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwGameID = pMsg->ReadForwardOnly<DWORD>();
    BYTE byKind = pMsg->ReadForwardOnly<BYTE>();
    DWORD dwOption = pMsg->ReadForwardOnly<DWORD>();
    WORD wResult = CGObjPC_COSManager::SetPetOption(dwOption, &pPC->m_COSManager, dwGameID,
                                                    byKind);
    if (wResult != 1)
    {
        GObjPC_SendError(pPC, MSG_PET_OPTION_ACK, wResult);
        return;
    }
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_PET_OPTION_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pAck->WriteBytes(&dwGameID, 4);
    pAck->WriteBytes(&byKind, 1);
    pAck->WriteBytes(&dwOption, 4);
    pPC->SendMsgToPeer(pAck);
}

// The release of a COS that is not a pet (error 5): a cart drops its items first (slot 398);
// the entry is released (error 2 when that fails), answer {1}.
void GObjPC_OnCOSReleaseReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwGameID = pMsg->ReadForwardOnly<DWORD>();
    COSData* pData = pPC->m_COSManager.FindData(dwGameID);
    if (!pData || !pData->m_pCOS || pData->m_pCOS->IsPet() == 1)
    {
        GObjPC_SendError(pPC, MSG_COS_RELEASE_ACK, 5);
        return;
    }
    if (pData->m_pCOS->IsCart() == 1)
        pData->m_pCOS->DropItems(NULL);
    // The error DWORD goes to the unused fourth argument; it stays 2.
    DWORD dwError = 2;
    if (!pPC->m_COSManager.ReleaseCOSByID(dwGameID, FALSE, 1, (DWORD)&dwError))
    {
        GObjPC_SendError(pPC, MSG_COS_RELEASE_ACK, (WORD)dwError);
        return;
    }
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_COS_RELEASE_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pPC->SendMsgToPeer(pAck);
}

// The cart is sold to an NPC in a menu (state 6) that offers interaction 11 (else 3): kind 3
// only (else 5), a sellable cart (0x440A) without items (0x440B), the state byte 14 not 1
// (0x4409). The player gets the price of the reference (1 .. 10,000,000; reason 8) and the
// cart is released; answer {1, kind}. Other states are ignored.
void GObjPC_OnCOSSellReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (pPC->m_pLifeState[6] != 6)
        return;
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwTargetID) != 1
        || pNPC->m_setInteractionPerGObj.find(11) == pNPC->m_setInteractionPerGObj.end())
    {
        GObjPC_SendError(pPC, MSG_COS_SELL_ACK, 3);
        return;
    }
    CGObjCOS* pCart = pPC->m_COSManager.GetCart();
    if (!pCart)
    {
        GObjPC_SendError(pPC, MSG_COS_SELL_ACK, 5);
        return;
    }
    BYTE byKind = pMsg->ReadForwardOnly<BYTE>();
    if (byKind != 3)
    {
        GObjPC_SendError(pPC, MSG_COS_SELL_ACK, 5);
        return;
    }
    if (!pCart->CanSell())
    {
        GObjPC_SendError(pPC, MSG_COS_SELL_ACK, 0x440A);
        return;
    }
    if (pCart->InventoryHasItem() == 1)
    {
        GObjPC_SendError(pPC, MSG_COS_SELL_ACK, 0x440B);
        return;
    }
    if (pPC->m_pLifeState[14] == 1)
    {
        GObjPC_SendError(pPC, MSG_COS_SELL_ACK, 0x4409);
        return;
    }
    const BYTE* pRef = *(const BYTE**)((BYTE*)pCart->m_pRecord + 0x18);
    int nPrice = *(const int*)(pRef + 0xB0);
    if (nPrice < 1)
        nPrice = 1;
    else if (nPrice >= COS_SELL_PRICE_MAX)
        nPrice = COS_SELL_PRICE_MAX;
    pPC->OffsetGold(nPrice, 8, 1, 0);
    DWORD dwReason = 1;
    PC_ReleaseCOS(&dwReason, 0, 1, pPC, pCart->m_dwGameID);
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_COS_SELL_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pAck->WriteBytes(&byKind, 1);
    pPC->SendMsgToPeer(pAck);
}

// The NPC ID and the job type (1 .. 3) are read. A player from level 20 without a job, with the
// fee of 5000 x (level - 20) and without the rejoin delay joins: a trader through
// _InsertCharTrijobSafeTradeData (kind 6, posted with 1), the others through
// _QueryOldTrijobInfo (kind 0, posted with 0). Only byte 0 of the job data is set.
void GObjPC_OnTrijobJoinReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    BYTE byType = pMsg->ReadForwardOnly<BYTE>();
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwTargetID) != 1)
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_JOIN_ACK, 3);
        return;
    }
    BYTE byInteraction;
    switch (byType)
    {
    case 1:
    case 2:
    case 3:
        byInteraction = (BYTE)(INTERACTION_TRIJOB_FIRST + byType - 1);
        break;
    default:
        GObjPC_SendError(pPC, MSG_TRIJOB_JOIN_ACK, TRIJOB_ERR_TYPE);
        return;
    }
    if (!GObjChar_HasInteraction(pNPC, byInteraction))
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_JOIN_ACK, TRIJOB_ERR_INTERACTION);
        return;
    }
    if (pPC->GetLevel() < TRIJOB_MIN_LEVEL)
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_JOIN_ACK, TRIJOB_ERR_LEVEL);
        return;
    }
    if (TrijobBlock_GetType(&pPC->m_Trijob))
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_JOIN_ACK, TRIJOB_ERR_HAS_JOB);
        return;
    }
    CInstancePC* pRecord = (CInstancePC*)pPC->m_pRecord;
    if (pRecord->RemainGold < (__int64)(TRIJOB_JOIN_FEE * (pPC->GetLevel() - TRIJOB_MIN_LEVEL)))
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_JOIN_ACK, TRIJOB_ERR_GOLD);
        return;
    }
    if (GObjServiceSet_HasEntry((GOBJ_SERVICE_SET*)&pPC->m_TimedJobMgr, 2, 2) == 1)
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_JOIN_ACK, TRIJOB_ERR_SERVICE);
        return;
    }
    TRIJOB_JOB_DATA data;
    data.byValue = byType;
    BOOL bPosted;
    if (byType == 1)
        bPosted = PostTrijobJob(pPC, TRIJOB_INSERT_SAFE_TRADE, data, 1);
    else
        bPosted = PostTrijobJob(pPC, TRIJOB_QUERY_OLD_INFO, data, 0);
    if (!bPosted)
        GObjPC_SendError(pPC, MSG_TRIJOB_JOIN_ACK, 2);
}

// The NPC ID is read; the player leaves his job at its NPC. A trader leaves through
// _DeleteCharTrijobSafeTradeData (kind 7); a hunter / thief at once with the rejoin delay, the
// save and {1}.
void GObjPC_OnTrijobLeaveReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwTargetID) != 1)
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_LEAVE_ACK, 3);
        return;
    }
    BYTE byType = TrijobBlock_GetType(&pPC->m_Trijob);
    if (byType < 1 || byType > 3)
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_LEAVE_ACK, TRIJOB_ERR_TYPE);
        return;
    }
    if (!GObjChar_HasInteraction(pNPC, (BYTE)(INTERACTION_TRIJOB_FIRST + byType - 1)))
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_LEAVE_ACK, TRIJOB_ERR_INTERACTION);
        return;
    }
    if (pPC->GetJobState() != TRIJOB_JOB_STATE)
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_LEAVE_ACK, TRIJOB_ERR_NO_JOB_STATE);
        return;
    }
    if (QuestManager_Sub572340(&pPC->m_QuestManager) == 1)
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_LEAVE_ACK, TRIJOB_ERR_QUEST);
        return;
    }
    if (TrijobBlock_GetType(&pPC->m_Trijob) == 1)
    {
        TRIJOB_JOB_DATA data;
        data.byValue = TrijobBlock_GetType(&pPC->m_Trijob);
        if (!PostTrijobJob(pPC, TRIJOB_DELETE_SAFE_TRADE, data, 0))
            GObjPC_SendError(pPC, MSG_TRIJOB_LEAVE_ACK, 2);
        return;
    }
    GObjPC_RegisterTimedJob(pPC, 2, 2, TRIJOB_REJOIN_DELAY, 0, 0, 0, 0, 0, 0, 0);
    TrijobBlock_Sub60DB70(&pPC->m_Trijob);
    // byte_AE07FC: the empty text.
    GObj_PassTextToRecord("", pPC);
    pPC->BackupData(0x480, 0);
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_TRIJOB_LEAVE_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pPC->SendMsgToPeer(pAck);
}

// The NPC ID, the kind and the nick name are read. Kind 0 asks whether the name may be taken
// (_CanAssignThisNickName, kind 1), kind 1 takes it (_AssignNickName, kind 2; 2 .. 12
// characters, 50000 x level gold when the player has a nick name). Both are posted with 1. An
// error answers {2, error, kind, name}.
void GObjPC_OnTrijobNickNameReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    BYTE byKind = pMsg->ReadForwardOnly<BYTE>();
    std::string strName;
    Msg_ReadString(&strName, pMsg);
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwTargetID) != 1)
    {
        SendNickNameError(pPC, 3, byKind, strName);
        return;
    }
    BYTE byType = TrijobBlock_GetType(&pPC->m_Trijob);
    if (byType < 1 || byType > 3)
    {
        SendNickNameError(pPC, TRIJOB_ERR_TYPE, byKind, strName);
        return;
    }
    if (!GObjChar_HasInteraction(pNPC, (BYTE)(INTERACTION_TRIJOB_FIRST + byType - 1)))
    {
        SendNickNameError(pPC, TRIJOB_ERR_INTERACTION, byKind, strName);
        return;
    }
    if (pPC->GetJobState() != TRIJOB_JOB_STATE)
    {
        SendNickNameError(pPC, TRIJOB_ERR_NO_JOB_STATE, byKind, strName);
        return;
    }
    if (!g_pGame)
        BSAssertFail();
    if (!g_pGame->IsValidCharName(strName))
    {
        SendNickNameError(pPC, TRIJOB_ERR_NAME, byKind, strName);
        return;
    }
    int nJobKind = TRIJOB_ASSIGN_NICKNAME;
    if (!byKind)
    {
        nJobKind = TRIJOB_CAN_ASSIGN_NICKNAME;
    }
    else if (byKind == 1)
    {
        if (strName.size() > TRIJOB_NAME_MAX || strName.size() < TRIJOB_NAME_MIN)
        {
            SendNickNameError(pPC, TRIJOB_ERR_NAME, byKind, strName);
            return;
        }
        CInstancePC* pRecord = (CInstancePC*)pPC->m_pRecord;
        if (lstrlenA(pPC->GetNickName()) > 0 &&
            pRecord->RemainGold < (__int64)(TRIJOB_RENAME_FEE * pPC->GetLevel()))
        {
            SendNickNameError(pPC, TRIJOB_ERR_GOLD, byKind, strName);
            return;
        }
    }
    else
    {
        SendNickNameError(pPC, TRIJOB_ERR_INTERACTION, byKind, strName);
        return;
    }
    char szName[0x40];
    // BUG(GS-830): kind 0 does not limit the name length; strcpy_s fails on 64 characters.
    strcpy_s(szName, sizeof(szName), strName.c_str());
    TRIJOB_JOB_DATA data;
    memcpy(&data, szName, sizeof(data));
    if (!PostTrijobJob(pPC, nJobKind, data, 1))
        SendNickNameError(pPC, 2, byKind, strName);
}

// The NPC ID, the job type (1 .. 3) and the kind (0, 1) are read; the ranking data of the
// reference data is answered {1, type, kind, the bytes}.
void GObjPC_OnTrijobRankingReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    BYTE byType = pMsg->ReadForwardOnly<BYTE>();
    BYTE byKind = pMsg->ReadForwardOnly<BYTE>();
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwTargetID) != 1)
    {
        SendRankingError(pPC, 3, byType, byKind);
        return;
    }
    if (!byType || byType > 3)
    {
        SendRankingError(pPC, TRIJOB_ERR_TYPE, byType, byKind);
        return;
    }
    TRIJOB_RANKING_DATA* pData;
    if (!byKind)
    {
        pData = RefData_TrijobRankings(GetSingleton_CGameReferenceData(), 0x990)->at(byType - 1);
    }
    else if (byKind == 1)
    {
        pData = RefData_TrijobRankings(GetSingleton_CGameReferenceData(), 0x9A0)->at(byType - 1);
    }
    else
    {
        SendRankingError(pPC, TRIJOB_ERR_INTERACTION, byType, byKind);
        return;
    }
    pData->nPos = 0;
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_TRIJOB_RANKING_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pAck->WriteBytes(&byType, 1);
    pAck->WriteBytes(&byKind, 1);
    int nPos = pData->nPos;
    int nSize = pData->nSize;
    if (nPos < 0 || nPos >= pData->nCapacity)
        BSAssertFail();
    pAck->WriteBytes(pData->pData + nPos, (WORD)nSize);
    pPC->SendMsgToPeer(pAck);
}

// The NPC ID and the operation are read. A hunter / thief sees the reward of his job (op 0,
// {1, 0, reward}) or takes it as gold (op 1, {1, 1, reward}, the save and the log 96).
void GObjPC_OnTrijobRewardReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    BYTE byOp = pMsg->ReadForwardOnly<BYTE>();
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwTargetID) != 1)
    {
        SendRewardError(pPC, 3, byOp);
        return;
    }
    BYTE byInteraction;
    switch (TrijobBlock_GetType(&pPC->m_Trijob))
    {
    case 2:
        byInteraction = 21;
        break;
    case 3:
        byInteraction = 22;
        break;
    default:
        SendRewardError(pPC, TRIJOB_ERR_TYPE, byOp);
        return;
    }
    if (!GObjChar_HasInteraction(pNPC, byInteraction))
    {
        SendRewardError(pPC, TRIJOB_ERR_INTERACTION, byOp);
        return;
    }
    if (!byOp)
    {
        DWORD dwReward = pPC->m_Trijob.GetReward();
        CMsg* pAck = pPC->AllocMsgForPeer(MSG_TRIJOB_REWARD_ACK);
        BYTE byOk = 1;
        pAck->WriteBytes(&byOk, 1);
        pAck->WriteBytes(&byOp, 1);
        pAck->WriteBytes(&dwReward, 4);
        pPC->SendMsgToPeer(pAck);
        return;
    }
    if (byOp != 1)
    {
        SendRewardError(pPC, TRIJOB_ERR_INTERACTION, byOp);
        return;
    }
    DWORD dwReward = pPC->m_Trijob.GetReward();
    if (!dwReward)
    {
        SendRewardError(pPC, TRIJOB_ERR_NO_REWARD, byOp);
        return;
    }
    pPC->OffsetGold((__int64)dwReward, 12, 1, 0);
    pPC->m_Trijob.ClearReward();
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_TRIJOB_REWARD_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pAck->WriteBytes(&byOp, 1);
    pAck->WriteBytes(&dwReward, 4);
    pPC->SendMsgToPeer(pAck);
    pPC->BackupData(0x480, 0);
    GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 0x60, dwReward, 0);
}

// The NPC ID is read; the old jobs of the player are queried (_GetOldTrijobData, kind 5).
void GObjPC_OnTrijobOldDataReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwTargetID) != 1)
    {
        GObjPC_SendError(pPC, MSG_TRIJOB_OLD_DATA_ACK, 3);
        return;
    }
    TRIJOB_JOB_DATA data;
    memset(&data, 0, sizeof(data));
    if (!PostTrijobJob(pPC, TRIJOB_GET_OLD_DATA, data, 0))
        GObjPC_SendError(pPC, MSG_TRIJOB_OLD_DATA_ACK, 2);
}

// The NPC ID is read. 0x703E repairs through the NPC (CGObjNPCNPC 0x4C7A10), 0x703F answers 5;
// the save (0xC0), {1} on the answer opcode and the log of the gold spent.
void GObjPC_OnRepairReq(CGObjPC* pPC, CMsg* pMsg)
{
    CGObjChar* pNPC = NULL;
    DWORD dwTargetID;
    *pMsg >> dwTargetID;
    WORD wAck = 0;
    WORD wOpcode = pMsg->GetOpcode();
    if (wOpcode == MSG_REPAIR_REQ)
        wAck = MSG_REPAIR_ACK;
    else if (wOpcode == MSG_REPAIR_ALL_REQ)
        wAck = MSG_REPAIR_ALL_ACK;
    else
        BSAssertFail();
    __int64 nGoldBefore = ((CInstancePC*)pPC->m_pRecord)->RemainGold;
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, &pNPC, TARGET_FILTER_REPAIR);
    if (wResult == 1)
    {
        if (pNPC->IsNPCNPC() != 1)
        {
            wResult = 3;
        }
        else
        {
            if (pMsg->GetOpcode() == MSG_REPAIR_REQ)
                wResult = ((CGObjNPCNPC*)pNPC)->OnRepairRequest(pPC, pMsg);
            else
                wResult = RepairAllStub();
            if (wResult == 1)
            {
                pPC->BackupData(0xC0, 0);
                CMsg* pAck = pPC->AllocMsgForPeer(wAck);
                BYTE byOk = 1;
                pAck->WriteBytes(&byOk, 1);
                pPC->SendMsgToPeer(pAck);
                __int64 nSpent = nGoldBefore - ((CInstancePC*)pPC->m_pRecord)->RemainGold;
                if (nSpent < 0)
                    BSAssertFail();
                GetSingleton_CLogBuilder()->LogItem(pPC, NULL, LOG_OP_REPAIR, 0xFE, 0xFE, 6,
                                                    -nSpent, NULL, NULL, 0);
                return;
            }
        }
    }
    pMsg->SkipRemaining();
    GObjPC_SendError(pPC, wAck, wResult);
}

// The NPC ID is read; a teleport NPC with the designate flag becomes the return point of the
// player (AppointedTeleport = its RefObjID) and {1} is answered.
void GObjPC_OnDesignateReq(CGObjPC* pPC, CMsg* pMsg)
{
    CGObjChar* pNPC = NULL;
    DWORD dwTargetID;
    *pMsg >> dwTargetID;
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, &pNPC, TARGET_FILTER_DESIGNATE);
    if (wResult != 1)
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_DESIGNATE_ACK, wResult);
        return;
    }
    const RefObjCommon* pRef = (const RefObjCommon*)pNPC->m_pRecord->m_pRefObj;
    std::set<BYTE>::const_iterator it = pRef->TeleportFlags.find(TELEPORT_FLAG_DESIGNATE);
    if (pNPC->IsTeleportGate() != 1 || it == pRef->TeleportFlags.end())
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_DESIGNATE_ACK, 3);
        return;
    }
    int nRefObjID = (int)pNPC->GetRefObjID();
    CInstancePC* pRecord = (CInstancePC*)pPC->m_pRecord;
    // sub_51DB20 (GS43): the column setter of AppointedTeleport.
    if (nRefObjID != pRecord->AppointedTeleport)
        pRecord->SetColumn(&InstancePCData::AppointedTeleport, nRefObjID);
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_DESIGNATE_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pPC->SendMsgToPeer(pAck);
}

WORD GObjPC_CheckTeleportLink(CGObjPC* pPC, const RefTeleLink* pLink)
{
    std::vector<BYTE> vecTakeSlot;
    typedef std::vector<RefTeleLinkRestrict>::const_iterator RestrictIter;
    for (RestrictIter it = pLink->vecRestrict.begin(); it != pLink->vecRestrict.end(); ++it)
    {
        int nResult = 1;
        switch (it->Restrict)
        {
        case LINK_RESTRICT_LEVEL:
            {
                BYTE byLevel = pPC->GetLevel();
                if (byLevel < it->Data1 || byLevel > it->Data2)
                    nResult = LINK_ERROR_LEVEL;
            }
            break;
        case LINK_RESTRICT_NO_CART:
            if (pPC->IHaveCart() == 1)
                nResult = TELEPORT_ERROR_HAS_CART;
            break;
        case LINK_RESTRICT_STATE:
            if ((1 << pPC->m_pLifeState[0x0C]) & it->Data1)
                nResult = LINK_ERROR_STATE;
            break;
        case LINK_RESTRICT_HAS_ITEM:
        case LINK_RESTRICT_TAKE_ITEM:
            if (it->Data1)
            {
                const BYTE* pRef =
                    GameReferenceData_FindObj(GetSingleton_CGameReferenceData(), it->Data1);
                if (!pRef)
                    nResult = TELEPORT_ERROR_INVALID;
                // A missing reference object is searched as NULL all the same.
                BYTE bySlot = 0xFF;
                GStorage_FindItemHasSameRefObj(&pPC->m_Inventory, INVENTORY_FIRST_BAG_SLOT,
                                               pPC->m_Inventory.m_nSize, (RefObjCommon*)pRef,
                                               &bySlot);
                if (bySlot == 0xFF)
                    nResult = LINK_ERROR_NO_ITEM;
                else if (it->Restrict == LINK_RESTRICT_TAKE_ITEM)
                    vecTakeSlot.push_back(bySlot);
            }
            break;
        case LINK_RESTRICT_NO_JOB:
            if (it->Data1 || it->Data2)
                BSAssertFail();
            else if (pPC->GetJobState() != JOB_STATE_NONE)
                nResult = LINK_ERROR_JOB;
            break;
        case LINK_RESTRICT_JOB_SUIT_CART:
            {
                CGItem* pSuit = pPC->m_Inventory.GetItem(INVENTORY_SLOT_JOB_SUIT);
                if (pSuit && pSuit->IsJobSuitType2() == 1 && pPC->IHaveCart() == 1)
                    nResult = TELEPORT_ERROR_HAS_CART;
            }
            break;
        }
        if (!pLink->RestrictBindMethod && (WORD)nResult != 1)
            return (WORD)nResult;
    }

    // The bind method 1 (any one of the restrictions) is not supported.
    if (pLink->RestrictBindMethod == 1)
    {
        BSAssertFail();
        return TELEPORT_ERROR_INVALID;
    }
    for (size_t i = 0; i < vecTakeSlot.size(); ++i)
    {
        DWORD dwCount = 1;
        if (!pPC->DelItem_EXT(0, vecTakeSlot[i], 1, (DWORD)&dwCount, 3, 0))
            return LINK_ERROR_NO_ITEM;
    }
    return 1;
}

void GObjPC_OnTeleportRelayReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID;
    BYTE byKind = 0;
    DWORD dwKey = MAKELONG(1, 1);
    *pMsg >> dwTargetID;
    *pMsg >> byKind;

    CGObjChar* pNPC = Game_FindObjectByID(dwTargetID);
    if (!pNPC)
        return;

    DWORD dwFilter = pNPC->IsNPCNPC() ? TELEPORT_FILTER_NPCNPC : TELEPORT_FILTER_OTHER;
    WORD wResult;
    if (pPC->GetTeleportState())
    {
        wResult = TELEPORT_ERROR_TELEPORTING;
    }
    else
    {
        wResult = GObjChar_FindTarget(dwTargetID, pPC, &pNPC, dwFilter);
        if (wResult == 1)
        {
            if (!pNPC->HasAnyInteraction_8_28_9_30())
            {
                wResult = TELEPORT_ERROR_FAILED;
            }
            else
            {
                BOOL bRelay = FALSE;
                switch (byKind)
                {
                case TELEPORT_KIND_TOWN:
                    bRelay = TRUE;
                    break;

                case TELEPORT_KIND_LINK:
                    {
                        DWORD dwLinkID;
                        *pMsg >> dwLinkID;
                        RefTeleLink* pLink = pNPC->FindTeleportLink(dwLinkID);
                        if (!pLink || !pLink->pTargetTeleport)
                        {
                            wResult = TELEPORT_ERROR_INVALID;
                            break;
                        }
                        DWORD dwFee = pLink->Fee;
                        if (pPC->GetMaxLevel() <= TELEPORT_FREE_LEVEL)
                            dwFee = 0;
                        if (pPC->GetMaxLevel() <= TELEPORT_FREE_LEVEL2)
                            dwFee = 0;
                        if (pNPC->HasFortressID())
                        {
                            DWORD dwGuildID = GObjPC_GetGuildID(pPC);
                            dwFee += (DWORD)GObj_GetFortressTax(pNPC, dwGuildID, dwFee);
                        }
                        if (((CInstancePC*)pPC->m_pRecord)->RemainGold < (__int64)dwFee)
                        {
                            pMsg->SkipRemaining();
                            wResult = TELEPORT_ERROR_NO_GOLD;
                            break;
                        }
                        if (!pLink->pTargetTeleport)
                            BSAssertFail();
                        float vPos[3];
                        DWORD dwRegion;
                        DWORD dwWorld = 0;
                        GObjPC_GetTeleportPoint(pLink->pTargetTeleport, (WORD*)&dwRegion, vPos,
                                                (WORD*)&dwWorld);
                        WORD wWorldID = (WORD)dwWorld;
                        // The siege test of the target world; its result is not used.
                        GetSingleton_CGameWorldMgr()->IsSiegeWorld(wWorldID);
                        CGameWorld* pWorld =
                            GetSingleton_CGameWorldMgr()->FindWorld(wWorldID);
                        if (!pWorld)
                        {
                            wResult = TELEPORT_ERROR_INVALID;
                            break;
                        }
                        DWORD dwInstance = 0;
                        DWORD dwEntry = pWorld->CheckEnter(pPC, 0);
                        if ((WORD)dwEntry == 1)
                        {
                            switch (pWorld->GetEntryKind(pPC, &dwInstance))
                            {
                            case 1:
                                dwKey = MAKELONG(*(const WORD*)pWorld->GetRef(),
                                                 (WORD)dwInstance);
                                bRelay = TRUE;
                                break;
                            case 3:
                                dwEntry = pWorld->CreateRelayEntry(pPC, &dwInstance);
                                if ((WORD)dwEntry == 1)
                                {
                                    dwKey = GameWorld_MakeKey(
                                        *(const WORD*)pWorld->GetRef(), (WORD)dwInstance);
                                    bRelay = TRUE;
                                }
                                else if ((WORD)dwEntry == 15)
                                {
                                    LogPrintf(0x2000000, "CREATE GAMEWORLD SUCCESSED!!!");
                                    return;
                                }
                                break;
                            case 30:
                                wResult = TELEPORT_ERROR_WORLD_REFUSED;
                                break;
                            default:
                                BSAssertFail();
                                wResult = TELEPORT_ERROR_INVALID;
                                break;
                            }
                            if (bRelay || (WORD)dwEntry == 1)
                                break;
                        }
                        GetSingleton_CGameWorldMgr()->ToErrorCode(&wResult, &dwEntry);
                    }
                    break;

                case TELEPORT_KIND_SPAWN:
                    {
                        BYTE byPoint = 0;
                        *pMsg >> byPoint;
                        DWORD dwSpawnKey = MAKELONG(1, 1);
                        DWORD dwRegion;
                        float vPos[3];
                        if (!pNPC->m_SpawnInfo.GetTarget(byPoint, pPC, (WORD*)&dwSpawnKey,
                                                        (WORD*)&dwRegion, vPos))
                        {
                            wResult = TELEPORT_ERROR_INVALID;
                            break;
                        }
                        dwKey = dwSpawnKey;
                        bRelay = TRUE;
                    }
                    break;

                case TELEPORT_KIND_RETURN:
                    {
                        BYTE byPoint = pMsg->ReadForwardOnly<BYTE>();
                        if (byPoint != 2 && byPoint != 3)
                        {
                            wResult = TELEPORT_ERROR_INVALID;
                            break;
                        }
                        float vPos[3];
                        DWORD dwWorld = 0;
                        DWORD dwRegion = 0;
                        BOOL bFound = (byPoint == 2)
                            ? GObjChar_GetReturnPointA(pPC, (WORD*)&dwRegion, vPos,
                                                       (WORD*)&dwWorld)
                            : GObjChar_GetReturnPointB(pPC, (WORD*)&dwRegion, vPos,
                                                       (WORD*)&dwWorld);
                        if (!bFound)
                        {
                            wResult = TELEPORT_ERROR_INVALID;
                            break;
                        }
                        if ((WORD)dwRegion == 0)
                        {
                            wResult = TELEPORT_ERROR_NO_RETURN_POINT;
                            break;
                        }
                        dwKey = GameWorld_MakeKey((WORD)dwWorld, 1);
                        bRelay = TRUE;
                    }
                    break;

                default:
                    wResult = TELEPORT_ERROR_UNKNOWN_KIND;
                    break;
                }

                if (bRelay)
                {
                    CMsg* pRelay = g_pBSNet->AllocMsg(FALSE);
                    pRelay->SetOpcode(MSG_SM_TELEPORT_RELAY);
                    BYTE byRelayKind = SM_TELEPORT_RELAY_KIND;
                    pRelay->WriteBytes(&byRelayKind, 1);
                    DWORD dwJID = pPC->GetJID();
                    pRelay->WriteBytes(&dwKey, 4);
                    pRelay->WriteBytes(&dwJID, 4);
                    pRelay->CopyPayloadFrom(pMsg, 0);
                    MainProcess_SendToShardManager(pRelay);
                    // BUG(GS-831): the relayed request falls through to the failure answer
                    // with the error 1 (the result of the target search).
                }
            }
        }
    }
    pMsg->SkipRemaining();
    GObjPC_SendError(pPC, MSG_TELEPORT_ANSWER, wResult);
}

void GObjPC_OnTeleportCancelReq(CGObjPC* pPC, CMsg* /*pMsg*/)
{
    if (!pPC->GetTeleportState())
    {
        GObjPC_SendError(pPC, MSG_TELEPORT_CANCEL_ANSWER, 6);
        return;
    }
    AJStateChanger* pJob = (AJStateChanger*)pPC->m_AsyncJobMgr.FindJob(AJ_STATE_TELEPORT);
    if (!pJob || pJob->m_nTarget != AJ_TARGET_SLOT183)
    {
        pPC->m_AsyncJobMgr.RemoveJob(AJ_STATE_TELEPORT, AJ_STATE_TELEPORT, 0);
        GObjChar_4E0B50(pPC, 0, 0, 0xFF, 0.0f, 0);
    }
}

WORD GObjPC_CheckPartyMaster(CGObjPC* pPC)
{
    if (pPC->QB_IsBlocked(QB_BLOCK_PARTY))
        return PARTY_ERROR_BLOCKED;
    BYTE* pState = GObjPC_StateBlock(pPC);
    if (pState[4] == 1)
        return PARTY_ERROR_STATE;
    if (pPC->GetLifeState() != LIFE_STATE_ALIVE)
        return PARTY_ERROR_STATE;
    pState = GObjPC_StateBlock(pPC);
    BYTE byTrade = pState[7];
    if (byTrade && byTrade != 4 && pState[6])
        return PARTY_ERROR_STATE;
    if (pPC->GetLevel() < PARTY_MIN_LEVEL)
        return PARTY_ERROR_LEVEL;
    if (pPC->m_pParty)
        BSAssertFail();
    return 1;
}

WORD GObjPC_CheckPartyInvitee(CGObjPC* pInviter, CGObjPC* pTarget)
{
    if (GObjPC_StateBlock(pTarget)[4] == 1)
        return PARTY_ERROR_BUSY;
    if (pTarget->GetLifeState() != LIFE_STATE_ALIVE &&
        pTarget->GetLifeState() != LIFE_STATE_DEAD)
        return PARTY_ERROR_INVALID;
    if (pTarget->m_pParty)
    {
        DWORD dwInviterParty = GObjPC_GetPartyID(pInviter);
        return GObjPC_GetPartyID(pTarget) != dwInviterParty ? PARTY_ERROR_OTHER_PARTY
                                                            : PARTY_ERROR_IN_PARTY;
    }
    if (pTarget->m_dwPartyMatchingID)
        return PARTY_ERROR_STALL;
    BYTE* pState = GObjPC_StateBlock(pTarget);
    if (pState[7] || pState[6])
        return PC_CheckTradeState(pState[7]);
    if (PC_IsInNoPartyWorld(pTarget))
    {
        GOBJ_POSITION pos;
        DWORD dwWorld = *(const DWORD*)pTarget->GetWorldID(&pos);
        CBattleArenaInfo* pArena = GetSingleton_CBattleArenaManager()->FindArena(dwWorld);
        if (pArena)
        {
            BYTE byInviterTeam = pArena->GetTeam(pInviter->GetJID());
            if (pArena->GetTeam(pTarget->GetJID()) != byInviterTeam)
                return PARTY_ERROR_ARENA_TEAM;
        }
    }
    return 1;
}

WORD GObjPC_CheckPartyMatchingForm(CGObjPC* pPC)
{
    if (GObjPC_StateBlock(pPC)[4] == 1 || pPC->GetLifeState() != LIFE_STATE_ALIVE)
        return PARTY_ERROR_STATE;
    if (GObjPC_StateBlock(pPC)[0x13])
        return PARTY_ERROR_STATE_13;
    if (pPC->GetJobState() != JOB_STATE_NONE && !lstrlenA(pPC->GetNickName()))
        return 5;
    BYTE byTrade = GObjPC_StateBlock(pPC)[7];
    if (byTrade && byTrade != 2)
        return PARTY_ERROR_JOB;
    void* pParty = pPC->m_pParty;
    if (pParty)
    {
        if (pPC->GetJID() != Party_GetMasterJID(pParty))
            return PARTY_ERROR_NOT_MASTER;
    }
    else if (pPC->GetLevel() < PARTY_MIN_LEVEL)
    {
        return PARTY_ERROR_LEVEL;
    }
    return PC_IsInNoPartyWorld(pPC) ? PARTY_ERROR_WORLD : 1;
}

WORD GObjPC_CheckPartyMatchingMaster(CGObjPC* pPC)
{
    if (GObjPC_StateBlock(pPC)[4] == 1 || pPC->GetLifeState() != LIFE_STATE_ALIVE)
        return PARTY_ERROR_STATE;
    void* pParty = pPC->m_pParty;
    if (pParty && pPC->GetJID() != Party_GetMasterJID(pParty))
        return PARTY_ERROR_NOT_MASTER;
    return pPC->m_dwPartyMatchingID ? 1 : PARTY_ERROR_NO_MATCHING;
}

WORD GObjPC_CheckPartyMatchingEntry(CGObjPC* pPC)
{
    if (GObjPC_StateBlock(pPC)[4] == 1 || pPC->GetLifeState() != LIFE_STATE_ALIVE)
        return PARTY_ERROR_STATE;
    return pPC->m_dwPartyMatchingID ? 1 : PARTY_ERROR_NO_MATCHING;
}

WORD GObjPC_CheckPartyMatchingJoin(CGObjPC* pPC)
{
    if (GObjPC_StateBlock(pPC)[4] == 1)
        return PARTY_ERROR_BUSY;
    if (pPC->GetLifeState() != LIFE_STATE_ALIVE && pPC->GetLifeState() != LIFE_STATE_DEAD)
        return PARTY_ERROR_INVALID;
    if (pPC->m_pParty)
        return PARTY_ERROR_IN_PARTY;
    BYTE* pState = GObjPC_StateBlock(pPC);
    if (!pState[7] && !pState[6])
        return PC_IsInNoPartyWorld(pPC) ? PARTY_ERROR_WORLD : 1;
    return PC_CheckTradeState(pState[7]);
}

void GObjPC_OnPartyCreateReq(CGObjPC* pPC, CMsg* pMsg)
{
    WORD wResult = GObjPC_CheckPartyMaster(pPC);
    if (wResult != 1)
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_PARTY_CREATE_ACK, wResult);
        return;
    }
    DWORD dwTargetID;
    BYTE byType;
    *pMsg >> dwTargetID;
    *pMsg >> byType;
    if (dwTargetID == pPC->m_dwGameID)
        return;
    CGObjChar* pTarget = NULL;
    wResult = GObjChar_FindTarget(dwTargetID, pPC, &pTarget, TARGET_FILTER_PARTY);
    if (wResult == 1)
    {
        if (!pTarget->IsPC())
            wResult = PARTY_ERROR_INVALID;
        else
        {
            wResult = GObjPC_CheckPartyInvitee(pPC, (CGObjPC*)pTarget);
            if (wResult == 1)
            {
                GetSingleton_CPartyManager();
                wResult = PartyManager_InviteToNewParty(pPC, (CGObjPC*)pTarget, byType);
                if (wResult == 1)
                    return;
            }
        }
    }
    pMsg->SkipRemaining();
    GObjPC_SendError(pPC, MSG_PARTY_CREATE_ACK, wResult);
}

void GObjPC_LeaveParty(CGObjPC* pPC, int nMode)
{
    if (!pPC->m_pParty)
        return;
    GetSingleton_CPartyManager();
    PartyManager_RemoveMember(pPC->GetJID(), pPC->m_pParty, nMode);
    GObjPC_SetParty(NULL, pPC);
}

void GObjPC_OnPartyInviteReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID;
    *pMsg >> dwTargetID;
    void* pParty = pPC->m_pParty;
    if (!pParty)
        return;
    if (pPC->GetJID() != Party_GetMasterJID(pParty) &&
        !(Party_GetFlags(pParty) & PARTY_FLAG_ANY_INVITES))
        return;
    if (dwTargetID == pPC->m_dwGameID)
        return;
    BOOL bFull = (Party_GetFlags(pParty) & PARTY_FLAG_SHARE_EXP)
        ? Party_GetMemberCount(pParty) == 8
        : Party_GetMemberCount(pParty) == 4;
    if (bFull)
    {
        if (Party_GetFlags(pParty) & PARTY_FLAG_SHARE_EXP)
            GObjPC_SendError(pPC, MSG_PARTY_INVITE_ACK, PARTY_ERROR_FULL_EXP);
        else
            GObjPC_SendError(pPC, MSG_PARTY_INVITE_ACK, PARTY_ERROR_FULL);
        return;
    }
    CGObjChar* pTarget = NULL;
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, &pTarget, TARGET_FILTER_PARTY);
    if (wResult == 1 && !pTarget->IsPC())
        wResult = PARTY_ERROR_INVALID;
    if (wResult == 1)
        wResult = GObjPC_CheckPartyInvitee(pPC, (CGObjPC*)pTarget);
    if (wResult != 1)
    {
        GObjPC_SendError(pPC, MSG_PARTY_INVITE_ACK, wResult);
        return;
    }
    BYTE byFlags = Party_GetFlags(pPC->m_pParty);
    GetSingleton_CPartyManager();
    wResult = PartyManager_InviteToParty(pPC, (CGObjPC*)pTarget, byFlags);
    if (wResult != 1)
    {
        pMsg->SkipRemaining();
        // BUG(GS-833): the refusal of the party manager goes out with the opcode of the
        // party creation answer.
        GObjPC_SendError(pPC, MSG_PARTY_CREATE_ACK, wResult);
    }
}

void GObjPC_OnPartyKickReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwJID;
    *pMsg >> dwJID;
    if (!pPC->m_pParty)
        return;
    if (pPC->GetJID() != Party_GetMasterJID(pPC->m_pParty))
        return;
    if (dwJID == pPC->GetJID())
        return;
    GetSingleton_CPartyManager();
    PartyManager_RemoveMember(dwJID, pPC->m_pParty, PARTY_LEAVE_KICKED);
}

void GObjPC_OnPartyMatchingReqA(CGObjPC* pPC, CMsg* pMsg)
{
    GetSingleton_CPartyManager();
    WORD wResult = PartyManager_Sub5BF560(pMsg, pPC);
    if (wResult != 1)
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_PARTY_MATCHING_A_ACK, wResult);
    }
}

void GObjPC_OnPartyMatchingReqB(CGObjPC* pPC, CMsg* pMsg)
{
    GetSingleton_CPartyManager();
    WORD wResult = PartyManager_Sub5BF570(pMsg, pPC);
    if (wResult != 1)
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_PARTY_MATCHING_B_ACK, wResult);
    }
}

void GObjPC_OnPartyMatchingRelayReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (GObjPC_GetPartyID(pPC))
    {
        GetSingleton_CGame();
        GameMsg_SendBC00(pMsg, MSG_PARTY_MATCHING_B_ACK);
        return;
    }
    DWORD dw1;
    DWORD dw2;
    BYTE byWithInfo;
    *pMsg >> dw1;
    *pMsg >> dw2;
    *pMsg >> byWithInfo;
    CMsg* pRelay = g_pBSNet->AllocMsg(FALSE);
    pRelay->SetOpcode(pMsg->GetOpcode());
    pRelay->WriteBytes(&dw1, 4);
    pRelay->WriteBytes(&dw2, 4);
    pRelay->WriteBytes(&byWithInfo, 1);
    if (byWithInfo == 1)
    {
        sPartyMember member;
        PartyMember_FillFromPC(&member, pPC);
        member.m_Info.Write(pRelay, PARTY_MEMBER_ALL);
    }
    if (pMsg->GetUnreadSize())
        pRelay->CopyPayloadFrom(pMsg, 1);
    GetSingleton_CGame();
    GameMsg_SendBC00(pRelay, MSG_PARTY_MATCHING_B_ACK);
    pRelay->SkipRemaining();
    g_pBSNet->ReleaseMsg(pRelay);
}

WORD GObjPC_CheckGuildCreate(CGObjPC* pPC, DWORD* pdwPenalty)
{
    if (pPC->m_pLifeState[4] == 1)
        return GUILD_ERROR_STATE;
    if (pPC->GetLifeState() != 1)
        return GUILD_ERROR_DEAD;
    if (pPC->GetLevel() < GUILD_MIN_LEVEL)
        return GUILD_ERROR_LEVEL;
    if (((CInstancePC*)pPC->m_pRecord)->RemainGold < GUILD_CREATE_GOLD)
        return GUILD_ERROR_GOLD;
    if (pPC->GetJobState() != JOB_STATE_NONE)
        return GUILD_ERROR_JOB;
    CGObjCharEntry* pEntry =
        GObjServiceSet_FindEntry(PC_ServiceSet(pPC), TIMED_JOB_PENALTY, TIMED_JOB_GUILD_PENALTY);
    if (!pEntry)
        return pPC->m_pGuildMember ? GUILD_ERROR_IN_GUILD : 1;
    GS_DATETIME now;
    DateTime_GetCurrent(&now);
    GS_DATETIME end;
    DateTime_FromTime(&end, GObjCharEntry_GetTime(pEntry));
    int nSpan;
    DateTime_Diff(&nSpan, &end, &now);
    *pdwPenalty = nSpan < 0 ? 0 : nSpan;
    return GUILD_ERROR_PENALTY;
}

WORD GObjPC_CheckGuildInvitee(CGObjPC* pTarget, CGObjPC* pInviter)
{
    BYTE* pState = pTarget->m_pLifeState;
    if (pState[4] == 1 || pState[6])
        return GUILD_ERROR_BUSY;
    if (pTarget->GetLifeState() != 1)
        return GUILD_ERROR_INVALID;
    if (GObjServiceSet_HasEntry(PC_ServiceSet(pTarget), TIMED_JOB_PENALTY,
                                TIMED_JOB_GUILD_PENALTY) == 1)
        return GUILD_ERROR_JOIN_PENALTY;
    if (pTarget->m_pGuildMember)
    {
        DWORD dwInviterGuild = GObjPC_GetGuildID(pInviter);
        return GObjPC_GetGuildID(pTarget) != dwInviterGuild ? GUILD_ERROR_IN_GUILD
                                                            : GUILD_ERROR_SAME_GUILD;
    }
    return pTarget->GetJobState() != JOB_STATE_NONE ? GUILD_ERROR_TARGET_JOB : 1;
}

void GObjPC_OnGuildCreateReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwPenalty = 0;
    WORD wResult = GObjPC_CheckGuildCreate(pPC, &dwPenalty);
    if (wResult == GUILD_ERROR_PENALTY)
    {
        pMsg->SkipRemaining();
        CMsg* pAck = pPC->AllocMsgForPeer(MSG_GUILD_CREATE_ACK);
        BYTE byResult = 2;
        pAck->WriteBytes(&byResult, 1);
        pAck->WriteBytes(&wResult, 2);
        pAck->WriteBytes(&dwPenalty, 4);
        pPC->SendMsgToPeer(pAck);
        return;
    }
    if (wResult != 1)
    {
        SendRefused(pPC, pMsg, MSG_GUILD_CREATE_ACK, wResult);
        return;
    }
    DWORD dwNPCID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwNPCID) != 1 ||
        !GObjChar_HasInteraction(pNPC, NPC_INTERACTION_GUILD))
    {
        GObjPC_SendError(pPC, MSG_GUILD_CREATE_ACK, GUILD_ERROR_INVALID);
        return;
    }
    std::string strName;
    *pMsg >> strName;
    if (strName.size() - 2 > 10)
    {
        SendRefused(pPC, pMsg, MSG_GUILD_CREATE_ACK, GUILD_ERROR_NAME_LENGTH);
        return;
    }
    std::string strResult;
    if (GetSingleton_CShardDB()->CheckSqlInjection(strName, strResult) == 1)
    {
        GObjPC_SendError(pPC, MSG_GUILD_CREATE_ACK, GUILD_ERROR_INVALID);
        return;
    }
    GetSingleton_CGuildManager();
    wResult = GuildManager_CreateGuild(pPC, &strName);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_GUILD_CREATE_ACK, wResult);
}

void GObjPC_OnGuildInviteReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID;
    *pMsg >> dwTargetID;
    CGuildCommon* pGuild = PC_Guild(pPC);
    if (!pGuild)
        return;
    if (!Guild_HasPermission(PC_CharID(pPC), pGuild, GUILD_PERMISSION_INVITE))
    {
        GObjPC_SendError(pPC, MSG_GUILD_INVITE_ACK, GUILD_ERROR_PERMISSION);
        return;
    }
    if (dwTargetID == pPC->m_dwGameID)
        return;
    if (pGuild->IsMemberCountFull())
    {
        GObjPC_SendError(pPC, MSG_GUILD_INVITE_ACK, GUILD_ERROR_FULL);
        return;
    }
    if (GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
    {
        DWORD dwGuildID = GObjPC_GetGuildID(pPC);
        if (!GetSingleton_CSiegeFortressMgr()->Sub635470(dwGuildID))
        {
            GObjPC_SendError(pPC, MSG_GUILD_INVITE_ACK, GUILD_ERROR_SIEGE_INVITE);
            return;
        }
    }
    CGObjChar* pTarget = NULL;
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, &pTarget, TARGET_FILTER_PLAYER);
    if (wResult == 1)
    {
        if (!pTarget->IsPC())
        {
            wResult = GUILD_ERROR_INVALID;
        }
        else
        {
            wResult = GObjPC_CheckGuildInvitee((CGObjPC*)pTarget, pPC);
            if (wResult == 1)
            {
                GetSingleton_CGuildManager();
                wResult = GuildManager_Invite(pPC, (CGObjPC*)pTarget, PC_Guild(pPC));
                if (wResult == 1)
                    return;
                pMsg->SkipRemaining();
            }
        }
    }
    GObjPC_SendError(pPC, MSG_GUILD_INVITE_ACK, wResult);
}

void GObjPC_OnGuildLeaveReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (!pPC->m_pGuildMember)
        return;
    if (!PC_PassesSiegeGuild(GObjPC_GetGuildID(pPC)))
    {
        SendRefused(pPC, pMsg, MSG_GUILD_LEAVE_ACK, GUILD_ERROR_SIEGE_LEAVE);
        return;
    }
    DWORD dwNPCID;
    *pMsg >> dwNPCID;
    CGObjChar* pNPC = NULL;
    if (GObjChar_FindTarget(dwNPCID, pPC, &pNPC, TARGET_FILTER_NPC) != 1)
    {
        GObjPC_SendError(pPC, MSG_GUILD_LEAVE_ACK, GUILD_ERROR_INVALID);
        return;
    }
    // The master cannot leave (no answer).
    if (PC_Guild(pPC)->IsMemberMaster(PC_CharID(pPC)) == 1)
        return;
    CGuildMember* pMember = PC_Guild(pPC)->FindMember(PC_CharID(pPC));
    if (!pMember)
        return;
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_RemoveMember(pPC, pMember, GUILD_REMOVE_LEAVE);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_GUILD_LEAVE_ACK, wResult);
}

void GObjPC_OnGuildKickReq(CGObjPC* pPC, CMsg* pMsg)
{
    CGuildCommon* pGuild = PC_Guild(pPC);
    if (!pGuild)
        return;
    if (!Guild_HasPermission(PC_CharID(pPC), pGuild, GUILD_PERMISSION_KICK))
    {
        GObjPC_SendError(pPC, MSG_GUILD_KICK_ACK, GUILD_ERROR_PERMISSION);
        return;
    }
    std::string strName;
    *pMsg >> strName;
    CGuildMember* pMember = Guild_FindMemberByName(strName.c_str(), PC_Guild(pPC));
    if (!pMember)
        return;
    if (!PC_PassesSiegeGuild(GObjPC_GetGuildID(pPC)))
    {
        SendRefused(pPC, pMsg, MSG_GUILD_KICK_ACK, GUILD_ERROR_SIEGE_KICK);
        return;
    }
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_RemoveMember(pPC, pMember, GUILD_REMOVE_KICK);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_GUILD_KICK_ACK, wResult);
}

void GObjPC_OnGuildDisbandReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (!pPC->m_pGuildMember)
        return;
    // BUG(GS-834): the refusals before the NPC check go out with the opcode of the kick answer.
    if (!PC_Guild(pPC)->IsMemberMaster(PC_CharID(pPC)))
    {
        GObjPC_SendError(pPC, MSG_GUILD_KICK_ACK, GUILD_ERROR_PERMISSION);
        return;
    }
    if (Guild_Sub5C5730(PC_Guild(pPC)))
    {
        SendRefused(pPC, pMsg, MSG_GUILD_KICK_ACK, GUILD_ERROR_DISBAND);
        return;
    }
    // Without the siege test of the other requests: sub_635470 decides alone.
    CSiegeFortressMgr* pSiegeMgr = GetSingleton_CSiegeFortressMgr();
    if (!pSiegeMgr->Sub635470(GObjPC_GetGuildID(pPC)))
    {
        SendRefused(pPC, pMsg, MSG_GUILD_KICK_ACK, GUILD_ERROR_SIEGE_DISBAND);
        return;
    }
    DWORD dwNPCID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwNPCID) != 1 ||
        !GObjChar_HasInteraction(pNPC, NPC_INTERACTION_GUILD))
    {
        GObjPC_SendError(pPC, MSG_GUILD_DISBAND_ACK, GUILD_ERROR_INVALID);
        return;
    }
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_Disband(pPC);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_GUILD_DISBAND_ACK, wResult);
}

BOOL GObjPC_IsTradeCloseError(WORD wError)
{
    return wError == 2 || wError == 3 || wError == 5 || wError == 0x181B || wError == 0x1825 ||
           wError == 0x181F || wError == 0x1820 || wError == 0x1823 || wError == 0x1841 ||
           wError == 0x1811 || wError == 0x181C;
}

void GObjPC_OnTradeReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (GObjPC_4F0A00(pPC, 1) == 1)
    {
        pMsg->SkipRemaining();
        return;
    }
    if (pPC->QB_IsBlocked(QB_BLOCK_TRADE))
    {
        SendRefused(pPC, pMsg, MSG_TRADE_REQUEST_ACK, TRADE_ERROR_BLOCKED);
        return;
    }
    GObjPC_Slot426(pPC);
    DWORD dwTargetID;
    *pMsg >> dwTargetID;
    if (dwTargetID == pPC->m_dwGameID)
    {
        SendRefused(pPC, pMsg, MSG_TRADE_REQUEST_ACK, 3);
        return;
    }
    CGObjChar* pTarget = Game_FindObjectByID(dwTargetID);
    if (!pTarget || !pTarget->IsPC())
    {
        SendRefused(pPC, pMsg, MSG_TRADE_REQUEST_ACK, 3);
        return;
    }
    if (!GObjPC_CanStartTrade(pPC))
    {
        BYTE* pState = pPC->m_pLifeState;
        if (pPC->GetLifeState() != 1 || pState[7] == 1)
        {
            SendRefused(pPC, pMsg, MSG_TRADE_REQUEST_ACK, TRADE_ERROR_CANNOT);
            return;
        }
        BYTE byState = pState[6];
        if (byState == 2 || byState == 7)
        {
            SendRefused(pPC, pMsg, MSG_TRADE_REQUEST_ACK, TRADE_ERROR_STALL);
            return;
        }
        if (byState != 1)
        {
            SendRefused(pPC, pMsg, MSG_TRADE_REQUEST_ACK, TRADE_ERROR_CANNOT);
            return;
        }
        // A trade is running already: with the same player nothing happens, another trade is
        // cancelled first (its answer read from a message of its own).
        if (!pPC->m_dwTradeID)
            BSAssertFail();
        DWORD dwTradeID = pPC->m_dwTradeID;
        if (GetSingleton_CTradeMgr()->IsParticipant(dwTradeID, dwTargetID) == 1)
            return;
        CMsg msgCancel;
        GObjPC_OnTradeCancelReq(pPC, &msgCancel);
    }

    float vTo[3];
    vTo[0] = GObjChar_GetPlacePos(pPC)[0];
    vTo[1] = GObjChar_GetPlacePos(pPC)[1];
    vTo[2] = GObjChar_GetPlacePos(pPC)[2];
    float vFrom[3];
    vFrom[0] = GObjChar_GetPlacePos(pTarget)[0];
    vFrom[1] = GObjChar_GetPlacePos(pTarget)[1];
    vFrom[2] = GObjChar_GetPlacePos(pTarget)[2];
    WORD wRegion;
    WORD wTargetRegion;
    const WORD* pRegion = pPC->GetRegionID(&wRegion);
    const WORD* pTargetRegion = pTarget->GetRegionID(&wTargetRegion);
    float vOffset[3];
    Region_GetOffset(vOffset, vTo, vFrom, pTargetRegion, pRegion);
    if (!(Vec3_Length(vOffset) < TRADE_MAX_DISTANCE))
    {
        SendRefused(pPC, pMsg, MSG_TRADE_REQUEST_ACK, 4);
        return;
    }
    DWORD dwTradeID = 0;
    WORD wResult = GetSingleton_CTradeMgr()->OpenTradeSession(pPC, dwTargetID, &dwTradeID);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_TRADE_REQUEST_ACK, wResult);
}

void GObjPC_OnTradeConfirmReq(CGObjPC* pPC, CMsg* pMsg)
{
    GObjPC_Slot426(pPC);
    WORD wResult = GetSingleton_CTradeMgr()->ConfirmTrade(pPC);
    PC_FinishTradeStep(pPC, pMsg, MSG_TRADE_CONFIRM_ACK, wResult);
}

void GObjPC_OnTradeExchangeReq(CGObjPC* pPC, CMsg* pMsg)
{
    GObjPC_Slot426(pPC);
    WORD wResult = GetSingleton_CTradeMgr()->Exchange(pPC);
    PC_FinishTradeStep(pPC, pMsg, MSG_TRADE_EXCHANGE_ACK, wResult);
}

void GObjPC_OnTradeCancelReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTradeID = pPC->m_dwTradeID;
    WORD wResult = GetSingleton_CTradeMgr()->CloseTradeSession(pPC->m_dwGameID, dwTradeID,
                                                               TRADE_ERROR_CANCELLED);
    if (wResult == 1)
        SendOk(pPC, MSG_TRADE_CANCEL_ACK);
    else
        SendRefused(pPC, pMsg, MSG_TRADE_CANCEL_ACK, wResult);
}

void GObjPC_OnMasteryReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwMasteryID;
    BYTE byValue;
    *pMsg >> dwMasteryID;
    *pMsg >> byValue;
    if (pPC->m_SkillBlock.RaiseMastery(dwMasteryID, byValue) == 1)
        pPC->NotifyRelations(NOTIFY_SKILLS);
}

void GObjPC_OnBerserkReq(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byKind;
    *pMsg >> byKind;
    if (pPC->GetBodyMode() == BODY_MODE_BERSERK)
    {
        GObjPC_SendError(pPC, MSG_BERSERK_ACK, 4);
        return;
    }
    if (byKind == 0)
    {
        GObjPC_SendError(pPC, MSG_BERSERK_ACK, 3);
        return;
    }
    if (byKind == 1)
    {
        DWORD dwType = SkillBlock_GetRunningSkillType(&pPC->m_SkillBlock);
        if (dwType == 1 || dwType == 2 || dwType == 3 || dwType == 4)
        {
            GObjPC_SendError(pPC, MSG_BERSERK_ACK, 5);
            return;
        }
        if (pPC->GetBodyMode() == BODY_MODE_6 || pPC->GetBodyMode() == BODY_MODE_7)
        {
            GObjPC_SendError(pPC, MSG_BERSERK_ACK, 5);
            return;
        }
        if (pPC->GetBodyMode() == BODY_MODE_1)
        {
            GObjPC_SendError(pPC, MSG_BERSERK_ACK, 3);
            return;
        }
    }
    if (((CInstancePC*)pPC->m_pRecord)->RemainHwanCount < BERSERK_GAUGE_FULL)
    {
        GObjPC_SendError(pPC, MSG_BERSERK_ACK, 1);
        return;
    }
    if (pPC->GetBodyMode() == BODY_MODE_3 || pPC->GetBodyMode() == BODY_MODE_4)
    {
        GObjPC_SendError(pPC, MSG_BERSERK_ACK, 3);
        return;
    }
    if (byKind != 1)
    {
        BSAssertFail();
        pPC->SetBodyMode(byKind, 0xFF, 0.0f, 0);
        return;
    }
    pPC->m_SkillBlock.EndBuffsByFlags(4, NULL);
    GObjPC_4E4D00(pPC, -5, 0);
    float fTime = pPC->m_Param.GetValue(PARAM_BERSERK_TIME);
    float fBonus = pPC->m_Param.GetValue(PARAM_BERSERK_TIME_BONUS);
    if (fBonus >= 0.0f && (fBonus >= 100.0 || fBonus != 0.0f))
        fTime = pPC->m_Param.GetValue(PARAM_BERSERK_TIME_BONUS) + fTime;
    pPC->SetBodyMode(1, 0, fTime, 0);
}

BOOL GObjPC_IsFMarketAllowed(CGObjPC* pPC)
{
    void* pController = pPC->m_WorldContext.m_pController;
    if (!pController)
    {
        BSAssertFail();
        return FALSE;
    }
    return WorldContextController_Slot7(pController, pPC);
}

BOOL GObjPC_IsFMarketOwner(CGObjPC* pPC)
{
    CFleaMarket* pMarket = PC_GetStall(pPC);
    return pMarket && GObjPC_StateBlock(pPC)[6] == FMARKET_STATE_OWNER &&
           pMarket->m_pOwner == pPC;
}

WORD GObjPC_CanEnterFMarket(CGObjPC* pOwner, CGObjPC* pVisitor)
{
    CFleaMarket* pMarket = PC_GetStall(pOwner);
    if (pMarket && GObjPC_IsFMarketOwner(pOwner))
        return pMarket->CanEnter(pVisitor);
    return 3;
}

void GObjPC_CloseOwnFMarket(CGObjPC* pPC, WORD wError)
{
    if (!GObjPC_IsFMarketOwner(pPC))
        return;
    GetSingleton_CFMarketManager()->Close(pPC->m_dwGameID, wError);
    GObjPC_StateBlock(pPC)[6] = FMARKET_STATE_NONE;
    DWORD dwKind;
    __int64 nValue = 0;
    switch (wError)
    {
    case FMARKET_CLOSE_LEAVE_WORLD:
        dwKind = 2;
        break;
    case FMARKET_CLOSE_BY_OWNER:
        dwKind = 1;
        break;
    case FMARKET_CLOSE_SOLD_OUT:
        dwKind = 4;
        break;
    default:
        dwKind = 0;
        nValue = wError;
        break;
    }
    GetSingleton_CLogBuilder()->LogItem(pPC, NULL, LOG_OP_FMARKET_CLOSE, 0xFF, 0xFF, dwKind,
                                        nValue, NULL, NULL, 0);
}

void GObjPC_SetFMarket(CGObjPC* pPC, CFleaMarket* pMarket, BOOL bOwner)
{
    pPC->m_pStall = pMarket;
    if (pMarket)
    {
        if (bOwner == 1)
        {
            GObjPC_StateBlock(pPC)[6] = FMARKET_STATE_OWNER;
            GStorage_ProtectItemsFromPenaltyDrop(&pPC->m_Inventory, 1);
        }
        else
        {
            GObjPC_StateBlock(pPC)[6] = FMARKET_STATE_VISITOR;
        }
    }
    else
    {
        if (bOwner == 1)
            GStorage_ProtectItemsFromPenaltyDrop(&pPC->m_Inventory, 0);
        GObjPC_StateBlock(pPC)[6] = FMARKET_STATE_NONE;
    }
}

void GObjPC_LeaveFMarket(CGObjPC* pPC)
{
    CFleaMarket* pMarket = PC_GetStall(pPC);
    if (!pMarket)
        return;
    pMarket->RemoveParticipant(pPC);
    GObjPC_SetFMarket(pPC, NULL, GObjPC_StateBlock(pPC)[6] == FMARKET_STATE_OWNER);
}

void GObjPC_OnFMarketOpenReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (GObjPC_4F0A00(pPC, 1) == 1)
    {
        pMsg->SkipRemaining();
        return;
    }
    if (pPC->QB_IsBlocked(QB_BLOCK_FMARKET))
    {
        SendRefused(pPC, pMsg, MSG_FMARKET_OPEN_ACK, FMARKET_ERROR_BLOCKED);
        return;
    }
    if (!GObjPC_IsFMarketAllowed(pPC))
    {
        SendRefused(pPC, pMsg, MSG_FMARKET_OPEN_ACK, FMARKET_ERROR_NOT_HERE);
        return;
    }
    BYTE* pState = GObjPC_StateBlock(pPC);
    if (pState[0x0E])
    {
        SendRefused(pPC, pMsg, MSG_FMARKET_OPEN_ACK, FMARKET_ERROR_RIDING);
        return;
    }
    if (pState[0x0C] == 2)
    {
        SendRefused(pPC, pMsg, MSG_FMARKET_OPEN_ACK, FMARKET_ERROR_STATE_C);
        return;
    }
    if (pPC->GetJobState() != JOB_STATE_NONE)
    {
        SendRefused(pPC, pMsg, MSG_FMARKET_OPEN_ACK, FMARKET_ERROR_JOB);
        return;
    }
    if (pPC->GetMotionState() == MOTION_STATE_SIT)
        pPC->ChangeMotion(MOTION_STATE_SIT);
    GObjPC_Slot426(pPC);
    CFleaMarket* pMarket = NULL;
    WORD wResult = GetSingleton_CFMarketManager()->Open(pPC, pMsg, &pMarket);
    if (wResult != 1)
    {
        SendRefused(pPC, pMsg, MSG_FMARKET_OPEN_ACK, wResult);
        return;
    }
    GObjPC_SetFMarket(pPC, pMarket, 1);
    SendOk(pPC, MSG_FMARKET_OPEN_ACK);
    GetSingleton_CLogBuilder()->LogItem(pPC, NULL, LOG_OP_FMARKET_OPEN, 0xFF, 0xFF, 0, 0, NULL,
                                        NULL, 0);
}

void GObjPC_OnFMarketChangeReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (!GObjPC_IsFMarketOwner(pPC))
    {
        SendRefused(pPC, pMsg, MSG_FMARKET_CHANGE_ACK, FMARKET_ERROR_CLOSED);
        return;
    }
    CMsg* pAns = GameMsg_Alloc(MSG_FMARKET_CHANGE_ACK);
    CFleaMarket* pMarket = PC_GetStall(pPC);
    WORD wResult = pMarket->OnChangeRequest(pMsg, pAns);
    if (wResult == 1)
    {
        pMarket->BroadcastToParticipants(pAns);
        return;
    }
    pMsg->SkipRemaining();
    g_pBSNet->ReleaseMsg(pAns);
    GObjPC_SendError(pPC, MSG_FMARKET_CHANGE_ACK, wResult);
}

void GObjPC_OnSkippedReq(CGObjPC* /*pPC*/, CMsg* pMsg)
{
    pMsg->SkipRemaining();
}

void GObjPC_OnFMarketEnterReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (GObjPC_4F0A00(pPC, 1) == 1)
    {
        pMsg->SkipRemaining();
        return;
    }
    if (pPC->QB_IsBlocked(QB_BLOCK_FMARKET))
    {
        // BUG(GS-832): the refusal goes out with the opcode of the open answer.
        SendRefused(pPC, pMsg, MSG_FMARKET_OPEN_ACK, FMARKET_ERROR_BLOCKED2);
        return;
    }
    DWORD dwTargetID = 0;
    CGObjChar* pTarget = NULL;
    WORD wResult;
    if (!GObjPC_IsFMarketAllowed(pPC))
    {
        wResult = FMARKET_ERROR_NOT_HERE;
    }
    else
    {
        *pMsg >> dwTargetID;
        wResult = GObjChar_FindTarget(dwTargetID, pPC, &pTarget, TARGET_FILTER_FMARKET);
        if (wResult == 1)
        {
            float vTo[3];
            vTo[0] = GObjChar_GetPlacePos(pTarget)[0];
            vTo[1] = GObjChar_GetPlacePos(pTarget)[1];
            vTo[2] = GObjChar_GetPlacePos(pTarget)[2];
            float vFrom[3];
            vFrom[0] = GObjChar_GetPlacePos(pPC)[0];
            vFrom[1] = GObjChar_GetPlacePos(pPC)[1];
            vFrom[2] = GObjChar_GetPlacePos(pPC)[2];
            WORD wTargetRegion;
            WORD wRegion;
            const WORD* pTargetRegion = pTarget->GetRegionID(&wTargetRegion);
            const WORD* pRegion = pPC->GetRegionID(&wRegion);
            float vOffset[3];
            Region_GetOffset(vOffset, vTo, vFrom, pRegion, pTargetRegion);
            CGObjPC* pOwner = (CGObjPC*)pTarget;
            if (Vec3_Length(vOffset) > FMARKET_MAX_DISTANCE)
            {
                wResult = 4;
            }
            else if (!pTarget->IsPC())
            {
                wResult = 3;
            }
            else if (!GObjPC_IsFMarketOwner(pOwner) ||
                     GObjPC_CanEnterFMarket(pOwner, pPC) != 1)
            {
                wResult = FMARKET_ERROR_CLOSED;
            }
            else
            {
                GObjPC_Slot426(pPC);
                if (GObjPC_StateBlock(pPC)[6] || pPC->m_pStall)
                    BSAssertFail();
                CFleaMarket* pMarket = PC_GetStall(pOwner);
                if (!pMarket)
                    BSAssertFail();
                wResult = pMarket->AddParticipant(pPC);
                if (wResult == 1)
                {
                    GObjPC_SetFMarket(pPC, pMarket, 0);
                    CMsg* pAck = pPC->AllocMsgForPeer(MSG_FMARKET_ENTER_ACK);
                    BYTE byOk = 1;
                    pAck->WriteBytes(&byOk, 1);
                    pMarket->WriteInfo(pAck, pPC);
                    pPC->SendMsgToPeer(pAck);
                    return;
                }
            }
        }
    }
    SendRefused(pPC, pMsg, MSG_FMARKET_ENTER_ACK, wResult);
}

void GObjPC_OnFMarketLeaveReq(CGObjPC* pPC, CMsg* /*pMsg*/)
{
    if (GObjPC_StateBlock(pPC)[6] != FMARKET_STATE_VISITOR)
    {
        GObjPC_SendError(pPC, MSG_FMARKET_LEAVE_ACK, FMARKET_ERROR_NOT_IN);
        GObjPC_Disconnect(pPC, 4);
        return;
    }
    if (!pPC->m_pStall)
    {
        GObjPC_SendError(pPC, MSG_FMARKET_LEAVE_ACK, FMARKET_ERROR_NOT_IN);
        return;
    }
    GObjPC_LeaveFMarket(pPC);
    SendOk(pPC, MSG_FMARKET_LEAVE_ACK);
}

// sub_5165F0 (player in eax; part 42): the character of the publisher the first own relation of
// the player observes (the selected target), NULL when it observes none. A player without
// relations asserts twice and crashes on the NULL relation.
CGObj* GObjChar_GetFirstTarget(CGObjPC* pPC)
{
    if (pPC->m_RelationMgr.m_vecRelation.empty())
        BSAssertFail();
    CGObjRelation* pRelation = pPC->m_RelationMgr.GetRelation(0);
    CPublisher* pPublisher = pRelation->m_pPublisher;
    if (pPublisher)
        return pPublisher->m_pOwner;
    return NULL;
}

// sub_516670 (__thiscall player; part 42): the menu entry the player chose in the talk with his
// target NPC. The BYTE goes to the unaligned DWORD +0x201D of the player. With a running menu
// event (+0x2028) the target hears (event, 2, player); otherwise entry 5 and later select the
// entries of the list +0x2194 (the target hears (entry DWORD +4, 0, player)). Without an NPC
// target or for an entry out of range the menu ends.
void GObjPC_OnTalkMenuSelectReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwChoice = pMsg->ReadForwardOnly<BYTE>();
    *(DWORD*)((BYTE*)pPC + 0x201D) = dwChoice;
    CGObj* pTarget = GObjChar_GetFirstTarget(pPC);
    if (!pTarget || !pTarget->IsNPCNPC())
    {
        GObjPC_TerminateMenu(pPC);
        return;
    }
    DWORD dwMenuEvent = pPC->m_adw2018[4];
    if (dwMenuEvent)
    {
        pTarget->RaiseEventSingle(dwMenuEvent, 2, (DWORD)pPC);
        return;
    }
    size_t nCount = pPC->m_lst2194.size();
    if (!nCount || dwChoice - 5 > nCount - 1)
    {
        GObjPC_TerminateMenu(pPC);
        return;
    }
    int nIndex = (int)dwChoice - 5;
    int i = 0;
    for (std::list<PC_LIST2194_ENTRY>::iterator it = pPC->m_lst2194.begin();
         it != pPC->m_lst2194.end(); ++it, ++i)
    {
        if (i > nIndex)
            return;
        if (i == nIndex)
        {
            pTarget->RaiseEventSingle(it->adw[1], 0, (DWORD)pPC);
            return;
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Part 42

// sub_5167D0 (player in esi, request pushed): the quest of the ID goes to the quest manager of
// the player (sub_571B80; no answer here).
void GObjPC_OnQuestReq5167D0(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwQuestID;
    *pMsg >> dwQuestID;
    QuestMgr_Sub571B80(&pPC->m_QuestManager, dwQuestID);
}

// sub_516870 (__thiscall player): the bits of the QWORD go into QuestData1 of the player's
// QEVENT_GUIDE quest (stored at once; 0xB1EA {1, the bits}); without the quest {2, 0x5C01}.
void GObjPC_OnEventGuideReq(CGObjPC* pPC, CMsg* pMsg)
{
    unsigned __int64 nBits;
    *pMsg >> nBits;
    CMsg* pAck = pPC->AllocMsgForPeer(0xB1EA);
    const BYTE* pQuest = QuestManager_FindQuestByName("QEVENT_GUIDE", GetSingleton_CQuestManager());
    PC_QUEST_DATA_HEAD* pData = NULL;
    if (pQuest)
        pData = (PC_QUEST_DATA_HEAD*)QuestMgr_FindQuestData(&pPC->m_QuestManager,
                                                            *(const DWORD*)(pQuest + 4));
    BYTE byResult;
    WORD wLen;
    if (pData)
    {
        pData->nQuestData1 |= nBits;
        PCQuest_StoreQuestData(pData);
        byResult = 1;
        pAck->WriteBytes(&byResult, 1);
        wLen = 8;
    }
    else
    {
        *(DWORD*)&nBits = 0x5C01;
        byResult = 2;
        pAck->WriteBytes(&byResult, 1);
        wLen = 2;
    }
    pAck->WriteBytes(&nBits, wLen);
    pPC->SendMsgToPeer(pAck);
}

void GObjPC_OnSkillRestoreReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwRefItemID;
    DWORD dwValue;
    BYTE byValue;
    *pMsg >> dwRefItemID;
    *pMsg >> dwValue;
    *pMsg >> byValue;
    const BYTE* pRef = GameReferenceData_FindObj(GetSingleton_CGameReferenceData(), dwRefItemID);
    if (!pRef)
        return;
    int nKind = GetRestoreKind(RefObj_GetCodeName(pRef));
    if (!nKind)
        return;
    WORD wResult = pPC->m_SkillBlock.WithdrawSkill(RefObj_GetCodeName(pRef), dwValue, byValue,
                                                   (DWORD)nKind);
    if (wResult != SKILL_RESULT_POSTED)
        SendRestoreError(pPC, MSG_SKILL_RESTORE_ACK, wResult);
}

void GObjPC_OnSkillRestore2Req(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwRefItemID;
    DWORD dwValue;
    BYTE byValue;
    *pMsg >> dwRefItemID;
    *pMsg >> dwValue;
    *pMsg >> byValue;
    const BYTE* pRef = GameReferenceData_FindObj(GetSingleton_CGameReferenceData(), dwRefItemID);
    if (!pRef)
        return;
    int nKind = GetRestoreKind(RefObj_GetCodeName(pRef));
    if (!nKind)
        return;
    WORD wResult = pPC->m_SkillBlock.WithdrawMastery((DWORD)nKind, RefObj_GetCodeName(pRef),
                                                     dwValue, byValue);
    if (wResult == SKILL_RESULT_POSTED)
        pPC->NotifyRelations(NOTIFY_SKILLS);
    else
        SendRestoreError(pPC, MSG_SKILL_RESTORE2_ACK, wResult);
}

void GObjPC_OnGuildReqB0FA(CGObjPC* pPC, CMsg* pMsg)
{
    PC_OnGuildNPCRequest(pPC, pMsg, s_ReqB0FA);
}

void GObjPC_OnGuildReqB0F9(CGObjPC* pPC, CMsg* pMsg)
{
    if (GObjPC_4F0A00(pPC, 0) == 1)
    {
        pMsg->SkipRemaining();
        return;
    }
    std::string strName1;
    std::string strName2;
    *pMsg >> strName1 >> strName2;
    std::string strResult;
    if (GetSingleton_CShardDB()->CheckSqlInjection(strName1, strResult) == 1)
        return;
    if (GetSingleton_CShardDB()->CheckSqlInjection(strName2, strResult) == 1)
        return;
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_Sub5C6480(pPC, &strName1, &strName2);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_GUILD_B0F9_ACK, wResult);
}

void GObjPC_OnGuildReqB0FB(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTargetID;
    *pMsg >> dwTargetID;
    CGObjChar* pTarget = NULL;
    if (GObjChar_FindTarget(dwTargetID, pPC, &pTarget, TARGET_FILTER_PLAYER) != 1)
    {
        GObjPC_SendError(pPC, MSG_GUILD_B0FB_ACK, GUILD_ERROR_INVALID);
        return;
    }
    if (GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
    {
        DWORD dwGuildID = GObjPC_GetGuildID(pPC);
        if (!GetSingleton_CSiegeFortressMgr()->Sub635470(dwGuildID))
        {
            GObjPC_SendError(pPC, MSG_GUILD_B0FB_ACK, GUILD_ERROR_SIEGE_B0FB);
            return;
        }
        // The target is used as a player whatever object the ID found.
        dwGuildID = GObjPC_GetGuildID((CGObjPC*)pTarget);
        if (!GetSingleton_CSiegeFortressMgr()->Sub635470(dwGuildID))
        {
            GObjPC_SendError(pPC, MSG_GUILD_B0FB_ACK, GUILD_ERROR_SIEGE_B0FB);
            return;
        }
    }
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_CheckAllianceInvite(pPC, dwTargetID);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_GUILD_B0FB_ACK, wResult);
}

void GObjPC_OnGuildReqB0FD(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwGuildID = pMsg->ReadForwardOnly<DWORD>();
    if (GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
    {
        DWORD dwOwnGuildID = GObjPC_GetGuildID(pPC);
        if (!GetSingleton_CSiegeFortressMgr()->Sub635470(dwOwnGuildID) ||
            !GetSingleton_CSiegeFortressMgr()->Sub635470(dwGuildID))
        {
            GObjPC_SendError(pPC, MSG_GUILD_B0FD_ACK, GUILD_ERROR_SIEGE_B0FD);
            return;
        }
    }
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_Sub5C67A0(pPC, dwGuildID);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_GUILD_B0FD_ACK, wResult);
}

void GObjPC_OnGuildReqB103(CGObjPC* pPC, CMsg* pMsg)
{
    CGObjChar* pNPC;
    if (!PC_FindGuildNPC(pPC, pMsg, &pNPC))
    {
        GObjPC_SendError(pPC, MSG_GUILD_B103_ACK, GUILD_ERROR_INVALID);
        return;
    }
    DWORD dwValue;
    *pMsg >> dwValue;
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_Sub5C6900(pPC, dwValue);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_GUILD_B103_ACK, wResult);
}

void GObjPC_OnGuildReqB104(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byCount;
    *pMsg >> byCount;
    GuildValuePairVector vecPair(byCount);
    for (DWORD i = 0; i < byCount; ++i)
    {
        *pMsg >> vecPair[i].first;
        *pMsg >> vecPair[i].second;
    }
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_Sub5C69F0(&vecPair, pPC);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_GUILD_B104_ACK, wResult);
}

void GObjPC_OnGuildReqB105(CGObjPC* pPC, CMsg* pMsg)
{
    PC_OnGuildNPCRequest(pPC, pMsg, s_ReqB105);
}

void GObjPC_OnGuildVoteReq(CGObjPC* pPC, CMsg* pMsg)
{
    CGObjChar* pNPC;
    if (!PC_FindGuildNPC(pPC, pMsg, &pNPC))
    {
        SendRefused(pPC, pMsg, MSG_GUILD_VOTE_ACK, GUILD_ERROR_INVALID);
        return;
    }
    DWORD dwValue;
    BYTE byValue;
    *pMsg >> dwValue;
    *pMsg >> byValue;
    CVoteManager* pVoteMgr = GetSingleton_CVoteManager();
    WORD wResult = pVoteMgr->Vote(dwValue, PC_CharID(pPC), byValue);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_GUILD_VOTE_ACK, wResult);
}

void GObjPC_OnGuildReqB250(CGObjPC* pPC, CMsg* pMsg)
{
    PC_OnGuildNPCRequest(pPC, pMsg, s_ReqB250);
}

void GObjPC_OnGuildReqB251(CGObjPC* pPC, CMsg* pMsg)
{
    PC_OnGuildNPCRequest(pPC, pMsg, s_ReqB251);
}

void GObjPC_OnGuildStorageReq(CGObjPC* pPC, CMsg* pMsg)
{
    CGObjChar* pNPC;
    WORD wResult;
    if (!PC_FindGuildNPC(pPC, pMsg, &pNPC))
    {
        wResult = GUILD_ERROR_INVALID;
    }
    else if (!pPC->m_pGuildMember)
    {
        wResult = GUILD_ERROR_NO_GUILD;
    }
    else if (Guild_GetLevel(PC_Guild(pPC)) < 2)
    {
        wResult = GUILD_ERROR_GUILD_LEVEL;
    }
    else
    {
        // Only the member that holds the guild lock opens the storage.
        CGuildMember* pLock = PC_Guild(pPC)->m_pLockMember;
        if (!pLock || (__int64)pLock->GetCharID() != pPC->GetID64())
        {
            wResult = GUILD_ERROR_NOT_LOCKER;
        }
        else
        {
            wResult = ((CGObjNPCNPC*)pNPC)->OnAvatarStorageRequest(pPC);
            if (wResult == 1)
                return;
        }
    }
    SendRefused(pPC, pMsg, MSG_GUILD_STORAGE_ACK, wResult);
}

void GObjPC_OnGuildReqB256(CGObjPC* pPC, CMsg* pMsg)
{
    if (!pPC->m_pGuildMember)
    {
        SendRefused(pPC, pMsg, MSG_GUILD_B256_ACK, GUILD_ERROR_NO_GUILD);
        return;
    }
    DWORD dwValue;
    std::string strText;
    *pMsg >> dwValue;
    *pMsg >> strText;
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_Sub5C7560(&strText, pPC, dwValue);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_GUILD_B256_ACK, wResult);
}

void GObjPC_OnGuildReqB258(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwValue = pMsg->ReadForwardOnly<DWORD>();
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_Sub5C7880(dwValue, pPC);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_GUILD_B258_ACK, wResult);
}

void GObjPC_OnGuildReqB259(CGObjPC* pPC, CMsg* pMsg)
{
    CGObjChar* pNPC;
    if (!PC_FindGuildNPC(pPC, pMsg, &pNPC))
    {
        SendRefused(pPC, pMsg, MSG_GUILD_B259_ACK, GUILD_ERROR_INVALID);
        return;
    }
    BYTE byValue = pMsg->ReadForwardOnly<BYTE>();
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_Sub5C7900(byValue, pPC);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_GUILD_B259_ACK, wResult);
}

void GObjPC_OnGuildReqB0FF(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwValue = pMsg->ReadForwardOnly<DWORD>();
    BYTE byValue = pMsg->ReadForwardOnly<BYTE>();
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_Sub5C7BB0(byValue, pPC, dwValue);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_GUILD_B0FF_ACK, wResult);
}

void GObjPC_OnGuildInfoReq(CGObjPC* pPC, CMsg* pMsg)
{
    CGObjChar* pNPC;
    if (!PC_FindGuildNPC(pPC, pMsg, &pNPC))
    {
        GObjPC_SendError(pPC, MSG_GUILD_INFO_ACK, GUILD_ERROR_INVALID);
        return;
    }
    CGuildCommon* pGuild = PC_Guild(pPC);
    if (!pGuild)
    {
        GObjPC_SendError(pPC, MSG_GUILD_INFO_ACK, GUILD_ERROR_NO_GUILD);
        return;
    }
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_GUILD_INFO_ACK);
    if (!pAck)
    {
        BSAssertFail();
        return;
    }
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    Guild_WriteInfo(pGuild, pAck);
    pPC->SendMsgToPeer(pAck);
}

void GObjPC_OnMessengerReqB302(CGObjPC* pPC, CMsg* pMsg)
{
    std::string strName;
    *pMsg >> strName;
    GetSingleton_CMessengerMgr();
    WORD wResult = Messenger_RequestAddFriend(pPC, strName);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_MESSENGER_B302_ACK, wResult);
}

void GObjPC_OnMessengerReqB304(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwValue = pMsg->ReadForwardOnly<DWORD>();
    GetSingleton_CMessengerMgr();
    WORD wResult = MessengerMgr_Sub5D77D0(pPC, dwValue);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_MESSENGER_B304_ACK, wResult);
}

void GObjPC_OnMessengerReqB309(CGObjPC* pPC, CMsg* pMsg)
{
    if (GObjPC_4F0A00(pPC, 0) == 1)
    {
        pMsg->SkipRemaining();
        return;
    }
    std::string strName1;
    std::string strName2;
    *pMsg >> strName1 >> strName2;
    std::string strResult;
    if (GetSingleton_CShardDB()->CheckSqlInjection(strName1, strResult) == 1)
    {
        GObjPC_SendError(pPC, MSG_MESSENGER_B309_ACK, 2);
        return;
    }
    if (GetSingleton_CShardDB()->CheckSqlInjection(strName2, strResult) == 1)
    {
        GObjPC_SendError(pPC, MSG_MESSENGER_B309_ACK, MESSENGER_ERROR_NAME);
        return;
    }
    GetSingleton_CMessengerMgr();
    WORD wResult = MessengerMgr_Sub5D7890(pPC, &strName1, &strName2);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_MESSENGER_B309_ACK, wResult);
}

void GObjPC_OnGuildMailReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (GObjPC_4F0A00(pPC, 0) == 1)
    {
        pMsg->SkipRemaining();
        return;
    }
    CGuildCommon* pGuild = (CGuildCommon*)pPC->m_pGuildMember;
    if (!pGuild)
    {
        SendRefused(pPC, pMsg, MSG_MESSENGER_MAIL_ACK, MESSENGER_ERROR_NO_GUILD);
        return;
    }
    BYTE byKind;
    *pMsg >> byKind;
    if (byKind == GUILD_MAIL_MEMBERS)
    {
        if (Guild_GetLevel(pGuild) < 3)
        {
            SendRefused(pPC, pMsg, MSG_MESSENGER_MAIL_ACK, MESSENGER_ERROR_LEVEL);
            return;
        }
    }
    else if (byKind == GUILD_MAIL_ANY)
    {
        if (Guild_GetLevel(pGuild) < 4)
        {
            SendRefused(pPC, pMsg, MSG_MESSENGER_MAIL_ACK, MESSENGER_ERROR_LEVEL);
            return;
        }
    }
    else
    {
        SendRefused(pPC, pMsg, MSG_MESSENGER_MAIL_ACK, 5);
        return;
    }
    BYTE byCount;
    *pMsg >> byCount;
    std::string strResult;
    std::string strName;
    std::vector<std::string> vecName;
    vecName.reserve(byCount);
    for (int i = 0; i < byCount; ++i)
    {
        *pMsg >> strName;
        if (GetSingleton_CShardDB()->CheckSqlInjection(strName, strResult) == 1)
        {
            pMsg->SkipRemaining();
            return;
        }
        if (byKind != GUILD_MAIL_MEMBERS || Guild_FindMemberByName(strName.c_str(), pGuild))
            vecName.push_back(strName);
    }
    std::string strText;
    *pMsg >> strText;
    if (GetSingleton_CShardDB()->CheckSqlInjection(strText, strResult) == 1)
        return;
    GetSingleton_CMessengerMgr();
    WORD wResult = MessengerMgr_SendGuildMail(&vecName, pPC, &strText);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_MESSENGER_MAIL_ACK, wResult);
}

void GObjPC_OnMessengerReqB308(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byValue = pMsg->ReadForwardOnly<BYTE>();
    GetSingleton_CMessengerMgr();
    WORD wResult = MessengerMgr_Sub5D79C0(pPC, byValue);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_MESSENGER_B308_ACK, wResult);
}

void GObjPC_OnMessengerReqB30A(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byValue = pMsg->ReadForwardOnly<BYTE>();
    GetSingleton_CMessengerMgr();
    WORD wResult = MessengerMgr_Sub5D7A90(pPC, byValue);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_MESSENGER_B30A_ACK, wResult);
}

void GObjPC_OnGuildWarReq(CGObjPC* pPC, CMsg* pMsg)
{
    std::string strGuildName;
    *pMsg >> strGuildName;
    GUILD_WAR_REQUEST request;
    request.b00 = 0;
    request.bVictoryPointIndex = 0;
    request.dwDuration = 0;
    request.dwLodgedGold = 0;
    GuildWarRequest_ReadFromMsg(request, pMsg);
    GetSingleton_CGuildManager();
    WORD wResult = GuildManager_RequestWar(&strGuildName, pPC, &request);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_GUILD_WAR_ACK, wResult);
}

void GObjPC_OnGuildReqB114(CGObjPC* pPC, CMsg* pMsg)
{
    PC_OnGuildNPCRequest(pPC, pMsg, s_ReqB114);
}

void GObjPC_OnGuildReqB113(CGObjPC* pPC, CMsg* pMsg)
{
    PC_OnGuildNPCRequest(pPC, pMsg, s_ReqB113);
}

// GObjNPC.h: the slot call of the NPC parts.
void GObjPC_GainKillExp(CGObjChar* pPC, CGObjChar* pNPC, DWORD dwDamage, float fRate,
                        int nArg4)
{
    static_cast<CGObjPC*>(pPC)->GainKillExp(pNPC, dwDamage, fRate, nArg4);
}

// ---------------------------------------------------------------------------------------------
// The auto invest setting (part 43)

void GObjPC_SetAutoInvest(CGObjPC* pPC, BYTE byAutoInvest)
{
    CInstancePC* pRecord = PCRecord(pPC);
    if ((byAutoInvest & 1) && pRecord->MaxLevel > 0x13)
        return;
    if (pRecord->AutoInvestExp == byAutoInvest)
        return;
    pRecord->SetColumn(&InstancePCData::AutoInvestExp, byAutoInvest);
    CMsg* pMsg = GameMsg_Alloc(0xB402);
    DWORD dwGameID = pPC->m_dwGameID;
    pMsg->WriteBytes(&dwGameID, 4);
    pMsg->WriteBytes(&byAutoInvest, 1);
    GObj_SendToRegion(pPC, pMsg);
}

void GObjPC_OnAutoInvestReq(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byAutoInvest = pMsg->ReadForwardOnly<BYTE>();
    GObjPC_SetAutoInvest(pPC, byAutoInvest);
}

// ---------------------------------------------------------------------------------------------
// Part 43: the client configuration and the 0x711B relay

void GObjPC_OnClientConfigRequest(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byKind = 0;
    *pMsg >> byKind;
    switch (byKind)
    {
    case 0:
        pPC->m_ClientConfig.Reset(pMsg);
        return;
    case 1:
        pPC->m_ClientConfig.OnSetQuickSlot(pMsg);
        return;
    case 2:
        pPC->m_ClientConfig.OnSetOptions(pMsg);
        return;
    }
    LogPrintf(0x2000001, "Unhandled Client Config Data Msg Type was Detected!!! (%d)", byKind);
    BSAssertFail();
}

void GObjPC_RelayRequest711B(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE abyValue[2] = { 0, 0 };
    *pMsg >> abyValue[0];
    *pMsg >> abyValue[1];
    CMsg* pRelay = g_pBSNet->AllocMsg(FALSE);
    pRelay->SetOpcode(0x711B);
    DWORD dwJID = pPC->GetJID();
    DWORD dwGameID = pPC->m_dwGameID;
    pRelay->WriteBytes(&dwJID, 4);
    pRelay->WriteBytes(&dwGameID, 4);
    pRelay->WriteBytes(&abyValue[0], 1);
    pRelay->WriteBytes(&abyValue[1], 1);
    MainProcess_SendToShardManager(pRelay);
}

// ---------------------------------------------------------------------------------------------
// The whisper block list (part 43)

void GObjPC_OnWhisperBlockReq(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byKind = 0;
    BYTE byResult = 4;
    pPC->GetID64();
    std::string strName;
    WMGR::CWhisperManager* pMgr = &pPC->m_WhisperMgr;
    if (!pMgr)
        BSAssertFail();
    *pMsg >> byKind;
    *pMsg >> strName;
    if (byKind == 1)
    {
        switch (pMgr->AddBlock(strName))
        {
        case 0:
            return;
        case 1:
            byResult = 3;
            break;
        case 2:
            byResult = 1;
            break;
        case 3:
            byResult = 2;
            break;
        default:
            byResult = 4;
            break;
        }
    }
    else if (byKind == 2)
    {
        int nResult = pMgr->DelBlock(strName);
        if (nResult == 0)
            return;
        byResult = (BYTE)(2 * (nResult != 3) + 2);
    }
    else
    {
        BSAssertFail();
    }
    CMsg* pAck = pPC->AllocMsgForPeer(0xB30D);
    pAck->WriteBytes(&byKind, 1);
    pAck->WriteBytes(&byResult, 1);
    pPC->SendMsgToPeer(pAck);
}

void GObjPC_OnCampCreateReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwValue = 0;
    WORD wResult = GObjPC_CheckCreateCamp(pPC, &dwValue);
    if (wResult != 1)
    {
        pMsg->SkipRemaining();
        if (wResult == CAMP_ERROR_CREATE_WAIT)
            SendRefusedWithValue(pPC, MSG_CAMP_CREATE_ACK, wResult, dwValue);
        else
            GObjPC_SendError(pPC, MSG_CAMP_CREATE_ACK, wResult);
        return;
    }
    if (!PC_FindCampNPC(pPC, pMsg))
    {
        GObjPC_SendError(pPC, MSG_CAMP_CREATE_ACK, CAMP_ERROR_INVALID);
        return;
    }
    AssertCampManager();
    wResult = TrainingCampManager_Sub5DEDC0(pPC);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_CAMP_CREATE_ACK, wResult);
}

void GObjPC_OnCampReqB471(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwValue = 0;
    WORD wResult = GObjPC_CheckCampLeaderRequest(pPC, &dwValue);
    if (wResult == CAMP_ERROR_B471_WAIT)
    {
        pMsg->SkipRemaining();
        SendRefusedWithValue(pPC, MSG_CAMP_B471_ACK, wResult, dwValue);
        return;
    }
    if (wResult != 1)
    {
        // BUG(GS-850): the refusal of the check is answered with the create opcode 0xB470.
        SendRefused(pPC, pMsg, MSG_CAMP_CREATE_ACK, wResult);
        return;
    }
    AssertCampManager();
    wResult = TrainingCampManager_Sub5DF140(pPC);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_CAMP_B471_ACK, wResult);
}

void GObjPC_OnCampInviteReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwGameID;
    *pMsg >> dwGameID;
    WORD wResult = GObjPC_CheckCampInvite(pPC, dwGameID);
    if (wResult != 1)
    {
        GObjPC_SendError(pPC, MSG_CAMP_INVITE_ACK, wResult);
        return;
    }
    CGObjChar* pTarget = NULL;
    wResult = GObjChar_FindTarget(dwGameID, pPC, &pTarget, TARGET_FILTER_PLAYER);
    if (wResult != 1)
    {
        GObjPC_SendError(pPC, MSG_CAMP_INVITE_ACK, wResult);
        return;
    }
    if (!pTarget->IsPC())
    {
        GObjPC_SendError(pPC, MSG_CAMP_INVITE_ACK, CAMP_ERROR_INVALID);
        return;
    }
    if (pTarget->GetLevel() > CAMP_TRAINEE_MAX_LEVEL)
    {
        if (pTarget->GetLevel() > CAMP_MENTOR_MAX_LEVEL)
        {
            GObjPC_SendError(pPC, MSG_CAMP_INVITE_ACK, CAMP_ERROR_INVALID);
            return;
        }
        if (pPC->m_pTrainingCamp->IsMentorFull())
        {
            GObjPC_SendError(pPC, MSG_CAMP_INVITE_ACK, CAMP_ERROR_MENTOR_FULL);
            return;
        }
    }
    else if (pPC->m_pTrainingCamp->IsTraineeFull())
    {
        GObjPC_SendError(pPC, MSG_CAMP_INVITE_ACK, CAMP_ERROR_TRAINEE_FULL);
        return;
    }
    CGObjPC* pTargetPC = (CGObjPC*)pTarget;
    wResult = GObjPC_CheckCampJoin(pTargetPC, pPC);
    if (wResult != 1)
    {
        GObjPC_SendError(pPC, MSG_CAMP_INVITE_ACK, wResult);
        return;
    }
    GetSingleton_CTrainingCampManager();
    wResult = TrainingCampManager_Sub5DF8B0(pTargetPC, pPC, pPC->m_pTrainingCamp);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_CAMP_INVITE_ACK, wResult);
}

void GObjPC_OnCampKickReq(CGObjPC* pPC, CMsg* pMsg)
{
    CTrainingCampCommon* pCamp = pPC->m_pTrainingCamp;
    if (!pCamp)
    {
        SendRefused(pPC, pMsg, MSG_CAMP_KICK_ACK, CAMP_ERROR_NO_CAMP);
        return;
    }
    if (!pCamp->IsMemberLeader(PC_CharID(pPC)))
    {
        SendRefused(pPC, pMsg, MSG_CAMP_KICK_ACK, CAMP_ERROR_NOT_LEADER);
        return;
    }
    std::string strName;
    *pMsg >> strName;
    TrainingCampMember* pMember =
        TrainingCamp_FindMemberByName(pPC->m_pTrainingCamp, strName.c_str());
    if (!pMember)
    {
        GObjPC_SendError(pPC, MSG_CAMP_KICK_ACK, CAMP_ERROR_NO_MEMBER);
        return;
    }
    DWORD dwCharID = PC_CharID(pPC);
    if (pMember->GetCharID() == dwCharID)
    {
        GObjPC_SendError(pPC, MSG_CAMP_KICK_ACK, CAMP_ERROR_NOT_LEADER);
        return;
    }
    if (!TrainingCampMember_Sub5DD3F0(pMember))
    {
        GObjPC_SendError(pPC, MSG_CAMP_KICK_ACK, CAMP_ERROR_KICK);
        return;
    }
    GetSingleton_CTrainingCampManager();
    WORD wResult = TrainingCampManager_Sub5DEEB0(pPC, pMember, 2);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_CAMP_KICK_ACK, wResult);
}

void GObjPC_OnCampLeaveReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (!pPC->m_pTrainingCamp)
    {
        SendRefused(pPC, pMsg, MSG_CAMP_LEAVE_ACK, CAMP_ERROR_NO_CAMP);
        return;
    }
    DWORD dwCharID = PC_CharID(pPC);
    if (pPC->m_pTrainingCamp->IsMemberLeader(dwCharID) == 1)
    {
        GObjPC_SendError(pPC, MSG_CAMP_LEAVE_ACK, CAMP_ERROR_NOT_LEADER);
        return;
    }
    TrainingCampMember* pMember = pPC->m_pTrainingCamp->FindMember(dwCharID);
    if (!pMember)
    {
        SendRefused(pPC, pMsg, MSG_CAMP_LEAVE_ACK, CAMP_ERROR_NO_MEMBER);
        return;
    }
    if (!TrainingCampMember_Sub5DD490(pMember))
    {
        // BUG(GS-851): this refusal is answered with the kick opcode 0xB473.
        GObjPC_SendError(pPC, MSG_CAMP_KICK_ACK, CAMP_ERROR_LEAVE);
        return;
    }
    GetSingleton_CTrainingCampManager();
    WORD wResult = TrainingCampManager_Sub5DEEB0(pPC, pMember, 1);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_CAMP_LEAVE_ACK, wResult);
}

void GObjPC_OnCampGraduateReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (!pPC->m_pTrainingCamp)
    {
        SendRefused(pPC, pMsg, MSG_CAMP_GRADUATE_ACK, CAMP_ERROR_NO_CAMP);
        return;
    }
    DWORD dwCharID = PC_CharID(pPC);
    if (pPC->m_pTrainingCamp->IsMemberLeader(dwCharID) == 1)
    {
        SendRefused(pPC, pMsg, MSG_CAMP_GRADUATE_ACK, CAMP_ERROR_STATE);
        return;
    }
    TrainingCampMember* pMember = pPC->m_pTrainingCamp->FindMember(dwCharID);
    if (!pMember)
    {
        SendRefused(pPC, pMsg, MSG_CAMP_GRADUATE_ACK, CAMP_ERROR_NO_MEMBER);
        return;
    }
    BOOL bCheckLevel = TRUE;
    BOOL bTooLow = FALSE;
    if (pMember->IsTrainee())
        bTooLow = pPC->GetMaxLevel() < CAMP_TRAINEE_MAX_LEVEL + 1;
    else if (pMember->IsMentor())
        bTooLow = pPC->GetMaxLevel() < CAMP_MENTOR_MAX_LEVEL + 1;
    else
        bCheckLevel = FALSE;
    if (bCheckLevel && bTooLow)
    {
        SendRefused(pPC, pMsg, MSG_CAMP_GRADUATE_ACK, CAMP_ERROR_LEVEL);
        return;
    }
    BYTE byRating = pMsg->ReadForwardOnly<BYTE>();
    int nValue = 0;
    if (pMember->IsTrainee())
    {
        if (byRating >= 5)
        {
            GObjPC_SendError(pPC, MSG_CAMP_GRADUATE_ACK, CAMP_ERROR_STATE);
            return;
        }
        nValue = s_anTraineeRating[byRating];
    }
    GetSingleton_CTrainingCampManager();
    WORD wResult = TrainingCampManager_Sub5DEF20(pPC, pMember, 1, nValue);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_CAMP_GRADUATE_ACK, wResult);
}

void GObjPC_OnCampGraduateMemberReq(CGObjPC* pPC, CMsg* pMsg)
{
    CTrainingCampCommon* pCamp = pPC->m_pTrainingCamp;
    if (!pCamp)
    {
        SendRefused(pPC, pMsg, MSG_CAMP_GRADUATE2_ACK, CAMP_ERROR_NO_CAMP);
        return;
    }
    if (!pCamp->IsMemberLeader(PC_CharID(pPC)))
    {
        SendRefused(pPC, pMsg, MSG_CAMP_GRADUATE2_ACK, CAMP_ERROR_NOT_LEADER);
        return;
    }
    std::string strName;
    *pMsg >> strName;
    TrainingCampMember* pMember =
        TrainingCamp_FindMemberByName(pPC->m_pTrainingCamp, strName.c_str());
    if (!pMember)
    {
        GObjPC_SendError(pPC, MSG_CAMP_GRADUATE2_ACK, CAMP_ERROR_NO_MEMBER);
        return;
    }
    DWORD dwCharID = PC_CharID(pPC);
    if (pMember->GetCharID() == dwCharID)
    {
        GObjPC_SendError(pPC, MSG_CAMP_GRADUATE2_ACK, CAMP_ERROR_STATE);
        return;
    }
    // The record is read before the class tests (which allow a member without record).
    BYTE byMaxLevel = pMember->m_pRecord->CharMaxLevel;
    if ((pMember->IsTrainee() && byMaxLevel <= CAMP_TRAINEE_MAX_LEVEL + 1) ||
        (pMember->IsMentor() && byMaxLevel <= CAMP_MENTOR_MAX_LEVEL + 1))
    {
        GObjPC_SendError(pPC, MSG_CAMP_GRADUATE2_ACK, CAMP_ERROR_GRADUATE);
        return;
    }
    GetSingleton_CTrainingCampManager();
    WORD wResult = TrainingCampManager_Sub5DEF20(pPC, pMember, 0, 1);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_CAMP_GRADUATE2_ACK, wResult);
}

void GObjPC_OnCampReqB477(CGObjPC* pPC, CMsg* pMsg)
{
    if (GObjPC_4F0A00(pPC, 0) == 1)
    {
        pMsg->SkipRemaining();
        return;
    }
    // BUG(GS-852): the camp is not tested; a player without one crashes the server here.
    if (!pPC->m_pTrainingCamp->IsMemberLeader(PC_CharID(pPC)))
    {
        SendRefused(pPC, pMsg, MSG_CAMP_B477_ACK, CAMP_ERROR_NOT_LEADER);
        return;
    }
    std::string strFirst;
    std::string strSecond;
    *pMsg >> strFirst;
    *pMsg >> strSecond;
    std::string strResult;
    if (GetSingleton_CShardDB()->CheckSqlInjection(strFirst, strResult) == 1)
        return;
    if (GetSingleton_CShardDB()->CheckSqlInjection(strSecond, strResult) == 1)
        return;
    GetSingleton_CTrainingCampManager();
    WORD wResult = TrainingCampManager_Sub5DF070(pPC, &strSecond, &strFirst);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_CAMP_B477_ACK, wResult);
}

void GObjPC_OnCampReqB478(CGObjPC* pPC, CMsg* pMsg)
{
    if (!PC_FindCampNPC(pPC, pMsg))
    {
        GObjPC_SendError(pPC, MSG_CAMP_B478_ACK, CAMP_ERROR_INVALID);
        return;
    }
    AssertCampManager();
    WORD wResult = g_pTrainingCampManager->SendRecruitBoard(pPC);
    if (wResult != 1)
        GObjPC_SendError(pPC, MSG_CAMP_B478_ACK, wResult);
}

void GObjPC_OnCampReqB47D(CGObjPC* pPC, CMsg* pMsg)
{
    AssertCampManager();
    WORD wResult = TrainingCampManager_Sub5DF240(pPC, pMsg);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_CAMP_B47D_ACK, wResult);
}

void GObjPC_OnCampReqB47E(CGObjPC* pPC, CMsg* pMsg)
{
    AssertCampManager();
    WORD wResult = TrainingCampManager_Sub5DF260(pPC, pMsg);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_CAMP_B47E_ACK, wResult);
}

void GObjPC_OnCampBuffNoticeReq(CGObjPC* pPC, CMsg* /*pMsg*/)
{
    CTrainingCampCommon* pCamp = pPC->m_pTrainingCamp;
    if (!pCamp)
        return;
    TrainingCampMember* pMember = pCamp->FindMember(PC_CharID(pPC));
    if (!pMember || pMember->IsLeader() == 1)
        return;
    TrainingCampMemberBuffData* pBuff = pMember->GetSaveUpBuff();
    if (!pBuff || !pBuff->m_pRecord)
        return;
    TIMESTAMP_STRUCT start = pBuff->m_pRecord->StartingTime;
    if ((DWORD)Timestamp_GetSpanToNow(2, &start) < 60)
        return;
    CInstanceTrainingCampMember* pLeader = pPC->m_pTrainingCamp->m_pLeader;
    if (!pLeader)
        return;
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(0x7C84);
    const int* pnPoints = &pBuff->m_pRecord->RemainBuffPoint;
    const char* pszLeader = pLeader->CharName.c_str();
    *pMsg << pPC->GetCharName();
    *pMsg << pszLeader;
    pMsg->WriteBytes(pnPoints, 4);
    MainProcess_SendToShardManager(pMsg);
}

void GObjPC_OnSiegeNPCReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwGameID = pMsg->ReadForwardOnly<DWORD>();
    BYTE byKind = pMsg->ReadForwardOnly<BYTE>();
    CGObjChar* pNPC = NULL;
    WORD wResult;
    if (byKind != SIEGE_KIND_BY_ID_A && byKind != SIEGE_KIND_BY_ID_B)
    {
        CGObjChar* pFound = NULL;
        wResult = GObjPC_FindInteractionNPC(pPC, &pFound, dwGameID);
        if (wResult != 1)
            goto refused;
        pNPC = pFound;
    }
    if (byKind >= SIEGE_KIND_COUNT)
    {
        wResult = SIEGE_ERROR_KIND;
        goto refused;
    }
    if (byKind == SIEGE_KIND_BY_ID_A)
    {
        GetSingleton_CSiegeFortressMgr()->Sub633EC0(pPC, pMsg, dwGameID);
        return;
    }
    if (byKind == SIEGE_KIND_BY_ID_B)
    {
        GetSingleton_CSiegeFortressMgr()->Sub634020(pPC, pMsg, dwGameID);
        return;
    }
    {
        const SIEGE_NPC_CASE& entry = s_aSiegeCase[byKind];
        if (!GObjChar_HasInteraction(pNPC, entry.byInteraction))
        {
            wResult = SIEGE_ERROR_INTERACTION;
            goto refused;
        }
        CSiegeFortressMgr* pMgr = GetSingleton_CSiegeFortressMgr();
        if (byKind == SIEGE_KIND_CHECK_ONLY)
            return;
        (pMgr->*entry.pfnJob)(pPC, pMsg, pNPC);
        return;
    }

refused:
    pMsg->SkipRemaining();
    {
        CMsg* pAck = pPC->AllocMsgForPeer(MSG_SIEGE_NPC_ACK);
        BYTE byFailed = 2;
        pAck->WriteBytes(&byKind, 1);
        pAck->WriteBytes(&byFailed, 1);
        pAck->WriteBytes(&wResult, 2);
        pPC->SendMsgToPeer(pAck);
    }
}

int GObjPC_RunSiegeGMJob(CGObjPC* pPC, CMsg* pMsg, BYTE byKind)
{
    switch (byKind)
    {
    case 10:
        return AssertedSiegeMgr()->Sub6341B0(pPC, pMsg, NULL);
    case 11:
        return AssertedSiegeMgr()->Sub634350(pPC, pMsg, NULL);
    case 12:
        return AssertedSiegeMgr()->Sub634950(pPC, pMsg, NULL);
    case 21:
        return AssertedSiegeMgr()->Sub634E30(pPC, pMsg, pPC);
    default:
        return 0;
    }
}

void GObjPC_OnFortressTeleportReq(CGObjPC* pPC, CMsg* pMsg)
{
    WORD wResult = 1;
    DWORD dwID = pMsg->ReadForwardOnly<DWORD>();
    WORD wWorld = 0;
    WORD wRegion = 0;
    float afPos[3];
    const BYTE* pStruct;
    if (!AssertedSiegeMgr()->Sub635370(dwID, &wResult, pPC))
        goto refused;
    {
        WORD wFortressID = (WORD)AssertedSiegeMgr()->Sub6353A0(dwID);
        if (!wFortressID)
        {
            wResult = FORTRESS_ERROR_FORTRESS;
            goto refused;
        }
        if (!g_pGameReferenceData)
            BSAssertFail();
        pStruct = GameReferenceData_PickFortressStruct(g_pGameReferenceData, wFortressID, 2, 0);
        if (!pStruct)
        {
            wResult = FORTRESS_ERROR_STRUCT;
            goto refused;
        }
    }
    {
        if (!g_pGameWorldMgr)
            BSAssertFail();
        CGameWorldMgr* pWorldMgr = g_pGameWorldMgr;
        GOBJ_POSITION pos;
        if (pWorldMgr->Sub5F6C90(*(const DWORD*)pPC->GetWorldID(&pos)))
        {
            wResult = FORTRESS_ERROR_WORLD;
            goto refused;
        }
    }
    if (GObjChar_HasEntry(pPC, TIMED_JOB_KIND, TIMED_JOB_FORTRESS_TELEPORT))
    {
        wResult = FORTRESS_ERROR_TIMED_JOB;
        goto refused;
    }
    if (!GObjPC_RegisterTimedJob(pPC, TIMED_JOB_KIND, TIMED_JOB_FORTRESS_TELEPORT,
                                 FORTRESS_TELEPORT_TIME, 0, 0, 0, 0, 0, 0, 0))
        BSAssertFail();
    {
        DWORD dwRegion = 0;
        WORD wPointWorld = 0;
        AJPointRecord_Get48((const AJ_POINT_RECORD*)pStruct, afPos, &wRegion, &wPointWorld);
        dwRegion = wRegion;
        wWorld = wPointWorld;
        DWORD dwWorldRegion = MAKELONG(wWorld, 1);
        pPC->MoveTo(&dwWorldRegion, (WORD)dwRegion, afPos[0], afPos[1], afPos[2], 2);
    }
    return;

refused:
    pMsg->SkipRemaining();
    {
        CMsg* pAck = pPC->AllocMsgForPeer(MSG_FORTRESS_TELEPORT_ACK);
        BYTE byFailed = 2;
        pAck->WriteBytes(&byFailed, 1);
        pAck->WriteBytes(&wResult, 2);
        pPC->SendMsgToPeer(pAck);
    }
}

// ---------------------------------------------------------------------------------------------
// Part 43: the battle arena, service entry and item quotation requests

void GObjPC_OnBattleArenaReq(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byValue;
    *pMsg >> byValue;
    if (!g_pBattleArenaManager)
        BSAssertFail();
    CBattleArenaManager* pMgr = g_pBattleArenaManager;
    BattleArenaManager_Sub669350(pMgr, pPC->GetJID(), byValue, pMsg);
}

void GObjPC_OnServiceEntryReq(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byKind;
    BYTE byValue;
    *pMsg >> byKind;
    *pMsg >> byValue;
    GOBJ_SERVICE_ENTRY* pEntry =
        GObjServiceSet_FindByKind((GOBJ_SERVICE_SET*)&pPC->m_TimedJobMgr, byKind);
    if (pEntry)
        ((CTJ_PremiumKeeper*)pEntry)->OnServiceEntryReq(byValue);   // sub_653560
}

void GObjPC_OnItemQuotationReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwNpcID = 0;
    *pMsg >> dwNpcID;
    AQ_ItemQuotation* pJob = AQ_ItemQuotation::Alloc();
    if (!pJob->Init(dwNpcID, pPC->GetJID()))
    {
        // Init always succeeds; the job would still be posted after its return to the pool.
        LogPrintf(0x1000000, "Failed to initialize ItemQuotation Data");
        pJob->ReturnToPool();
    }
    if (!GameDBJob_Post(pJob, 0))
        LogPrintf(0x1000000, "Failed to initialize ItemQuotation Data");
}

// sub_51A960 (__stdcall player, mask; sub_4C8D10, sub_4F0C90, sub_5237B0, sub_526090,
// sub_60E800, CGObjPC::vf391): only for a trader (type 1). The mask 0x40 / 0x41 ends the safe
// trade, 0x50 starts it (with the values and TRADE_SAFETY_NUM of the reference data), 0x51
// tells it; another mask ends it and asserts.
void GObjPC_SendTrijobState(CGObjChar* pChar, DWORD dwMask)
{
    CGObjPC* pPC = (CGObjPC*)pChar;
    BYTE byMask = (BYTE)dwMask;
    PC_TRIJOB_BLOCK* pBlock = &pPC->m_Trijob;
    if (!pBlock || TrijobBlock_GetType(pBlock) != 1)
        return;
    BYTE bySafetyNum = 0;
    int nSafetyNum = 0;
    if (!g_pGameReferenceData)
        BSAssertFail();
    if (GameReferenceData_GetConfigInt("TRADE_SAFETY_NUM", &nSafetyNum))
        bySafetyNum = (BYTE)nSafetyNum;
    else
        BSAssertFail();
    CMsg* pMsg = pPC->AllocMsgForPeer(MSG_TRIJOB_STATE);
    BYTE byState;
    BYTE byValue;
    BYTE byEnd = 0x40;
    switch (byMask)
    {
    case 0x40:
    case 0x41:
        TrijobBlock_SetTraderValue20(pBlock, 0);
        byState = TrijobBlock_Sub60E4D0(pBlock);
        pMsg->WriteBytes(&byState, 1);
        pMsg->WriteBytes(&byMask, 1);
        break;
    case 0x50:
        TrijobBlock_SetTraderValue20(pBlock, 1);
        byValue = TrijobBlock_Sub60E3D0(pBlock);
        byState = TrijobBlock_Sub60E4D0(pBlock);
        pMsg->WriteBytes(&byState, 1);
        pMsg->WriteBytes(&byMask, 1);
        pMsg->WriteBytes(&byValue, 1);
        pMsg->WriteBytes(&bySafetyNum, 1);
        break;
    case 0x51:
        if (TrijobBlock_Sub60E4D0(pBlock))
        {
            byValue = TrijobBlock_Sub60E3D0(pBlock);
            byState = TrijobBlock_Sub60E4D0(pBlock);
            pMsg->WriteBytes(&byState, 1);
            pMsg->WriteBytes(&byMask, 1);
            pMsg->WriteBytes(&byValue, 1);
            pMsg->WriteBytes(&bySafetyNum, 1);
        }
        else
        {
            byState = TrijobBlock_Sub60E4D0(pBlock);
            pMsg->WriteBytes(&byState, 1);
            pMsg->WriteBytes(&byEnd, 1);
        }
        break;
    default:
        TrijobBlock_SetTraderValue20(pBlock, 0);
        byState = TrijobBlock_Sub60E4D0(pBlock);
        pMsg->WriteBytes(&byState, 1);
        pMsg->WriteBytes(&byEnd, 1);
        BSAssertFail();
        break;
    }
    pPC->SendMsgToPeer(pMsg);
}

// 203 (0x51ABB0): not on a teenage shard; from MaxLevel 105 the player gets 0x34E1 with 1 in a
// temple world (INS_TEMPLE_*) or when sub_572340 of his quests says so, else 0. A world without
// reference asserts and sends nothing.
void CGObjPC::NotifyClientAPIconStatus()
{
    if (!g_pMainProcess)
        BSAssertFail();
    if (g_pMainProcess->m_ShardInfo.bTeenage == 1)
        return;
    BYTE byStatus = 0;
    if (GetMaxLevel() < ASSOCIATION_MIN_LEVEL)
        return;
    if (!g_pGameReferenceData)
        BSAssertFail();
    CGameReferenceData* pRef = g_pGameReferenceData;
    GOBJ_POSITION pos;
    const BYTE* pWorld = GameReferenceData_FindWorldRef(pRef, GetWorldID(&pos)->wGameWorldID);
    if (!pWorld)
    {
        BSAssertFail();
        return;
    }
    const std::string& strName = *(const std::string*)(pWorld + 8);
    int nTempleLen = lstrlenA("INS_TEMPLE_SELK");
    int nNameLen = lstrlenA(strName.c_str());
    BOOL bTemple = CompareStringA(0x400, NORM_IGNORECASE | NORM_IGNOREKANATYPE, strName.c_str(),
                                  nNameLen, "INS_TEMPLE_SELK", nTempleLen) == CSTR_EQUAL;
    const int nTemples = sizeof(s_apszTempleWorld) / sizeof(s_apszTempleWorld[0]);
    for (int i = 0; !bTemple && i < nTemples; ++i)
        bTemple = Util_StrCmpNoCase(strName.c_str(), s_apszTempleWorld[i]) == 0;
    if (bTemple)
        byStatus = 1;
    if (QuestManager_Sub572340(&m_QuestManager) == 1)
        byStatus = 1;
    CMsg* pMsg = AllocMsgForPeer(MSG_AP_ICON_STATUS);
    pMsg->WriteBytes(&byStatus, 1);
    SendMsgToPeer(pMsg);
}

// sub_51AD80 (__thiscall player, request pushed): {kind; kind 0: the NPC ID}: the reputation of
// the two associations (0xB4DF {0, the two blocks}); kind 0 needs an association NPC of another
// side than the player's job (a hunter at the merchant / hunter NPC, a trader or thief at the
// thief NPC: {1, 1}). {1, error}: 3 no job, 4 below MaxLevel 105, 2 no such NPC, 0 a failure.
void GObjPC_OnAssociationInfoReq(CGObjPC* pPC, CMsg* pMsg)
{
    ASSOCIATION_REPUTATION repFirst;
    ASSOCIATION_REPUTATION repSecond;
    memset(&repFirst, 0, sizeof(repFirst));
    memset(&repSecond, 0, sizeof(repSecond));
    BYTE byKind = 0xFF;
    CGObjChar* pNPC = NULL;
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_ASSOCIATION_INFO_ACK);
    PC_TRIJOB_BLOCK* pBlock = &pPC->m_Trijob;
    if (!pBlock)
    {
        SendAssociationFailure(pPC, pAck, 0);
        return;
    }
    if (!TrijobBlock_GetType(pBlock))
    {
        SendAssociationFailure(pPC, pAck, 3);
        return;
    }
    if (pPC->GetMaxLevel() < ASSOCIATION_MIN_LEVEL)
    {
        SendAssociationFailure(pPC, pAck, 4);
        return;
    }
    *pMsg >> byKind;
    if (byKind == 0)
    {
        DWORD dwNPCID;
        *pMsg >> dwNPCID;
        if (GObjChar_FindTarget(dwNPCID, pPC, &pNPC, 0) != 1)
        {
            SendAssociationFailure(pPC, pAck, 2);
            return;
        }
        if (Util_StrCmpNoCase(pNPC->GetCodeName(), "NPC_SD_M_AREA_MERCHANT") &&
            Util_StrCmpNoCase(pNPC->GetCodeName(), "NPC_SD_M_AREA_HUNTER"))
        {
            if (Util_StrCmpNoCase(pNPC->GetCodeName(), "NPC_SD_T_AREA_THIEF"))
            {
                SendAssociationFailure(pPC, pAck, 2);
                return;
            }
            if (TrijobBlock_GetType(&pPC->m_Trijob) == 3 ||
                TrijobBlock_GetType(&pPC->m_Trijob) == 1)
            {
                SendAssociationFailure(pPC, pAck, 1);
                return;
            }
        }
        else if (TrijobBlock_GetType(&pPC->m_Trijob) == 2)
        {
            SendAssociationFailure(pPC, pAck, 1);
            return;
        }
    }
    else if (byKind != 1)
    {
        BSAssertFail();
        SendAssociationFailure(pPC, pAck, 0);
        return;
    }
    if (!GuildWarManager_GetReputation(&repFirst, 0, GetSingleton_CGuildWarManager()))
    {
        BSAssertFail();
        SendAssociationFailure(pPC, pAck, 0);
        return;
    }
    if (!GuildWarManager_GetReputation(&repSecond, 1, GetSingleton_CGuildWarManager()))
    {
        BSAssertFail();
        SendAssociationFailure(pPC, pAck, 0);
        return;
    }
    BYTE byOk = 0;
    pAck->WriteBytes(&byOk, 1);
    WriteReputation(pAck, repFirst);
    WriteReputation(pAck, repSecond);
    pPC->SendMsgToPeer(pAck);
}

// sub_51B240 (__thiscall player): the two DWORDs of both association reputations (0xB4E0); a
// failure of the manager asserts and sends nothing.
void GObjPC_OnAssociationReputationReq(CGObjPC* pPC, CMsg* /*pMsg*/)
{
    ASSOCIATION_REPUTATION repFirst;
    ASSOCIATION_REPUTATION repSecond;
    memset(&repFirst, 0, sizeof(repFirst));
    memset(&repSecond, 0, sizeof(repSecond));
    if (!g_pGuildWarManager)
        BSAssertFail();
    if (!GuildWarManager_GetReputation(&repFirst, 0, g_pGuildWarManager))
    {
        BSAssertFail();
        return;
    }
    if (!g_pGuildWarManager)
        BSAssertFail();
    if (!GuildWarManager_GetReputation(&repSecond, 1, g_pGuildWarManager))
    {
        BSAssertFail();
        return;
    }
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_ASSOCIATION_REP_ACK);
    pAck->WriteBytes(&repFirst.dw0C, 4);
    pAck->WriteBytes(&repFirst.dw10, 4);
    pAck->WriteBytes(&repSecond.dw0C, 4);
    pAck->WriteBytes(&repSecond.dw10, 4);
    pPC->SendMsgToPeer(pAck);
}

// ---------------------------------------------------------------------------------------------
// Part 43: the reward selection

// sub_51B370 (__thiscall player, request pushed): {ID, count, count x item ID}: the reward items
// chosen for the quest (ID below 10000) or event reward (10000 and up) of the ID go to the NPC
// the player talks to (state 5): slot 80 (ID, 60, item, player) per item, then slot 83 with the
// running menu event or slot 81 (1, 2, player). The menu ends; 0xB515 {1}, or {2, 1} for an
// unknown ID and {2, 2} for a count other than the reward's (+5).
void GObjPC_OnRewardSelectReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwID;
    BYTE byCount;
    *pMsg >> dwID;
    *pMsg >> byCount;
    BYTE byResult = 1;
    BYTE byError = 0;
    BYTE byRewardCount;
    BOOL bFound;
    if (dwID < 10000)
    {
        if (!g_pGameReferenceData)
            BSAssertFail();
        RefQuestReward* pReward =
            RefData_FindQuestReward((CReferenceData*)g_pGameReferenceData, dwID);
        bFound = pReward != NULL;
        byRewardCount = pReward ? pReward->b05 : 0;
    }
    else
    {
        if (!g_pGameReferenceData)
            BSAssertFail();
        RefEventRewardRow* pReward =
            RefData_FindEventReward((CReferenceData*)g_pGameReferenceData, dwID);
        bFound = pReward != NULL;
        byRewardCount = pReward ? pReward->b05 : 0;
    }
    if (!bFound)
    {
        byResult = 2;
        byError = 1;
    }
    else if (byCount != byRewardCount)
    {
        byResult = 2;
        byError = 2;
    }
    else
    {
        CGObj* pNPC = GObjChar_GetFirstTarget(pPC);
        if (pNPC && pPC->m_pLifeState[6] == 5)
        {
            DWORD dwItem = 0;
            for (int i = byCount; i; --i)
            {
                *pMsg >> dwItem;
                pNPC->RaiseEvent(dwID, 60, dwItem, (DWORD)pPC);
            }
            DWORD dwMenuEvent = pPC->m_adw2018[4];
            if (dwMenuEvent)
                pNPC->RaiseEventSingle(dwMenuEvent, 2, (DWORD)pPC);
            else
                pNPC->RaiseEvent2(1, 2, pPC);
        }
    }
    GObjPC_TerminateMenu(pPC);
    CMsg* pAck = pPC->AllocMsgForPeer(0xB515);
    if (byResult == 2)
    {
        pAck->WriteBytes(&byResult, 1);
        pAck->WriteBytes(&byError, 1);
    }
    else
    {
        BYTE byOk = 1;
        pAck->WriteBytes(&byOk, 1);
    }
    pPC->SendMsgToPeer(pAck);
}

WORD GObjPC_StartOpenMarketSearch(CGObjPC* pPC)
{
    if (GObjPC_4F0A00(pPC, 1) == 1)
        return OPEN_MARKET_ERROR_STATE;
    if (pPC->GetMotionState() == 4)
        pPC->ChangeMotion(4);
    pPC->vf426();
    pPC->m_pLifeState[6] = PC_STATE_OPEN_MARKET_SEARCH;
    return 1;
}

// sub_51B5D0 (player in esi; sub_4DEF00, sub_4DF050, sub_51B610)
void GObjPC_EndOpenMarketSearch(CGObjPC* pPC)
{
    pPC->m_pLifeState[6] = PC_STATE_NONE;
    if (!g_pOpenMarketMgr)
        BSAssertFail();
    COpenMarketMgr* pMgr = g_pOpenMarketMgr;
    pMgr->RemoveContext((DWORD)pPC->GetID64());
}

void GObjPC_OnOpenMarketSearchEndReq(CGObjPC* pPC, CMsg* /*pMsg*/)
{
    GObjPC_EndOpenMarketSearch(pPC);
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_OPEN_MARKET_SEARCH_END_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pPC->SendMsgToPeer(pAck);
}

void GObjPC_OnFreeBattleTeamReq(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byTeam = pMsg->ReadForwardOnly<BYTE>();
    BYTE byCurrentTeam = pPC->m_byFreeBattleTeam;
    if (byTeam > FREE_BATTLE_MAX_TEAM)
    {
        PC_RefuseFreeBattle(byTeam, pPC, byCurrentTeam);
        return;
    }
    if (pPC->m_pLifeState[0x13])
    {
        if (!byTeam)
            GObjChar_4E0C60(pPC, 0);
        else
            PC_RefuseFreeBattle(byTeam, pPC, byCurrentTeam);
        return;
    }
    if (byCurrentTeam == byTeam || pPC->GetLifeState() != 1)
    {
        PC_RefuseFreeBattle(byTeam, pPC, byCurrentTeam);
        return;
    }
    if (PC_WearsJobSuit(pPC) == 1)
    {
        GObjPC_SendError(pPC, MSG_FREE_BATTLE_ACK, FREE_BATTLE_ERROR_JOB_SUIT);
        return;
    }
    if (pPC->IsCasting() || pPC->IsMoving() || pPC->m_pLifeState[0x0D] == 1)
    {
        PC_RefuseFreeBattle(byTeam, pPC, byCurrentTeam);
        return;
    }
    BYTE byState = pPC->m_pLifeState[6];
    if (byState == 4 || byState == 2 || byState == 7)
    {
        PC_RefuseFreeBattle(byTeam, pPC, byCurrentTeam);
        return;
    }
    GOBJ_POSITION pos;
    pPC->GetWorldID(&pos);
    if (GetSingleton_CGameWorldMgr()->IsSiegeWorld(pos.wGameWorldID) == 1 &&
        GetSingleton_CSiegeFortressMgr()->IsSiegeRunning())
    {
        PC_RefuseFreeBattle(byTeam, pPC, byCurrentTeam);
        return;
    }
    if (GetSingleton_CFlagWorldManager()->HasWorld((const DWORD*)&pos) ||
        BattleArenaManager_HasWorld(GetSingleton_CBattleArenaManager(), (const DWORD*)&pos) ||
        pPC->m_COSManager.m_pRide || pPC->m_COSManager.GetCart())
    {
        PC_RefuseFreeBattle(byTeam, pPC, byCurrentTeam);
        return;
    }
    pPC->StopMove(pPC->GetMoveAngle(), 1);
    GObjPC_StartState13Job(pPC, (void*)(DWORD)byTeam);
    CMsg* pState = GameMsg_Alloc(MSG_FREE_BATTLE_STATE);
    BYTE byKind = 2;
    BYTE byValue = 1;
    BYTE bySeconds = 10;
    pState->WriteBytes(&pPC->m_dwGameID, 4);
    pState->WriteBytes(&byKind, 1);
    pState->WriteBytes(&byValue, 1);
    pState->WriteBytes(&bySeconds, 1);
    GObj_SendToRegion(pPC, pState);
}

void GObjPC_OnCallUserNPCReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwNPCID = pMsg->ReadForwardOnly<DWORD>();
    CGObjChar* pNPC = NULL;
    if (GObjPC_FindInteractionNPC(pPC, &pNPC, dwNPCID) != 1 ||
        !NPC_HasInteraction(pNPC, NPC_INTERACTION_CALL_A))
    {
        SendRefused(pPC, pMsg, MSG_CALL_USER_NPC_ACK, CALL_ERROR_INVALID);
        return;
    }
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_CALL_USER_NPC_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pPC->SendMsgToPeer(pAck);
}

void GObjPC_OnPartyCallReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (!PC_FindCallNPC(pPC, pMsg, NPC_INTERACTION_CALL_B))
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_ACK, CALL_ERROR_INVALID);
        return;
    }
    void* pParty = pPC->m_pParty;
    if (!pParty)
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_ACK, CALL_ERROR_NO_PARTY);
        return;
    }
    void* pMaster = Party_GetMemberByJID(pParty, Party_GetMasterJID(pParty));
    if (!pMaster || pPC->GetJID() != PartyMember_GetJID(pMaster))
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_ACK, CALL_ERROR_NOT_MASTER);
        return;
    }
    if (*(const int*)((const BYTE*)pParty + 0x1C) < 2)
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_ACK, CALL_ERROR_FAILED);
        return;
    }
    GetSingleton_COverlappedJobMgr();
    CMsg* pTransaction = Transaction_NewMsg7C00(pPC->GetJID(), TRANSACTION_PARTY_CALL);
    if (!pTransaction)
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_ACK, CALL_ERROR_FAILED);
        return;
    }
    GOBJ_POSITION pos;
    pTransaction->WriteBytes(pPC->GetWorldID(&pos), 4);
    float fRange = PARTY_CALL_RANGE;
    pTransaction->WriteBytes(&fRange, 4);
    MainProcess_SendToShardManager(pTransaction);
}

void GObjPC_OnPartyCallMemberReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwJID;
    *pMsg >> dwJID;
    void* pParty = pPC->m_pParty;
    if (!pParty)
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_MEMBER_ACK, CALL_ERROR_NO_PARTY);
        return;
    }
    void* pMaster = Party_GetMemberByJID(pParty, Party_GetMasterJID(pParty));
    if (!pMaster || pPC->GetJID() != PartyMember_GetJID(pMaster))
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_MEMBER_ACK, CALL_ERROR_NOT_MASTER);
        return;
    }
    if (pPC->GetJID() == dwJID)
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_MEMBER_ACK, CALL_ERROR_INVALID);
        return;
    }
    // The member count is a DWORD (sub_51BB70); only its low byte is tested here.
    if (*((const BYTE*)pParty + 0x1C) < 2)
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_MEMBER_ACK, CALL_ERROR_FAILED);
        return;
    }
    void* pMember = Party_GetMemberByJID(pParty, dwJID);
    if (!pMember)
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_MEMBER_ACK, CALL_ERROR_INVALID);
        return;
    }
    DWORD dwMemberWorld = PartyMember_GetWorldLayer(pMember);
    GOBJ_POSITION pos;
    if (*(const DWORD*)pPC->GetWorldID(&pos) == dwMemberWorld)
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_MEMBER_ACK, CALL_ERROR_SAME_WORLD);
        return;
    }
    GetSingleton_CCallUserMgr();
    if (!CallUserMgr_Sub5B9F70(pPC, dwJID))
    {
        SendRefused(pPC, pMsg, MSG_PARTY_CALL_MEMBER_ACK, CALL_ERROR_FAILED);
        return;
    }
    GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 0xF4, 0, 0);
}

// sub_51BF10 (__thiscall player, request pushed; part 43): the same relay as 0xBC00 / 0xB51A
// (the party call answers of the shard manager, GObjPC_CallUser.cpp).
void GObjPC_RelayRequestB51A(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwFirst;
    DWORD dwSecond;
    *pMsg >> dwFirst;
    *pMsg >> dwSecond;
    CMsg* pRelay = PC_BuildRelay(pPC, pMsg, dwFirst);
    GetSingleton_CGame();
    GameMsg_SendBC00(pRelay, 0xB51A);
    pMsg->SkipRemaining();
    g_pBSNet->ReleaseMsg(pMsg);
}

// sub_513F20 (text in eax, player in ebx; sub_4154D0, sub_51DE90): a GM command of the player
// goes to the log of the shard manager (0x7808: WORD 0x302C, the JID, the text); nothing for an
// empty text.
void GObjPC_LogGMCommand(const std::string* pText, CGObjPC* pPC)
{
    if (pText->empty())
        return;
    CMsg* pMsg = PC_AllocNetMsg();
    pMsg->SetOpcode(0x7808);
    DWORD dwJID = pPC->GetJID();
    WORD wKind = 0x302C;
    pMsg->WriteBytes(&wKind, 2);
    pMsg->WriteBytes(&dwJID, 4);
    *pMsg << *pText;
    MainProcess_SendToShardManager(pMsg);
}

void GObjPC_OnReturnToSavedPlaceReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (!PC_FindCallNPC(pPC, pMsg, NPC_INTERACTION_RETURN))
    {
        SendRefused(pPC, pMsg, MSG_RETURN_SAVED_ACK, CALL_ERROR_INVALID);
        return;
    }
    if (pPC->QB_IsBlocked(QB_BLOCK_RETURN))
    {
        SendRefused(pPC, pMsg, MSG_RETURN_SAVED_ACK, CALL_ERROR_FAILED);
        return;
    }
    if (pPC->GetLifeState() == 2)
    {
        SendRefused(pPC, pMsg, MSG_RETURN_SAVED_ACK, CALL_ERROR_DEAD);
        return;
    }
    if (pPC->IHaveCart())
    {
        SendRefused(pPC, pMsg, MSG_RETURN_SAVED_ACK, CALL_ERROR_CART);
        return;
    }
    if (pPC->m_pLifeState[6] > 1)
    {
        SendRefused(pPC, pMsg, MSG_RETURN_SAVED_ACK, CALL_ERROR_FAILED);
        return;
    }
    WORD wRegion;
    float afPos[3];
    WORD wWorld;
    GObjPC_GetSavedPlace(pPC, &wRegion, afPos, &wWorld);
    CGameWorld* pWorld = GetSingleton_CGameWorldMgr()->FindWorld(wWorld);
    if (!GetSingleton_CGameWorldMgr()->CanReturnTo(wWorld) || !pWorld)
    {
        SendRefused(pPC, pMsg, MSG_RETURN_SAVED_ACK, CALL_ERROR_FAILED);
        return;
    }
    DWORD dwResult = pWorld->CheckEnter(pPC, 1);
    if (dwResult != 1)
    {
        WORD wError;
        GetSingleton_CGameWorldMgr()->ToErrorCode(&wError, &dwResult);
        SendRefused(pPC, pMsg, MSG_RETURN_SAVED_ACK, wError);
        return;
    }
    DWORD dwWorldKey = GameWorld_MakeKey(wWorld, 1);
    if (!pPC->MoveTo(&dwWorldKey, wRegion, afPos[0], afPos[1], afPos[2], 2))
    {
        SendRefused(pPC, pMsg, MSG_RETURN_SAVED_ACK, CALL_ERROR_FAILED);
        return;
    }
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_RETURN_SAVED_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pPC->SendMsgToPeer(pAck);
}

// sub_51D260 (the map +0xB8)
const BYTE* GameReferenceData_PickFortressStruct(CGameReferenceData* pRef, WORD wValue,
                                                 BYTE byMode, DWORD dwFortressID)
{
    std::vector<const BYTE*> vecFound;
    RefByIDMap& map = *(RefByIDMap*)((BYTE*)pRef + 0xB8);
    unsigned int nCount = map.size();
    RefByIDMap::iterator it = map.begin();
    for (unsigned int i = 0; i < nCount; ++i, ++it)
    {
        const BYTE* pEntry = it->second;
        const BYTE* pRefObj = *(const BYTE* const*)(pEntry + 0x30);
        WORD wEntryValue = *(const WORD*)(pEntry + 0x48);
        BOOL bMatch = FALSE;
        if (byMode == 1)
        {
            if (!pRefObj)
                continue;
            if (wValue == 1)
            {
                if (!g_pGameReferenceData)
                    BSAssertFail();
                DWORD dwID = GameReferenceData_FindFortressID(
                    g_pGameReferenceData, *(const std::string*)(pRefObj + 0x164));
                WORD wTypeID = *(const WORD*)(pRefObj + 0x80);
                bMatch = (wTypeID & 2) == 0 && (wTypeID & 0x1C) == 0x10 &&
                         (wTypeID & 0x60) == 0x20 && (wTypeID & 0x780) == 0x80 &&
                         (wTypeID & 0xF800) == 0x800 && wEntryValue == 1 &&
                         dwFortressID == dwID;
            }
            else
            {
                WORD wTypeID = *(const WORD*)(pRefObj + 0x80);
                bMatch = (wTypeID & 2) == 0 && (wTypeID & 0x1C) == 0x10 &&
                         (wTypeID & 0x60) == 0x20 && (wTypeID & 0x780) == 0x80 &&
                         (wTypeID & 0xF800) == 0x800 && wEntryValue == wValue;
            }
        }
        else if (byMode == 2)
        {
            if (!pRefObj)
                continue;
            WORD wTypeID = *(const WORD*)(pRefObj + 0x80);
            bMatch = (wTypeID & 2) == 0 && (wTypeID & 0x1C) == 0x10 &&
                     (wTypeID & 0x60) == 0x20 && (wTypeID & 0x780) == 0x80 &&
                     (wTypeID & 0xF800) == 0x1000 && wEntryValue == wValue;
        }
        else
        {
            BSAssertFail();
            return NULL;
        }
        if (bMatch)
            vecFound.push_back(pEntry);
    }
    // The count is taken as a BYTE.
    BYTE byFound = (BYTE)vecFound.size();
    if (vecFound.empty() || !byFound)
        return NULL;
    BYTE byIndex = (BYTE)(rand() % byFound);
    return vecFound.at(byIndex);
}

// sub_51D0B0 (the map +0xA98)
const BYTE* GameReferenceData_FindConfig(CGameReferenceData* pRef, const std::string& strName)
{
    RefConfigMap& map = *(RefConfigMap*)((BYTE*)pRef + 0xA98);
    RefConfigMap::iterator it = map.find(strName);
    if (it == map.end())
        return NULL;
    return it->second;
}

// sub_51CF70
BOOL GameReferenceData_GetConfigIntStr(std::string strName, int* pnValue)
{
    std::string strKey(strName.c_str());
    if (!g_pGameReferenceData)
        BSAssertFail();
    const BYTE* pConfig = GameReferenceData_FindConfig(g_pGameReferenceData, strKey);
    if (!pConfig)
    {
        BSAssertFail();
        BSAssertFail();
        return FALSE;
    }
    if (!IsSameString(RefParam_Type(pConfig).c_str(), "INT32"))
    {
        BSAssertFail();
        return FALSE;
    }
    *pnValue = atol(RefParam_Value(pConfig).c_str());
    return TRUE;
}

// sub_51CEC0
BOOL GameReferenceData_GetConfigInt(const char* pszName, int* pnValue)
{
    std::string strName(pszName);
    return GameReferenceData_GetConfigIntStr(strName, pnValue);
}

GOBJ_TYPEID_TEST(TypeID_Is3_3_1_8,  FALSE, 3, 3, 1, 8)     // sub_51DC30 (part 43)

// sub_51DC70 (TypeID in eax; part 43, sub_510980): TypeID 3-3-12 with TypeID4 1, 2 or 3.
BOOL TypeID_Is3_3_12_1to3(const WORD* pwTypeID)
{
    WORD wTypeID = *pwTypeID;
    if (!TypeID_Is(wTypeID, FALSE, 3, 3, 12, -1))
        return FALSE;
    WORD wTID4 = (WORD)(wTypeID >> 11);
    return wTID4 == 1 || wTID4 == 2 || wTID4 == 3;
}

// ---------------------------------------------------------------------------------------------
// Part 43

void* GuildManager_FindGuildByName(const std::string& strName, CGuildManager* pMgr)
{
    typedef stdext::hash_map<std::string, void*> GuildNameMap;
    GuildNameMap& map = *(GuildNameMap*)((BYTE*)pMgr + 0x2C);
    GuildNameMap::iterator it = map.find(strName);
    if (it == map.end())
        return NULL;
    return it->second;
}

// sub_51DD90 (part 43)
CGObjPC* CGame::FindPCByName2(const char* pszName)
{
    GamePCNameMap::iterator it = m_mapPCByName2.find(std::string(pszName));
    if (it == m_mapPCByName2.end())
        return NULL;
    return it->second;
}

#undef GOBJ_TYPEID_TEST
