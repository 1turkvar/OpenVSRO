#pragma once

#include <winsock2.h>
#include <windows.h>


class CGObjPC;
class CGObjPC_COSManager;
class CGObjPC_QuestManager;
class CGObjPC_SpotManager;
class CTimedJobManagerForPC;
class CMsg;
struct PC_BLOCK_1F40;
struct PC_TRIJOB_BLOCK;
struct PC_BLOCK_22C0;

// GObjPCProvidedA.h: what the CGObjPC bodies of GObjPC_Life.cpp, GObjPC_State.cpp and the
// other GObjPC_*.cpp files of this part call in classes and parts that come later. Each block
// names its owner; the owner replaces the declaration with its definition (or a member).

// ---------------------------------------------------------------------------------------------
// Provided by GS38 (CGObjPC_COSManager, 0x4F8B50 ..)

// sub_4F9FA0 (__stdcall; CGObjPC::vf214, the manager's dtor): every COS let go, the lists and
// maps emptied.
void COSManager_Clear(CGObjPC_COSManager* pMgr);
// sub_4F9DC0 (__thiscall on the manager; player, the CharData vector of the COS pushed;
// CGObjPC::vf212): the COS of the player from the loaded data. FALSE on failure.
BOOL COSManager_Init(CGObjPC_COSManager* pMgr, CGObjPC* pOwner, void* pvecCharData);
// sub_4FC880 (manager in eax, kind pushed; sub_4E0B20 1, sub_4E2940 2): the COS follow a state
// change of the owner.
void COSManager_OnOwnerStateChanged(CGObjPC_COSManager* pMgr, int nKind);
// sub_4FA1F0 (manager in ecx, reason in bl; sub_4DEF90): the COS leave with the owner.
void COSManager_OnOwnerLeave(CGObjPC_COSManager* pMgr, BYTE byReason);

// ---------------------------------------------------------------------------------------------
// Provided by GS38: the column setters of the player record (CInstancePC) are the
// DBRecord_SetColumn instances of RecordT.h (sub_4F95A0 / sub_4F95D0 / sub_4F9600 /
// sub_4F9850 / sub_4F9920 / sub_4F9950 ...); GObjPC_*.cpp call DBRecord_SetColumn directly.

// ---------------------------------------------------------------------------------------------
// Provided by GS56 / GS58 / GS63 / GS80 / GS90 / GS103 (the member blocks of CGObjPC)

// sub_56F4F0 (__stdcall; CGObjPC::vf212): the quests of the player from the list (PCData +0x84).
BOOL QuestManager_Init(CGObjPC_QuestManager* pMgr, CGObjPC* pOwner, void* pQuestList);
// sub_56F9A0 (__stdcall; CGObjPC::vf214): every quest let go.
void QuestManager_Clear(CGObjPC_QuestManager* pMgr);
// sub_579AC0 (__stdcall; CGObjPC::vf214): every spot let go.
void SpotManager_Clear(CGObjPC_SpotManager* pMgr);
// sub_655F10 (__stdcall; CGObjPC::vf212): the timed jobs of the player from the list (PCData
// +0x40); sub_655AC0 (CTimedJobManagerForPet::Clear, the same code for the player):
// TimedJobMgr_Clear.
BOOL TimedJobMgr_Init(CTimedJobManagerForPC* pMgr, CGObjPC* pOwner, void* pTimedJobList);
void TimedJobMgr_Clear(CTimedJobManagerForPC* pMgr);
// sub_656500 (manager in ?, value pushed; sub_4E2940): the PK state of the owner changed.
void TimedJobMgr_OnPKStateChanged(CTimedJobManagerForPC* pMgr, BYTE byState);
// sub_59A680 (skill list in eax; block, player, mastery list pushed; CGObjPC::vf212): the
// learned skills and masteries of the player. FALSE on failure.
BOOL SkillBlock_LoadPCSkills(void* pSkillList, void* pBlock, CGObjPC* pOwner,
                             void* pMasteryList);
// sub_59E870 (block in eax; sub_4E30D0): the highest level among the masteries.
BYTE SkillBlock_GetMaxMasteryLevel(void* pBlock);
// sub_60D9D0 (block in esi; player, trijob record, safe trade record pushed; CGObjPC::vf212) /
// sub_60D960 (block in esi; CGObjPC::vf214, the dtor): the trijob records taken / given back.
BOOL TrijobBlock_Init(PC_TRIJOB_BLOCK* pBlock, CGObjPC* pOwner, void* pTrijob, void* pSafeTrade);
void TrijobBlock_Release(PC_TRIJOB_BLOCK* pBlock);
// sub_64B340 (__stdcall; CGObjPC::vf214): the block +0x1F40 back to its empty state.
void Block1F40_Clear(PC_BLOCK_1F40* pBlock);
// sub_69E1F0 (block in ecx, player in eax, list pushed; CGObjPC::vf212): the collection book
// of the player (PCData +0xE4). FALSE on failure. sub_69E210 (block in eax; CGObjPC::vf214):
// the collection book let go.
BOOL CollectionBook_Init(PC_BLOCK_22C0* pBlock, CGObjPC* pOwner, void* pList);
void CollectionBook_Release(PC_BLOCK_22C0* pBlock);

// ---------------------------------------------------------------------------------------------
// Provided by GS36 / GS37 (CGObjPC, 0x4EB860 .. 0x4F8B50)

// sub_4F0540 (player in eax; CGObjPC::vf214, sub_4F0420, sub_5107C0): m_lst2194 emptied.
void GObjPC_ClearList2194(CGObjPC* pPC);
// sub_4F1DA0 (__cdecl, the player in a register; CGObjPC::vf214 ..): the token map +0x22A4
// let go.
void GObjPC_ReleaseTokens(CGObjPC* pPC);
// sub_4F23C0 (player in edi; CGObjPC::vf214): the vector +0x22B0 let go.
void GObjPC_ReleaseVector22B0(CGObjPC* pPC);
// OptLvGroupOp::ctor (0x4F2250, IDA's name; __stdcall; CGObjPC::vf212): the last step of the
// creation, 0 on failure.
int __stdcall GObjPC_InitOptLvGroups(CGObjPC* pPC);

// ---------------------------------------------------------------------------------------------
// Provided by GS194

// sub_937800 (__cdecl; CGObjPC::vf158): a network message 0x2209 to the agent server with the
// client ID and the opcode in front.
CMsg* AgentMsg_AllocForClient(int nOpcode, DWORD dwClientID);
