#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString, LList
#include "Data/CSkillData.h"
#include "SSkillEffectDef.h"

class CIEntity;
class CICharactor;

// SDecoSkillView: the fields of the unported CIDecoSkill (RTTI .?AVCIDecoSkill@@, sizeof 0x190,
// runtime class 0x0110A808; analysis CIDecoSkill_portanalysis.md) that CICharactor reads from its
// attached decorations after an IsKindOf(CIDecoSkill) test. Replace with the real CIDecoSkill
// header once it is ported. Never constructed (a view of a live object).
struct SDecoSkillView
{
    // One entry of the running effect list (60 bytes; unported).
    struct SActiveEffect
    {
        BYTE reserved[60];
    };

    BYTE                         reserved_000[0x54];   // +0x000 CIDeco / CIEntity
    int                          nPhase;               // +0x054 2 started by the server, 3 started from a script
    CICharactor*                 pCaster;              // +0x058
    int                          nSkillId;             // +0x05C skill (effect) id; <= 0 for client-side effects
    const SSkillEffectDef*       pSkillRow;            // +0x060 the skill effect definition
    BYTE                         reserved_064[0x10];   // +0x064
    LString                      strName;              // +0x074
    LList<SActiveEffect>::Type   listEffects;          // +0x090 the running effects
    BYTE                         reserved_09C[0x2A];   // +0x09C
    BYTE                         bMovementRegistered;  // +0x0C6 an animation of the skill is running
    BYTE                         byPad0C7;             // +0x0C7
    DWORD                        dwParamC8;            // +0x0C8
    BYTE                         reserved_0CC[0x30];   // +0x0CC
    DWORD                        dwFlagsFC;            // +0x0FC bit 0 set by CICUser::SetHwanEffect on its Hwan deco
    BYTE                         reserved_100[0x38];   // +0x100
    int                          n138;                 // +0x138 negative: the caster gets a 5 s action delay
                                                       //        when its cast state (2) starts
    BYTE                         reserved_13C[0x10];   // +0x13C
    DWORD                        dwAnimHandle;         // +0x14C the caster's play handle whose animation events
                                                       //        (1 next effect group, 100 end) drive the cast
    BYTE                         reserved_150[4];      // +0x150
    CSkillData*                  pSkillData;           // +0x154 the skill record (NULL for client-side effects)
    BYTE                         reserved_158[0x34];   // +0x158
    DWORD                        dwTargetGID;          // +0x18C the target of the cast (CNetProcessIn::OnSkillCast)

    static SDecoSkillView* From(CIEntity* pDeco) { return reinterpret_cast<SDecoSkillView*>(pDeco); }

private:
    SDecoSkillView();   // a view only
};
C_ASSERT(sizeof(SDecoSkillView::SActiveEffect) == 60);
C_ASSERT(offsetof(SDecoSkillView, nPhase)              == 0x054);
C_ASSERT(offsetof(SDecoSkillView, nSkillId)            == 0x05C);
C_ASSERT(offsetof(SDecoSkillView, pSkillRow)           == 0x060);
C_ASSERT(offsetof(SDecoSkillView, strName)             == 0x074);
C_ASSERT(offsetof(SDecoSkillView, listEffects)         == 0x090);
C_ASSERT(offsetof(SDecoSkillView, bMovementRegistered) == 0x0C6);
C_ASSERT(offsetof(SDecoSkillView, dwParamC8)           == 0x0C8);
C_ASSERT(offsetof(SDecoSkillView, dwFlagsFC)           == 0x0FC);
C_ASSERT(offsetof(SDecoSkillView, n138)                == 0x138);
C_ASSERT(offsetof(SDecoSkillView, dwAnimHandle)        == 0x14C);
C_ASSERT(offsetof(SDecoSkillView, pSkillData)          == 0x154);
C_ASSERT(offsetof(SDecoSkillView, dwTargetGID)         == 0x18C);
