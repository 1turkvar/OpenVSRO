#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_EU_HWAN_2_1.h: the quest QNO_CH_HWAN_2_6, a CBasicQuest with a vftable of its own.
// Its own slots come with later chunks.

BASIC_QUEST_CLASS(CQNO_CH_HWAN_2_6)

// The global object (0xD5DE98; dynamic initializer sub_9057B0, template Q001).
extern CQNO_CH_HWAN_2_6 g_QNO_CH_HWAN_2_6;

BASIC_QUEST_CLASS_BEGIN(CQNO_CH_HWAN_2_5)
    virtual int OnEvent08(IGObj* pObj, int nEvent, int nKind, IGObj* pOther); // 29
BASIC_QUEST_CLASS_END()

// The global object (0xD5D920; dynamic initializer sub_904B80, template Q001).
extern CQNO_CH_HWAN_2_5 g_QNO_CH_HWAN_2_5;

BASIC_QUEST_CLASS(CQNO_EU_HWAN_2_1)

// The global object (0xD5E410; dynamic initializer sub_9076E0, template Q001).
extern CQNO_EU_HWAN_2_1 g_QNO_EU_HWAN_2_1;

BASIC_QUEST_CLASS(CQNO_CH_HWAN_2_4)

// The global object (0xD5D3A8; dynamic initializer sub_9033A0, template Q001).
extern CQNO_CH_HWAN_2_4 g_QNO_CH_HWAN_2_4;

// The event handlers of the quest scripts of QNO_CH_HWAN_2_5 (RTTI namespace QNO_CH_HWAN_2_5).
namespace QNO_CH_HWAN_2_5
{
extern GOBJ_POSITION g_InstanceWorld; // 0xC676E4 the instance world of the quest (set by its SetupConfig).
// QNO_CH_HWAN_2_5::OnInstanceInvitaionAnswered (vftable 0xb3c130): slot 1 0x903A40.
QUEST_EVENT_HANDLER(OnInstanceInvitaionAnswered)
extern DWORD g_dwQuestID; // 0xC82770 the quest ID of QNO_CH_HWAN_2_5 (0 until a handler of the quest looks it up).
// QNO_CH_HWAN_2_5::OnLeaveWorld (vftable 0xb3c154): slot 1 0x904340.
QUEST_EVENT_HANDLER(OnLeaveWorld)
}  // namespace QNO_CH_HWAN_2_5

// The event handlers of the quest scripts of QNO_EU_HWAN_2_1 (RTTI namespace QNO_EU_HWAN_2_1).
namespace QNO_EU_HWAN_2_1
{
extern GOBJ_POSITION g_InstanceWorld; // 0xC676E8 the instance world of the quest (set by its SetupConfig).
// QNO_EU_HWAN_2_1::OnInstanceInvitaionAnswered (vftable 0xb3c4d4): slot 1 0x905FC0.
QUEST_EVENT_HANDLER(OnInstanceInvitaionAnswered)
extern DWORD g_dwQuestID; // 0xC82774 the quest ID of QNO_EU_HWAN_2_1 (0 until a handler of the quest looks it up).
// QNO_EU_HWAN_2_1::OnLeaveWorld (vftable 0xb3c510): slot 1 0x906E60.
QUEST_EVENT_HANDLER(OnLeaveWorld)
}  // namespace QNO_EU_HWAN_2_1
