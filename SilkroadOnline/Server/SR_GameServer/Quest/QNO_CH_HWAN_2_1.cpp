#include "SR_GameServer/Quest/QNO_CH_HWAN_2_1.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_CH_HWAN_2_1.cpp: the quest objects of this .obj.

// sub_8FF9F0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_HWAN_1_6", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_HWAN_1_6, g_QNO_EU_HWAN_1_6, "QNO_EU_HWAN_1_6")

// sub_8FEE50 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_HWAN_1_5", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_HWAN_1_5, g_QNO_EU_HWAN_1_5, "QNO_EU_HWAN_1_5")

// sub_901940 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_2_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_2_1, g_QNO_CH_HWAN_2_1, "QNO_CH_HWAN_2_1")

// sub_8FCBF0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_HWAN_1_4_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_HWAN_1_4_1, g_QNO_EU_HWAN_1_4_1, "QNO_EU_HWAN_1_4_1")

// 0xC676DC: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_EU_HWAN_1_5::g_InstanceWorld = { 1, 1 };

// QNO_EU_HWAN_1_5::OnInstanceInvitaionAnswered::vf01 (0x8FDD10; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_EU_HWAN_1_5)

// 0xC676E0: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_CH_HWAN_2_1::g_InstanceWorld = { 1, 1 };

// QNO_CH_HWAN_2_1::OnInstanceInvitaionAnswered::vf01 (0x900200; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_CH_HWAN_2_1)

// 0xC82768: the quest ID of QNO_EU_HWAN_1_5 (0 until a handler of the quest looks it up).
DWORD QNO_EU_HWAN_1_5::g_dwQuestID;

// QNO_EU_HWAN_1_5::OnLeaveWorld::vf01 (0x8FE610; template Q008).
QUEST_ON_LEAVE_WORLD(QNO_EU_HWAN_1_5)

// 0xC8276C: the quest ID of QNO_CH_HWAN_2_1 (0 until a handler of the quest looks it up).
DWORD QNO_CH_HWAN_2_1::g_dwQuestID;

// QNO_CH_HWAN_2_1::OnLeaveWorld::vf01 (0x9010A0; template Q008).
QUEST_ON_LEAVE_WORLD(QNO_CH_HWAN_2_1)

// CQNO_EU_HWAN_1_5::vf29 (0x8FF810; template Q012): slot 29 (OnEvent08).
QUEST_DROP_TAKE_ITEMS(CQNO_EU_HWAN_1_5, "ITEM_QNO_EU_HWAN_1_5_01", "ITEM_QNO_CH_HWAN_1_5_02")
