#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_CH_HWAN_2_1.h: the quest QNO_EU_HWAN_1_6, a CBasicQuest with a vftable of its own.
// Its own slots come with later chunks.

BASIC_QUEST_CLASS(CQNO_EU_HWAN_1_6)

// The global object (0xD5BDC8; dynamic initializer sub_8FF9F0, template Q001).
extern CQNO_EU_HWAN_1_6 g_QNO_EU_HWAN_1_6;

BASIC_QUEST_CLASS_BEGIN(CQNO_EU_HWAN_1_5)
    virtual int OnEvent08(IGObj* pObj, int nEvent, int nKind, IGObj* pOther); // 29
BASIC_QUEST_CLASS_END()

// The global object (0xD5B850; dynamic initializer sub_8FEE50, template Q001).
extern CQNO_EU_HWAN_1_5 g_QNO_EU_HWAN_1_5;

BASIC_QUEST_CLASS(CQNO_CH_HWAN_2_1)

// The global object (0xD5C340; dynamic initializer sub_901940, template Q001).
extern CQNO_CH_HWAN_2_1 g_QNO_CH_HWAN_2_1;

BASIC_QUEST_CLASS(CQNO_EU_HWAN_1_4_1)

// The global object (0xD5B2D8; dynamic initializer sub_8FCBF0, template Q001).
extern CQNO_EU_HWAN_1_4_1 g_QNO_EU_HWAN_1_4_1;

// The event handlers of the quest scripts of QNO_EU_HWAN_1_5 (RTTI namespace QNO_EU_HWAN_1_5).
namespace QNO_EU_HWAN_1_5
{
extern GOBJ_POSITION g_InstanceWorld; // 0xC676DC the instance world of the quest (set by its SetupConfig).
// QNO_EU_HWAN_1_5::OnInstanceInvitaionAnswered (vftable 0xb3b698): slot 1 0x8FDD10.
QUEST_EVENT_HANDLER(OnInstanceInvitaionAnswered)
extern DWORD g_dwQuestID; // 0xC82768 the quest ID of QNO_EU_HWAN_1_5 (0 until a handler of the quest looks it up).
// QNO_EU_HWAN_1_5::OnLeaveWorld (vftable 0xb3b6bc): slot 1 0x8FE610.
QUEST_EVENT_HANDLER(OnLeaveWorld)
}  // namespace QNO_EU_HWAN_1_5

// The event handlers of the quest scripts of QNO_CH_HWAN_2_1 (RTTI namespace QNO_CH_HWAN_2_1).
namespace QNO_CH_HWAN_2_1
{
extern GOBJ_POSITION g_InstanceWorld; // 0xC676E0 the instance world of the quest (set by its SetupConfig).
// QNO_CH_HWAN_2_1::OnInstanceInvitaionAnswered (vftable 0xb3ba3c): slot 1 0x900200.
QUEST_EVENT_HANDLER(OnInstanceInvitaionAnswered)
extern DWORD g_dwQuestID; // 0xC8276C the quest ID of QNO_CH_HWAN_2_1 (0 until a handler of the quest looks it up).
// QNO_CH_HWAN_2_1::OnLeaveWorld (vftable 0xb3ba78): slot 1 0x9010A0.
QUEST_EVENT_HANDLER(OnLeaveWorld)
}  // namespace QNO_CH_HWAN_2_1
