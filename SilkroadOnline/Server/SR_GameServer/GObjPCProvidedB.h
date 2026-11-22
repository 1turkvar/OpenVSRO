#pragma once

#include <winsock2.h>
#include <windows.h>
#include <sql.h>
#include <sqlext.h>
#include <string>

class CByteStream;
class CGameWorldMgr;
class CGObjPC;
class CGObjPC_COSManager;
class CGuild;
class CGuildManager;
class CMsg;
class CMsgStream;
class CSiegeFortressMgr;
class CTimedJobManagerForPC;
class CTrainingCampCommon;
class TrainingCampMember;
class TrainingCampMemberBuffData;
struct GAME_DATA_BUFFER;
struct PC_BLOCK_1F40;
struct STORAGE_UPDATE;

// GObjPCProvidedB.h: what the CGObjPC bodies of GObjPC_Enter.cpp and the other GObjPC_*.cpp
// files of the second run of this part call in later parts. Each block names its owner; the
// owner replaces the declaration with its definition (or a member).

// GS37 / GS38: sub_4F76E0 Msg_WriteStorageUpdate (GObjPC_StorageMsg.h), sub_4FA430
// CGObjPC_COSManager::SpawnLoaded, sub_4F9820 Timestamp_GetSpanToNow / sub_4F9380
// GameRefData_FindQuestID (GObjPCRecord.h).

// GS56: the quest manager calls (QuestMgr_GetQuestStatus, QuestMgr_GetAchievementCount,
// QuestMgr_FindQuestData, ..) are declared in GObjPC_Calls.h (GS36).

// ---------------------------------------------------------------------------------------------
// Provided by the guild part (CGuild, CGuildManager, the alliance)

// sub_5C3770: CGuild::AttachPC (Guild.h).
// CGuild slot 5 (+0x14; stream, mask pushed) / slot 8 (+0x20; message pushed).
void Guild_WriteToStream(CGuild* pGuild, CByteStream* pStream, BYTE byMask);
void Guild_WriteSlot8(CGuild* pGuild, CMsg* pMsg);
// The byte +0x44 of a guild: CGuild::GetByte44 (Guild.h).
// CGuildManager slot 9: CGuildMgrCommon::FindAlliance (GuildCommon.h).
// sub_5B8EB0: CAlliance::WriteToMsg (GuildCommon.h, SR_GameServer\AssociationReputationMgr.cpp).
// sub_5C4BA0 is CGuild::GetChestSize (Guild.h).
// The data buffer 0xC66A00 that g_PCDataStream (0xCD3A80) attaches to; its +08 / +0C are
// cleared before the attach.
extern GAME_DATA_BUFFER g_PCDataBuffer;
// The data buffer 0xC66A14 (the one after it) that CGuildManager::OnGuildJoined (sub_5C8D40)
// attaches g_PCDataStream to.
extern GAME_DATA_BUFFER g_GuildDataBuffer;

// ---------------------------------------------------------------------------------------------
// Provided by GS74 (the training camp of the game server)

// sub_5DCDE0: CTrainingCamp::AttachPC (TrainingCamp.h).
// sub_5DE820: CTrainingCamp::ReloadMemberBuffs (TrainingCamp.h).
// 0x5E3A00 (IDA's j_STL_vector_Xran_85) is TrainingCampMember::GetSaveUpBuff
// (TrainingCampCommon.h).
// sub_5E3A20 / 0x5E3AB0: TrainingCampMember::CountDonorBuffs / IsSaveUpBuffType2
// (TrainingCampCommon.h).
// sub_5E3900 (member in ecx): the first buff of type 4 with a record from slot 1, NULL without.
TrainingCampMemberBuffData* TrainingCampMember_FindDonorBuff(TrainingCampMember* pMember);
// sub_5DD350 (camp in eax; sub_4E4780).
DWORD TrainingCamp_Sub5DD350(CTrainingCampCommon* pCamp);
class CTrainingCampManager;
// sub_5E1870: CTrainingCampManager::OnSaveUpBuffChanged (TrainingCamp.h).
// sub_5E1E50 (__stdcall manager, kind, value, donor, out; sub_4E4580).
BOOL TrainingCampManager_Sub5E1E50(CTrainingCampManager* pMgr, int nKind, DWORD dwValue,
                                   DWORD dwDonor, DWORD* pdwResult);

// ---------------------------------------------------------------------------------------------
// Provided by the siege fortress and game world parts

