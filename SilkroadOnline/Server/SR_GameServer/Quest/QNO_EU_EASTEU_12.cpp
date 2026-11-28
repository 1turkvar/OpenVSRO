#include "SR_GameServer/Quest/QNO_EU_EASTEU_12.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

#include "SR_GameServer/Quest/QNO_EU_EASTEU_5.h"

// QNO_EU_EASTEU_12.cpp: the quest objects of this .obj.

// sub_8AED10 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_EASTEU_12", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_EASTEU_12, g_QNO_EU_EASTEU_12, "QNO_EU_EASTEU_12")

// sub_8AEC40 (C126; slot 23 of CQNO_EU_EASTEU_5 and, by identical code folding, of
// CQNO_CA_GORIA_6 / CQNO_EU_EASTEU_11_1 / 14_1 / 17_1 / 19, whose classes get it with their
// chunks): the game day into the quest data of the player (saved), then the base slot.
int CQNO_EU_EASTEU_5::OnEvent05(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer)
{
    sBasicQuestData* pData = (sBasicQuestData*)(DWORD_PTR)pPlayer->GetQuestData(m_dwID);
    if (pData)
    {
        pData->m_w0C = (WORD)g_pEventGameServer->GetGameDay();
        pPlayer->SaveQuestNow(m_dwID);
    }
    return CBasicQuest::OnEvent05(pObj, nEvent, nKind, pPlayer);
}
