#pragma once

#include <winsock2.h>
#include <windows.h>

class CGObjPC;
class CMsg;
class CGCharSkillBlock;

// GObjPC_SkillReq.cpp (part 42): the skill block requests of a player (__thiscall on the player,
// request pushed; the player's message table).

// sub_515AB0: the mastery request (DWORD mastery ID, BYTE); the relations hear 0x20 when the
// skill block took it (no answer here).
void GObjPC_OnMasteryReq(CGObjPC* pPC, CMsg* pMsg);
// sub_515B30: the berserk request (kind 1 starts it with a full gauge; 0xB0A7 on a refusal).
void GObjPC_OnBerserkReq(CGObjPC* pPC, CMsg* pMsg);
// sub_5169D0 / sub_516BB0: the skill restoration items (the item's RefObjID, a DWORD, a BYTE;
// 0xB202 / 0xB203 {2, error} unless the skill block posted the job).
void GObjPC_OnSkillRestoreReq(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnSkillRestore2Req(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// Provided by GS62 / GS63 (CGCharSkillBlock)

// sub_59C4E0 (__thiscall block; mastery ID, BYTE): 1 when the request is taken.
int SkillBlock_Sub59C4E0(CGCharSkillBlock* pBlock, DWORD dwMasteryID, BYTE byValue);
// sub_59F8B0 / sub_59FD60 (0x7800 when the job is posted): CGCharSkillBlock::WithdrawSkill /
// WithdrawMastery (GCharSkillBlock.h); the restore kind is their flags.
