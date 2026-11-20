#pragma once

#include <winsock2.h>
#include <windows.h>

#include "GameServer/GameServerExtern.h"
#include "GameServer/GameConfig.h"

// The calls the formulas and the game world (CGame) make into the game objects and the data
// they read. The classes belong to later parts; the free functions stand for their virtual slots
// (numbers in the comments) and the inline accessors for fields at fixed offsets. The owners
// replace them with the members.

class CGObjChar;
class CGObjPC;
class CSkillData;
class CGItem;

// ---------------------------------------------------------------------------------------------
// Provided by GS34 / GS36 (CGObjChar, the base of the players, monsters and NPCs)

// slot 10 (+0x28)
inline int GObjChar_IsMob(CGObjChar* pChar)
{
    return GObj_Cast(pChar)->IsMonster();
}
// slot 62 (+0xF8), 1: alive
inline BYTE GObjChar_GetState(CGObjChar* pChar)
{
    return GObj_Cast(pChar)->GetLifeState();
}
// slot 65 (+0x104): a value of the character's parameter table (attack points, defences,
// rates ...), by the parameter's number.
inline float GObjChar_GetParam(CGObjChar* pChar, int nParam)
{
    return GObj_Cast(pChar)->GetParam((WORD)nParam);
}
// slot 66 (+0x108)
inline int GObjChar_GetHP(CGObjChar* pChar)
{
    return GObj_Cast(pChar)->GetCurHP();
}
// slot 68 (+0x110)
inline int GObjChar_GetMaxHP(CGObjChar* pChar)
{
    return GObj_Cast(pChar)->GetMaxHP();
}
// slot 71 (+0x11C)
inline BYTE GObjChar_GetJobState(CGObjChar* pChar)
{
    return GObj_Cast(pChar)->GetJobState();
}
// slot 73 (+0x124)
inline BYTE GObjChar_GetLevel(CGObjChar* pChar)
{
    return GObj_Cast(pChar)->GetLevel();
}
// slot 74 (+0x128)
inline BYTE GObjChar_GetMaxLevel(CGObjChar* pChar)
{
    return GObj_Cast(pChar)->GetMaxLevel();
}
// slot 75 (+0x12C), 3: unique
inline BYTE GObjChar_GetMobRarity(CGObjChar* pChar)
{
    return GObj_Cast(pChar)->GetMonsterClass();
}
// slot 87 (+0x15C, __cdecl): the debug message of the character.
// A wrapper cannot forward the variadic slot (OutputChatMsg): the owner calls
// GObj_Cast(pChar)->OutputChatMsg(...) at the call sites.
void GObjChar_DebugPrintf(CGObjChar* pChar, const char* pszFormat, ...);
// slot 192 (+0x300)
inline BYTE GObjChar_GetMonsterType(CGObjChar* pChar)
{
    return GObj_Cast(pChar)->GetMonsterType();
}
// slot 270 (+0x438)
inline int GObjChar_IsGoldPet(CGObjChar* pChar)
{
    return GObj_Cast(pChar)->IsGoldPet();
}
DWORD GObjChar_GetSlot332(CGObjChar* pChar);                // slot 332 (+0x530)
CGItem* GObjChar_GetEquippedItem(CGObjChar* pChar, int nSlot);    // slot 350 (+0x578)
float GObjChar_GetSlot359(CGObjChar* pChar);                // slot 359 (+0x59C)

// sub_5A0330: the active parameter (buff value) with the ID in the list at +0xA30, NULL when
// there is none.
struct GOBJ_PARAM_VALUE
{
    DWORD   dwID;           // +0
    DWORD   dwValue;        // +4
};
const GOBJ_PARAM_VALUE* GObjChar_FindParamValue(CGObjChar* pChar, DWORD dwID);
// sub_4B3740 (ID in eax, the block +0x1EC of the character in edi; GParamKeeper.cpp): a value of
// the parameter keeper.
float GObjChar_GetRefParam(CGObjChar* pChar, DWORD dwID);
// sub_5237A0 (character in ecx, one argument).
BYTE GObjChar_Sub5237A0(CGObjChar* pChar, int nValue);
// sub_4A86A0 (__stdcall): the character gets the amount back (flag 0x40 from the absorb
// formula).
void GObjChar_Recover(CGObjChar* pChar, int nAmount, int nZero, DWORD dwFlags);

