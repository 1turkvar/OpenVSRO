#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_CA_THIEF_2.h: the quest QNO_CA_GORIA_7, a CBasicQuest with a vftable of its own.
// Its own slots come with later chunks.

BASIC_QUEST_CLASS(CQNO_CA_GORIA_7)

// The global object (0xD475A8; dynamic initializer sub_8C3960, template Q001).
extern CQNO_CA_GORIA_7 g_QNO_CA_GORIA_7;

BASIC_QUEST_CLASS(CQNO_CA_GORIA_6)

// The global object (0xD47030; dynamic initializer sub_8C0E90, template Q001).
extern CQNO_CA_GORIA_6 g_QNO_CA_GORIA_6;

BASIC_QUEST_CLASS(CQNO_CA_THIEF_2)

// The global object (0xD47B20; dynamic initializer sub_8C4B70, template Q001).
extern CQNO_CA_THIEF_2 g_QNO_CA_THIEF_2;

// The event handlers of the quest scripts of QNO_CA_GORIA_7 (RTTI namespace QNO_CA_GORIA_7).
namespace QNO_CA_GORIA_7
{
// QNO_CA_GORIA_7::OnAfterActivated (vftable 0xb35074): slot 1 0x8C1DD0.
QUEST_EVENT_HANDLER(OnAfterActivated)
extern GOBJ_POSITION g_InstanceWorld; // 0xC676AC the instance world of the quest (set by its SetupConfig).
extern DWORD g_dwQuestID; // 0xC82724 the quest ID of QNO_CA_GORIA_7 (0 until a handler of the quest looks it up).
// QNO_CA_GORIA_7::OnLeaveWorld (vftable 0xb350a4): slot 1 0x8C30A0.
QUEST_EVENT_HANDLER_1(OnLeaveWorld, CEVENTHandler*, m_pTimer)            // +24 the timer handler
}  // namespace QNO_CA_GORIA_7
