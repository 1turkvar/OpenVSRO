#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LMap
#include "SSkillListEntry.h"

// SPlayerSkillLists: the local character's mastery and skill lists, a member of the skill window
// (CIFSkill +0x36C, the third panel of CIFMainPopup; unported). Filled by CICPlayer::ReadSkillLists
// (0x9D92B0; the inserts 0x9D8390 / 0x9C0980 are std::map inserts), emptied by Clear 0x6A98E0; the
// learn / withdraw packets change them through the members below (source
// Client\Skill\SkillStructureByServer.cpp, 0x9C0B50 .. 0x9C1750). Only the two maps are modelled; no
// sizeof claim. The skill entries' pRecord is the CSkillData of the skill.
struct SPlayerSkillLists
{
    typedef LMap<DWORD, SSkillListEntry*>::Type EntryMap;

    // 0x9C0B50: the mastery dwMasteryId is in the list.
    bool HasMastery(DWORD dwMasteryId);
    // 0x9C0B90: the skill dwSkillId, or a level of its line at least as high, is learned.
    bool IsSkillOrHigherKnown(DWORD dwSkillId);
    // 0x9C0F40: the learned skill of the skill line dwGroupId; 0 when none.
    DWORD FindSkillByGroup(DWORD dwGroupId);
    // 0x9C1180: the mastery dwMasteryId; NULL when it is not there.
    SSkillListEntry* FindMastery(DWORD dwMasteryId);
    // 0x9C1240: the learned skill dwSkillId leaves the list (asserts it is there). BUG(CL-1934).
    void RemoveSkill(DWORD dwSkillId);
    // 0x9C12B0: the skill dwSkillId joins the list (asserts it is not there yet).
    void AddSkill(DWORD dwSkillId);
    // 0x9C15D0: a learned skill: a level above 1 replaces the previous level of its line.
    void LearnSkill(DWORD dwSkillId);
    // 0x9C1750: a withdrawn skill level: the learned dwLearnedSkillId leaves the list (asserts it is
    // there); a non-zero dwNewSkillId (the level below) joins it. BUG(CL-1934).
    void ReplaceSkill(DWORD dwLearnedSkillId, DWORD dwNewSkillId);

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
