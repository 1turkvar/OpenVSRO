#include "SR_GameServer/Quest/QNO_EU_EASTEU_12.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

#include "SR_GameServer/Quest/QNO_EU_EASTEU_11_1.h"
#include "SR_GameServer/Quest/QNO_EU_EASTEU_14_1.h"
#include "SR_GameServer/Quest/QNO_EU_EASTEU_17_1.h"
#include "SR_GameServer/Quest/QNO_EU_EASTEU_21.h"   // CQNO_EU_EASTEU_19 (slot 23, C131)
#include "SR_GameServer/Quest/QNO_EU_EASTEU_5.h"

// QNO_EU_EASTEU_12.cpp: the quest objects of this .obj.

// sub_8AED10 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_EASTEU_12", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_EASTEU_12, g_QNO_EU_EASTEU_12, "QNO_EU_EASTEU_12")

// sub_8AEC40 (C126; slot 23 of CQNO_EU_EASTEU_5 and, by identical code folding, of
// CQNO_CA_GORIA_6 / CQNO_EU_EASTEU_11_1 / 14_1 / 17_1 / 19, whose classes get it with their
// chunks): the game day into the quest data of the player (saved), then the base slot. C127:
// the body is the static CQNO_EU_EASTEU_5::SaveGameDayEvent05 the folded slots forward to.
int CQNO_EU_EASTEU_5::SaveGameDayEvent05(CBasicQuest* pQuest, IGObj* pObj, int nEvent, int nKind,
                                         IGObj* pPlayer)
{
    sBasicQuestData* pData = (sBasicQuestData*)(DWORD_PTR)pPlayer->GetQuestData(pQuest->m_dwID);
    if (pData)
    {
        pData->m_w0C = (WORD)g_pEventGameServer->GetGameDay();
        pPlayer->SaveQuestNow(pQuest->m_dwID);
    }
    return pQuest->CBasicQuest::OnEvent05(pObj, nEvent, nKind, pPlayer);
}

int CQNO_EU_EASTEU_5::OnEvent05(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer)
{
    return SaveGameDayEvent05(this, pObj, nEvent, nKind, pPlayer);
}

// sub_8AEC40: slot 23 of CQNO_EU_EASTEU_11_1 / 14_1 (C127; the same folded body).
int CQNO_EU_EASTEU_11_1::OnEvent05(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer)
{
    return CQNO_EU_EASTEU_5::SaveGameDayEvent05(this, pObj, nEvent, nKind, pPlayer);
}

int CQNO_EU_EASTEU_14_1::OnEvent05(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer)
{
    return CQNO_EU_EASTEU_5::SaveGameDayEvent05(this, pObj, nEvent, nKind, pPlayer);
}

// sub_8AEC40: slot 23 of CQNO_EU_EASTEU_17_1 (C131; the same folded body).
int CQNO_EU_EASTEU_17_1::OnEvent05(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer)
{
    return CQNO_EU_EASTEU_5::SaveGameDayEvent05(this, pObj, nEvent, nKind, pPlayer);
}

// sub_8AEC40: slot 23 of CQNO_EU_EASTEU_19 (C131; the same folded body).
int CQNO_EU_EASTEU_19::OnEvent05(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer)
{
    return CQNO_EU_EASTEU_5::SaveGameDayEvent05(this, pObj, nEvent, nKind, pPlayer);
}
