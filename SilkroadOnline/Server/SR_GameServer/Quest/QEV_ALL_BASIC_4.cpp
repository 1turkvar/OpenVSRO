#include "SR_GameServer/Quest/QEV_ALL_BASIC_4.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

// QEV_ALL_BASIC_4.cpp: the quest objects of this .obj.

// sub_879640 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QEV_ALL_BASIC_4", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQEV_ALL_BASIC_4, g_QEV_ALL_BASIC_4, "QEV_ALL_BASIC_4")

// CQEV_ALL_BASIC_4::vf23 (0x879A60; template Q002): slot 23 (OnEvent05).
QEV_ALL_BASIC_ONEVENT05(CQEV_ALL_BASIC_4, "SN_TALK_QEV_ALL_BASIC_4_03")
