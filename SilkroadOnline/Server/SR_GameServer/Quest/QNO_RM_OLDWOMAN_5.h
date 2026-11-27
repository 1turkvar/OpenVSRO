#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_RM_OLDWOMAN_5.h: the quest QNO_RM_OLDWOMAN_6, a CBasicQuest with a vftable of its own.
// Its own slots come with later chunks.

BASIC_QUEST_CLASS(CQNO_RM_OLDWOMAN_6)

// The global object (0xD38508; dynamic initializer sub_8A3030, template Q001).
extern CQNO_RM_OLDWOMAN_6 g_QNO_RM_OLDWOMAN_6;

BASIC_QUEST_CLASS(CQNO_RM_OLDWOMAN_5)

// The global object (0xD37F90; dynamic initializer sub_8A0060, template Q001).
extern CQNO_RM_OLDWOMAN_5 g_QNO_RM_OLDWOMAN_5;

// The event handlers of the quest scripts of QNO_RM_OLDWOMAN_6 (RTTI namespace QNO_RM_OLDWOMAN_6).
namespace QNO_RM_OLDWOMAN_6
{
// QNO_RM_OLDWOMAN_6::OnAfterActivated (vftable 0xb306e8): slot 1 0x8A1170.
QUEST_EVENT_HANDLER(OnAfterActivated)
extern GOBJ_POSITION g_InstanceWorld; // 0xC676A0 the instance world of the quest (set by its SetupConfig).
// QNO_RM_OLDWOMAN_6::OnInstanceInvitaionAnswered (vftable 0xb306dc): slot 1 0x8A1050.
QUEST_EVENT_HANDLER(OnInstanceInvitaionAnswered)
extern DWORD g_dwQuestID; // 0xC826FC the quest ID of QNO_RM_OLDWOMAN_6 (0 until a handler of the quest looks it up).
// QNO_RM_OLDWOMAN_6::OnLeaveWorld (vftable 0xb30718): slot 1 0x8A2660.
QUEST_EVENT_HANDLER_1(OnLeaveWorld, CEVENTHandler*, m_pTimer)            // +24 the timer handler
}  // namespace QNO_RM_OLDWOMAN_6
