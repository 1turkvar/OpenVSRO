#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>
#include <string>
#include <vector>

#include "BSLib/ChunkAllocator.h"
#include "GameServer/GSkillObject.h"    // SKILLOBJ_TARGET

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

// Skill::sSkillMastery (vftable 0xAFE160; slot 0 0x599E80, chunk 86): a mastery of the skill
// block. Only its release is used here.
struct sSkillMastery;

// Skill::sSkill (vftable 0xAFE158; slot 0 0x599EE0, chunk 86; 0x14 bytes): a learned skill.
struct sSkill
{
    sSkill();                                   // Provided by chunk 24 (the pool's array ctor)
    virtual void Release();                     // 0 Provided by chunk 86

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    DWORD           dw08;           // +08
    DWORD           dw0C;           // +0C
    DWORD           dw10;           // +10
};
C_ASSERT(sizeof(sSkill) == 0x14);

// Skill::sDamageReturnData (slot 0 0x5A9C90, chunk 45; 0x30 bytes).
struct sDamageReturnData
{
    // sub_5A96A0: the two lists and the in-use byte.
    sDamageReturnData() : byInUse(0) {}
    virtual void Release();                     // 0 Provided by chunk 45

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    DWORD           dw08;           // +08
    DWORD           dw0C;           // +0C
    DWORD           dw10;           // +10
    std::list<DWORD> list14;        // +14
    DWORD           dw20;           // +20
    std::list<DWORD> list24;        // +24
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
    std::vector<DWORD> vec4C;       // +4C
};
C_ASSERT(FIELD_OFFSET(sSkillPreEngageData, vecTargets) == 0x3C);
C_ASSERT(sizeof(sSkillPreEngageData) == 0x5C);

// Skill::sSingleHitResult (slot 0 0x5AA160, chunk 45). Only its release is used here.
struct sSingleHitResult;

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
// of the hit result of the parameter block +0x50). Only the fields its New clears are named;
// the size is not checked here.
struct sTargetHitResult
{
    sTargetHitResult();                         // Provided by chunk 24 (the pool's array ctor)
    virtual void Release();                     // 0 Provided by chunk 45

    BYTE            byInUse;        // +04
    BYTE            by05;           // +05
    BYTE            ab06[2];        // +06
    DWORD           dw08;           // +08
    DWORD           adw0C[4];       // +0C
    DWORD           dw1C;           // +1C
    DWORD           dw20;           // +20
    DWORD           dw24;           // +24
    DWORD           adw28[4];       // +28
    DWORD           dw38;           // +38
    DWORD           dw3C;           // +3C
    DWORD           dw40;           // +40
    DWORD           adw44[8];       // +44
    std::list<sAbnormalStatus*> listStatus;     // +64
    DWORD           dw70;           // +70
    DWORD           dw74;           // +74
    DWORD           dw78;           // +78
};
C_ASSERT(FIELD_OFFSET(sTargetHitResult, listStatus) == 0x64);
C_ASSERT(FIELD_OFFSET(sTargetHitResult, dw78) == 0x78);

} // namespace Skill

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
extern CChunkAllocatorST<Skill::sMoveResult>          g_SkillMoveResultPool;      // 0xCE2C98
extern CChunkAllocatorST<Skill::sBowShotResult>       g_SkillBowShotResultPool;   // 0xCE2CF8

// ---------------------------------------------------------------------------------------------
// New / Delete (eax: the block; the Delete helpers leave the eax of the Free or the block)

// sub_599E60 (pointer in esi): the mastery back to its pool, the pointer NULL.
void SkillMastery_Delete(Skill::sSkillMastery** ppMastery);
// sub_599EB0: a learned skill from its pool.
Skill::sSkill* Skill_New();
// sub_599EC0 (pointer in esi): the skill back to its pool, the pointer NULL.
void Skill_Delete(Skill::sSkill** ppSkill);
// sub_5A9C40: a damage return block, +08 / +20 and its two lists cleared.
Skill::sDamageReturnData* SkillDamageReturnData_New();
// sub_5A9CC0: a parasite block, its DWORDs +08 .. +10 and its map cleared.
Skill::sParasiteData* SkillParasiteData_New();
// sub_5A9D60: a link block, its DWORDs and its string cleared.
Skill::sLinkSkillData* SkillLinkData_New();
// sub_5A9DF0 (__thiscall; the skill in ecx is not used): a heal block, +08 .. +10 cleared.
BYTE* SkillHealData_New();
// sub_5A9F20 (__thiscall; ecx not used): a target hit result, the fields it names cleared.
Skill::sTargetHitResult* SkillTargetHitResult_New();
// sub_5AA140 (pointer in esi): the single hit result back to its pool, the pointer NULL.
void SkillSingleHitResult_Delete(Skill::sSingleHitResult** ppResult);
// sub_5AA1A0 (pointer in esi): the abnormal status back to its pool, the pointer NULL.
void SkillAbnormalStatus_Delete(Skill::sAbnormalStatus** ppStatus);
// SkillAction_New (sub_5A9E60) / SkillTargetBlock_New (sub_5AA0B0): GSkillObject.h;
// SkillPlace_New (sub_5AA270) / SkillFlight_New (sub_5AA2D0): SkillAction.h;
// AbnormalStatus_SetIndex (sub_5AA450): GCharAbnormalStatusMgr.h.

// sub_5AA600 (target ID in eax, flag in bl, skill ID in edi, block in esi; AISkill.cpp declares
// it too): with flag 1 and a target the target (by04 0, by05 100) is appended to the targets of
// the block; then the skill ID (+08) and the flag (+0C).
void SkillTargetBlock_Init(BYTE* pBlock, DWORD dwSkillID, DWORD dwTargetID, BYTE bTarget);
