#include "SR_GameServer/Quest/QNO_EU_HWAN_2_1.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_EU_HWAN_2_1.cpp: the quest objects of this .obj.

// sub_9057B0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_2_6", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_2_6, g_QNO_CH_HWAN_2_6, "QNO_CH_HWAN_2_6")

// sub_904B80 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_2_5", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_2_5, g_QNO_CH_HWAN_2_5, "QNO_CH_HWAN_2_5")

// sub_9076E0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_HWAN_2_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_HWAN_2_1, g_QNO_EU_HWAN_2_1, "QNO_EU_HWAN_2_1")

// sub_9033A0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_2_4", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_2_4, g_QNO_CH_HWAN_2_4, "QNO_CH_HWAN_2_4")

// 0xC676E4: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_CH_HWAN_2_5::g_InstanceWorld = { 1, 1 };

// QNO_CH_HWAN_2_5::OnInstanceInvitaionAnswered::vf01 (0x903A40; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_CH_HWAN_2_5)

// 0xC676E8: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_EU_HWAN_2_1::g_InstanceWorld = { 1, 1 };

// QNO_EU_HWAN_2_1::OnInstanceInvitaionAnswered::vf01 (0x905FC0; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_EU_HWAN_2_1)

// 0xC82770: the quest ID of QNO_CH_HWAN_2_5 (0 until a handler of the quest looks it up).
DWORD QNO_CH_HWAN_2_5::g_dwQuestID;

// QNO_CH_HWAN_2_5::OnLeaveWorld::vf01 (0x904340; template Q008).
QUEST_ON_LEAVE_WORLD(QNO_CH_HWAN_2_5)

// 0xC82774: the quest ID of QNO_EU_HWAN_2_1 (0 until a handler of the quest looks it up).
DWORD QNO_EU_HWAN_2_1::g_dwQuestID;

// QNO_EU_HWAN_2_1::OnLeaveWorld::vf01 (0x906E60; template Q008).
QUEST_ON_LEAVE_WORLD(QNO_EU_HWAN_2_1)

// CQNO_CH_HWAN_2_5::vf29 (0x905530; template Q012): slot 29 (OnEvent08).
QUEST_DROP_TAKE_ITEMS(CQNO_CH_HWAN_2_5, "ITEM_QNO_CH_HWAN_2_5_01", "ITEM_QNO_CH_HWAN_2_5_02")
