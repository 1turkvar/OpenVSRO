#include "SR_GameServer/Quest/QNO_TQ_GENERALORDER_4.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_TQ_GENERALORDER_4.cpp: the quest objects of this .obj.

// sub_8D5E70 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_ORNAMENT_2", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_ORNAMENT_2, g_QNO_TQ_ORNAMENT_2, "QNO_TQ_ORNAMENT_2")

// sub_8D1E20 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_GENERALORDER_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_GENERALORDER_1, g_QNO_TQ_GENERALORDER_1, "QNO_TQ_GENERALORDER_1")

// sub_8D4D80 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_GENERALORDER_4", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_GENERALORDER_4, g_QNO_TQ_GENERALORDER_4, "QNO_TQ_GENERALORDER_4")

// QNO_TQ_GENERALORDER_4::OnDeadForGeneral1::vf01 (0x8D23C0; template Q006).
QUEST_ON_DEAD_FOR_GENERAL(QNO_TQ_GENERALORDER_4, OnDeadForGeneral1, "MOB_QT_TQ_NORTHGUARDIAN", "SN_TALK_QNO_TQ_GENERALORDER_4_07")

// QNO_TQ_GENERALORDER_4::OnDeadForGeneral2::vf01 (0x8D2520; template Q006).
QUEST_ON_DEAD_FOR_GENERAL(QNO_TQ_GENERALORDER_4, OnDeadForGeneral2, "MOB_QT_TQ_SOUTHGUARDIAN", "SN_TALK_QNO_TQ_GENERALORDER_4_10")

// QNO_TQ_GENERALORDER_4::OnDeadForGeneral3::vf01 (0x8D2680; template Q006).
QUEST_ON_DEAD_FOR_GENERAL(QNO_TQ_GENERALORDER_4, OnDeadForGeneral3, "MOB_QT_TQ_WESTGUARDIAN", "SN_TALK_QNO_TQ_GENERALORDER_4_13")

// QNO_TQ_GENERALORDER_4::OnAfterActivated::vf01 (0x8D22A0; template Q007).
QUEST_ON_AFTER_ACTIVATED(QNO_TQ_GENERALORDER_4)

// 0xC676B0: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_TQ_GENERALORDER_4::g_InstanceWorld = { 1, 1 };

// QNO_TQ_GENERALORDER_4::OnInstanceInvitaionAnswered::vf01 (0x8D2180; template Q011).
QUEST_ON_INSTANCE_INVITATION_ANSWERED_PARTY(QNO_TQ_GENERALORDER_4)
