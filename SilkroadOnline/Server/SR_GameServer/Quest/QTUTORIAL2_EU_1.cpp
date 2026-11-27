#include "SR_GameServer/Quest/QTUTORIAL2_EU_1.h"

#include "SR_GameServer/Quest/QuestTemplates.h"
#include "SR_GameServer/Quest/QTUTORIAL2_CH_1.h"     // CQTUTORIAL2_CH_1 (slots 61 .. 63, C125)
#include "SR_GameServer/GObj.h"

// QTUTORIAL2_EU_1.cpp: the quest objects of this .obj.

// sub_8827E0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QTUTORIAL2_EU_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQTUTORIAL2_EU_1, g_QTUTORIAL2_EU_1, "QTUTORIAL2_EU_1")

// sub_882AC0 (C125; CQTUTORIAL2_CH_1 slot 63, also CQTUTORIAL2_EU_1's): a ready quest
// unregisters the event 38 handler, then CBasicQuest::DropQuest.
int CQTUTORIAL2_CH_1::DropQuest(IGObj* pPlayer, int nArg)
{
    sBasicQuestHandlers* pHandlers =
        (sBasicQuestHandlers*)(DWORD_PTR)pPlayer->GetVolatileQuestData(m_dwID);
    if (m_bReady)
        pPlayer->UnregisterEventHandler(pHandlers->m_dwEvent38);
    return CBasicQuest::DropQuest(pPlayer, nArg);
}

// sub_882B10 (C125; slot 62, also CQTUTORIAL2_EU_1's)
int CQTUTORIAL2_CH_1::CloseQuest(IGObj* pPlayer)
{
    sBasicQuestHandlers* pHandlers =
        (sBasicQuestHandlers*)(DWORD_PTR)pPlayer->GetVolatileQuestData(m_dwID);
    pPlayer->UnregisterEventHandler(pHandlers->m_dwEvent38);
    return CBasicQuest::CloseQuest(pPlayer);
}

// sub_882BD0 (C125; slot 61, also CQTUTORIAL2_EU_1's)
int CQTUTORIAL2_CH_1::StartQuest(IGObj* pPlayer)
{
    sBasicQuestHandlers* pHandlers =
        (sBasicQuestHandlers*)(DWORD_PTR)pPlayer->GetVolatileQuestData(m_dwID);
    pHandlers->m_dwEvent38 = (DWORD)(DWORD_PTR)pPlayer->RegisterEventHandler(1, m_dwID, 38);
    return CBasicQuest::StartQuest(pPlayer);
}
