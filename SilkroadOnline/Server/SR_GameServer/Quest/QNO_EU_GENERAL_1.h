#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

namespace Quest { class CGameServer; }

// QNO_EU_GENERAL_1.h: the quest QNO_EU_GENERAL_2, a CBasicQuest with a vftable of its own.

BASIC_QUEST_CLASS(CQNO_EU_GENERAL_2)

// The global object (0xD44470; dynamic initializer sub_8B88F0, template Q001).
extern CQNO_EU_GENERAL_2 g_QNO_EU_GENERAL_2;

// The quest QNO_EU_GENERAL_1 (C132): CQNO_EU_EASTEU_14_1's timed item quest at NPC_EU_GENERAL
// (level 13, party level 23): five ITEM_QNO_EU_GENERAL_1_01 (catch mission, kind 8) fetched,
// MOB_AM_ROGUE drops ITEM_QNO_EU_GENERAL_1_02 (20 seconds to bring it). The pay removes _01 and
// _02.
BASIC_QUEST_CLASS_BEGIN(CQNO_EU_GENERAL_1)
    // 22 (vf22 0x8B7E30): the talk of NPC_EU_GENERAL (CQNO_EU_EASTEU_14_1's shape).
    virtual int OnEvent01(IGObj* pNPC, int nEvent, int nKind, IGObj* pPlayer);  // 22
    // 23 (sub_8AEC40, folded; QNO_EU_EASTEU_12.cpp): the game day saved, then
    // CBasicQuest::OnEvent05.
    virtual int OnEvent05(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer);  // 23
    // 32 (vf32 0x8B7C40, group Q079): QuestScript::TimedItemTick.
    virtual int OnEvent14(IGObj* pPlayer, int nEvent, int nKind, IGObj* pOther); // 32
    // 39 (vf39 0x8B7D50): QuestScript::HandInTimedItem (_13).
    virtual int OnEvent25(IGObj* pPlayer, int nEvent, int nKind, IGObj* pOther); // 39
    // 41 (vf41 0x8B8520): QuestScript::TryTimedItemDrop without the running test.
    virtual int OnEvent29(IGObj* pPlayer, int nEvent, int nKind, IGObj* pOther); // 41
    // 42 (sub_8BA940, folded; QNO_EU_IVY_1.cpp): QuestScript::ResendCatchTime.
    virtual int OnEvent30(IGObj* pPlayer, int nEvent, int nKind, IGObj* pOther); // 42
BASIC_QUEST_CLASS_END()

// The global object (0xD43EF8; dynamic initializer sub_8B7920, template Q001).
extern CQNO_EU_GENERAL_1 g_QNO_EU_GENERAL_1;

// The event handlers of the quest scripts of QNO_EU_GENERAL_1 (RTTI namespace QNO_EU_GENERAL_1;
// Provided by chunk 137: slots 1 0x8B7690 OnSetupQuest, 0x8B7870 OnAbortQuest, 0x8B7570
// OnPreUseItem).
namespace QNO_EU_GENERAL_1
{
// QNO_EU_GENERAL_1::OnSetupQuest (vftable 0xb33f38): new'd (0x24 bytes) by the setup, event 17.
QUEST_EVENT_HANDLER(OnSetupQuest)
// QNO_EU_GENERAL_1::OnAbortQuest (vftable 0xb33f44): new'd (0x24 bytes) by the setup, event 18.
QUEST_EVENT_HANDLER(OnAbortQuest)
// QNO_EU_GENERAL_1::OnPreUseItem (vftable 0xb33f2c).
QUEST_EVENT_HANDLER(OnPreUseItem)
// 0xC8270C: the quest game server of the handlers (g_pEventGameServer, copied by the setup).
extern Quest::CGameServer* g_pQuestServer;
}  // namespace QNO_EU_GENERAL_1
