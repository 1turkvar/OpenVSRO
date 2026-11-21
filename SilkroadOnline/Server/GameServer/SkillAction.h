#pragma once

#include <winsock2.h>
#include <windows.h>

class CGObjChar;
class CSkillData;
class CSkillAction;
class CMsg;

// SkillAction*.cpp: the handlers of the action kinds (g_apfnSkillActionHandler, SkillGlobal.h)
// and their helpers: the event of an action (ebx of SkillActionHandler) runs the stage of the
// cast (0 the check of the request, 3 the engage, 4 / 5 the hits, 6 the end ...).

// ---------------------------------------------------------------------------------------------
// Provided by GS65: CSkillAction, as far as the handlers read it. +0x14 the target block
// (sub_5AA0B0: +08 skill ID, +0C flags, +10 target ID, +3C the targets), +0x18 the parameter
// block (+08 the skill, +0C the action ID, +10 / +14 the costs, +18 a flag, +20 the state ...).

inline BYTE* SkillAction_Targets(CSkillAction* pAction)
{
    return *(BYTE**)((BYTE*)pAction + 0x14);
}
inline BYTE* SkillAction_Params(CSkillAction* pAction)
{
    return *(BYTE**)((BYTE*)pAction + 0x18);
}
inline const CSkillData* SkillAction_GetSkill(CSkillAction* pAction)
{
    return *(const CSkillData**)(SkillAction_Params(pAction) + 8);
}

// ---------------------------------------------------------------------------------------------
// The handlers (SKILL_ACTION_HANDLER)

// CheckSkillPreEngageCondition (0x586700): kind 0.
int __cdecl CheckSkillPreEngageCondition(int nEvent, CGObjChar* pChar, CSkillAction* pAction,
                                         int nZero);
// sub_5857B0: kind 1.
int __cdecl SkillActionHandler_Kind1(int nEvent, CGObjChar* pChar, CSkillAction* pAction,
                                     int nZero);
// sub_5830B0: kind 3.
int __cdecl SkillActionHandler_Kind3(int nEvent, CGObjChar* pChar, CSkillAction* pAction,
                                     int nZero);
// sub_587260: kind 4 (3 engage and add the action to the character's skill block, 4 / 5 1, 6
// sub_587210, others asserted, 1).
int __cdecl SkillActionHandler_Kind4(int nEvent, CGObjChar* pChar, CSkillAction* pAction,
                                     int nZero);
