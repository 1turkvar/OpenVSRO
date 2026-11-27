#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_TQ_STONEBOARD_4.h: the quest QNO_TQ_STONEBOARD_2, a CBasicQuest with a vftable of its own.
// Its own slots come with later chunks.

BASIC_QUEST_CLASS(CQNO_TQ_STONEBOARD_2)

// The global object (0xD519B8; dynamic initializer sub_8DB530, template Q001).
extern CQNO_TQ_STONEBOARD_2 g_QNO_TQ_STONEBOARD_2;

BASIC_QUEST_CLASS(CQNO_TQ_STONEBOARD_4)

// The global object (0xD51F30; dynamic initializer sub_8DE650, template Q001).
extern CQNO_TQ_STONEBOARD_4 g_QNO_TQ_STONEBOARD_4;

// The event handlers of the quest scripts of QNO_TQ_STONEBOARD_4 (RTTI namespace QNO_TQ_STONEBOARD_4).
namespace QNO_TQ_STONEBOARD_4
{
// QNO_TQ_STONEBOARD_4::OnDeadForGeneral1 (vftable 0xb384c4): slot 1 0x8DBCF0.
QUEST_EVENT_HANDLER(OnDeadForGeneral1)
// QNO_TQ_STONEBOARD_4::OnDeadForGeneral2 (vftable 0xb384d0): slot 1 0x8DBE50.
QUEST_EVENT_HANDLER(OnDeadForGeneral2)
// QNO_TQ_STONEBOARD_4::OnDeadForGeneral3 (vftable 0xb384dc): slot 1 0x8DBFB0.
QUEST_EVENT_HANDLER(OnDeadForGeneral3)
// QNO_TQ_STONEBOARD_4::OnAfterActivated (vftable 0xb384ac): slot 1 0x8DBBD0.
QUEST_EVENT_HANDLER(OnAfterActivated)
extern GOBJ_POSITION g_InstanceWorld; // 0xC676B8 the instance world of the quest (set by its SetupConfig).
// QNO_TQ_STONEBOARD_4::OnInstanceInvitaionAnswered (vftable 0xb384a0): slot 1 0x8DBAB0.
QUEST_EVENT_HANDLER(OnInstanceInvitaionAnswered)
}  // namespace QNO_TQ_STONEBOARD_4
