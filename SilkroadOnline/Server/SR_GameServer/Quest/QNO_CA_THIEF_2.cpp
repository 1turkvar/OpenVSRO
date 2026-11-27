#include "SR_GameServer/Quest/QNO_CA_THIEF_2.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_CA_THIEF_2.cpp: the quest objects of this .obj.

// sub_8C3960 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CA_GORIA_7", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CA_GORIA_7, g_QNO_CA_GORIA_7, "QNO_CA_GORIA_7")

// sub_8C0E90 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CA_GORIA_6", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CA_GORIA_6, g_QNO_CA_GORIA_6, "QNO_CA_GORIA_6")

// sub_8C4B70 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CA_THIEF_2", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CA_THIEF_2, g_QNO_CA_THIEF_2, "QNO_CA_THIEF_2")

// QNO_CA_GORIA_7::OnAfterActivated::vf01 (0x8C1DD0; template Q007).
QUEST_ON_AFTER_ACTIVATED(QNO_CA_GORIA_7)

// 0xC676AC: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_CA_GORIA_7::g_InstanceWorld = { 1, 1 };

// 0xC82724: the quest ID of QNO_CA_GORIA_7 (0 until a handler of the quest looks it up).
DWORD QNO_CA_GORIA_7::g_dwQuestID;

// QNO_CA_GORIA_7::OnLeaveWorld::vf01 (0x8C30A0; template Q022).
QUEST_ON_LEAVE_WORLD_TIMER(QNO_CA_GORIA_7)
