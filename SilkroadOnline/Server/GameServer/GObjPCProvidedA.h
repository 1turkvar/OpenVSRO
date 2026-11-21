#pragma once

#include <winsock2.h>
#include <windows.h>


class CGObjPC;
class CGObjPC_COSManager;
class CGObjPC_QuestManager;
class CGObjPC_SpotManager;
class CTimedJobManagerForPC;
class CMsg;
class CGameWorld;
class CBattleArenaManager;
class CManager_D6A998;
struct PC_BLOCK_1F40;
struct PC_TRIJOB_BLOCK;
struct PC_BLOCK_22C0;

// GObjPCProvidedA.h: what the CGObjPC bodies of GObjPC_Life.cpp, GObjPC_State.cpp and the
// other GObjPC_*.cpp files of this part call in classes and parts that come later. Each block
// names its owner; the owner replaces the declaration with its definition (or a member).

// The COS manager of the player is CGObjPC_COSManager (GObjPC_COSManager.h: Initialize
// sub_4F9DC0, Release sub_4F9FA0, RemoveAll sub_4FA1F0, SendOwnerState sub_4FC880). The column
// setters of the player record (sub_4F95A0 .. sub_4F9950) are CDBRecordT<CInstancePC>::SetColumn,
// sub_4F9850 is InstancePC_SetPosition (GObjPCRecord.h).

// ---------------------------------------------------------------------------------------------
// Provided by GS56 / GS58 / GS63 / GS80 / GS90 / GS103 (the member blocks of CGObjPC)

// GObjPC_QuestManager.cpp: sub_56F4F0 (__stdcall; CGObjPC::vf212): the quests of the player from the list (PCData +0x84).
BOOL QuestManager_Init(CGObjPC_QuestManager* pMgr, CGObjPC* pOwner, void* pQuestList);
// sub_56F9A0 (__stdcall; CGObjPC::vf214): every quest let go.
void QuestManager_Clear(CGObjPC_QuestManager* pMgr);
// sub_579AC0 (__stdcall; CGObjPC::vf214; GObjPC_SpotManager.cpp): every spot let go; the
// list's head node.
int SpotManager_Clear(CGObjPC_SpotManager* pMgr);
// TimedJobMgr_Init (sub_655F10, GObjPC_COSManager.h; CGObjPC::vf212): the timed jobs of the
// player from the list (PCData +0x40). sub_655AC0 (CTimedJobManagerForPet::Clear, the same code
// for the player): TimedJobMgr_Clear.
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

// GS36 (GObjPC_Calls.h): sub_4F0540 GObjPC_ClearTalkMenu, sub_4EB860 / sub_4EBA60
// GObjPC_NotifyTrainingCampExpBuff / _Buffs. GS37: sub_4F1DA0 GObjPC_ReleaseTokens
// (GObjPC_Token.h), sub_4F23C0 / 0x4F2250 GObjPC_DeleteAlchemyMeritOps / _Create..
// (AlchemyMeritOp.h).

// ---------------------------------------------------------------------------------------------
// The stall and the party of the player (part 42: GObjPC_FMarket.cpp / GObjPC_Party.cpp) and
// the open market search (part 43: GObjPC_OpenMarket.cpp)

// sub_515DA0 (error in eax, player in esi; sub_4DEF00): the owner closes his stall (the manager
// closes it with the error; the log 0x47 with the kind of the reason).
void GObjPC_CloseOwnFMarket(CGObjPC* pPC, WORD wError);
// sub_515EE0 (player in eax; sub_4DEF00): a visitor (or the owner) leaves the stall.
void GObjPC_LeaveFMarket(CGObjPC* pPC);
// sub_51B5D0 (player in esi; sub_4DEF00, sub_4DF050): the open market search of the player ends.
void GObjPC_EndOpenMarketSearch(CGObjPC* pPC);
// sub_5144E0 (player in esi, mode pushed; sub_4DEF90): the player leaves his party (mode 3, 1
// for the leave reason 4).
void GObjPC_LeaveParty(CGObjPC* pPC, int nMode);

// ---------------------------------------------------------------------------------------------
// Provided by the guild, training camp, messenger, battle arena, skill and game world parts

// sub_5C6080 (__thiscall on the player): the guild member leaves (sub_4DEF90; sub_5C62E0 before
// it is Guild_GatherSkillPoints, GObjPC_Exp.h). Guild.cpp.
void GObjPC_GuildSub5C6080(CGObjPC* pPC);
// sub_5DEE80 (__thiscall on the player, after the training camp manager is asserted;
// TrainingCamp.cpp).
void GObjPC_TrainingCampSub5DEE80(CGObjPC* pPC);
// sub_5D7580 (__thiscall on the player, the messenger manager pushed; sub_4DF050).
void GObjPC_MessengerSub5D7580(CGObjPC* pPC, CManager_D6A998* pMgr);
// sub_669C20 (player in esi; manager, 4 pushed; sub_4DF050): the battle arena game of the
// player ends.
void BattleArenaMgr_Sub669C20(CBattleArenaManager* pMgr, int nReason, CGObjPC* pPC);
// sub_59ACD0 (__stdcall, the skill block +0xA30; sub_4DF290, CGObjPC::vf391).
void SkillBlock_Sub59ACD0(void* pBlock);
// CGameWorld slot 36 (+0x90): the return point of the player in the world (world, region,
// position); FALSE without one.
BOOL GameWorld_GetReturnPoint(CGameWorld* pWorld, CGObjPC* pPC, WORD* pwWorld, WORD* pwRegion,
                              float* pPos);

// ---------------------------------------------------------------------------------------------
// Provided by GS194

// sub_937800 (__cdecl; CGObjPC::vf158): a network message 0x2209 to the agent server with the
// client ID and the opcode in front.
CMsg* AgentMsg_AllocForClient(int nOpcode, DWORD dwClientID);
