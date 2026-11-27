#include "SR_GameServer/Quest/QNO_EU_IVY_3.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_EU_IVY_3.cpp: the quest objects of this .obj.

// sub_8BABE0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_IVY_2", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_IVY_2, g_QNO_EU_IVY_2, "QNO_EU_IVY_2")

// sub_8BDB30 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_IVY_3", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_IVY_3, g_QNO_EU_IVY_3, "QNO_EU_IVY_3")

// QNO_EU_IVY_3::OnAfterActivated::vf01 (0x8BBA20; template Q007).
QUEST_ON_AFTER_ACTIVATED(QNO_EU_IVY_3)

// 0xC676A8: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_EU_IVY_3::g_InstanceWorld = { 1, 1 };

// QNO_EU_IVY_3::OnInstanceInvitaionAnswered::vf01 (0x8BB900; template Q011).
QUEST_ON_INSTANCE_INVITATION_ANSWERED_PARTY(QNO_EU_IVY_3)

// 0xC8271C: the quest ID of QNO_EU_IVY_3 (0 until a handler of the quest looks it up).
DWORD QNO_EU_IVY_3::g_dwQuestID;

// QNO_EU_IVY_3::OnLeaveWorld::vf01 (0x8BD160; template Q022).
QUEST_ON_LEAVE_WORLD_TIMER(QNO_EU_IVY_3)
