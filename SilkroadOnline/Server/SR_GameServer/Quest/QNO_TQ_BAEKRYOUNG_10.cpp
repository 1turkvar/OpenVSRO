#include "SR_GameServer/Quest/QNO_TQ_BAEKRYOUNG_10.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_TQ_BAEKRYOUNG_10.cpp: the quest objects of this .obj.

// sub_8E46A0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_BAEKRYOUNG_11", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_BAEKRYOUNG_11, g_QNO_TQ_BAEKRYOUNG_11, "QNO_TQ_BAEKRYOUNG_11")

// sub_8E2C80 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_BAEKRYOUNG_9", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_BAEKRYOUNG_9, g_QNO_TQ_BAEKRYOUNG_9, "QNO_TQ_BAEKRYOUNG_9")

// sub_8E3BE0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_BAEKRYOUNG_10", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_BAEKRYOUNG_10, g_QNO_TQ_BAEKRYOUNG_10, "QNO_TQ_BAEKRYOUNG_10")

// 0xC676BC: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_TQ_BAEKRYEOUNG_10::g_InstanceWorld = { 1, 1 };

// QNO_TQ_BAEKRYEOUNG_10::OnInstanceInvitaionAnswered::vf01 (0x8E3070; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_TQ_BAEKRYEOUNG_10)

// 0xC82734: the quest ID of QNO_TQ_BAEKRYEOUNG_10 (0 until a handler of the quest looks it up).
DWORD QNO_TQ_BAEKRYEOUNG_10::g_dwQuestID;

// QNO_TQ_BAEKRYEOUNG_10::OnLeaveWorld::vf01 (0x8E33C0; template Q024).
QUEST_ON_LEAVE_WORLD_STEP(QNO_TQ_BAEKRYEOUNG_10)
