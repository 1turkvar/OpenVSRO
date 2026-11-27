#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_TQ_GENERALORDER_4.h: the quest QNO_TQ_ORNAMENT_2, a CBasicQuest with a vftable of its own.
// Its own slots come with later chunks.

BASIC_QUEST_CLASS(CQNO_TQ_ORNAMENT_2)

// The global object (0xD503D8; dynamic initializer sub_8D5E70, template Q001).
extern CQNO_TQ_ORNAMENT_2 g_QNO_TQ_ORNAMENT_2;

BASIC_QUEST_CLASS(CQNO_TQ_GENERALORDER_1)

// The global object (0xD4F8E8; dynamic initializer sub_8D1E20, template Q001).
extern CQNO_TQ_GENERALORDER_1 g_QNO_TQ_GENERALORDER_1;

BASIC_QUEST_CLASS(CQNO_TQ_GENERALORDER_4)

// The global object (0xD4FE60; dynamic initializer sub_8D4D80, template Q001).
extern CQNO_TQ_GENERALORDER_4 g_QNO_TQ_GENERALORDER_4;

// The event handlers of the quest scripts of QNO_TQ_GENERALORDER_4 (RTTI namespace QNO_TQ_GENERALORDER_4).
namespace QNO_TQ_GENERALORDER_4
{
// QNO_TQ_GENERALORDER_4::OnDeadForGeneral1 (vftable 0xb379d4): slot 1 0x8D23C0.
QUEST_EVENT_HANDLER(OnDeadForGeneral1)
// QNO_TQ_GENERALORDER_4::OnDeadForGeneral2 (vftable 0xb379e0): slot 1 0x8D2520.
QUEST_EVENT_HANDLER(OnDeadForGeneral2)
// QNO_TQ_GENERALORDER_4::OnDeadForGeneral3 (vftable 0xb379ec): slot 1 0x8D2680.
QUEST_EVENT_HANDLER(OnDeadForGeneral3)
// QNO_TQ_GENERALORDER_4::OnAfterActivated (vftable 0xb379bc): slot 1 0x8D22A0.
QUEST_EVENT_HANDLER(OnAfterActivated)
extern GOBJ_POSITION g_InstanceWorld; // 0xC676B0 the instance world of the quest (set by its SetupConfig).
// QNO_TQ_GENERALORDER_4::OnInstanceInvitaionAnswered (vftable 0xb379b0): slot 1 0x8D2180.
QUEST_EVENT_HANDLER(OnInstanceInvitaionAnswered)
}  // namespace QNO_TQ_GENERALORDER_4
