#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <set>
#include <vector>

#include "BSLib/ChunkAllocator.h"
#include "BSNet/Session.h"
#include "GameServer/GObj.h"

class CByteStream;
class CGObjChar;
class CSkillData;
class CSkillAction;
class CGSkillObject;

// GSkillObject.cpp: the skill object (CGSkillObject), the object a skill leaves on the ground
// (a trap, an area attack or an area buff of the caster). The skill and the caster come from the
// spawn argument of slot 212; Update (slot 211) looks for targets every 300 ms within the radius
// of the skill's area block.

// The skill objects are linked in CClassLink<CGSkillObject> (0xC825D8 .. 0xC825EC); its Unlink
// (sub_48DCD0) asserts that the list has a head.
template <>
struct CClassLinkTraits<CGSkillObject>
{
    enum { bAssertHead = 1 };
};

// What the skill object does with a target (+0x17C, set by slot 212).
enum
{
    SKILLOBJ_MODE_TRAP      = 0,    // the skill lists the RefObjIDs of the monsters it catches
    SKILLOBJ_MODE_ATTACK    = 1,    // the targets are collected and the attack is fired
    SKILLOBJ_MODE_BUFF      = 2,    // each target gets the buff while it stays in range
};

// The spawn argument of slot 212 (its fifth argument).
struct SKILLOBJ_SPAWN
{
    DWORD       dwSkillID;          // +0
    CGObjChar*  pCaster;            // +4
};

// The target entry of the target block of an attack (the vector +0x3C of the block +0x1C of the
// skill action, 8 bytes; sub_48DBB0 appends it).
struct SKILLOBJ_TARGET
{
    DWORD   dwGameID;               // +0
    BYTE    by04;                   // +4 0
    BYTE    by05;                   // +5 100
    WORD    w06;                    // +6 not set
};

C_ASSERT(sizeof(SKILLOBJ_TARGET) == 8);

// ---------------------------------------------------------------------------------------------
// CGSkillObject (vftable 0xAE8804, 300 slots; CBase vftable 0xAE8CB8, 0x190 bytes). Pool
// g_SkillObjectPool; its getter GObjPool_New5_2 (sub_48C950, GObjFactory.h) is defined in
// GSkillObject.cpp.

class CGSkillObject : public CGObj
{
public:
    // sub_48C9F0 (pool block constructor of sub_48E860): the link unlinked, the members
    // cleared (sub_48CAA0), the life state pointer (+0x30) to m_byLifeState.
    CGSkillObject();
    // sub_48CAE0 (deleting 0x48EB80 through the CBase thunk 0x48F300)
    virtual ~CGSkillObject();

    // CGSkillObject::vf00 (0x48CB70): CGObj::Reset, the members cleared, the link linked again.
    virtual void Reset();                                                   // 0
    // 0x5ECFD0
    virtual int IsSkillObject() { return 1; }                               // 48
    // CGSkillObject::vf211 (0x48CEA0)
    virtual void Update(float fElapsed);                                    // 211
    // CGSkillObject::vf212 (0x48CCC0): dwArg5 is the SKILLOBJ_SPAWN.
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);                    // 212
    // CGSkillObject::vf213 (0x48C990): back to g_SkillObjectPool when taken (+0x140), else
    // logged.
    virtual void FreeToPool(CGObj** ppObj);                                 // 213
    // CGSkillObject::vf214 (0x48CB90)
    virtual void Release();                                                 // 214
    virtual void SetID64(__int64 nID64) {}                                  // 223 0x9371F0
    // 224 0x52DB70 (xor eax, eax: the high DWORD is what edx holds; 0 here)
    virtual __int64 GetID64() { return 0; }
    // CGSkillObject::vf294 (0x48CE60)
    virtual void WriteToStream(CByteStream* pStream, int nMode);            // 294

    // sub_48CAA0 (object in eax): the members of the ctor and of Reset cleared.
    void ResetFields();

protected:
    // sub_48D690 (__stdcall): what the object does with a target in range; FALSE stops the
    // search of this update (a one-shot skill, +0x4A0).
    BOOL ApplyTo(CGObjChar* pTarget);
    // sub_48D9B0 (object in esi): fires the attack on the collected targets, then clears them.
    void FireAttack();

public:
    CClassLink<CGSkillObject>   m_Link;             // +14C
    DWORD               m_dwSkillID;                // +15C
    CSkillData*         m_pSkill;                   // +160
    DWORD               m_dwLastUpdate;             // +164 tick of the last target search
    DWORD               m_dwPartyID;                // +168 of a player caster
    DWORD               m_dwCreateTime;             // +16C tick of slot 212
    BYTE                m_byLifeState;              // +170 (CGObj +0x30 points here)
    BYTE                m_by171;                    // +171
    BYTE                m_pad172[2];                // +172
    DWORD               m_dwLastFire;               // +174 tick of the last attack
    DWORD               m_dwCasterID;               // +178
    BYTE                m_byMode;                   // +17C SKILLOBJ_MODE_*
    BYTE                m_pad17D[3];                // +17D
    CSkillAction*       m_pAction;                  // +180 the attack (SKILLOBJ_MODE_ATTACK)
    std::set<DWORD>     m_setTarget;                // +184 game IDs with the buff (MODE_BUFF)
};

