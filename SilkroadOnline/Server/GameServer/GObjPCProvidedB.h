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
// sub_5E3A00 (__thiscall; IDA's j_STL_vector_Xran_85): the buff of slot 0 (the vector +0x3C,
// at(0): out_of_range when it is empty).
TrainingCampMemberBuffData* TrainingCampMember_GetFirstBuff(TrainingCampMember* pMember);
// sub_5E3A20 (member in edi): the buffs of type 4 with a donor among the slots from 1, -1 (logged)
// for a NULL buff or buff record.
int TrainingCampMember_CountDonorBuffs(TrainingCampMember* pMember);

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
