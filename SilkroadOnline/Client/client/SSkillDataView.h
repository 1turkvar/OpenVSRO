#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SSkillDataView: the fields of the unported skill record (CGlobalDataManager::FindSkillDataOnDemand
// 0x93F250; CIDecoSkill keeps the same record at +0x154) that CICharactor reads. Typed view; replace
// it with the real skill record once that is ported. No sizeof claim (used only through a pointer).
struct SSkillDataView
{
    // The level masks of the stealth / detection parameters: every set bit of dwMask is one
    // stealth kind (32 kinds), all at level dwLevel.
    struct SLevelMask
    {
        DWORD dwMask;    // +0x00
        DWORD dwLevel;   // +0x04
    };
    // The range parameter: kind 1 limits the detection to dwRange units.
    struct SRange
    {
        DWORD dwUnknown00;   // +0x00
        DWORD dwKind;        // +0x04
        DWORD dwRange;       // +0x08
    };
    // The sub-record behind the inlined accessor 0x95F4D0 (+0x774).
    struct SParam
    {
        BYTE reserved_00[0x61];
        BYTE bHasToken;      // +0x61 the spawn packet carries a token for the skill
    };

    BYTE        reserved_000[0x64];
    SRange*     pRange;            // +0x064
    BYTE        reserved_068[0xD8 - 0x68];
    DWORD       dwWeaponType;      // +0x0D8 required weapon kind (CICMonster::BuildJobDisguise picks the gear by it)
    BYTE        reserved_0DC[0x23C - 0xDC];
    SLevelMask* pDetectLevels;     // +0x23C detection of the stealth kinds (CICharactor::GetDetectionLevels)
    SLevelMask* pRevealLevels;     // +0x240 (CICharactor::CollectAttachedEffectLevels)
    SLevelMask* pStealthLevels;    // +0x244 stealth kinds the skill gives (CICharactor::GetStealthLevels)
    BYTE        reserved_248[0x264 - 0x248];
    DWORD       dwIdleEffectId;    // +0x264 effect a disguised monster shows with the skill (BuildJobDisguise)
    BYTE        reserved_268[0x2C8 - 0x268];
    DWORD       dwHasFlag;         // +0x2C8 nonzero = the spawn packet carries a flag byte
    BYTE        reserved_2CC[0x774 - 0x2CC];
    SParam      param;             // +0x774
};
C_ASSERT(sizeof(SSkillDataView::SLevelMask) == 0x08);
C_ASSERT(offsetof(SSkillDataView::SRange, dwRange)   == 0x08);
C_ASSERT(offsetof(SSkillDataView::SParam, bHasToken) == 0x61);
C_ASSERT(offsetof(SSkillDataView, pRange)            == 0x064);
C_ASSERT(offsetof(SSkillDataView, dwWeaponType)      == 0x0D8);
C_ASSERT(offsetof(SSkillDataView, pDetectLevels)     == 0x23C);
C_ASSERT(offsetof(SSkillDataView, dwIdleEffectId)    == 0x264);
C_ASSERT(offsetof(SSkillDataView, pRevealLevels)     == 0x240);
C_ASSERT(offsetof(SSkillDataView, pStealthLevels)    == 0x244);
C_ASSERT(offsetof(SSkillDataView, dwHasFlag)         == 0x2C8);
C_ASSERT(offsetof(SSkillDataView, param)             == 0x774);
