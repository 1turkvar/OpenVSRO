#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_TQ_BAEKRYOUNG_16.h: the quest QNO_CH_HWAN_1_2, a CBasicQuest with a vftable of its own.
// Its own slots come with later chunks.

BASIC_QUEST_CLASS(CQNO_CH_HWAN_1_2)

// The global object (0xD57138; dynamic initializer sub_8F2E10, template Q001).
extern CQNO_CH_HWAN_1_2 g_QNO_CH_HWAN_1_2;

BASIC_QUEST_CLASS(CQNO_TQ_BAEKRYOUNG_12)

// The global object (0xD54AF0; dynamic initializer sub_8E4A80, template Q001).
extern CQNO_TQ_BAEKRYOUNG_12 g_QNO_TQ_BAEKRYOUNG_12;

BASIC_QUEST_CLASS(CQNO_TQ_BAEKRYOUNG_13)

// The global object (0xD55068; dynamic initializer sub_8E60A0, template Q001).
extern CQNO_TQ_BAEKRYOUNG_13 g_QNO_TQ_BAEKRYOUNG_13;

BASIC_QUEST_CLASS(CQNO_TQ_BAEKRYOUNG_14)

// The global object (0xD555E0; dynamic initializer sub_8E8440, template Q001).
extern CQNO_TQ_BAEKRYOUNG_14 g_QNO_TQ_BAEKRYOUNG_14;

BASIC_QUEST_CLASS(CQNO_TQ_BAEKRYOUNG_15)

// The global object (0xD55B58; dynamic initializer sub_8E9B40, template Q001).
extern CQNO_TQ_BAEKRYOUNG_15 g_QNO_TQ_BAEKRYOUNG_15;

BASIC_QUEST_CLASS(CQNO_TQ_BAEKRYOUNG_16)

// The global object (0xD560D0; dynamic initializer sub_8EB940, template Q001).
extern CQNO_TQ_BAEKRYOUNG_16 g_QNO_TQ_BAEKRYOUNG_16;

BASIC_QUEST_CLASS(CQNO_TQ_BAEKRYOUNG_17)

// The global object (0xD56648; dynamic initializer sub_8EF710, template Q001).
extern CQNO_TQ_BAEKRYOUNG_17 g_QNO_TQ_BAEKRYOUNG_17;

BASIC_QUEST_CLASS(CQNO_CH_HWAN_1_1)

// The global object (0xD56BC0; dynamic initializer sub_8F2470, template Q001).
extern CQNO_CH_HWAN_1_1 g_QNO_CH_HWAN_1_1;

// The event handlers of the quest scripts of QNO_TQ_BAEKRYEOUNG_13 (RTTI namespace QNO_TQ_BAEKRYEOUNG_13).
namespace QNO_TQ_BAEKRYEOUNG_13
{
extern GOBJ_POSITION g_InstanceWorld; // 0xC676C0 the instance world of the quest (set by its SetupConfig).
// QNO_TQ_BAEKRYEOUNG_13::OnInstanceInvitaionAnswered (vftable 0xb39438): slot 1 0x8E5140.
QUEST_EVENT_HANDLER(OnInstanceInvitaionAnswered)
extern DWORD g_dwQuestID; // 0xC82738 the quest ID of QNO_TQ_BAEKRYEOUNG_13 (0 until a handler of the quest looks it up).
// QNO_TQ_BAEKRYEOUNG_13::OnLeaveWorld (vftable 0xb39474): slot 1 0x8E5770.
QUEST_EVENT_HANDLER(OnLeaveWorld)
}  // namespace QNO_TQ_BAEKRYEOUNG_13

