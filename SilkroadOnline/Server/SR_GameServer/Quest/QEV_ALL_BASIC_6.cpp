#include "SR_GameServer/Quest/QEV_ALL_BASIC_6.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

// QEV_ALL_BASIC_6.cpp: the quest objects of this .obj.

// sub_87A070 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QEV_ALL_BASIC_6", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQEV_ALL_BASIC_6, g_QEV_ALL_BASIC_6, "QEV_ALL_BASIC_6")

// CQEV_ALL_BASIC_6::vf23 (0x87A490; template Q002): slot 23 (OnEvent05).
QEV_ALL_BASIC_ONEVENT05(CQEV_ALL_BASIC_6, "SN_TALK_QEV_ALL_BASIC_6_03")
