#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_EU_HWAN_1_1.h: the quest QNO_EU_HWAN_1_2, a CBasicQuest with a vftable of its own.
// Its own slots come with later chunks.

BASIC_QUEST_CLASS(CQNO_EU_HWAN_1_2)

// The global object (0xD59CF8; dynamic initializer sub_8FABE0, template Q001).
extern CQNO_EU_HWAN_1_2 g_QNO_EU_HWAN_1_2;

// The quest QNO_CH_HWAN_1_5 (C132): after QNO_CH_HWAN_1_4_1 (level and party level 95) at
// NPC_CH_SHAMAN; an instance quest (INS_QNO_CH_HWAN_1_5, 12 minutes): one kill of
// MOB_QT_CH_CHARGHOST_01 (kind 2) in body mode 1 and ITEM_QNO_CH_HWAN_1_5_01 brought back (kind
// 4).
BASIC_QUEST_CLASS_BEGIN(CQNO_CH_HWAN_1_5)
    // 22 (vf22 0x8F7A00, group Q028): QuestScript::HwanItemTalk.
    virtual int OnEvent01(IGObj* pNPC, int nEvent, int nKind, IGObj* pPlayer);  // 22
    // 24 (sub_8F7E70, folded; defined here by address): QuestScript::HwanKillMissions.
    virtual int OnEvent04(IGObj* pPlayer, int nEvent, int nKind, IGObj* pMob); // 24
    virtual int OnEvent08(IGObj* pObj, int nEvent, int nKind, IGObj* pOther); // 29
    // 32 (sub_9055D0, folded; QNO_EU_HWAN_2_1.cpp): QuestScript::CountDownInWorld (tick text).
    virtual int OnEvent14(IGObj* pPlayer, int nEvent, int nKind, IGObj* pOther); // 32
    // 43 (sub_8E3FB0, folded): QuestScript::KeepEvent26Value.
    virtual int OnEvent26(IGObj* pPlayer, int nEvent, int nKind, IGObj* pOther); // 43
    // 103 (vf103 0x8F8010, group Q029): QuestScript::CreateJobInstance without the job test.
    virtual BOOL CreateInstance(IGObj* pPlayer);                            // 103
    // 104 (sub_902360, folded): QuestScript::RaiseInstance.
    virtual int EnterInstance(IGObj* pPlayer);                              // 104
BASIC_QUEST_CLASS_END()

// The global object (0xD58C90; dynamic initializer sub_8F75D0, template Q001).
extern CQNO_CH_HWAN_1_5 g_QNO_CH_HWAN_1_5;

BASIC_QUEST_CLASS(CQNO_CH_HWAN_1_6)

// The global object (0xD59208; dynamic initializer sub_8F8310, template Q001).
extern CQNO_CH_HWAN_1_6 g_QNO_CH_HWAN_1_6;

BASIC_QUEST_CLASS(CQNO_EU_HWAN_1_1)

// The global object (0xD59780; dynamic initializer sub_8FA120, template Q001).
extern CQNO_EU_HWAN_1_1 g_QNO_EU_HWAN_1_1;

BASIC_QUEST_CLASS(CQNO_CH_HWAN_1_4_1)

// The global object (0xD58718; dynamic initializer sub_8F5370, template Q001).
extern CQNO_CH_HWAN_1_4_1 g_QNO_CH_HWAN_1_4_1;

// The event handlers of the quest scripts of QNO_CH_HWAN_1_5 (RTTI namespace QNO_CH_HWAN_1_5).
namespace QNO_CH_HWAN_1_5
{
extern GOBJ_POSITION g_InstanceWorld; // 0xC676D4 the instance world of the quest (set by its SetupConfig).
// QNO_CH_HWAN_1_5::OnInstanceInvitaionAnswered (vftable 0xb3a8b0): slot 1 0x8F6490.
QUEST_EVENT_HANDLER(OnInstanceInvitaionAnswered)
extern DWORD g_dwQuestID; // 0xC82758 the quest ID of QNO_CH_HWAN_1_5 (0 until a handler of the quest looks it up).
// QNO_CH_HWAN_1_5::OnLeaveWorld (vftable 0xb3a8d4): slot 1 0x8F6D90.
QUEST_EVENT_HANDLER(OnLeaveWorld)
// QNO_CH_HWAN_1_5::OnSetupQuest (new'd with 0x24 bytes by the setup, event 17; Provided by chunk
// 139: slot 1 0x8F72B0).
QUEST_EVENT_HANDLER(OnSetupQuest)
}  // namespace QNO_CH_HWAN_1_5

// The event handlers of the quest scripts of QNO_EU_HWAN_1_1 (RTTI namespace QNO_EU_HWAN_1_1).
namespace QNO_EU_HWAN_1_1
{
extern GOBJ_POSITION g_InstanceWorld; // 0xC676D8 the instance world of the quest (set by its SetupConfig).
// QNO_EU_HWAN_1_1::OnInstanceInvitaionAnswered (vftable 0xb3ac54): slot 1 0x8F8C10.
QUEST_EVENT_HANDLER(OnInstanceInvitaionAnswered)
extern DWORD g_dwQuestID; // 0xC8275C the quest ID of QNO_EU_HWAN_1_1 (0 until a handler of the quest looks it up).
// QNO_EU_HWAN_1_1::OnLeaveWorld (vftable 0xb3ac78): slot 1 0x8F9880.
QUEST_EVENT_HANDLER(OnLeaveWorld)
}  // namespace QNO_EU_HWAN_1_1
