#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_TQ_BAEKRYOUNG_10.h: the quest QNO_TQ_BAEKRYOUNG_11, a CBasicQuest with a vftable of its own.
// Its own slots come with later chunks.

BASIC_QUEST_CLASS(CQNO_TQ_BAEKRYOUNG_11)

// The global object (0xD54578; dynamic initializer sub_8E46A0, template Q001).
extern CQNO_TQ_BAEKRYOUNG_11 g_QNO_TQ_BAEKRYOUNG_11;

BASIC_QUEST_CLASS(CQNO_TQ_BAEKRYOUNG_9)

// The global object (0xD53A88; dynamic initializer sub_8E2C80, template Q001).
extern CQNO_TQ_BAEKRYOUNG_9 g_QNO_TQ_BAEKRYOUNG_9;

BASIC_QUEST_CLASS(CQNO_TQ_BAEKRYOUNG_10)

// The global object (0xD54000; dynamic initializer sub_8E3BE0, template Q001).
extern CQNO_TQ_BAEKRYOUNG_10 g_QNO_TQ_BAEKRYOUNG_10;

// The event handlers of the quest scripts of QNO_TQ_BAEKRYEOUNG_10 (RTTI namespace QNO_TQ_BAEKRYEOUNG_10).
namespace QNO_TQ_BAEKRYEOUNG_10
{
extern GOBJ_POSITION g_InstanceWorld; // 0xC676BC the instance world of the quest (set by its SetupConfig).
// QNO_TQ_BAEKRYEOUNG_10::OnInstanceInvitaionAnswered (vftable 0xb38f08): slot 1 0x8E3070.
QUEST_EVENT_HANDLER(OnInstanceInvitaionAnswered)
extern DWORD g_dwQuestID; // 0xC82734 the quest ID of QNO_TQ_BAEKRYEOUNG_10 (0 until a handler of the quest looks it up).
// QNO_TQ_BAEKRYEOUNG_10::OnLeaveWorld (vftable 0xb38f20): slot 1 0x8E33C0.
QUEST_EVENT_HANDLER(OnLeaveWorld)
}  // namespace QNO_TQ_BAEKRYEOUNG_10
