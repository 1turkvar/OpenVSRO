#include "SR_GameServer/Quest/QNO_EU_EASTEU_21.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_EU_EASTEU_21.cpp: the quest objects of this .obj.

// sub_8B6130 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CA_HORSE_3", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CA_HORSE_3, g_QNO_CA_HORSE_3, "QNO_CA_HORSE_3")

// sub_8B4DD0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_EASTEU_21", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_EASTEU_21, g_QNO_EU_EASTEU_21, "QNO_EU_EASTEU_21")

// sub_8B20C0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_EASTEU_19", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_EASTEU_19, g_QNO_EU_EASTEU_19, "QNO_EU_EASTEU_19")

// QNO_EU_EASTEU_21::OnAfterActivated::vf01 (0x8B3160; template Q007).
QUEST_ON_AFTER_ACTIVATED(QNO_EU_EASTEU_21)

// 0xC676A4: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_EU_EASTEU_21::g_InstanceWorld = { 1, 1 };

// QNO_EU_EASTEU_21::OnInstanceInvitaionAnswered::vf01 (0x8B3040; template Q011).
QUEST_ON_INSTANCE_INVITATION_ANSWERED_PARTY(QNO_EU_EASTEU_21)

// 0xC82708: the quest ID of QNO_EU_EASTEU_21 (0 until a handler of the quest looks it up).
DWORD QNO_EU_EASTEU_21::g_dwQuestID;

// QNO_EU_EASTEU_21::OnLeaveWorld::vf01 (0x8B4400; template Q022).
QUEST_ON_LEAVE_WORLD_TIMER(QNO_EU_EASTEU_21)
