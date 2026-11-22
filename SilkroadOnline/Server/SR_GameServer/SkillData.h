#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>
#include <string>
#include <vector>

#include "BSLib/ChunkAllocator.h"
#include "SR_GameServer/GSkillObject.h"    // SKILLOBJ_TARGET

class CGObjChar;
class CMsg;
class CSkillAction;

// SkillData.cpp: the data blocks of the skill system (namespace Skill). Every block has one
// virtual function (slot 0: back to its pool, +4 cleared) and the in-use byte +4; each kind has
// its own CChunkAllocatorST pool (the pools sit 0x60 bytes apart from 0xCE2698 on) and its own
// free list type CQue<Skill::sX> (the CQue_sX_Skill vftables). The New helpers take a block
// from the pool, clear what the kind needs and set the in-use byte; the Delete helpers give it
// back when the byte is set and clear the pointer.
//
// The pools, their dynamic initializers / atexit and the slot 0 bodies are of later chunks
// (24 / 25: the pool constructors and destructors; 45 / 86 / 121 / 123: the slot 0 bodies). The
// element types of the lists, maps and the second vector are not known yet (DWORD stand-ins).

namespace Skill
{

// The in-use byte (+4) of every block; also for the kinds only forward declared here.
inline BYTE& Data_InUse(void* pData)
{
    return *((BYTE*)pData + 4);
}

// Skill::sSkillMastery (vftable 0xAFE160; slot 0 0x599E80, chunk 86; 0x14 bytes): a mastery of
// the skill block (the entries of CGCharSkillBlock::m_mapMastery; layout from sub_59A680).
struct sSkillMastery
{
    sSkillMastery();                            // Provided by chunk 24 (the pool's array ctor)
    virtual void Release();                     // 0 Provided by chunk 86

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    void*           pRecord;        // +08 the CInstanceSkillMastery record
    BYTE            byState;        // +0C 3: not usable
    BYTE            ab0D[3];        // +0D
    const void*     pRef;           // +10 the _RefSkillMastery row (RefSkillMasteryRow)
};
C_ASSERT(sizeof(sSkillMastery) == 0x14);

// Skill::sSkill (vftable 0xAFE158; slot 0 0x599EE0, chunk 86; 0x14 bytes): a learned skill.
struct sSkill
{
    sSkill();                                   // Provided by chunk 24 (the pool's array ctor)
    virtual void Release();                     // 0 Provided by chunk 86

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    DWORD           dw08;           // +08
    BYTE            byState;        // +0C 2: not usable
    BYTE            ab0D[3];        // +0D
    const CSkillData* pSkill;       // +10 the reference skill
};
C_ASSERT(sizeof(sSkill) == 0x14);

// Skill::sDamageReturnData (slot 0 0x5A9C90, chunk 45; 0x30 bytes): damage a hit passes on
// (the blocks +0x70 / +0x74 / +0x78 of a target hit result; CGCharSkillBlock::
// ApplyDefenderBuffs fills them).
struct sDamageReturnData
{
    // sub_5A96A0: the two lists and the in-use byte.
    sDamageReturnData() : byInUse(0) {}
    virtual void Release();                     // 0 Provided by chunk 45
    // sub_587430 (source in eax, this in ecx; sub_593800): the compiler-generated copy
    // assignment; the in-use byte stays (it belongs to the pool block). eax is the result of the
    // second list's insert; the only caller ignores it.
    sDamageReturnData& operator=(const sDamageReturnData& other)
    {
        dwTargetID = other.dwTargetID;
        dwSkillID = other.dwSkillID;
        dwDamage = other.dwDamage;
        dwSourceID = other.dwSourceID;
        listJID = other.listJID;
        listDamage = other.listDamage;
        return *this;
    }

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    DWORD           dwTargetID;     // +08 who takes the damage (the split: the count of listJID)
    DWORD           dwSkillID;      // +0C the attacking skill
    DWORD           dwSourceID;     // +10 who passes it on
    std::list<DWORD> listJID;       // +14 the split: the JIDs of the party members
    DWORD           dwDamage;       // +20 the sum of listDamage
    std::list<DWORD> listDamage;    // +24 one amount per hit
};
C_ASSERT(sizeof(sDamageReturnData) == 0x30);

// Skill::sParasiteData (slot 0 0x5A9D30, chunk 45; 0x20 bytes).
struct sParasiteData
{
    // sub_5A9770: the map and the in-use byte. sub_5AF900: the implicit destructor (the map).
    sParasiteData() : byInUse(0) {}
    virtual void Release();                     // 0 Provided by chunk 45

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    DWORD           dw08;           // +08
    DWORD           dw0C;           // +0C
    DWORD           dw10;           // +10
    std::map<DWORD, DWORD> map14;   // +14
};
C_ASSERT(sizeof(sParasiteData) == 0x20);

// Skill::sLinkSkillData (slot 0 0x5A9DC0, chunk 45; 0x50 bytes): a link between two characters
// (0xB0BE tells the player about it).
struct sLinkSkillData
{
    // sub_5A9710: the string and the in-use byte.
    sLinkSkillData() : byInUse(0) {}
    virtual void Release();                     // 0 Provided by chunk 45

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    DWORD           dw08;           // +08
    DWORD           dw0C;           // +0C
    DWORD           dw10;           // +10 the third DWORD of 0xB0BE
    DWORD           dw14;           // +14 the second DWORD of 0xB0BE
    DWORD           dw18;           // +18
    std::string     strName;        // +1C the string of 0xB0BE
    DWORD           dw38;           // +38
    DWORD           dw3C;           // +3C
    DWORD           dw40;           // +40
    DWORD           dw44;           // +44
    DWORD           dw48;           // +48
    DWORD           dw4C;           // +4C
};
C_ASSERT(FIELD_OFFSET(sLinkSkillData, strName) == 0x1C);
C_ASSERT(sizeof(sLinkSkillData) == 0x50);

// Skill::sSkillActor (slot 0 0x5A9EB0, chunk 123; 0x24 bytes): the skill action (CSkillAction
// of the handlers; SkillAction.h reads +0x14 / +0x18 through its own view).
struct sSkillActor
{
    sSkillActor();                              // Provided by chunk 24 (the pool's array ctor)
    virtual void Release();                     // 0 Provided by chunk 123
    // sub_5A9AA0 (actor in edi; Provided by chunk 18): the blocks +0x14 .. +0x20 back to their
    // pools, +0x10 cleared.
    void ReleaseData();

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    DWORD           dw08;           // +08
    DWORD           dw0C;           // +0C
    DWORD           dw10;           // +10 1 when new
    DWORD           dw14;           // +14
    DWORD           dw18;           // +18
    DWORD           dw1C;           // +1C
    DWORD           dw20;           // +20
};
C_ASSERT(sizeof(sSkillActor) == 0x24);

// A target position of a cast (0x0E bytes, packed): the region and the position; the vector
// +0x4C of the target block holds them (sub_5AA6F0 appends, sub_5AA630 writes the first).
#pragma pack(push, 2)
struct SKILL_TARGET_POS
{
    WORD            wRegionID;      // +00
    float           x;              // +02
    float           y;              // +06
    float           z;              // +0A
};
#pragma pack(pop)
C_ASSERT(sizeof(SKILL_TARGET_POS) == 0x0E);

// Skill::sSkillPreEngageData (vftable 0xAFE2C8; slot 0 0x5AA0F0, chunk 45; 0x5C bytes): the
// target block of a cast (BYTE* in the callers).
struct sSkillPreEngageData
{
    // sub_5A9610: the fields below; +08, +10 and +14 stay as they are.
    sSkillPreEngageData()
    {
        dw38 = 0;
        dw34 = 0;
        dw24 = 0;
        dw30 = 0;
        dw28 = 0;
        w2C = 0;
        byInUse = 0;
        byFlag = 0;
        fX = 0.0f;
        fY = 0.0f;
        fZ = 0.0f;
    }
    virtual void Release();                     // 0 Provided by chunk 45

