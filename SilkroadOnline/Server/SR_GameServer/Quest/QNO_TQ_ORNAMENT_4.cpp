#include "SR_GameServer/Quest/QNO_TQ_ORNAMENT_4.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_TQ_ORNAMENT_4.cpp: the quest objects of this .obj.

// sub_8D6240 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_ORNAMENT_3", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_ORNAMENT_3, g_QNO_TQ_ORNAMENT_3, "QNO_TQ_ORNAMENT_3")

// sub_8D9C70 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_ORNAMENT_4", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_ORNAMENT_4, g_QNO_TQ_ORNAMENT_4, "QNO_TQ_ORNAMENT_4")

// QNO_TQ_ORNAMENT_4::OnDeadForGeneral1::vf01 (0x8D7310; template Q006).
QUEST_ON_DEAD_FOR_GENERAL(QNO_TQ_ORNAMENT_4, OnDeadForGeneral1, "MOB_QT_TQ_SNAKEGENERAL1", "SN_TALK_QNO_TQ_ORNAMENT_4_07")

// QNO_TQ_ORNAMENT_4::OnDeadForGeneral2::vf01 (0x8D7470; template Q006).
QUEST_ON_DEAD_FOR_GENERAL(QNO_TQ_ORNAMENT_4, OnDeadForGeneral2, "MOB_QT_TQ_SNAKEGENERAL2", "SN_TALK_QNO_TQ_ORNAMENT_4_10")

// QNO_TQ_ORNAMENT_4::OnDeadForGeneral3::vf01 (0x8D75D0; template Q006).
QUEST_ON_DEAD_FOR_GENERAL(QNO_TQ_ORNAMENT_4, OnDeadForGeneral3, "MOB_QT_TQ_SNAKEGENERAL3", "SN_TALK_QNO_TQ_ORNAMENT_4_13")

// QNO_TQ_ORNAMENT_4::OnAfterActivated::vf01 (0x8D7150; template Q007).
QUEST_ON_AFTER_ACTIVATED(QNO_TQ_ORNAMENT_4)

// 0xC676B4: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_TQ_ORNAMENT_4::g_InstanceWorld = { 1, 1 };

// QNO_TQ_ORNAMENT_4::OnInstanceInvitaionAnswered::vf01 (0x8D7030; template Q011).
QUEST_ON_INSTANCE_INVITATION_ANSWERED_PARTY(QNO_TQ_ORNAMENT_4)

// CQNO_TQ_ORNAMENT_3::vf29 (0x8D6F20; template Q012): slot 29 (OnEvent08).
QUEST_DROP_TAKE_ITEMS(CQNO_TQ_ORNAMENT_3, "ITEM_QNO_TQ_ORNAMENT_3_01", "ITEM_QNO_TQ_ORNAMENT_3_02")
