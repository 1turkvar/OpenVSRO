#include "SR_GameServer/Quest/QNO_TQ_BAEKRYOUNG_4.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

#include "SR_GameServer/Quest/QNO_EU_EASTEU_5.h"
#include "SR_GameServer/Quest/QNO_TQ_FINDTHIEF_2.h"
#include "SR_GameServer/Quest/QuestScriptUtil.h"

// QNO_TQ_BAEKRYOUNG_4.cpp: the quest objects of this .obj.

// sub_8E0320 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_BAEKRYOUNG_4", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_BAEKRYOUNG_4, g_QNO_TQ_BAEKRYOUNG_4, "QNO_TQ_BAEKRYOUNG_4")

// sub_8E1450 (C126; slot 42 of CQNO_EU_EASTEU_5 and, by identical code folding, of
// CQNO_EU_EASTEU_17_1 / CQNO_TQ_BAEKRYOUNG_4 / CQNO_TQ_FINDTHIEF_2, whose classes get it with
// their chunks): event 30 while caught (m_w0A 10) without the COS: it is spawned again at the
// player (as CQNO_RM_FLYSHIP1_3::OnEvent30) and the time left is resent. eax: the status / data
// checks' results, BSAssertFail's with the COS still there, else the call results.
// C127: the body of sub_8E1450 as the static CQNO_EU_EASTEU_5::RespawnCatchCOS the folded
// slots 42 forward to (the event arguments other than the player are not read).
int CQNO_EU_EASTEU_5::RespawnCatchCOS(CBasicQuest* pQuest, IGObj* pPlayer)
{
    if (pPlayer->GetQuestStatus(pQuest->m_dwID) != 1 && pPlayer->GetQuestStatus(pQuest->m_dwID) != 7)
    {
        BYTE byStatus = pPlayer->GetQuestStatus(pQuest->m_dwID);
        if (byStatus != 8)
            return byStatus;
    }
    sBasicQuestData* pData = (sBasicQuestData*)(DWORD_PTR)pPlayer->GetQuestData(pQuest->m_dwID);
    if (!pData || pData->m_w0A != 10)
        return 0;
    if (pPlayer->SearchHaveCatchMob(pQuest->m_pCatchMonster->m_dwRefObjID) == 1)
    {
        BSAssertFail();
        return 0;
    }
    GOBJ_PLACE place;
    place.dw00 = 0;
    place.dw04 = 0;
    place.wRegionID = 0;
    place.w0A = 0;          // not set in the binary (stack garbage)
    place.x = 0.0f;
    place.y = 0.0f;
    place.z = 0.0f;
    pQuest->GetObjPlace(pPlayer, &place);
    GOBJ_POSITION pos;
    const DWORD* pdwWorld = (const DWORD*)pPlayer->GetWorldID(&pos);
    int nCOS = g_pEventGameServer->SpawnMonster(pdwWorld, 2, pQuest->m_pCatchMonster->m_dwRefObjID,
                                                pQuest->m_pCatchMonster->m_dwAI, place, 0, 5.0f, pPlayer, 0);
    if (!nCOS)
        return 0;
    int nResult = pPlayer->SpawnCatchCOSForCatchQuest((DWORD)nCOS, pQuest->m_pCatchMonster->m_byArg);
    if (!nResult)
        return 0;
    return pPlayer->UpdateQuestTimeLimit(pQuest->m_dwID, pData->m_byRemainTime / 60,
                                         pData->m_byRemainTime % 60, 0);
}

int CQNO_EU_EASTEU_5::OnEvent30(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* /*pOther*/)
{
    return RespawnCatchCOS(this, pPlayer);
}

// sub_8E1450: slot 42 of CQNO_TQ_FINDTHIEF_2 (C127; the same folded body).
int CQNO_TQ_FINDTHIEF_2::OnEvent30(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* /*pOther*/)
{
    return CQNO_EU_EASTEU_5::RespawnCatchCOS(this, pPlayer);
}

// sub_8E15E0 (C127): slot 23 of CQNO_TQ_FINDTHIEF_2 (and of CQNO_TQ_BAEKRYOUNG_4, whose class
// gets it with its chunk): QuestScript::SaveThenEvent05.
int CQNO_TQ_FINDTHIEF_2::OnEvent05(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer)
{
    return QuestScript::SaveThenEvent05(this, pObj, nEvent, nKind, pPlayer);
}
