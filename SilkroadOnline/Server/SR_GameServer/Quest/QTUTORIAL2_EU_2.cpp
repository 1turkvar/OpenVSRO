#include "SR_GameServer/Quest/QTUTORIAL2_EU_2.h"

#include "SR_GameServer/Quest/QuestTemplates.h"
#include "SR_GameServer/Quest/QTUTORIAL2_CH_2.h"     // CQTUTORIAL2_CH_2 (slot 61, C125)
#include "SR_GameServer/GObj.h"

// QTUTORIAL2_EU_2.cpp: the quest objects of this .obj.

// sub_884710 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QTUTORIAL2_EU_2", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQTUTORIAL2_EU_2, g_QTUTORIAL2_EU_2, "QTUTORIAL2_EU_2")

// sub_884A50 (C125; CQTUTORIAL2_CH_2 slot 61, also CQTUTORIAL2_EU_2's): the event 39 handler
// into the volatile quest data, then CBasicQuest::StartQuest.
int CQTUTORIAL2_CH_2::StartQuest(IGObj* pPlayer)
{
    sBasicQuestHandlers* pHandlers =
        (sBasicQuestHandlers*)(DWORD_PTR)pPlayer->GetVolatileQuestData(m_dwID);
    pHandlers->m_dwEvent39 = (DWORD)(DWORD_PTR)pPlayer->RegisterEventHandler(1, m_dwID, 39);
    return CBasicQuest::StartQuest(pPlayer);
}
