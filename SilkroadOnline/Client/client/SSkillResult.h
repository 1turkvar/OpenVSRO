#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3dx9math.h>       // D3DXVECTOR3

// SSkillResult (no RTTI; name from CIDecoSkill::m_pResult 0xE0, "SSkillResult*"): one hit of a skill as the
// server reports it, the record CIDecoDamageEffect::InitializeDamageEffects applies to the victim. Only the
// fields it reads are named; sizeof from the frame of CBattleArenaMgr::PlayArenaEffect (0x4DE6A0).
struct SSkillResult
{
    // Values of byType.
    enum
    {
        TYPE_BLOCK     = 2,    // blocked: no health change, the "snd_blocking" cue
        TYPE_KNOCKBACK = 4,    // the victim moves to vKnockPos (state 4)
        TYPE_PUSH      = 5,    // the victim is pushed by a skill motion towards vPushPos
        TYPE_NO_DAMAGE = 7,    // no health change, no hit effect on the character
    };
    // Bits of byFlags.
    enum
    {
        FLAG_UNKNOWN_1 = 1,    // set by the arena score effect (CBattleArenaMgr::PlayArenaEffect)
        FLAG_CRITICAL  = 2,    // "snd_cridmg" instead of "snd_dmg"
    };

    BYTE        abyReserved00[8];   // +0x00
    BYTE        byKilled;           // +0x08 nonzero: the victim dies (state 1)
    BYTE        byType;             // +0x09 TYPE_*
    BYTE        byFlags;            // +0x0A FLAG_*
    BYTE        byReserved0B;       // +0x0B
    int         nDamage;            // +0x0C health taken (the hit number)
    BYTE        abyReserved10[0x0C];// +0x10
    WORD        wKnockRegion;       // +0x1C region of vKnockPos (TYPE_KNOCKBACK)
    WORD        wReserved1E;        // +0x1E
    D3DXVECTOR3 vKnockPos;          // +0x20
    WORD        wPushRegion;        // +0x2C first argument of CIDecoSkill::BeginSkillMovement (TYPE_PUSH)
    WORD        wReserved2E;        // +0x2E
    D3DXVECTOR3 vPushPos;           // +0x30
    void*       pHandle;            // +0x3C reference-counted handle, released with 0xA56130 (index ReleaseHandle); NULL when none
};
C_ASSERT(offsetof(SSkillResult, byKilled)     == 0x08);
C_ASSERT(offsetof(SSkillResult, byType)       == 0x09);
C_ASSERT(offsetof(SSkillResult, byFlags)      == 0x0A);
C_ASSERT(offsetof(SSkillResult, nDamage)      == 0x0C);
C_ASSERT(offsetof(SSkillResult, wKnockRegion) == 0x1C);
C_ASSERT(offsetof(SSkillResult, vKnockPos)    == 0x20);
C_ASSERT(offsetof(SSkillResult, wPushRegion)  == 0x2C);
C_ASSERT(offsetof(SSkillResult, vPushPos)     == 0x30);
C_ASSERT(offsetof(SSkillResult, pHandle)      == 0x3C);
C_ASSERT(sizeof(SSkillResult)              == 0x40);