C_ASSERT(FIELD_OFFSET(CGSkillObject, m_Link) == 0x14C);
C_ASSERT(FIELD_OFFSET(CGSkillObject, m_dwSkillID) == 0x15C);
C_ASSERT(FIELD_OFFSET(CGSkillObject, m_byLifeState) == 0x170);
C_ASSERT(FIELD_OFFSET(CGSkillObject, m_dwCasterID) == 0x178);
C_ASSERT(FIELD_OFFSET(CGSkillObject, m_pAction) == 0x180);
C_ASSERT(FIELD_OFFSET(CGSkillObject, m_setTarget) == 0x184);
C_ASSERT(sizeof(CGSkillObject) == 0x190);

// The pool of the skill objects (0xCCEE70; dynamic initializer 0xACB640 -> sub_48DEB0, exit
// destructor sub_48DF80): no init function, 500 per block, "CGSkillObject". The pointer to
// member of a class with two bases is 8 bytes, so the pool members sit 4 bytes later than in
// the other pools.
extern CChunkAllocatorST<CGSkillObject> g_SkillObjectPool;

// The region cells near a skill (0xCE2678): Map_CollectCells fills it; the skill code walks it.
extern std::vector<void*> g_vecSkillCells;

// sub_48DD60 (__cdecl; the skill object and the skill checks of the skill part): makes room for
// 16 cells.
void SkillCells_Reserve();

// ---------------------------------------------------------------------------------------------
// Provided by the skill part (CSkillData, the data of a skill of the reference data map +0x888)

// +0x294: the area block of the skill.
struct SKILL_AREA
{
    DWORD   dw00;           // +00
    DWORD   dw04;           // +04
    DWORD   dwRadius;       // +08
    DWORD   dwMaxCount;     // +0C 0: any number of targets
    DWORD   dw10;           // +10
    DWORD   dwFlags;        // +14 SKILL_AREA_*
};

enum
{
    SKILL_AREA_CASTER       = 0x01,     // the caster is a target
    SKILL_AREA_PARTY        = 0x02,
    SKILL_AREA_08           = 0x08,
    SKILL_AREA_04           = 0x04,
    SKILL_AREA_OBJECTS      = 0x10,     // the other objects of the cells are searched too
    SKILL_AREA_20           = 0x20,
};

inline DWORD SkillData_GetID(const CSkillData* pSkill)
{
    return *(const DWORD*)((const BYTE*)pSkill + 4);
}
// +0x8C: Action_Overlap.
inline DWORD SkillData_GetOverlap(const CSkillData* pSkill)
{
    return *(const DWORD*)((const BYTE*)pSkill + 0x8C);
}
// +0x280: the lifetime (ms) of the skill object, NULL without one.
inline const DWORD* SkillData_GetDuration(const CSkillData* pSkill)
{
    return *(const DWORD* const*)((const BYTE*)pSkill + 0x280);
}
// +0x28C: a value of the caster's part of an attack.
inline DWORD SkillData_Get28C(const CSkillData* pSkill)
{
    return *(const DWORD*)((const BYTE*)pSkill + 0x28C);
}
inline const SKILL_AREA* SkillData_GetArea(const CSkillData* pSkill)
{
    return *(const SKILL_AREA* const*)((const BYTE*)pSkill + 0x294);
}
inline DWORD SkillData_Get324(const CSkillData* pSkill)
{
    return *(const DWORD*)((const BYTE*)pSkill + 0x324);
}
// +0x384: the interval (ms) of the attack, NULL without one.
inline const DWORD* SkillData_GetInterval(const CSkillData* pSkill)
{
    return *(const DWORD* const*)((const BYTE*)pSkill + 0x384);
}
inline DWORD SkillData_Get3D0(const CSkillData* pSkill)
{
    return *(const DWORD*)((const BYTE*)pSkill + 0x3D0);
}
// +0x49C: the trap block (DWORDs +4 .. +C: RefObjIDs of the monsters it catches, 0 ends).
inline const DWORD* SkillData_GetTrapTargets(const CSkillData* pSkill)
{
    return *(const DWORD* const*)((const BYTE*)pSkill + 0x49C);
}
// +0x4A0: the object ends after its first hit.
inline DWORD SkillData_GetOneShot(const CSkillData* pSkill)
{
    return *(const DWORD*)((const BYTE*)pSkill + 0x4A0);
}