    // sub_5A95A0 (block in edi; Provided by chunk 18): the block is emptied before it goes back to
    // its pool.
    void Clear();
    // sub_5AA480 (message in edi; block, bFromRequest pushed): without bFromRequest the skill ID,
    // then the flags; +10 / +14 cleared; flag 1: the targets become the one read (by04 0, by05
    // 100), which is also the target ID / +14 when they are 0; flag 2: the positions become the
    // one read (region, 12 bytes). Each read follows the message's read direction. ax: the last
    // read's leftover; the callers ignore it.
    void Read(CMsg* pMsg, BOOL bFromRequest);
    // sub_5AA630 (block in eax, message in ebx): the skill ID, the flags, with flag 1 the first
    // target's game ID, with flag 2 the first position (region, 12 bytes). ax: a leftover; the
    // callers ignore it.
    void Write(CMsg* pMsg);

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    DWORD           dwSkillID;      // +08
    BYTE            byFlag;         // +0C
    BYTE            ab0D[3];        // +0D
    DWORD           dwTargetID;     // +10
    DWORD           dw14;           // +14
    float           fX;             // +18
    float           fY;             // +1C
    float           fZ;             // +20
    DWORD           dw24;           // +24
    DWORD           dw28;           // +28
    WORD            w2C;            // +2C
    WORD            w2E;            // +2E
    DWORD           dw30;           // +30
    DWORD           dw34;           // +34
    DWORD           dw38;           // +38
    std::vector<SKILLOBJ_TARGET> vecTargets;    // +3C (sub_48DBB0 appends)
    std::vector<SKILL_TARGET_POS> vecPos;       // +4C
};
C_ASSERT(FIELD_OFFSET(sSkillPreEngageData, vecTargets) == 0x3C);
C_ASSERT(sizeof(sSkillPreEngageData) == 0x5C);

// Skill::sSingleHitResult (slot 0 0x5AA160, chunk 45; pool 0xCE2B78): one hit on one target
// (the list +0x58 of the target hit result; sub_5855F0 writes it). The position is packed at
// +0x0E. The size is not checked here.
#pragma pack(push, 2)
struct sSingleHitResult
{
    sSingleHitResult();                         // Provided by chunk 24 (the pool's array ctor)
    virtual void Release();                     // 0 Provided by chunk 45

