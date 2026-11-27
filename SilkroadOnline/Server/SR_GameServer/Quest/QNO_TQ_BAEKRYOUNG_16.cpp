#include "SR_GameServer/Quest/QNO_TQ_BAEKRYOUNG_16.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_TQ_BAEKRYOUNG_16.cpp: the quest objects of this .obj.

// sub_8F2E10 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_1_2", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_1_2, g_QNO_CH_HWAN_1_2, "QNO_CH_HWAN_1_2")

// sub_8E4A80 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_BAEKRYOUNG_12", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_BAEKRYOUNG_12, g_QNO_TQ_BAEKRYOUNG_12, "QNO_TQ_BAEKRYOUNG_12")

// sub_8E60A0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_BAEKRYOUNG_13", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_BAEKRYOUNG_13, g_QNO_TQ_BAEKRYOUNG_13, "QNO_TQ_BAEKRYOUNG_13")

// sub_8E8440 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_BAEKRYOUNG_14", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_BAEKRYOUNG_14, g_QNO_TQ_BAEKRYOUNG_14, "QNO_TQ_BAEKRYOUNG_14")

// sub_8E9B40 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_BAEKRYOUNG_15", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_BAEKRYOUNG_15, g_QNO_TQ_BAEKRYOUNG_15, "QNO_TQ_BAEKRYOUNG_15")

// sub_8EB940 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_BAEKRYOUNG_16", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_BAEKRYOUNG_16, g_QNO_TQ_BAEKRYOUNG_16, "QNO_TQ_BAEKRYOUNG_16")

// sub_8EF710 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_BAEKRYOUNG_17", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_BAEKRYOUNG_17, g_QNO_TQ_BAEKRYOUNG_17, "QNO_TQ_BAEKRYOUNG_17")

// sub_8F2470 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_1_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_1_1, g_QNO_CH_HWAN_1_1, "QNO_CH_HWAN_1_1")

// 0xC676C0: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_TQ_BAEKRYEOUNG_13::g_InstanceWorld = { 1, 1 };

// QNO_TQ_BAEKRYEOUNG_13::OnInstanceInvitaionAnswered::vf01 (0x8E5140; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_TQ_BAEKRYEOUNG_13)

// 0xC676C4: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_TQ_BAEKRYEOUNG_14::g_InstanceWorld = { 1, 1 };

// QNO_TQ_BAEKRYEOUNG_14::OnInstanceInvitaionAnswered::vf01 (0x8E6DA0; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_TQ_BAEKRYEOUNG_14)

// 0xC676C8: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_TQ_BAEKRYOUNG_15::g_InstanceWorld = { 1, 1 };

// QNO_TQ_BAEKRYOUNG_15::OnInstanceInvitaionAnswered::vf01 (0x8E8E40; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_TQ_BAEKRYOUNG_15)

// 0xC676CC: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_TQ_BAEKRYEOUNG_16::g_InstanceWorld = { 1, 1 };

// QNO_TQ_BAEKRYEOUNG_16::OnInstanceInvitaionAnswered::vf01 (0x8EA5B0; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_TQ_BAEKRYEOUNG_16)

// 0xC676D0: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_CH_HWAN_1_1::g_InstanceWorld = { 1, 1 };

// QNO_CH_HWAN_1_1::OnInstanceInvitaionAnswered::vf01 (0x8F0F60; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_CH_HWAN_1_1)

// QNO_TQ_BAEKRYOUNG_17::OnAfterActivated::vf01 (0x8EC8D0; template Q007).
QUEST_ON_AFTER_ACTIVATED(QNO_TQ_BAEKRYOUNG_17)

// 0xC8274C: the quest ID of QNO_CH_HWAN_1_1 (0 until a handler of the quest looks it up).
DWORD QNO_CH_HWAN_1_1::g_dwQuestID;

// QNO_CH_HWAN_1_1::OnLeaveWorld::vf01 (0x8F1BD0; template Q008).
QUEST_ON_LEAVE_WORLD(QNO_CH_HWAN_1_1)

// 0xC82738: the quest ID of QNO_TQ_BAEKRYEOUNG_13 (0 until a handler of the quest looks it up).
DWORD QNO_TQ_BAEKRYEOUNG_13::g_dwQuestID;

// QNO_TQ_BAEKRYEOUNG_13::OnLeaveWorld::vf01 (0x8E5770; template Q024).
QUEST_ON_LEAVE_WORLD_STEP(QNO_TQ_BAEKRYEOUNG_13)

// 0xC82740: the quest ID of QNO_TQ_BAEKRYOUNG_15 (0 until a handler of the quest looks it up).
DWORD QNO_TQ_BAEKRYOUNG_15::g_dwQuestID;

// QNO_TQ_BAEKRYOUNG_15::OnLeaveWorld::vf01 (0x8E9210; template Q024).
QUEST_ON_LEAVE_WORLD_STEP(QNO_TQ_BAEKRYOUNG_15)

// 0xC82744: the quest ID of QNO_TQ_BAEKRYEOUNG_16 (0 until a handler of the quest looks it up).
DWORD QNO_TQ_BAEKRYEOUNG_16::g_dwQuestID;

// QNO_TQ_BAEKRYEOUNG_16::OnLeaveWorld::vf01 (0x8EB0B0; template Q024).
QUEST_ON_LEAVE_WORLD_STEP(QNO_TQ_BAEKRYEOUNG_16)