// Fields of the monster and the player the formulas read.
inline BYTE GObjMob_Field1CD8(CGObjChar* pChar)
{
    return *((BYTE*)pChar + 0x1CD8);
}
inline float GObjPC_GetExpRate(CGObjChar* pChar)            // +0x1CD8
{
    return *(float*)((BYTE*)pChar + 0x1CD8);
}
inline float GObjPC_GetSpRate(CGObjChar* pChar)             // +0x1CDC
{
    return *(float*)((BYTE*)pChar + 0x1CDC);
}
// +0x1CB8: an object of the player whose BYTE +0x10 bit 0 enables the level bonus of the
// experience (40FFE0); +0x34 -> +0x18 -> BYTE +0x88: 1 selects the larger bonus table.
inline const BYTE* GObjPC_Field1CB8(CGObjChar* pChar)
{
    return *(const BYTE**)((BYTE*)pChar + 0x1CB8);
}
inline BYTE GObjPC_RefField88(CGObjChar* pChar)
{
    const BYTE* pRef = *(const BYTE**)((BYTE*)pChar + 0x34);
    const BYTE* pData = *(const BYTE**)(pRef + 0x18);
    return pData[0x88];
}

// ---------------------------------------------------------------------------------------------
// Provided by the item part (CGItem): the attack ranges of a weapon.
inline float GItem_GetPhyAttackMin(const CGItem* pItem)    { return *(const float*)((const BYTE*)pItem + 0x1B8); }
inline float GItem_GetPhyAttackMax(const CGItem* pItem)    { return *(const float*)((const BYTE*)pItem + 0x1BC); }
inline float GItem_GetMagAttackMin(const CGItem* pItem)    { return *(const float*)((const BYTE*)pItem + 0x1C0); }
inline float GItem_GetMagAttackMax(const CGItem* pItem)    { return *(const float*)((const BYTE*)pItem + 0x1C4); }

// ---------------------------------------------------------------------------------------------
// Provided by the skill part (CSkillData, the data of a skill the formulas get)

// +0x230: the attack block of the skill.
struct SKILL_ATTACK
{
    DWORD   dwFlags;        // +0  SKILL_ATTACK_*
    DWORD   dwPercent;      // +4  damage percent
    DWORD   dwMin;          // +8  added minimum attack point
    DWORD   dwMax;          // +C  added maximum attack point
};
enum
{
    SKILL_ATTACK_RATE_A     = 0x01,     // parameters 0x80 / 0x82 raise the damage
    SKILL_ATTACK_RATE_B     = 0x02,     // parameters 0x81 / 0x83 raise the damage
    SKILL_ATTACK_PHYSICAL   = 0x04,
    SKILL_ATTACK_MAGICAL    = 0x08,
};
inline const SKILL_ATTACK* SkillData_GetAttack(const CSkillData* pSkill)
{
    return *(const SKILL_ATTACK* const*)((const BYTE*)pSkill + 0x230);
}
// The pointers to parameter IDs at +0x400 .. +0x560 (the parameters that change the formulas;
// NULL without one).
inline const DWORD* SkillData_GetParamID(const CSkillData* pSkill, DWORD dwOffset)
{
    return *(const DWORD* const*)((const BYTE*)pSkill + dwOffset);
}
// The chain of the skill's lower levels (+0x59C) and the fields the cost sums read.
inline const BYTE* SkillData_GetLower(const BYTE* pSkill)   { return *(const BYTE* const*)(pSkill + 0x59C); }
inline BYTE SkillData_GetLevel(const BYTE* pSkill)          { return pSkill[0x64]; }

// g_bFormulaDebugMessage (0xC82530): GameConfig.h.

// ---------------------------------------------------------------------------------------------
// Provided by GS121 (CGameReferenceData)

// sub_7243E0 (level, the table +0x268 of the reference data): the value of the level.
int GameReferenceData_GetLevelValue(int nLevel, const BYTE* pTable);
inline const BYTE* GameReferenceData_GetLevelTable(CGameReferenceData* pRef)
{
    return (const BYTE*)pRef + 0x268;
}
// 0x411130 (CGameReferenceData::GetLevelData): the record of the level (vector +0x14, index
// level - 1), NULL out of range. Records: DWORD +0x10, DWORD +0x1C.
const BYTE* GameReferenceData_GetLevelData(CGameReferenceData* pRef, int nLevel);
