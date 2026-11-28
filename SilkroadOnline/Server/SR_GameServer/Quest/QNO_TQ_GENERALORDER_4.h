#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_TQ_GENERALORDER_4.h: the quest QNO_TQ_ORNAMENT_2, a CBasicQuest with a vftable of its own.
// Its own slots come with later chunks.

BASIC_QUEST_CLASS(CQNO_TQ_ORNAMENT_2)

// The global object (0xD503D8; dynamic initializer sub_8D5E70, template Q001).
extern CQNO_TQ_ORNAMENT_2 g_QNO_TQ_ORNAMENT_2;

BASIC_QUEST_CLASS(CQNO_TQ_GENERALORDER_1)

// The global object (0xD4F8E8; dynamic initializer sub_8D1E20, template Q001).
extern CQNO_TQ_GENERALORDER_1 g_QNO_TQ_GENERALORDER_1;

// The quest QNO_TQ_GENERALORDER_4 (C132): after QNO_TQ_GENERALORDER_3 (level 88, party level 90)
// at NPC_CH_GENARAL; a party instance quest (INS_QNO_TQ_GENERALORDER_4, 31 minutes) with one
// kill of MOB_QT_TQ_EASTGUARDIAN; the party leader opens it from the talk (page 20).
BASIC_QUEST_CLASS_BEGIN(CQNO_TQ_GENERALORDER_4)
    // 22 (vf22 0x8D52F0): the talk of NPC_CH_GENARAL.
    virtual int OnEvent01(IGObj* pNPC, int nEvent, int nKind, IGObj* pPlayer);  // 22
    // 23 (sub_8B5F90, folded; QNO_EU_EASTEU_21.cpp): QuestScript::StampDayThenEvent05.
    virtual int OnEvent05(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer);  // 23
    // 24 (vf24 0x8D5150): the kill missions.
    virtual int OnEvent04(IGObj* pPlayer, int nEvent, int nKind, IGObj* pMob); // 24
    // 43 (sub_8E3FB0, folded): QuestScript::KeepEvent26Value.
    virtual int OnEvent26(IGObj* pPlayer, int nEvent, int nKind, IGObj* pOther); // 43
    // 103 (vf103 0x8D5920): QuestScript::CreatePartyInstance.
    virtual BOOL CreateInstance(IGObj* pLeader);                            // 103
    // 104 (vf104 0x8D5BB0, group Q081): QuestScript::LeaderRaiseInstance.
    virtual int EnterInstance(IGObj* pPlayer);                              // 104
BASIC_QUEST_CLASS_END()

// The global object (0xD4FE60; dynamic initializer sub_8D4D80, template Q001).
extern CQNO_TQ_GENERALORDER_4 g_QNO_TQ_GENERALORDER_4;

// The event handlers of the quest scripts of QNO_TQ_GENERALORDER_4 (RTTI namespace QNO_TQ_GENERALORDER_4).
namespace QNO_TQ_GENERALORDER_4
{
// QNO_TQ_GENERALORDER_4::OnDeadForGeneral1 (vftable 0xb379d4): slot 1 0x8D23C0.
QUEST_EVENT_HANDLER(OnDeadForGeneral1)
// QNO_TQ_GENERALORDER_4::OnDeadForGeneral2 (vftable 0xb379e0): slot 1 0x8D2520.
QUEST_EVENT_HANDLER(OnDeadForGeneral2)
// QNO_TQ_GENERALORDER_4::OnDeadForGeneral3 (vftable 0xb379ec): slot 1 0x8D2680.
QUEST_EVENT_HANDLER(OnDeadForGeneral3)
// QNO_TQ_GENERALORDER_4::OnAfterActivated (vftable 0xb379bc): slot 1 0x8D22A0.
QUEST_EVENT_HANDLER(OnAfterActivated)
extern GOBJ_POSITION g_InstanceWorld; // 0xC676B0 the instance world of the quest (set by its SetupConfig).
// QNO_TQ_GENERALORDER_4::OnInstanceInvitaionAnswered (vftable 0xb379b0): slot 1 0x8D2180.
QUEST_EVENT_HANDLER(OnInstanceInvitaionAnswered)
// QNO_TQ_GENERALORDER_4::OnSetupQuest (new'd with 0x24 bytes by the setup, event 17; Provided by
// chunk 138: slot 1 0x8D4A90).
QUEST_EVENT_HANDLER(OnSetupQuest)
}  // namespace QNO_TQ_GENERALORDER_4
