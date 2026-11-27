#include "SR_GameServer/Quest/QNO_EU_HWAN_2_5.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_EU_HWAN_2_5.cpp: the quest objects of this .obj.

// sub_90A8B0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_HWAN_2_5", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_HWAN_2_5, g_QNO_EU_HWAN_2_5, "QNO_EU_HWAN_2_5")

// sub_9090D0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_HWAN_2_4", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_HWAN_2_4, g_QNO_EU_HWAN_2_4, "QNO_EU_HWAN_2_4")

// 0xC676EC: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_EU_HWAN_2_5::g_InstanceWorld = { 1, 1 };

// QNO_EU_HWAN_2_5::OnInstanceInvitaionAnswered::vf01 (0x909770; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_EU_HWAN_2_5)

// 0xC82778: the quest ID of QNO_EU_HWAN_2_5 (0 until a handler of the quest looks it up).
DWORD QNO_EU_HWAN_2_5::g_dwQuestID;

// QNO_EU_HWAN_2_5::OnLeaveWorld::vf01 (0x90A070; template Q008).
QUEST_ON_LEAVE_WORLD(QNO_EU_HWAN_2_5)

// CQNO_EU_HWAN_2_5::vf29 (0x90B260; template Q012): slot 29 (OnEvent08).
QUEST_DROP_TAKE_ITEMS(CQNO_EU_HWAN_2_5, "ITEM_QNO_EU_HWAN_2_5_01", "ITEM_QNO_CH_HWAN_2_5_02")
