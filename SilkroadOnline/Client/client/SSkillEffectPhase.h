#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3dx9math.h>       // D3DXVECTOR3

// SSkillEffectPhase: one 0xA0-byte effect entry of a skill effect phase group (SSkillEffectPhaseGroup;
// filled by ReadSkillEffectRecord 0xA9C470 / ReadSkillObjectEffectRecord 0xA9D0F0 and post-processed
// by FinalizeSkillEffectTables 0xA95310). Trivially destructible: the phase vectors free their
// storage without destroying elements. No RTTI; name ours. Only the fields the ported code uses are
// named.
struct SSkillEffectPhase
{
    enum
    {
        FLAG_KEY           = 0x01,   // a key entry of its group (set by the readers)
        FLAG_LAST_KEY      = 0x02,   // the definition's last key entry (FinalizeSkillEffectTables)
        FLAG_LAST_TYPED    = 0x04,   // the definition's last entry of type 3..11
        FLAG_LAST          = 0x08    // the definition's last entry
    };

    BYTE         abReserved00[2];    // +0x00
    BYTE         byFlags;            // +0x02 FLAG_*
    BYTE         abReserved03[0x0B]; // +0x03
    BYTE         byType;             // +0x0E 3..11: typed (FLAG_LAST_TYPED); 7..11: the light entry of
                                     //       the definition (SSkillEffectDef::pLightPhase)
    BYTE         abReserved0F[0x31]; // +0x0F
    D3DXVECTOR3* pOffsetA;           // +0x40 &vOffsetA, NULL when it is zero
    BYTE         abReserved44[4];    // +0x44
    D3DXVECTOR3  vOffsetA;           // +0x48
    BYTE         abReserved54[4];    // +0x54
    D3DXVECTOR3* pOffsetB;           // +0x58 &vOffsetB, NULL when it is zero
    BYTE         abReserved5C[4];    // +0x5C
    D3DXVECTOR3  vOffsetB;           // +0x60
    BYTE         abReserved6C[0x34]; // +0x6C
};
C_ASSERT(sizeof(SSkillEffectPhase) == 0xA0);
C_ASSERT(offsetof(SSkillEffectPhase, byFlags)  == 0x02);
C_ASSERT(offsetof(SSkillEffectPhase, byType)   == 0x0E);
C_ASSERT(offsetof(SSkillEffectPhase, pOffsetA) == 0x40);
C_ASSERT(offsetof(SSkillEffectPhase, vOffsetA) == 0x48);
C_ASSERT(offsetof(SSkillEffectPhase, pOffsetB) == 0x58);
C_ASSERT(offsetof(SSkillEffectPhase, vOffsetB) == 0x60);
