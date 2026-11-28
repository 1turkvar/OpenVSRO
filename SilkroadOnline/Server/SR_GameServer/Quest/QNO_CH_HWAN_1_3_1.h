#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_CH_HWAN_1_3_1.h: the quest QNO_CH_HWAN_1_3_1, a CBasicQuest with a vftable of its own.

// The quest QNO_CH_HWAN_1_3_1 (C132): after QNO_CH_HWAN_1_3 (level and party level 95), taken
// at NPC_CH_PRIEST, paid at NPC_CH_SHAMAN. The accept gives the bell ITEM_QNO_CH_HWAN_1_3_02;
// rung at the tomb it spawns MOB_QT_CH_TOMBSTONE_01, whose kill swaps the bell for
// ITEM_QNO_CH_HWAN_1_3_03 (the gather mission, kind 1).
BASIC_QUEST_CLASS_BEGIN(CQNO_CH_HWAN_1_3_1)
    // 1 (vf01 0x8F41D0, group Q094; player, item): the bell rung at the tomb.
    virtual int CheckRaise(DWORD dwPlayer, DWORD dwItem);                   // 1
    // 22 (vf22 0x8F3C60, group Q093): the talk of the priest and the shaman.
    virtual int OnEvent01(IGObj* pNPC, int nEvent, int nKind, IGObj* pPlayer);  // 22
    // 24 (vf24 0x8F4640, group Q095): the tombstone killed.
    virtual int OnEvent04(IGObj* pPlayer, int nEvent, int nKind, IGObj* pMob); // 24
    virtual int OnEvent08(IGObj* pObj, int nEvent, int nKind, IGObj* pOther); // 29
    // 70 (sub_8F4770, folded with CQNO_CH_HWAN_1_3; Provided by chunk 135): the spots.
    virtual int UpdateSpots(IGObj* pPlayer, IGObj* pNPC);                  // 70
BASIC_QUEST_CLASS_END()

// The global object (0xD57C28; dynamic initializer sub_8F3930, template Q001).
extern CQNO_CH_HWAN_1_3_1 g_QNO_CH_HWAN_1_3_1;
