#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_EU_HWAN_2_5.h: the quest QNO_EU_HWAN_2_5, a CBasicQuest with a vftable of its own.
// Its own slots come with later chunks.

BASIC_QUEST_CLASS_BEGIN(CQNO_EU_HWAN_2_5)
    virtual int OnEvent08(IGObj* pObj, int nEvent, int nKind, IGObj* pOther); // 29
BASIC_QUEST_CLASS_END()

// The global object (0xD5F9F0; dynamic initializer sub_90A8B0, template Q001).
extern CQNO_EU_HWAN_2_5 g_QNO_EU_HWAN_2_5;

BASIC_QUEST_CLASS(CQNO_EU_HWAN_2_4)

// The global object (0xD5F478; dynamic initializer sub_9090D0, template Q001).
extern CQNO_EU_HWAN_2_4 g_QNO_EU_HWAN_2_4;

// The event handlers of the quest scripts of QNO_EU_HWAN_2_5 (RTTI namespace QNO_EU_HWAN_2_5).
namespace QNO_EU_HWAN_2_5
{
extern GOBJ_POSITION g_InstanceWorld; // 0xC676EC the instance world of the quest (set by its SetupConfig).
// QNO_EU_HWAN_2_5::OnInstanceInvitaionAnswered (vftable 0xb3cbc8): slot 1 0x909770.
QUEST_EVENT_HANDLER(OnInstanceInvitaionAnswered)
extern DWORD g_dwQuestID; // 0xC82778 the quest ID of QNO_EU_HWAN_2_5 (0 until a handler of the quest looks it up).
// QNO_EU_HWAN_2_5::OnLeaveWorld (vftable 0xb3cbec): slot 1 0x90A070.
QUEST_EVENT_HANDLER(OnLeaveWorld)
}  // namespace QNO_EU_HWAN_2_5
