#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

class CGObjPC;
class CMsg;
class CTrainingCampCommon;
class CTrainingCampManager;
class TrainingCampMember;

// GObjPC_TrainingCampReq.cpp (part 43): the training camp (academy) requests of a player
// (0xB470 .. 0xB47E). They are checked here (GObjPC_TrainingCamp.cpp has the checks of
// sub_4E4680 ..) and carried out by the camp manager (g_pTrainingCampManager 0xD6A99C, asserted
// by the callers). The handlers are __thiscall on the player with the request pushed (the
// player's message table); each answers a refusal with GObjPC_SendError and the opcode in its
// comment.

// sub_518FD0: a camp is founded at an NPC with interaction 3 (0xB470; the refusal 0x681C
// carries the DWORD of the check: {2, 0x681C, DWORD}).
void GObjPC_OnCampCreateReq(CGObjPC* pPC, CMsg* pMsg);
// sub_519120: the leader request 0xB471 (the refusal 0x681D carries the DWORD of the check).
void GObjPC_OnCampReqB471(CGObjPC* pPC, CMsg* pMsg);
// sub_519230: the leader invites the player of the game ID (0xB472; a level up to 39 joins as
// a trainee, up to 59 as a mentor).
void GObjPC_OnCampInviteReq(CGObjPC* pPC, CMsg* pMsg);
// sub_5193A0: the leader removes the member of the name (0xB473).
void GObjPC_OnCampKickReq(CGObjPC* pPC, CMsg* pMsg);
// sub_519510: a member leaves the camp (0xB474).
void GObjPC_OnCampLeaveReq(CGObjPC* pPC, CMsg* pMsg);
// sub_519600: a member graduates (0xB475; a trainee rates with a BYTE index 0 .. 4).
void GObjPC_OnCampGraduateReq(CGObjPC* pPC, CMsg* pMsg);
// sub_519770: the leader graduates the member of the name (0xB476).
void GObjPC_OnCampGraduateMemberReq(CGObjPC* pPC, CMsg* pMsg);
// sub_519900: the leader sends two names (0xB477; a name taken in the shard database ends the
// request without an answer).
void GObjPC_OnCampReqB477(CGObjPC* pPC, CMsg* pMsg);
// sub_519AD0: the request 0xB478 at an NPC with interaction 3.
void GObjPC_OnCampReqB478(CGObjPC* pPC, CMsg* pMsg);
// sub_519C70 / sub_519CC0: the requests 0xB47D / 0xB47E, read by the manager.
void GObjPC_OnCampReqB47D(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnCampReqB47E(CGObjPC* pPC, CMsg* pMsg);
// sub_519D40: a member (not the leader) whose save-up buff runs 60 minutes or more tells the
// shard manager 0x7C84 {own name, leader name, RemainBuffPoint}; no answer.
void GObjPC_OnCampBuffNoticeReq(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// Provided by GS73 (the camp manager jobs; the manager is asserted by the callers, it is not
// passed except to sub_5DF010) and GS74 (the camp lookups)

// sub_5DEDC0 (player in ecx): the camp of the player is founded; 1 or the error.
WORD TrainingCampManager_Sub5DEDC0(CGObjPC* pPC);
// sub_5DF140 (player in eax): the job of the 0xB471 request; 1 or the error.
WORD TrainingCampManager_Sub5DF140(CGObjPC* pPC);
// sub_5DF8B0 (target in eax, player in ecx, camp pushed): the invitation; 1 or the error.
WORD TrainingCampManager_Sub5DF8B0(CGObjPC* pTarget, CGObjPC* pPC, CTrainingCampCommon* pCamp);
// sub_5DEEB0 (player in eax, member in ebx, kind pushed: 1 leave, 2 kick): 1 or the error.
WORD TrainingCampManager_Sub5DEEB0(CGObjPC* pPC, TrainingCampMember* pMember, BYTE byKind);
// sub_5DEF20 (player in ebx; member, kind, value pushed): the graduation (kind 1 own with the
// rating, kind 0 by the leader with 1); 1 or the error.
WORD TrainingCampManager_Sub5DEF20(CGObjPC* pPC, TrainingCampMember* pMember, BYTE byKind,
                                   int nValue);
// sub_5DF070 (player in eax, second name in ebx, first name pushed): 1 or the error.
WORD TrainingCampManager_Sub5DF070(CGObjPC* pPC, std::string* pSecond, std::string* pFirst);
// sub_5DF010 (player in edi, manager pushed): 1 or the error (TrainingCamp.cpp).
WORD TrainingCampManager_Sub5DF010(CGObjPC* pPC, CTrainingCampManager* pMgr);
// sub_5DF240 (request in ecx, player in ebx) / sub_5DF260 (request in ebx, player in edi): the
// requests 0xB47D / 0xB47E; 1 or the error.
WORD TrainingCampManager_Sub5DF240(CGObjPC* pPC, CMsg* pMsg);
WORD TrainingCampManager_Sub5DF260(CGObjPC* pPC, CMsg* pMsg);
// sub_5DD3F0 / sub_5DD490 (member in eax): the member may be kicked / may leave.
BOOL TrainingCampMember_Sub5DD3F0(TrainingCampMember* pMember);
BOOL TrainingCampMember_Sub5DD490(TrainingCampMember* pMember);
// sub_5E42C0 (name in ebx, camp pushed): the member of the name, NULL without one
// (TrainingCamp.cpp).
TrainingCampMember* TrainingCamp_FindMemberByName(CTrainingCampCommon* pCamp,
                                                  const char* pszName);
