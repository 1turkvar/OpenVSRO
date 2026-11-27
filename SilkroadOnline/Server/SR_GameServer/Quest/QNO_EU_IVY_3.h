#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_EU_IVY_3.h: the quest QNO_EU_IVY_2, a CBasicQuest with a vftable of its own.
// Its own slots come with later chunks.

BASIC_QUEST_CLASS(CQNO_EU_IVY_2)

// The global object (0xD44F60; dynamic initializer sub_8BABE0, template Q001).
extern CQNO_EU_IVY_2 g_QNO_EU_IVY_2;

BASIC_QUEST_CLASS(CQNO_EU_IVY_3)

// The global object (0xD454D8; dynamic initializer sub_8BDB30, template Q001).
extern CQNO_EU_IVY_3 g_QNO_EU_IVY_3;

// The event handlers of the quest scripts of QNO_EU_IVY_3 (RTTI namespace QNO_EU_IVY_3).
namespace QNO_EU_IVY_3
{
// QNO_EU_IVY_3::OnAfterActivated (vftable 0xb34624): slot 1 0x8BBA20.
QUEST_EVENT_HANDLER(OnAfterActivated)
extern GOBJ_POSITION g_InstanceWorld; // 0xC676A8 the instance world of the quest (set by its SetupConfig).
// QNO_EU_IVY_3::OnInstanceInvitaionAnswered (vftable 0xb34618): slot 1 0x8BB900.
QUEST_EVENT_HANDLER(OnInstanceInvitaionAnswered)
extern DWORD g_dwQuestID; // 0xC8271C the quest ID of QNO_EU_IVY_3 (0 until a handler of the quest looks it up).
// QNO_EU_IVY_3::OnLeaveWorld (vftable 0xb3466c): slot 1 0x8BD160.
QUEST_EVENT_HANDLER_1(OnLeaveWorld, CEVENTHandler*, m_pTimer)            // +24 the timer handler
}  // namespace QNO_EU_IVY_3
