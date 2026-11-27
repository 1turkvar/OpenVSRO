#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_CH_HWAN_1_3_1.h: the quest QNO_CH_HWAN_1_3_1, a CBasicQuest with a vftable of its own.
// Its own slots come with later chunks.

BASIC_QUEST_CLASS_BEGIN(CQNO_CH_HWAN_1_3_1)
    virtual int OnEvent08(IGObj* pObj, int nEvent, int nKind, IGObj* pOther); // 29
BASIC_QUEST_CLASS_END()

// The global object (0xD57C28; dynamic initializer sub_8F3930, template Q001).
extern CQNO_CH_HWAN_1_3_1 g_QNO_CH_HWAN_1_3_1;
