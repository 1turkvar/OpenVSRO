#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_EU_HWAN_1_3.h: the quest QNO_EU_HWAN_1_3, a CBasicQuest with a vftable of its own.
// Its own slots come with later chunks.

BASIC_QUEST_CLASS_BEGIN(CQNO_EU_HWAN_1_3)
    // 70 (sub_8F4770, folded; C135, QNO_CH_HWAN_1_4.cpp): CBasicQuest::UpdateHwanSpots.
    virtual int UpdateSpots(IGObj* pPlayer, IGObj* pNPC)                   // 70
    {
        return UpdateHwanSpots(pPlayer, pNPC);
    }
BASIC_QUEST_CLASS_END()

// The global object (0xD5A270; dynamic initializer sub_8FAF00, template Q001).
extern CQNO_EU_HWAN_1_3 g_QNO_EU_HWAN_1_3;
