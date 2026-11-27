#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_EU_HWAN_1_3_1.h: the quest QNO_EU_HWAN_1_3_1, a CBasicQuest with a vftable of its own.
// Its own slots come with later chunks.

BASIC_QUEST_CLASS_BEGIN(CQNO_EU_HWAN_1_3_1)
    virtual int OnEvent08(IGObj* pObj, int nEvent, int nKind, IGObj* pOther); // 29
BASIC_QUEST_CLASS_END()

// The global object (0xD5A7E8; dynamic initializer sub_8FB700, template Q001).
extern CQNO_EU_HWAN_1_3_1 g_QNO_EU_HWAN_1_3_1;
