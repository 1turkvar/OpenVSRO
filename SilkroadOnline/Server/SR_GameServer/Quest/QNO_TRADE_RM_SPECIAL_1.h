#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_TRADE_RM_SPECIAL_1.h: the quest QNO_TRADE_RM_SPECIAL_1, a CBasicQuest with a vftable of its own.
// Its own slots come with later chunks.

BASIC_QUEST_CLASS_BEGIN(CQNO_TRADE_RM_SPECIAL_1)
    // sub_8CDE60 (quest in esi, player in edi; not ported yet): the talk of m_apszNPC[0].
    int TalkFirstNPC(IGObj* pPlayer, IGObj* pNPC, int nKind);
    virtual int OnEvent01(IGObj* pObj, int nEvent, int nKind, IGObj* pOther); // 22
BASIC_QUEST_CLASS_END()

// The global object (0xD4C238; dynamic initializer sub_8CD720, template Q001).
extern CQNO_TRADE_RM_SPECIAL_1 g_QNO_TRADE_RM_SPECIAL_1;
