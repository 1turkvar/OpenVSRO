#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_EU_EASTEU_21.h: the quest QNO_CA_HORSE_3, a CBasicQuest with a vftable of its own.
// Its own slots come with later chunks.

BASIC_QUEST_CLASS(CQNO_CA_HORSE_3)

// The global object (0xD42E90; dynamic initializer sub_8B6130, template Q001).
extern CQNO_CA_HORSE_3 g_QNO_CA_HORSE_3;

BASIC_QUEST_CLASS(CQNO_EU_EASTEU_21)

// The global object (0xD42918; dynamic initializer sub_8B4DD0, template Q001).
extern CQNO_EU_EASTEU_21 g_QNO_EU_EASTEU_21;

BASIC_QUEST_CLASS(CQNO_EU_EASTEU_19)

// The global object (0xD423A0; dynamic initializer sub_8B20C0, template Q001).
extern CQNO_EU_EASTEU_19 g_QNO_EU_EASTEU_19;

// The event handlers of the quest scripts of QNO_EU_EASTEU_21 (RTTI namespace QNO_EU_EASTEU_21).
namespace QNO_EU_EASTEU_21
{
// QNO_EU_EASTEU_21::OnAfterActivated (vftable 0xb3384c): slot 1 0x8B3160.
QUEST_EVENT_HANDLER(OnAfterActivated)
extern GOBJ_POSITION g_InstanceWorld; // 0xC676A4 the instance world of the quest (set by its SetupConfig).
// QNO_EU_EASTEU_21::OnInstanceInvitaionAnswered (vftable 0xb33840): slot 1 0x8B3040.
QUEST_EVENT_HANDLER(OnInstanceInvitaionAnswered)
extern DWORD g_dwQuestID; // 0xC82708 the quest ID of QNO_EU_EASTEU_21 (0 until a handler of the quest looks it up).
// QNO_EU_EASTEU_21::OnLeaveWorld (vftable 0xb3387c): slot 1 0x8B4400.
QUEST_EVENT_HANDLER_1(OnLeaveWorld, CEVENTHandler*, m_pTimer)            // +24 the timer handler
}  // namespace QNO_EU_EASTEU_21