    BYTE            byInUse;        // +04
    BYTE            byKind;         // +05 0 hit, 2 blocked, 4 knocked down, 5 knocked back,
                                    //     7 the shield, 8 none; 0x80 the target died
    BYTE            byFlags;        // +06 1 / 2 normal / critical, 4, 8, 0x10, 0x20
    BYTE            by07;           // +07
    DWORD           dwStates;       // +08 the abnormal states of the hit (sub_590680)
    WORD            wRegionID;      // +0C the new place of a knocked target
    int             nX;             // +0E
    int             nY;             // +12
    int             nZ;             // +16
    WORD            wShieldLeft;    // +1A what the shield has left
    WORD            wShield1C;      // +1C
    WORD            w1E;            // +1E
    DWORD           dwDamage;       // +20
    DWORD           dwMagDamage;    // +24
    DWORD           dwPhyDamage;    // +28
};
#pragma pack(pop)
C_ASSERT(FIELD_OFFSET(sSingleHitResult, nX) == 0x0E);
C_ASSERT(FIELD_OFFSET(sSingleHitResult, dwDamage) == 0x20);

// Skill::sMoveResult (vftable 0xAFE310; slot 0 0x5AA2A0, chunk 45; 0x14 bytes): the place block
// (+6 region, +8 .. +10 the integer position).
struct sMoveResult
{
    sMoveResult();                              // Provided by chunk 25 (the pool's array ctor)
    virtual void Release();                     // 0 Provided by chunk 45

    BYTE            byInUse;        // +04
    BYTE            by05;           // +05
    WORD            wRegionID;      // +06
    int             nX;             // +08
    int             nY;             // +0C
    int             nZ;             // +10
};
C_ASSERT(sizeof(sMoveResult) == 0x14);

// Skill::sBowShotResult (vftable 0xAFE318; slot 0 0x5AA300, chunk 86; 0x10 bytes): the flight
// block.
struct sBowShotResult
{
    sBowShotResult();                           // Provided by chunk 25 (the pool's array ctor)
    virtual void Release();                     // 0 Provided by chunk 86

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    DWORD           dwStartTick;    // +08
    DWORD           dwFlightTime;   // +0C
};
C_ASSERT(sizeof(sBowShotResult) == 0x10);

struct sAbnormalStatus;     // GCharAbnormalStatusMgr.h

// Skill::sHealData (slot 0 0x5A9E30; pool 0xCE2938): the heal of the parameter block +0x70
// (CGCharSkillBlock::ApplyHeal writes the amounts). The size is not checked here.
struct sHealData
{
    sHealData();                                // Provided by chunk 24 (the pool's array ctor)
    virtual void Release();                     // 0 Provided by chunk 45

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    DWORD           dw08;           // +08
    int             nHP;            // +0C
    int             nMP;            // +10
};

// Skill::sTargetHitResult (slot 0 0x5A9F90; pool 0xCE29F8): the hit of one target (the list +8
// of the hit result of the parameter block +0x50). The fields its New clears keep their
// neutral names; the size is not checked here.
struct sTargetHitResult
{
    sTargetHitResult();                         // Provided by chunk 24 (the pool's array ctor)
    virtual void Release();                     // 0 Provided by chunk 45

