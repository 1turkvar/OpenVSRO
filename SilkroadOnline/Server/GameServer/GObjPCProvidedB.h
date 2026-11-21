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

// ---------------------------------------------------------------------------------------------
// Provided by GS37 / GS38

// sub_4F76E0 (message in eax; update, mode pushed; sub_4DF6B0): the update as a storage request.
void Msg_WriteStorageUpdate(CMsg* pMsg, STORAGE_UPDATE* pUpdate, int nMode);
// sub_4FA430 (__stdcall; sub_4DF6B0): the COS of the loaded data are spawned
// (CGObjPC_COSManager::SpawnLoaded of GS38).
void COSManager_SpawnLoaded(CGObjPC_COSManager* pMgr);
// sub_4F9820 (unit in ebx, stamp pushed; CGObjPC::vf391, sub_4E4410): Timestamp_GetSpan from the
// stamp to the local time now (GS38 GObjPCRecord.h).
LONG Timestamp_GetSpanToNow(int nUnit, const TIMESTAMP_STRUCT* pFrom);

// sub_4F9380 (__fastcall, reference data in edx; sub_4E13B0): the ID of the quest with the code
// name, 0 when there is none (GS38 GObjPCRecord.h).
class CGameReferenceData;
DWORD GameRefData_FindQuestID(CGameReferenceData* pRef, const std::string* pstrCodeName);

// ---------------------------------------------------------------------------------------------
// Provided by GS56 (CGObjPC_QuestManager; GS36 GObjPC_Calls.h has the same names)

class CGObjPC_QuestManager;
// sub_570C90 (ID in eax, manager pushed): the status of the quest.
BYTE QuestMgr_GetQuestStatus(DWORD dwQuestID, CGObjPC_QuestManager* pMgr);
// sub_5713D0 (ID in eax, manager pushed)
WORD QuestMgr_GetAchievementCount(DWORD dwQuestID, CGObjPC_QuestManager* pMgr);

// ---------------------------------------------------------------------------------------------
// Provided by the guild part (CGuild, CGuildManager, the alliance)

// sub_5C3770 (player in eax, guild in edi; CGObjPC::vf391): the guild member of the player.
void GObjPC_GuildSub5C3770(CGObjPC* pPC, CGuild* pGuild);
// CGuild slot 5 (+0x14; stream, mask pushed) / slot 8 (+0x20; message pushed).
void Guild_WriteToStream(CGuild* pGuild, CByteStream* pStream, BYTE byMask);
void Guild_WriteSlot8(CGuild* pGuild, CMsg* pMsg);
// The byte +0x44 of a guild (tested above 0 by CGObjPC::vf391).
inline BYTE Guild_GetByte44(CGuild* pGuild)
{
    return *((BYTE*)pGuild + 0x44);
}
// CGuildManager slot 9 (+0x24; alliance ID pushed): the alliance, NULL without one.
void* GuildManager_FindAlliance(CGuildManager* pMgr, DWORD dwAllianceID);
// sub_5B8EB0 (message in ebx, alliance in edi): the alliance into the message.
void Alliance_WriteToMsg(CMsg* pMsg, void* pAlliance);
// sub_5C4BA0 (member in eax; sub_4E1AD0): the slots of the guild chest of the member's guild.
int GuildMember_GetGuildChestSize(void* pGuildMember);
// The data buffer 0xC66A00 that g_PCDataStream (0xCD3A80) attaches to; its +08 / +0C are
// cleared before the attach.
extern GAME_DATA_BUFFER g_PCDataBuffer;

// ---------------------------------------------------------------------------------------------
// Provided by GS74 (the training camp of the game server)

// sub_5DCDE0 (player in esi, camp in ebx): the camp gets the player that entered the world.
void TrainingCamp_Sub5DCDE0(CTrainingCampCommon* pCamp, CGObjPC* pPC);
// sub_5DE820 (camp in ecx, CharID in edi)
void TrainingCamp_Sub5DE820(CTrainingCampCommon* pCamp, DWORD dwCharID);
// 0x5E3A00 (IDA's j_STL_vector_Xran_85) is TrainingCampMember_GetSaveUpBuff (AQGameJobs.h).
// sub_5E3A20 (member in edi): the buffs of type 4 with a donor among the slots from 1, -1 (logged)
// for a NULL buff or buff record.
int TrainingCampMember_CountDonorBuffs(TrainingCampMember* pMember);
// sub_5E3900 (member in ecx): the first buff of type 4 with a record from slot 1, NULL without.
TrainingCampMemberBuffData* TrainingCampMember_FindDonorBuff(TrainingCampMember* pMember);
// 0x5E3AB0 (IDA's NoOp_7, member in ecx): the save-up buff (slot 0) is of type 2, 0 without it.
BOOL TrainingCampMember_IsSaveUpBuffType2(TrainingCampMember* pMember);
// sub_5DD350 (camp in eax; sub_4E4780).
DWORD TrainingCamp_Sub5DD350(CTrainingCampCommon* pCamp);
class CTrainingCampManager;
// sub_5E1870 (__stdcall manager, CharID, kind; sub_4E4410): the manager takes the buff kind.
BOOL TrainingCampManager_Sub5E1870(CTrainingCampManager* pMgr, DWORD dwCharID, BYTE byKind);
// sub_5E1E50 (__stdcall manager, kind, value, donor, out; sub_4E4580).
BOOL TrainingCampManager_Sub5E1E50(CTrainingCampManager* pMgr, int nKind, DWORD dwValue,
                                   DWORD dwDonor, DWORD* pdwResult);
