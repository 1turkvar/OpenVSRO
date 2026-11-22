#pragma once

#include <winsock2.h>
#include <windows.h>

#include <string>

#include "ServerCommon/TrainingCampCommon.h"
#include "GameServer/Transaction.h"

// TrainingCamp.h: the leaf functions of the game server's training camp (CTrainingCampCommon
// and its members, shared with SR_ShardManager) and of the camp manager (CTrainingCampManager,
// GetSingleton_CTrainingCampManager; the class comes with a later chunk). The camp of a player
// is CGObjPC +0x1CCC.
//
// The game server's copies of the shared code: TrainingCampMemberBuffData::ctor (0x5E3300),
// TrainingCampMember::ctor (0x5E3320), PoolObject_Alloc<TrainingCampMemberBuffData> (0x5E3400,
// inlined in SR_ShardManager's TrainingCampMember::Init), CTrainingCampCommon::CountMentors /
// CountTrainees (0x5E43E0 / 0x5E4460).

class CGObjPC;
class CTrainingCampManager;

// sub_5E42C0 (name in ebx, camp pushed): the member whose name equals the name (case
// insensitive, CompareStringA), NULL for a name shorter than two characters or no such member.
TrainingCampMember* TrainingCamp_FindMemberByName(CTrainingCampCommon* pCamp,
                                                  const char* pszName);

// sub_5DE760 (text in eax, sender name in ecx, camp pushed; CGObjChar::vf382): the training camp
// chat to the shard manager: 0x7C81 {6, the camp ID, 16, the name, the text}. al: the send
// result; the caller ignores it.
void TrainingCamp_SendChat(const std::string& strText, const std::string& strName,
                           CTrainingCampCommon* pCamp);

// sub_5DEE80 (__thiscall on the player; sub_4DEF90): the player's entry in his camp forgets the
// player (member +0x38). The caller ignores eax.
void GObjPC_TrainingCampSub5DEE80(CGObjPC* pPC);

// sub_5DCB70 (manager in eax, CharID pushed; sub_5E1860): the camp of the character in the map
// +0x20 of the manager, NULL without one (CTrainingCampManager::FindCampByChar 0x455f70 of
// SR_ShardManager).
CTrainingCampCommon* TrainingCampManager_FindCampByChar(CTrainingCampManager* pMgr,
                                                        DWORD dwCharID);

// sub_5DF010 (player in edi, manager pushed; the 0xB478 request at an NPC): 0xB478 {1, the
// payload of the manager's packet +0x2C}; returns 1.
WORD TrainingCampManager_Sub5DF010(CGObjPC* pPC, CTrainingCampManager* pMgr);

// The failure answers of sub_5E0FA0 (job in eax / edi, error pushed / in ebx), Transaction.h:
//   sub_5E1110 WaitResponse_SendError<0xB471>, sub_5E10B0 WaitResponse_SendErrorByParam2<0xB474,
//   0xB473>, sub_5E10E0 <0xB475, 0xB476>, sub_5E12A0 <0xB477>, sub_5E12D0 <0xB47A>, sub_5E1300
//   <0xB47B>, sub_5E1330 <0xB47C>, sub_5E1360 <0xB47D>.

// The codes of the training camp honor buff skills by honor rank (0xC67418, 5 strings of 0x1C;
// dynamic initializer sub_ACC430, destroyed at exit by the vector destructor iterator it
// registers). The honor buff code (sub_5DD9B0, "[EngageHonorBuffSkill]") walks it from the last
// entry down. The last entry is empty.
const int TRAINING_CAMP_HONOR_BUFF_COUNT = 5;
extern std::string g_astrTrainingCampHonorBuffSkill[TRAINING_CAMP_HONOR_BUFF_COUNT];