    // sub_597950 (the list +0x64 in ebx): a new abnormal status (SkillAbnormalStatus_New) at
    // the end of listStatus; eax the status.
    sAbnormalStatus* NewStatus();
    // sub_593ED0 (target hit in eax, target pushed; sub_593800, CGCharSkillBlock::Update): every
    // status of listStatus joins the target's abnormal states (sub_4A4270); when one did, the
    // states are sent (sub_4A5C60). eax: the last result; the callers ignore it.
    void ApplyStatus(CGObjChar* pTarget);
    // sub_5AA7A0 / sub_5AA800 (the list in edi; Provided by chunk 18): every block of listHit /
    // listStatus back to its pool, then the list is emptied.
    void ClearHits();
    void ClearStatus();

    BYTE            byInUse;        // +04
    BYTE            by05;           // +05 the damage kind (sub_58E5F0: 0 .. 4)
    BYTE            ab06[2];        // +06
    DWORD           dwTargetID;     // +08
    BYTE            byAttackRate;   // +0C
    BYTE            byKnockdown;    // +0D 'ko' +4
    BYTE            byBlockRate;    // +0E
    BYTE            byCritical;     // +0F 'ck' +0
    DWORD           dw10;           // +10
    BYTE            byBlocked;      // +14 blocked hits
    BYTE            byHits;         // +15
    WORD            w16;            // +16
    DWORD           dwDamage;       // +18 the damage of all hits
    DWORD           dw1C;           // +1C the threat
    DWORD           dwStates;       // +20 the abnormal states of the 'cbuf' part
    DWORD           dw24;           // +24 1: the target moves (knocked down / back)
    WORD            wRegionID;      // +28 its new place
    WORD            w2A;            // +2A
    float           fX;             // +2C
    float           fY;             // +30
    float           fZ;             // +34
    DWORD           dw38;           // +38
    DWORD           dw3C;           // +3C
    DWORD           dw40;           // +40 1: the target dies
    BYTE            byMoveKind;     // +44 8 knocked down, 16 knocked back
    BYTE            by45;           // +45
    WORD            w46;            // +46
    float           fMoveTime;      // +48
    DWORD           dw4C;           // +4C
    DWORD           dw50;           // +50
    DWORD           dw54;           // +54 1: a player's attack killed a living target
    std::list<sSingleHitResult*> listHit;       // +58
    std::list<sAbnormalStatus*> listStatus;     // +64
    sDamageReturnData* pDamageReturn;           // +70 'dmgr' / 'bldr': back to the attacker
    sDamageReturnData* pLinkShare;              // +74 'lkdr': to the partners of the links
    sDamageReturnData* pPartySplit;             // +78 'lkdd': to the party members nearby
};
C_ASSERT(FIELD_OFFSET(sTargetHitResult, dwTargetID) == 0x08);
C_ASSERT(FIELD_OFFSET(sTargetHitResult, fMoveTime) == 0x48);
C_ASSERT(FIELD_OFFSET(sTargetHitResult, listHit) == 0x58);
C_ASSERT(FIELD_OFFSET(sTargetHitResult, listStatus) == 0x64);
C_ASSERT(FIELD_OFFSET(sTargetHitResult, pPartySplit) == 0x78);

// Skill::sHitResult (vftable 0xAFE308; slot 0 0x5AA230, pool 0xCE2C38): the attack result of
// the parameter block +0x50 (sub_585730 writes it). The size is not checked here.
struct sHitResult
{
    sHitResult();                               // Provided by chunk 24 (the pool's array ctor)
    virtual void Release();                     // 0 Provided by chunk 45

    // sub_597A00 (the list +8 in ebx): a new target hit result (SkillTargetHitResult_New) at
    // the end of listTarget; eax the target.
    sTargetHitResult* NewTarget();
    // sub_597990 (the list +8 in esi): every target goes back to its pool
    // (SkillTargetHitResult_Delete), then the list is emptied. eax is a leftover list node;
    // the only caller ignores it.
    void ClearTargets();

    BYTE            byInUse;        // +04
    BYTE            byHitCount;     // +05 hits per target ('mc' kind 2: its +4)
    BYTE            byHit;          // +06 the hit being computed
    BYTE            by07;           // +07
    std::list<sTargetHitResult*> listTarget;    // +08
};
C_ASSERT(FIELD_OFFSET(sHitResult, listTarget) == 0x08);

} // namespace Skill

