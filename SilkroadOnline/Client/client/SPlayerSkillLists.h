#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LMap
#include "SSkillListEntry.h"

// SPlayerSkillLists: the local character's mastery and skill lists, a member of the skill window
// (CIFSkill +0x36C, the third panel of CIFMainPopup; unported). Filled by CICPlayer::ReadSkillLists
// (0x9D92B0; the inserts 0x9D8390 / 0x9C0980 are std::map inserts), emptied by the unported
// ClearSkillData 0x6A98E0. Only the two maps are modelled; no sizeof claim.
struct SPlayerSkillLists
{
    typedef LMap<DWORD, SSkillListEntry*>::Type EntryMap;

    EntryMap masteries;     // +0x00 mastery id -> entry
    EntryMap skills;        // +0x0C skill id -> entry
};
C_ASSERT(offsetof(SPlayerSkillLists, skills) == 0x0C);
