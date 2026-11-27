#include "SR_GameServer/Quest/QEV_ALL_BASIC_9.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

// QEV_ALL_BASIC_9.cpp: the quest objects of this .obj.

// sub_87AFB0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QEV_ALL_BASIC_9", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQEV_ALL_BASIC_9, g_QEV_ALL_BASIC_9, "QEV_ALL_BASIC_9")

// CQEV_ALL_BASIC_9::vf23 (0x87B3E0; template Q002): slot 23 (OnEvent05).
QEV_ALL_BASIC_ONEVENT05(CQEV_ALL_BASIC_9, "SN_TALK_QEV_ALL_BASIC_9_03")