// GS35: sub_4EA5F0 (player in eax): the ID of the training camp (+0x1CCC), 0 without one.
DWORD GObjPC_GetTrainingCampID(CGObjPC* pPC);

// ---------------------------------------------------------------------------------------------
// Provided by the siege fortress and game world parts

// sub_62EBE0 (manager in ecx, stream in eax, guild ID pushed; sub_4E04D0).
void SiegeFortressMgr_WriteGuildInfo(CSiegeFortressMgr* pMgr, CMsgStream* pStream,
                                     DWORD dwGuildID);
// sub_635190 (fortress in eax, player in edi; manager, stream pushed; sub_4E05A0): FALSE when
// nothing was written.
BOOL SiegeFortressMgr_Sub635190(CSiegeFortressMgr* pMgr, CMsgStream* pStream, DWORD dwFortress,
                                CGObjPC* pPC);
// sub_635170 (fortress in eax; manager, stream pushed; sub_4E0680).
void SiegeFortressMgr_Sub635170(CSiegeFortressMgr* pMgr, CMsgStream* pStream, DWORD dwFortress);
// sub_6351C0 (fortress in eax; manager, player, stream pushed; sub_4E0750): FALSE when nothing
// was written.
BOOL SiegeFortressMgr_Sub6351C0(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsgStream* pStream,
                                DWORD dwFortress);
// CGameWorld slot 28 (+0x70, no argument): the value slot 198 of an entering player gets.
class CGameWorld;
float GameWorld_Slot28(CGameWorld* pWorld);
// sub_5F88C0 (manager in ecx; world / layer, player pushed; CGObjPC::vf391): the player entered a
// siege world.
void GameWorldMgr_Sub5F88C0(CGameWorldMgr* pMgr, DWORD dwWorldLayer, CGObjPC* pPC);

// ---------------------------------------------------------------------------------------------
// Provided by GS90 / GS9x (the member blocks of CGObjPC)

// sub_656060 (manager in eax; CGObjPC::vf391): the timed jobs start.
void TimedJobMgr_Start(CTimedJobManagerForPC* pMgr);
// sub_64BAE0 (__stdcall; CGObjPC::vf391): the block +0x1F40 after the world entry.
void Block1F40_OnEnterWorld(PC_BLOCK_1F40* pBlock);

// ---------------------------------------------------------------------------------------------
// Provided by GS35 (the same names in its GObjPC_Basic.h / GObjPC_Social.h)

class CGObjChar;
class CFlagWorldManager;
class CBattleArenaManager;
// sub_4EB590 (player in eax, value in esi): slot 8 of the world context controller.
int GObjPC_CallController8(CGObjPC* pPC, int nValue);
// sub_4EAFD0 / sub_4EAE70 / sub_4EB140: the TotalPK / PKPenaltyPoint / DailyPK offsets.
int GObjPC_OffsetTotalPK(int nAmount, CGObjPC* pPC, BOOL bSave);
void GObjPC_OffsetPKPenaltyPoint(int nAmount, CGObjPC* pPC);
void GObjPC_OffsetDailyPK(int nAmount, CGObjPC* pPC, BOOL bSave);
// sub_4EB620 (player in edi, other in esi) / sub_4EB390 (character in esi, other pushed).
BOOL GObjPC_IsJobEnemyOf(CGObjChar* pPC, CGObjChar* pOther);
BOOL GObjPC_IsHostileGuild(CGObjChar* pChar, CGObjPC* pOther);
// GS90 / GS96: sub_648220 (IDA's CPartyManager::FindParty_wrap) / sub_646160, sub_6676C0 /
// sub_669C80.
BOOL FlagWorldManager_HasWorld(CFlagWorldManager* pMgr, const DWORD* pdwWorldLayer);
BOOL FlagWorldManager_Sub646160(CGObjChar* pOwner, CGObjChar* pCaster, CFlagWorldManager* pMgr);
BOOL BattleArenaManager_HasWorld(CBattleArenaManager* pMgr, const DWORD* pdwWorldLayer);
BOOL BattleArenaManager_Sub669C80(CGObjChar* pOwner, CGObjChar* pCaster,
                                  CBattleArenaManager* pMgr);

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
// sub_580900 (name in ecx, quest manager pushed): the quest of the code name (+4 its ID), NULL
// without one. GItemExpendable.h declares the same address as QuestManager_Sub580900 (BOOL).
const BYTE* QuestManager_FindQuestByName(const char* pszName, Quest::CQuestManager* pMgr);
// sub_56FF50 (manager in eax, ID pushed; GS36 GObjPC_Calls.h): the quest data, NULL without.
BYTE* QuestMgr_FindQuestData(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);
// sub_4F0E80 (player in eax; GS36 / GS37): the client configuration into g_PCDataStream.
void GObjPC_WriteClientConfig(CGObjPC* pPC);
// sub_6149E0 (__stdcall): the manager 0xD6A9B0 writes into g_PCDataStream.
void Manager_D6A9B0_Sub6149E0(CManager_D6A9B0* pMgr);
// The game server's copy of PackedDateTime_GetLocal (SR_ShardManager 0x43F8C0,
// ShardManager/PackedDateTime.h): the local time packed into a DWORD.
void PackedDateTime_GetLocal(DWORD* pdwOut);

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
