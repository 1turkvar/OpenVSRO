#include "SR_GameServer/Quest/QNO_CH_HWAN_1_3_1.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_CH_HWAN_1_3_1.cpp: the quest objects of this .obj.

// sub_8F3930 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_1_3_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_1_3_1, g_QNO_CH_HWAN_1_3_1, "QNO_CH_HWAN_1_3_1")

// CQNO_CH_HWAN_1_3_1::vf29 (0x8F45A0; template Q012): slot 29 (OnEvent08).
QUEST_DROP_TAKE_ITEMS(CQNO_CH_HWAN_1_3_1, "ITEM_QNO_CH_HWAN_1_3_02", "ITEM_QNO_CH_HWAN_1_3_03")
