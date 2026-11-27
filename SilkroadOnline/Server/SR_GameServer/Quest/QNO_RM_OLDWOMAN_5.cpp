#include "SR_GameServer/Quest/QNO_RM_OLDWOMAN_5.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_RM_OLDWOMAN_5.cpp: the quest objects of this .obj.

// sub_8A3030 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_RM_OLDWOMAN_6", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_RM_OLDWOMAN_6, g_QNO_RM_OLDWOMAN_6, "QNO_RM_OLDWOMAN_6")

// sub_8A0060 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_RM_OLDWOMAN_5", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_RM_OLDWOMAN_5, g_QNO_RM_OLDWOMAN_5, "QNO_RM_OLDWOMAN_5")

// QNO_RM_OLDWOMAN_6::OnAfterActivated::vf01 (0x8A1170; template Q007).
QUEST_ON_AFTER_ACTIVATED(QNO_RM_OLDWOMAN_6)

// 0xC676A0: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_RM_OLDWOMAN_6::g_InstanceWorld = { 1, 1 };

// QNO_RM_OLDWOMAN_6::OnInstanceInvitaionAnswered::vf01 (0x8A1050; template Q011).
QUEST_ON_INSTANCE_INVITATION_ANSWERED_PARTY(QNO_RM_OLDWOMAN_6)

// 0xC826FC: the quest ID of QNO_RM_OLDWOMAN_6 (0 until a handler of the quest looks it up).
DWORD QNO_RM_OLDWOMAN_6::g_dwQuestID;

// QNO_RM_OLDWOMAN_6::OnLeaveWorld::vf01 (0x8A2660; template Q022).
QUEST_ON_LEAVE_WORLD_TIMER(QNO_RM_OLDWOMAN_6)
