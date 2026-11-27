#include "SR_GameServer/Quest/QNO_EU_HWAN_1_1.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_EU_HWAN_1_1.cpp: the quest objects of this .obj.

// sub_8FABE0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_HWAN_1_2", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_HWAN_1_2, g_QNO_EU_HWAN_1_2, "QNO_EU_HWAN_1_2")

// sub_8F75D0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_1_5", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_1_5, g_QNO_CH_HWAN_1_5, "QNO_CH_HWAN_1_5")

// sub_8F8310 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_1_6", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_1_6, g_QNO_CH_HWAN_1_6, "QNO_CH_HWAN_1_6")

// sub_8FA120 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_HWAN_1_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_HWAN_1_1, g_QNO_EU_HWAN_1_1, "QNO_EU_HWAN_1_1")

// sub_8F5370 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_1_4_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_1_4_1, g_QNO_CH_HWAN_1_4_1, "QNO_CH_HWAN_1_4_1")

// 0xC676D4: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_CH_HWAN_1_5::g_InstanceWorld = { 1, 1 };

// QNO_CH_HWAN_1_5::OnInstanceInvitaionAnswered::vf01 (0x8F6490; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_CH_HWAN_1_5)

// 0xC676D8: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_EU_HWAN_1_1::g_InstanceWorld = { 1, 1 };

// QNO_EU_HWAN_1_1::OnInstanceInvitaionAnswered::vf01 (0x8F8C10; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_EU_HWAN_1_1)

// 0xC82758: the quest ID of QNO_CH_HWAN_1_5 (0 until a handler of the quest looks it up).
DWORD QNO_CH_HWAN_1_5::g_dwQuestID;

// QNO_CH_HWAN_1_5::OnLeaveWorld::vf01 (0x8F6D90; template Q008).
QUEST_ON_LEAVE_WORLD(QNO_CH_HWAN_1_5)

// 0xC8275C: the quest ID of QNO_EU_HWAN_1_1 (0 until a handler of the quest looks it up).
DWORD QNO_EU_HWAN_1_1::g_dwQuestID;

// QNO_EU_HWAN_1_1::OnLeaveWorld::vf01 (0x8F9880; template Q008).
QUEST_ON_LEAVE_WORLD(QNO_EU_HWAN_1_1)

// CQNO_CH_HWAN_1_5::vf29 (0x8F8130; template Q012): slot 29 (OnEvent08).
QUEST_DROP_TAKE_ITEMS(CQNO_CH_HWAN_1_5, "ITEM_QNO_CH_HWAN_1_5_01", "ITEM_QNO_CH_HWAN_1_5_02")
