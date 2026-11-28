#include "SR_GameServer/Quest/QNO_TQ_STONEBOARD_4.h"

#include "SR_GameServer/Quest/QuestTemplates.h"
#include "SR_GameServer/Quest/QuestBase.h"         // COnEventZoneEntered

// QNO_TQ_STONEBOARD_4.cpp: the quest objects of this .obj.

// sub_8DB530 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_STONEBOARD_2", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_STONEBOARD_2, g_QNO_TQ_STONEBOARD_2, "QNO_TQ_STONEBOARD_2")

// sub_8DE650 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_STONEBOARD_4", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_STONEBOARD_4, g_QNO_TQ_STONEBOARD_4, "QNO_TQ_STONEBOARD_4")

// QNO_TQ_STONEBOARD_4::OnDeadForGeneral1::vf01 (0x8DBCF0; template Q006).
QUEST_ON_DEAD_FOR_GENERAL(QNO_TQ_STONEBOARD_4, OnDeadForGeneral1, "MOB_QT_TQ_TOMBGENERAL1", "SN_TALK_QNO_TQ_STONEBOARD_4_09")

// QNO_TQ_STONEBOARD_4::OnDeadForGeneral2::vf01 (0x8DBE50; template Q006).
QUEST_ON_DEAD_FOR_GENERAL(QNO_TQ_STONEBOARD_4, OnDeadForGeneral2, "MOB_QT_TQ_TOMBGENERAL2", "SN_TALK_QNO_TQ_STONEBOARD_4_12")

// QNO_TQ_STONEBOARD_4::OnDeadForGeneral3::vf01 (0x8DBFB0; template Q006).
QUEST_ON_DEAD_FOR_GENERAL(QNO_TQ_STONEBOARD_4, OnDeadForGeneral3, "MOB_QT_TQ_TOMBGENERAL3", "SN_TALK_QNO_TQ_STONEBOARD_4_15")

// QNO_TQ_STONEBOARD_4::OnAfterActivated::vf01 (0x8DBBD0; template Q007).
QUEST_ON_AFTER_ACTIVATED(QNO_TQ_STONEBOARD_4)

// 0xC676B8: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_TQ_STONEBOARD_4::g_InstanceWorld = { 1, 1 };

// QNO_TQ_STONEBOARD_4::OnInstanceInvitaionAnswered::vf01 (0x8DBAB0; template Q011).
QUEST_ON_INSTANCE_INVITATION_ANSWERED_PARTY(QNO_TQ_STONEBOARD_4)

// ReturnConst_3 (0x8DBAA0; C127): COnEventZoneEntered::Handle (QuestBase.h).
int COnEventZoneEntered::Handle(CGameEventArg* /*pArg*/)
{
    return 3;
}
