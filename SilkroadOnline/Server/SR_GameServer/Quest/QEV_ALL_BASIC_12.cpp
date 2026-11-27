#include "SR_GameServer/Quest/QEV_ALL_BASIC_12.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

// QEV_ALL_BASIC_12.cpp: the quest objects of this .obj.

// sub_87C000 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QEV_ALL_BASIC_12", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQEV_ALL_BASIC_12, g_QEV_ALL_BASIC_12, "QEV_ALL_BASIC_12")

// sub_87B9F0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QEV_ALL_BASIC_11", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQEV_ALL_BASIC_11, g_QEV_ALL_BASIC_11, "QEV_ALL_BASIC_11")

// CQEV_ALL_BASIC_11::vf23 (0x87BF10; template Q002): slot 23 (OnEvent05).
QEV_ALL_BASIC_ONEVENT05(CQEV_ALL_BASIC_11, "SN_TALK_QEV_ALL_BASIC_11_03")

// CQEV_ALL_BASIC_12::vf23 (0x87C430; template Q002): slot 23 (OnEvent05).
QEV_ALL_BASIC_ONEVENT05(CQEV_ALL_BASIC_12, "SN_TALK_QEV_ALL_BASIC_12_03")