// sub_589D20 (skill in eax): SkillGlobal.cpp.
BOOL SkillData_589D20(const CSkillData* pSkill);
// SkillData.cpp: sub_5A9E60 (a new skill action), sub_5A9E80 (the pointer in esi: frees the
// action); GS65: sub_5AA0B0 / sub_5A9AE0 (its target block +0x1C / +0x14 and parameter block +0x20 / +0x18),
// sub_5A9DF0 (__thiscall on the skill).
CSkillAction* SkillAction_New();
void SkillAction_Delete(CSkillAction** ppAction);
BYTE* SkillTargetBlock_New();
BYTE* SkillParamBlock_New();
DWORD SkillData_5A9DF0(const CSkillData* pSkill);
// GS61: sub_58CB70 (caster in ebx, target block in edi; __cdecl), sub_58E5F0 (__cdecl),
// sub_593800 (parameter block in ecx).
WORD SkillAttack_58CB70(CGObjChar* pCaster, BYTE* pTargetBlock, const CSkillData* pSkill,
                        DWORD dwValue, int nZero);
void SkillAttack_58E5F0(CGObjChar* pCaster, BYTE* pTargetBlock, BYTE* pParamBlock);
void SkillAttack_593800(BYTE* pParamBlock, CGObjChar* pCaster, BYTE* pTargetBlock);
// GS62: sub_59B220 (block in eax), sub_59B2A0 (__stdcall): the result of the attack to the
// caster's block.
void SkillBlock_59B220(BYTE* pBlock, DWORD dwValue, const CSkillData* pSkill);
void __stdcall SkillBlock_59B2A0(BYTE* pBlock, DWORD dwGameID, DWORD dwValue);
// GS63: the buffs of a character (its block +0xA30). sub_59EF90 (block in eax, skill ID in ebx,
// edi 0): the buff of the skill, NULL without one; sub_59EFF0: ends it; sub_59DB10 (block in
// edi): a buff of the overlap group is active; sub_59E220: adds the action; sub_5A09F0 (block in
// ebx, skill in esi); sub_5A1AD0 (block in eax, object in edi), sub_5A1B70 (object in edi, block
// in esi), sub_5A1BB0 (block in esi): the target relations of the area flags 8, 4 and 0x20.
void* SkillBlock_FindBuff(BYTE* pBlock, DWORD dwSkillID, DWORD dwZero);
void Buff_End(void* pBuff, int nReason);
BOOL SkillBlock_HasOverlap(BYTE* pBlock, DWORD dwOverlap);
void SkillBlock_AddAction(BYTE* pBlock, CSkillAction* pAction);
void SkillBlock_5A09F0(BYTE* pBlock, const CSkillData* pSkill, CGObjChar* pTarget, DWORD dwValue);
BOOL SkillBlock_5A1AD0(BYTE* pBlock, CGObjChar* pObj);
BOOL SkillBlock_5A1B70(CGObjChar* pObj, BYTE* pBlock);
BOOL SkillBlock_5A1BB0(BYTE* pBlock, CGObjChar* pObj);

// The skill block of a character (+0xA30, the active skills and buffs).
inline BYTE* GObjChar_GetSkillBlock(CGObjChar* pChar)
{
    return (BYTE*)pChar + 0xA30;
}

// ---------------------------------------------------------------------------------------------
// Map_CollectCells: Map.cpp; provided by GS47 (the region cells)

// sub_531180 (vector in eax, place in edi; __cdecl): the cells of the world / layer around the
// place within fRadius.
void Map_CollectCells(std::vector<void*>* pVec, const GOBJ_PLACE* pPlace,
                      const DWORD* pdwWorldLayer, float fRadius);
// sub_534740 / sub_534770 (object in eax, cell in ecx, out in esi; count pushed): the characters
// / the other objects of the cell in the layer of the object (+0x7A): the first one and the count.
GObjUserMap::iterator* RegionCell_GetChars(CGObj* pObj, void* pCell, GObjUserMap::iterator* pOut,
                                           DWORD* pdwCount);
GObjUserMap::iterator* RegionCell_GetObjects(CGObj* pObj, void* pCell,
                                             GObjUserMap::iterator* pOut, DWORD* pdwCount);

// ---------------------------------------------------------------------------------------------
// Provided by GS34 / GS36 (CGObjChar) and the monster part

// slots 355 (+0x58C), 393 (+0x624) and 405 (+0x654) of a character.
BOOL GObjChar_IsEnemy(CGObjChar* pChar, CGObjChar* pTarget, int nOne);
BOOL GObjChar_CheckAttackable(CGObjChar* pChar, CGObjChar* pTarget, int nOne, bool* pbOut);
WORD GObjChar_Slot405(CGObjChar* pChar);
// The object +0x188 of a monster (its owner's game ID at +0xBC), NULL without one.
inline const BYTE* GObjMonster_Get188(CGObjChar* pMonster)
{
    return *(const BYTE* const*)((const BYTE*)pMonster + 0x188);
}
