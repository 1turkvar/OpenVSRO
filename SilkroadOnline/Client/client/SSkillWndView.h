#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "SPlayerSkillLists.h"

// SSkillWndView: the skill window (CIFSkill, the third panel of CIFMainPopup; unported). Only its
// mastery / skill lists at +0x36C (CICPlayer::ReadSkillLists) are named. No sizeof claim.
struct SSkillWndView
{
    BYTE              reserved_000[0x36C];  // +0x000 .. +0x36B
    SPlayerSkillLists lists;                // +0x36C
};
C_ASSERT(offsetof(SSkillWndView, lists) == 0x36C);
