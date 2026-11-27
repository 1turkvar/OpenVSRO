#include "SR_GameServer/Quest/QNO_RM_MEETROC_ECT_1.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_RM_MEETROC_ECT_1.cpp: the quest objects of this .obj.

// sub_90D6B0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_RM_MEETROC_ECT_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_RM_MEETROC_ECT_1, g_QNO_RM_MEETROC_ECT_1, "QNO_RM_MEETROC_ECT_1")

// CQNO_RM_MEETROC_ECT_1::vf55 (0x90D720; template Q005): SetupConfig.
QUEST_SETUP_GATHER_AT_NPC(CQNO_RM_MEETROC_ECT_1, "QNO_RM_MEETROC_ECT_1", "ITEM_QNO_RM_MEETROC_ECT_01", "NPC_RM_YOUNGWOMAN1", "MOB_RM_ROC", 7)
