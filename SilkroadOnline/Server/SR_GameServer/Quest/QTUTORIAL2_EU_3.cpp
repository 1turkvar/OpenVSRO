#include "SR_GameServer/Quest/QTUTORIAL2_EU_3.h"
#include "SR_GameServer/Quest/QuestTemplates.h"
// QTUTORIAL2_EU_3.cpp: the .obj of the quest QTUTORIAL2_EU_3 (0x885440 .. 0x886B50). The class
// CQTUTORIAL2_EU_3 comes with its chunk; the slot 63 body here is shared (identical-code
// folding) with CQTUTORIAL2_CH_3, whose vtable points at this address.

#include "SR_GameServer/Quest/QTUTORIAL2_CH_3.h"

#include "SR_GameServer/GObj.h"

// sub_885A90 (slot 63 of CQTUTORIAL2_CH_3 and CQTUTORIAL2_EU_3): a ready quest unregisters the
// player's event 12 handler, then CBasicQuest::DropQuest.
int CQTUTORIAL2_CH_3::DropQuest(IGObj* pPlayer, int nArg)
{
    sBasicQuestHandlers* pHandlers =
        (sBasicQuestHandlers*)(DWORD_PTR)pPlayer->GetVolatileQuestData(m_dwID);
    if (m_bReady)
        pPlayer->UnregisterEventHandler(pHandlers->m_dwEvent12);
    return CBasicQuest::DropQuest(pPlayer, nArg);
}

// sub_885490 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QTUTORIAL2_EU_3", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQTUTORIAL2_EU_3, g_QTUTORIAL2_EU_3, "QTUTORIAL2_EU_3")