// The recovery parameters of an active skill (pool 0xCE27B8, sub_5A9BC0; the type's name and its
// slot 0 are not known): SkillAction_AddParamStatus fills it, the list +0x274 of the skill block
// keeps it.
struct SKILL_PARAM_STATUS
{
    SKILL_PARAM_STATUS() : byInUse(0) {}
    virtual void Release();                     // 0 Provided by a later chunk

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    DWORD           dwTick;         // +08 GetTickCount() of the start
    const CSkillData* pSkill;       // +0C
    DWORD           dw10;           // +10
    const DWORD*    apParam[8];     // +14 the skill's +0x338 .. +0x350 and +0x364

    // sub_596A40 (status in ebx, character pushed; CGCharSkillBlock::Update): one step of the
    // parameters ('pmhp' / 'pmmp': the HP / MP loss of kind 0 or the recovery parameters 3 / 4
    // of kind 1 while the character's flag +0xA2D / +0xA2C is set; 'pmdg' / 'pmdp': the
    // parameters 178 / 179 or 5 / 6 once; 'php1' / 'pmp1': HP / MP down to 1; 'pao': the
    // character stops (motion 13 for the time); 'pcdu': the storage roll of a player). 0 when
    // the status ends (a time ran out, or one of the single shot parameters), else 1.
    BOOL Update(CGObjChar* pChar);
};
C_ASSERT(FIELD_OFFSET(SKILL_PARAM_STATUS, apParam) == 0x14);

// ---------------------------------------------------------------------------------------------
// The pools (Provided by chunk 24 / 25: the dynamic initializers and the atexit destructors).

extern CChunkAllocatorST<Skill::sSkillMastery>        g_SkillMasteryPool;         // 0xCE2698
extern CChunkAllocatorST<Skill::sSkill>               g_SkillPool;                // 0xCE26F8
extern CChunkAllocatorST<Skill::sDamageReturnData>    g_SkillDamageReturnDataPool; // 0xCE2818
extern CChunkAllocatorST<Skill::sParasiteData>        g_SkillParasiteDataPool;    // 0xCE2878
extern CChunkAllocatorST<Skill::sLinkSkillData>       g_SkillLinkSkillDataPool;   // 0xCE28D8
extern CChunkAllocatorST<Skill::sHealData>            g_SkillHealDataPool;        // 0xCE2938
extern CChunkAllocatorST<Skill::sSkillActor>          g_SkillActorPool;           // 0xCE2998
extern CChunkAllocatorST<Skill::sTargetHitResult>     g_SkillTargetHitResultPool; // 0xCE29F8
extern CChunkAllocatorST<Skill::sSkillPreEngageData>  g_SkillPreEngageDataPool;   // 0xCE2B18
extern CChunkAllocatorST<Skill::sSingleHitResult>     g_SkillSingleHitResultPool; // 0xCE2B78
extern CChunkAllocatorST<Skill::sAbnormalStatus>      g_SkillAbnormalStatusPool;  // 0xCE2BD8
extern CChunkAllocatorST<Skill::sHitResult>           g_SkillHitResultPool;       // 0xCE2C38
extern CChunkAllocatorST<Skill::sMoveResult>         g_SkillMoveResultPool;      // 0xCE2C98
extern CChunkAllocatorST<Skill::sBowShotResult>       g_SkillBowShotResultPool;   // 0xCE2CF8
extern CChunkAllocatorST<SKILL_PARAM_STATUS>          g_SkillParamStatusPool;     // 0xCE27B8

// ---------------------------------------------------------------------------------------------
// New / Delete (eax: the block; the Delete helpers leave the eax of the Free or the block)

