#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SQuestStateView: the active quest record CQuestManager::FindActiveQuest (0x8B9150) returns for an
// NPC; CICharactor::UpdateStateEffect shows its mark. Unported; typed view. No sizeof claim.
struct SQuestStateView
{
    BYTE byUnknown00;         // +0x00
    BYTE byMarkState;         // +0x01 the quest mark kind (GetStateEffectId 0x9C75E0)
};
C_ASSERT(offsetof(SQuestStateView, byMarkState) == 0x01);
