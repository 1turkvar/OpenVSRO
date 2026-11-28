#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

class IGObj;

// QNO_TQ_STONEBOARD_4.h: the quest QNO_TQ_STONEBOARD_2, a CBasicQuest with a vftable of its own.
// Its own slots come with later chunks.

BASIC_QUEST_CLASS(CQNO_TQ_STONEBOARD_2)

// The global object (0xD519B8; dynamic initializer sub_8DB530, template Q001).
extern CQNO_TQ_STONEBOARD_2 g_QNO_TQ_STONEBOARD_2;

// CQNO_TQ_STONEBOARD_4 (C127): the instance quest after QNO_TQ_STONEBOARD_3 (level 80, party
// level 90) at NPC_CH_SHAMAN: the party leader near one of the two tomb places (region 0x8007,
// -3 / 11 / 674 or 2 / 11 / 1090) uses ITEM_QNO_TQ_STONEBOARD_4_03 (holding _01 too) to open the
// world INS_QNO_TQ_STONEBOARD_4 (32 minutes) for the party; one kill of MOB_QT_TQ_TOMBGENERAL4
// turns _01 / _03 into _02 (taken by the pay). The accept gives _01 and _03 (two free slots).
// The OnSetupQuest handler (17) is registered by the setup.
BASIC_QUEST_CLASS_BEGIN(CQNO_TQ_STONEBOARD_4)
    // 1 (vf01 0x8DF690; player, item): the use of _03: in range of a tomb place and in a shared
    // party the leader opens the instance (slot 103); _24 for a member, _23 without a shared
    // party, _25 out of range. Always 0.
    virtual int CheckRaise(DWORD dwPlayer, DWORD dwItem);                   // 1
    // 22 (vf22 0x8DEC80): the talk of NPC_CH_SHAMAN.
    virtual int OnEvent01(IGObj* pNPC, int nEvent, int nKind, IGObj* pPlayer);  // 22
    // 23 (vf23 0x8DF9A0): event 5: the quest restarted (the accept page 30, the game day), then
    // the quest block reset for the mission kinds 1 / 4 / 8 or m_byResetBlock.
    virtual int OnEvent05(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer);  // 23
    // 24 (vf24 0x8DEA40, group Q083): the kill missions; a counted kill swaps _01 / _03 for _02.
    virtual int OnEvent04(IGObj* pPlayer, int nEvent, int nKind, IGObj* pMob); // 24
    // 29 (vf29 0x8DFAE0, group Q084): event 8: the quest data reset, dropped, the items removed.
    virtual int OnEvent08(IGObj* pPlayer, int nEvent, int nKind, IGObj* pOther); // 29
    // 103 (vf103 0x8DF3A0): the party instance (QuestScript::CreatePartyInstance, 32 minutes).
    virtual BOOL CreateInstance(IGObj* pLeader);                            // 103
BASIC_QUEST_CLASS_END()

// The global object (0xD51F30; dynamic initializer sub_8DE650, template Q001).
extern CQNO_TQ_STONEBOARD_4 g_QNO_TQ_STONEBOARD_4;

// The event handlers of the quest scripts of QNO_TQ_STONEBOARD_4 (RTTI namespace QNO_TQ_STONEBOARD_4).
namespace QNO_TQ_STONEBOARD_4
{
// QNO_TQ_STONEBOARD_4::OnSetupQuest (vftable 0xb38518): slot 1 0x8DE360 (Provided by chunk 138);
// new'd (0x24 bytes) by CQNO_TQ_STONEBOARD_4::SetupConfig (C127), event 17.
QUEST_EVENT_HANDLER(OnSetupQuest)
// QNO_TQ_STONEBOARD_4::OnDeadForGeneral1 (vftable 0xb384c4): slot 1 0x8DBCF0.
QUEST_EVENT_HANDLER(OnDeadForGeneral1)
// QNO_TQ_STONEBOARD_4::OnDeadForGeneral2 (vftable 0xb384d0): slot 1 0x8DBE50.
QUEST_EVENT_HANDLER(OnDeadForGeneral2)
// QNO_TQ_STONEBOARD_4::OnDeadForGeneral3 (vftable 0xb384dc): slot 1 0x8DBFB0.
QUEST_EVENT_HANDLER(OnDeadForGeneral3)
// QNO_TQ_STONEBOARD_4::OnAfterActivated (vftable 0xb384ac): slot 1 0x8DBBD0.
QUEST_EVENT_HANDLER(OnAfterActivated)
extern GOBJ_POSITION g_InstanceWorld; // 0xC676B8 the instance world of the quest (set by its SetupConfig).
// QNO_TQ_STONEBOARD_4::OnInstanceInvitaionAnswered (vftable 0xb384a0): slot 1 0x8DBAB0.
QUEST_EVENT_HANDLER(OnInstanceInvitaionAnswered)
}  // namespace QNO_TQ_STONEBOARD_4