// sub_62EBE0: CSiegeFortressMgr::WriteGuildInfo (SiegeFortress.h).
// sub_635190 (fortress in eax, player in edi; manager, stream pushed; sub_4E05A0): FALSE when
// nothing was written.
// CSiegeFortressMgr::Sub635190 (SiegeFortress.h).
// sub_635170 (fortress in eax; manager, stream pushed; sub_4E0680).
// CSiegeFortressMgr::Sub635170 (SiegeFortress.h).
// sub_6351C0 (fortress in eax; manager, player, stream pushed; sub_4E0750): FALSE when nothing
// was written.
// CSiegeFortressMgr::Sub6351C0 (SiegeFortress.h).
// CGameWorld slot 28 (+0x70, no argument): CGameWorld::Slot28 (GameWorld.h).
// sub_5F88C0 (manager in ecx; world / layer, player pushed; CGObjPC::vf391): the player entered a
// siege world.
// CGameWorldMgr::Sub5F88C0: GameWorldMgr.h.

// ---------------------------------------------------------------------------------------------
// Provided by GS90 / GS9x (the member blocks of CGObjPC)

// sub_656060 (manager in eax; CGObjPC::vf391): CTimedJobManager::Start (TimedJob.h).
// sub_64BAE0 (CGObjPC::vf391): PC_BLOCK_1F40::OnEnterWorld (CoolTime.h).

// GS35: CGObjPC::CallController8 (GObjPC_Basic.h), CGObjPC::OffsetTotalPK / _OffsetPKPenaltyPoint
// / _OffsetDailyPK, CGObjPC::IsJobEnemyOf, CGObjPC::IsHostileGuild, CGObjPC::GetTrainingCampID and
// the
// flag world / battle arena calls (GObjPC_Social.h).

// ---------------------------------------------------------------------------------------------
// Provided by GS80 (the trijob block, +0x1FB4) and the party / guild parts

// sub_60DD90 (block in eax, amount pushed; sub_4E2830): the trijob experience offset, nonzero
// when the value changed. sub_60E080 (block in esi): the trijob experience.
BOOL TrijobBlock_OffsetExp(void* pBlock, int nAmount);
DWORD TrijobBlock_GetExp(void* pBlock);
// sub_5BD7F0 (__thiscall on the player; party, target pushed; sub_4E1F60): the trijob
// experience of a kill shared in the party.
void Party_ShareTrijobExp(CGObjPC* pPC, void* pParty, CGObjChar* pTarget);
// sub_5C6FB0 (object hit in ebx, player in edi, target in esi; sub_4E1F60 kind 5, after the
// guild manager is asserted).
void GObjPC_GuildSub5C6FB0(CGObjChar* pHit, CGObjPC* pPC, CGObjChar* pTarget);
// sub_5C5760 (guild in esi; sub_4E2260): the guild takes part in the siege of the world.
BOOL Guild_Sub5C5760(void* pGuild);

// ---------------------------------------------------------------------------------------------
// Provided by the quest, serialisation and manager parts (sub_4E3BB0)

namespace Quest { class CQuestManager; }
class CManager_D6A9B0;
// sub_580900 Quest::CQuestManager::FindQuestByName: GItemExpendableUse.h.

// sub_4F0E80 CGObjPC::SerializeClientConfig (GS36, GObjPC_Calls.h).

// sub_6149E0: CManager_D6A9B0::WriteToPCDataStream (Manager_D6A9B0.h).
// The game server's copy of PackedDateTime_GetLocal (0x4F9320) is declared by
// SR_ShardManager/PackedDateTime.h (SR_ShardManager 0x43F8C0).

// ---------------------------------------------------------------------------------------------
// Provided by the owners of the service set (0x4114D0) and of the date-time class (0x4B51D0,
// 0x975530; sub_4E4680)

struct GOBJ_SERVICE_SET;
class CGObjCharEntry;
// sub_4114D0 (set in eax; kind, ID pushed): the entry of the kind for the ID, NULL without one.
CGObjCharEntry* GObjServiceSet_FindEntry(GOBJ_SERVICE_SET* pSet, BYTE byKind, int nID);
// The date-time object of the game server (0x28 bytes on the stack of sub_4E4680; its owner
// replaces this view).
struct GS_DATETIME
{
    BYTE    ab[0x28];
};
// CDateTime::GetCurrent_4B51D0 (out in esi): now.
void DateTime_GetCurrent(GS_DATETIME* pOut);
// IDA's CTJ_PenaltyKeeper::SetField_0x24 (out in eax, time in ecx): the date-time of a time.
void DateTime_FromTime(GS_DATETIME* pOut, __time32_t tTime);
// sub_975530 (out in eax, the first in ecx, the second in edx): the seconds from the second to
// the first (IDA's CTJ_PenaltyKeeper::GetField_0x0 reads them).
void DateTime_Diff(int* pnOut, const GS_DATETIME* pA, const GS_DATETIME* pB);
