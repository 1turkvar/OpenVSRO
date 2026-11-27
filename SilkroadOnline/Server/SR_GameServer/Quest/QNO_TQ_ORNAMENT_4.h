#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_TQ_ORNAMENT_4.h: the quest QNO_TQ_ORNAMENT_3, a CBasicQuest with a vftable of its own.
// Its own slots come with later chunks.

BASIC_QUEST_CLASS_BEGIN(CQNO_TQ_ORNAMENT_3)
    virtual int OnEvent08(IGObj* pObj, int nEvent, int nKind, IGObj* pOther); // 29
BASIC_QUEST_CLASS_END()

// The global object (0xD50950; dynamic initializer sub_8D6240, template Q001).
extern CQNO_TQ_ORNAMENT_3 g_QNO_TQ_ORNAMENT_3;

BASIC_QUEST_CLASS(CQNO_TQ_ORNAMENT_4)

// The global object (0xD50EC8; dynamic initializer sub_8D9C70, template Q001).
extern CQNO_TQ_ORNAMENT_4 g_QNO_TQ_ORNAMENT_4;

// The event handlers of the quest scripts of QNO_TQ_ORNAMENT_4 (RTTI namespace QNO_TQ_ORNAMENT_4).
namespace QNO_TQ_ORNAMENT_4
{
// QNO_TQ_ORNAMENT_4::OnDeadForGeneral1 (vftable 0xb37f4c): slot 1 0x8D7310.
QUEST_EVENT_HANDLER(OnDeadForGeneral1)
// QNO_TQ_ORNAMENT_4::OnDeadForGeneral2 (vftable 0xb37f58): slot 1 0x8D7470.
QUEST_EVENT_HANDLER(OnDeadForGeneral2)
// QNO_TQ_ORNAMENT_4::OnDeadForGeneral3 (vftable 0xb37f64): slot 1 0x8D75D0.
QUEST_EVENT_HANDLER(OnDeadForGeneral3)
// QNO_TQ_ORNAMENT_4::OnAfterActivated (vftable 0xb37f34): slot 1 0x8D7150.
QUEST_EVENT_HANDLER(OnAfterActivated)
extern GOBJ_POSITION g_InstanceWorld; // 0xC676B4 the instance world of the quest (set by its SetupConfig).
// QNO_TQ_ORNAMENT_4::OnInstanceInvitaionAnswered (vftable 0xb37f28): slot 1 0x8D7030.
QUEST_EVENT_HANDLER(OnInstanceInvitaionAnswered)
}  // namespace QNO_TQ_ORNAMENT_4
