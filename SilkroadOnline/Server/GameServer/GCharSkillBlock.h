#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>

class CGItem;
class CGObjChar;
class CSkillData;

namespace Skill
{
struct sLinkSkillData;
}

// GCharSkillBlock.cpp: the leaf functions of the skill block of a character (CGCharSkillBlock,
// CGObjChar +0xA30, 0x300 bytes; GObjChar.h). The block's first DWORD is its character. What the
// functions use of the block:
//   +0x020  17 maps keyed by the item (0x18 bytes apart; sub_59DEB0)
//   +0x1B0  256 overlap bits (four QWORDs), +0x1D0 flags (bit 0)
//   +0x1D8  the casting action (+0x18 -> +8 the skill)
//   +0x210  the link of the character (+0x10 active, +0x18 the actor: +8 skill, +0x68 the
//           partner link, +0xC the partner's game ID)
//   +0x234  std::map<DWORD, ...*> (sub_59E7C0)
//   +0x268  std::list of the buffs (+0x0C state, +0x10 active, +0x14 / +0x18 the actor: +8
//           skill ID / skill, +0x0C caster, BYTE +0x20)
//   +0x2E0  std::list of the links of the character's party (+0x10 active, +0x14 +8 the skill
//           ID, +0x18 the actor), +0x2E8 their count
// The declarations of the functions earlier parts call stay where those parts put them:
// SkillBlock_OnStatus24End (sub_59B300, GCharAbnormalStatusMgr.h), SkillBlock_HasOverlap
// (sub_59DB10), SkillBlock_FindBuff (sub_59EF90) and Buff_End (sub_59EFF0) (GSkillObject.h),
// SkillBlock_59DE00 (SkillAction.h), GObjPC_59DEB0 (GStorageOPPool.h) and
// SkillBlock_RemoveOwnerBuffs (sub_5A0240, GObjCOS.h).

// The resistance of the block against one abnormal state kind (17 of them at +0x14, 0x18 bytes
// apart; CGCharSkillBlock::GetStatusResist).
struct SKILL_STATUS_RESIST_ENTRY
{
    DWORD                   dw00;           // +00
    DWORD                   dw04;           // +04
    std::map<DWORD, DWORD>  mapValue;       // +08

    // sub_599740 (entry in eax): the highest key of mapValue, 0 when it is empty.
    DWORD GetTopValue();
};

struct SKILL_STATUS_RESIST
{
    std::map<DWORD, SKILL_STATUS_RESIST_ENTRY*> mapByLevel;    // +00
    std::map<CGItem*, DWORD>                    mapByItem;     // +0C (sub_59DEB0)

    // sub_5999E0 (resist in eax; out pointers pushed): the highest level of mapByLevel and the
    // top value of its entry (0 / 0 when empty), and the sum of the item values. eax is the
    // address of mapByItem; the only caller ignores it.
    void Query(int* pnItemSum, int* pnLevel, int* pnValue);
};
C_ASSERT(sizeof(SKILL_STATUS_RESIST) == 0x18);

// sub_59AFF0 (__stdcall block, skill; link in eax): 0xB0BE to the character's peer (the skill
// ID, link +0x14, link +0x10, the link's string). eax: the send result.
BOOL __stdcall SkillBlock_SendLinkData(BYTE* pBlock, const CSkillData* pSkill,
                                       const Skill::sLinkSkillData* pLink);
// sub_5A03A0 (__stdcall): the partner of the character's link takes its share (the first value
// of 'lkag' in percent) of *pnDamage; the character's command source gets event 2.
void __stdcall SkillBlock_ShareDamageWithLink(BYTE* pBlock, CGObjChar* pOwner, int* pnDamage);
// sub_59E7C0 (block in eax): the sum of BYTE +0x20 of the entries (+8) of the map +0x234 whose
// BYTE +0x0C is not 3.
int SkillBlock_SumMap234(BYTE* pBlock);
// sub_59F7B0 (block in eax; code name, count, value pushed): deletes nCount items of the code
// name from the character's inventory slot by slot (InquireSameItem / DelItem_EXT). 0x7805: too
// few items, 0x7803: a deletion failed, 0x7800: done.
WORD SkillBlock_DeleteItems(BYTE* pBlock, const char* pszCodeName, int nCount, DWORD dwValue);
// sub_5A04A0 (amount in eax, block in ecx): every active link of the list +0x2E0 recovers its
// share (the 'lkdh' percentages of amount / count, at most the third value) of HP and MP.
void SkillBlock_RecoverLinks(DWORD dwAmount, BYTE* pBlock);
// sub_5A1840 (skill in eax, other skill in ecx): TRUE when a byte of the other skill's overlap is
// 29 and the same byte of the skill is 29, or it is 35 and the byte is 35 or 29.
BYTE SkillData_IsOverlap29Or35(const CSkillData* pSkill, const CSkillData* pOther);

// Provided by chunk 10: sub_5A2940 (parameter in eax, the list +0x240 of the block in ecx;
// CGCharSkillBlock::RemoveSkillParams). Always 0.
int SkillBlock_RemoveParam(BYTE* pList240, const DWORD* pParam);
// Provided by chunk 11: sub_599CC0 (chance in eax; the roll map +0x04 of the block and the flags
// pushed; CGCharSkillBlock::Roll): 1 at 100 or more, else a roll against the map entry of the
// flags.
BOOL SkillBlock_RollMap(int nChance, BYTE* pMap04, DWORD dwFlags);