// sub_599E50 (the pool's template Alloc, same body as 0x5E3400): a mastery from its pool, the
// in-use byte set.
Skill::sSkillMastery* SkillMastery_New();
// sub_599E60 (pointer in esi): the mastery back to its pool, the pointer NULL.
void SkillMastery_Delete(Skill::sSkillMastery** ppMastery);
// sub_599EB0: a learned skill from its pool.
Skill::sSkill* Skill_New();
// sub_599EC0 (pointer in esi): the skill back to its pool, the pointer NULL.
void Skill_Delete(Skill::sSkill** ppSkill);
// sub_5A9C40: a damage return block, +08 / +20 and its two lists cleared.
Skill::sDamageReturnData* SkillDamageReturnData_New();
// sub_5A9C70 (pointer in esi): the damage return block back to its pool while in use (pool
// 0xCE2818), the pointer NULL.
void SkillDamageReturnData_Delete(Skill::sDamageReturnData** ppData);
// sub_5A9CC0: a parasite block, its DWORDs +08 .. +10 and its map cleared.
Skill::sParasiteData* SkillParasiteData_New();
// sub_5A9D60: a link block, its DWORDs and its string cleared.
Skill::sLinkSkillData* SkillLinkData_New();
// sub_5A9DF0 (__thiscall; the skill in ecx is not used): a heal block, +08 .. +10 cleared.
BYTE* SkillHealData_New();
// sub_5A9F20 (__thiscall; ecx not used): a target hit result, the fields it names cleared.
Skill::sTargetHitResult* SkillTargetHitResult_New();
// sub_5A9F50 (pointer in ebx): the target hit result back to its pool (its lists +0x58 / +0x64
// released first), the pointer NULL.
void SkillTargetHitResult_Delete(Skill::sTargetHitResult** ppResult);
// sub_5AA130 / sub_5AA190 / sub_5AA1F0 (one template body with 0x5E3400; ecx not used): a
// single hit result / an abnormal status / a hit result from its pool, the in-use byte set.
Skill::sSingleHitResult* SkillSingleHitResult_New();
Skill::sAbnormalStatus* SkillAbnormalStatus_New();
Skill::sHitResult* SkillHitResult_New();
// sub_5AA140 (pointer in esi): the single hit result back to its pool, the pointer NULL.
void SkillSingleHitResult_Delete(Skill::sSingleHitResult** ppResult);
// sub_5AA1A0 (pointer in esi): the abnormal status back to its pool, the pointer NULL.
void SkillAbnormalStatus_Delete(Skill::sAbnormalStatus** ppStatus);
// sub_5A9BC0 (__thiscall; ecx not used): a recovery parameter block, its DWORDs +08 .. +1C and
// +24 .. +30 cleared (+20 is left as it is).
SKILL_PARAM_STATUS* SkillParamStatus_New();
// sub_5A9BF0 (pointer in esi): the recovery parameter block back to its pool (0xCE27B8) while
// in use, the pointer NULL.
void SkillParamStatus_Delete(SKILL_PARAM_STATUS** ppData);
// sub_5AA330 / sub_5AA390 / sub_5AA3F0 (one template body with 0x5E3400; Provided by chunk 24 /
// 25 with their pools): a Skill::sProtectionWallData / sBuffOnOffData / sHawkAttackData block
// (slot 0 0x5AA360 / 0x5AA3C0 / 0x5AA420), the in-use byte set. EngageSkill keeps them at +0x5C
// / +0x60 / +0x64 of the parameter block and sets their +8.
BYTE* SkillProtectionWallData_New();
BYTE* SkillBuffOnOffData_New();
BYTE* SkillHawkAttackData_New();
// sub_5AA050 (one template body with 0x5E3400; Provided by chunk 81 with the pool of
// Skill::sStoneData, slot 0 0x5AA080): a Skill::sStoneData block, the in-use byte set.
// SkillEngage_ApplyCharParams keeps it at +0x74 of the parameter block ('stns': +8 the tick,
// +0x10 the HP of the stone).
BYTE* SkillStoneData_New();
// SkillAction_New (sub_5A9E60) / SkillTargetBlock_New (sub_5AA0B0): GSkillObject.h;
// SkillPlace_New (sub_5AA270) / SkillFlight_New (sub_5AA2D0): SkillAction.h;
// AbnormalStatus_SetIndex (sub_5AA450): GCharAbnormalStatusMgr.h.

// sub_5AA600 (target ID in eax, flag in bl, skill ID in edi, block in esi; AISkill.cpp declares
// it too): with flag 1 and a target the target (by04 0, by05 100) is appended to the targets of
// the block; then the skill ID (+08) and the flag (+0C).
void SkillTargetBlock_Init(BYTE* pBlock, DWORD dwSkillID, DWORD dwTargetID, BYTE bTarget);
// sub_5AA0C0 (pointer in esi): a block in use is emptied (Clear) and goes back to its pool; the
// pointer becomes NULL. eax: the Free result or the block; the callers ignore it.
void SkillTargetBlock_Delete(BYTE** ppBlock);