// The event handlers of the quest scripts of QNO_TQ_BAEKRYEOUNG_14 (RTTI namespace QNO_TQ_BAEKRYEOUNG_14).
namespace QNO_TQ_BAEKRYEOUNG_14
{
extern GOBJ_POSITION g_InstanceWorld; // 0xC676C4 the instance world of the quest (set by its SetupConfig).
// QNO_TQ_BAEKRYEOUNG_14::OnInstanceInvitaionAnswered (vftable 0xb39658): slot 1 0x8E6DA0.
QUEST_EVENT_HANDLER(OnInstanceInvitaionAnswered)
}  // namespace QNO_TQ_BAEKRYEOUNG_14

// The event handlers of the quest scripts of QNO_TQ_BAEKRYOUNG_15 (RTTI namespace QNO_TQ_BAEKRYOUNG_15).
namespace QNO_TQ_BAEKRYOUNG_15
{
extern GOBJ_POSITION g_InstanceWorld; // 0xC676C8 the instance world of the quest (set by its SetupConfig).
// QNO_TQ_BAEKRYOUNG_15::OnInstanceInvitaionAnswered (vftable 0xb39848): slot 1 0x8E8E40.
QUEST_EVENT_HANDLER(OnInstanceInvitaionAnswered)
extern DWORD g_dwQuestID; // 0xC82740 the quest ID of QNO_TQ_BAEKRYOUNG_15 (0 until a handler of the quest looks it up).
// QNO_TQ_BAEKRYOUNG_15::OnLeaveWorld (vftable 0xb3986c): slot 1 0x8E9210.
QUEST_EVENT_HANDLER(OnLeaveWorld)
}  // namespace QNO_TQ_BAEKRYOUNG_15

// The event handlers of the quest scripts of QNO_TQ_BAEKRYEOUNG_16 (RTTI namespace QNO_TQ_BAEKRYEOUNG_16).
namespace QNO_TQ_BAEKRYEOUNG_16
{
extern GOBJ_POSITION g_InstanceWorld; // 0xC676CC the instance world of the quest (set by its SetupConfig).
// QNO_TQ_BAEKRYEOUNG_16::OnInstanceInvitaionAnswered (vftable 0xb39a48): slot 1 0x8EA5B0.
QUEST_EVENT_HANDLER(OnInstanceInvitaionAnswered)
extern DWORD g_dwQuestID; // 0xC82744 the quest ID of QNO_TQ_BAEKRYEOUNG_16 (0 until a handler of the quest looks it up).
// QNO_TQ_BAEKRYEOUNG_16::OnLeaveWorld (vftable 0xb39a60): slot 1 0x8EB0B0.
QUEST_EVENT_HANDLER(OnLeaveWorld)
}  // namespace QNO_TQ_BAEKRYEOUNG_16

// The event handlers of the quest scripts of QNO_CH_HWAN_1_1 (RTTI namespace QNO_CH_HWAN_1_1).
namespace QNO_CH_HWAN_1_1
{
extern GOBJ_POSITION g_InstanceWorld; // 0xC676D0 the instance world of the quest (set by its SetupConfig).
// QNO_CH_HWAN_1_1::OnInstanceInvitaionAnswered (vftable 0xb39e6c): slot 1 0x8F0F60.
QUEST_EVENT_HANDLER(OnInstanceInvitaionAnswered)
extern DWORD g_dwQuestID; // 0xC8274C the quest ID of QNO_CH_HWAN_1_1 (0 until a handler of the quest looks it up).
// QNO_CH_HWAN_1_1::OnLeaveWorld (vftable 0xb39e90): slot 1 0x8F1BD0.
QUEST_EVENT_HANDLER(OnLeaveWorld)
}  // namespace QNO_CH_HWAN_1_1

// The event handlers of the quest scripts of QNO_TQ_BAEKRYOUNG_17 (RTTI namespace QNO_TQ_BAEKRYOUNG_17).
namespace QNO_TQ_BAEKRYOUNG_17
{
// QNO_TQ_BAEKRYOUNG_17::OnAfterActivated (vftable 0xb39c44): slot 1 0x8EC8D0.
QUEST_EVENT_HANDLER(OnAfterActivated)
}  // namespace QNO_TQ_BAEKRYOUNG_17
