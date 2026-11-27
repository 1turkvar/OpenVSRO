#include "SR_GameServer/Quest/QNO_RM_MEETROC_ECT_2.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_RM_MEETROC_ECT_2.cpp: the quest objects of this .obj.

// sub_90DEC0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_RM_MEETROC_ECT_2", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_RM_MEETROC_ECT_2, g_QNO_RM_MEETROC_ECT_2, "QNO_RM_MEETROC_ECT_2")

// CQNO_RM_MEETROC_ECT_2::vf55 (0x90DF30; template Q005): SetupConfig.
QUEST_SETUP_GATHER_AT_NPC(CQNO_RM_MEETROC_ECT_2, "QNO_RM_MEETROC_ECT_2", "ITEM_QNO_RM_MEETROC_ECT_02", "NPC_RM_YOUNGWOMAN2", "MOB_RM_ROC", 10)
