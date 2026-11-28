#pragma once

#include "SR_GameServer/Quest/BasicQuest.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

// QNO_KT_SMITH_3.h: the quest QNO_KT_SMITH_3, a CBasicQuest with a vftable of its own.
// Its own slots come with later chunks.

BASIC_QUEST_CLASS(CQNO_KT_SMITH_3)

// The global object (0xD3B0C8; dynamic initializer sub_8A80C0).
extern CQNO_KT_SMITH_3 g_QNO_KT_SMITH_3;

BASIC_QUEST_CLASS(CQNO_KT_ACCESSORY_3)

// The global object (0xD3A060; dynamic initializer sub_8A60F0, template Q001).
extern CQNO_KT_ACCESSORY_3 g_QNO_KT_ACCESSORY_3;

// The quest QNO_KT_HORSE_1 (C127): level 69 (party level 79) at the three horse NPCs
// NPC_KT_HORSE / NPC_WC_HORSE / NPC_CH_HORSE. Three gather missions (kind 1) of
// MOB_TK_BONEGENERAL_CLON / MOB_TK_BONEGENERAL, one per NPC: 250 x _01 (50 %) paid at the KT
// horse; 150 x _02 / _03 (4 %, m_nGoldPerItem 200 / 400, m_bTakeAll 0) paid at the WC / CH
// horse. The KT horse gives the quest; the other two only pay.
BASIC_QUEST_CLASS_BEGIN(CQNO_KT_HORSE_1)
    // 22 (vf22 0x8A6D90): the talk by NPC (OnTalkKT / OnTalkWC / OnTalkCH; ready only).
    virtual int OnEvent01(IGObj* pNPC, int nEvent, int nKind, IGObj* pPlayer);  // 22
    // 31 (vf31 0x8A67E0; from the asm): the talk menu item of the quest at an NPC.
    virtual int OnEvent11(IGObj* pNPC, int nEvent, int nKind, IGObj* pPlayer);  // 31
    // 70 (vf70 0x8A6A40; from the asm): the spots of the three NPCs.
    virtual int UpdateSpots(IGObj* pPlayer, IGObj* pNPC);                  // 70

    // sub_8A6E60 (player in edi, quest in esi; NPC, kind pushed): the talk of NPC_KT_HORSE.
    int OnTalkKT(IGObj* pPlayer, IGObj* pNPC, int nKind);
    // sub_8A7240 / sub_8A7330 (NPC in eax, quest in edi, player in esi; kind pushed; group
    // Q071): the pay talk of NPC_WC_HORSE (_07, handler 1) / NPC_CH_HORSE (_08, handler 2).
    int OnTalkWC(IGObj* pNPC, IGObj* pPlayer, int nKind);
    int OnTalkCH(IGObj* pNPC, IGObj* pPlayer, int nKind);
BASIC_QUEST_CLASS_END()

// The global object (0xD3A5D8; dynamic initializer sub_8A6450, template Q001).
extern CQNO_KT_HORSE_1 g_QNO_KT_HORSE_1;

BASIC_QUEST_CLASS(CQNO_KT_SMITH_2)

// The global object (0xD3AB50; dynamic initializer sub_8A7490, template Q001).
extern CQNO_KT_SMITH_2 g_QNO_KT_SMITH_2;
