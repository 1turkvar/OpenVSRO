#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LMap
#include "SSkillListEntry.h"

// SPlayerSkillLists: the local character's mastery and skill lists, a member of the skill window
// (CIFSkill +0x36C, the third panel of CIFMainPopup; unported). Filled by CICPlayer::ReadSkillLists
// (0x9D92B0; the inserts 0x9D8390 / 0x9C0980 are std::map inserts), emptied by Clear 0x6A98E0. Only
// the two maps are modelled; no sizeof claim.
struct SPlayerSkillLists
{
    typedef LMap<DWORD, SSkillListEntry*>::Type EntryMap;

    // 0x6A98E0 (index ClearSkillData; called by CICPlayer and the skill window): free every entry
    // (operator new / free pairs) and empty both maps.
    void Clear()
    {
        for (EntryMap::iterator it = masteries.begin(); it != masteries.end(); ++it)
            delete it->second;
        for (EntryMap::iterator it = skills.begin(); it != skills.end(); ++it)
            delete it->second;
        masteries.clear();
        skills.clear();
    }

    EntryMap masteries;     // +0x00 mastery id -> entry
    EntryMap skills;        // +0x0C skill id -> entry
};
C_ASSERT(offsetof(SPlayerSkillLists, skills) == 0x0C);
