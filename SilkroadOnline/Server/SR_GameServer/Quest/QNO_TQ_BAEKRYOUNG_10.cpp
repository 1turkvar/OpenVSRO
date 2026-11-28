#include "SR_GameServer/Quest/QNO_TQ_BAEKRYOUNG_10.h"

#include "SR_GameServer/Quest/QuestTemplates.h"
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/Quest/QNO_RM_OLDWOMAN_5.h"   // CQNO_RM_OLDWOMAN_6 (slot 43, C127)

// QNO_TQ_BAEKRYOUNG_10.cpp: the quest objects of this .obj.

// sub_8E46A0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_BAEKRYOUNG_11", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_BAEKRYOUNG_11, g_QNO_TQ_BAEKRYOUNG_11, "QNO_TQ_BAEKRYOUNG_11")

// sub_8E2C80 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_BAEKRYOUNG_9", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_BAEKRYOUNG_9, g_QNO_TQ_BAEKRYOUNG_9, "QNO_TQ_BAEKRYOUNG_9")

// sub_8E3BE0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_BAEKRYOUNG_10", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_BAEKRYOUNG_10, g_QNO_TQ_BAEKRYOUNG_10, "QNO_TQ_BAEKRYOUNG_10")

// 0xC676BC: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_TQ_BAEKRYEOUNG_10::g_InstanceWorld = { 1, 1 };

// QNO_TQ_BAEKRYEOUNG_10::OnInstanceInvitaionAnswered::vf01 (0x8E3070; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_TQ_BAEKRYEOUNG_10)

// 0xC82734: the quest ID of QNO_TQ_BAEKRYEOUNG_10 (0 until a handler of the quest looks it up).
DWORD QNO_TQ_BAEKRYEOUNG_10::g_dwQuestID;

// QNO_TQ_BAEKRYEOUNG_10::OnLeaveWorld::vf01 (0x8E33C0; template Q024).
QUEST_ON_LEAVE_WORLD_STEP(QNO_TQ_BAEKRYEOUNG_10)

// sub_8E3FB0 (C127; slot 43 of CQNO_RM_OLDWOMAN_6 and, by identical code folding, of
// CQNO_CA_GORIA_7 / CQNO_CH_HWAN_1_1 / 1_5 / 2_1 / 2_5 / CQNO_EU_EASTEU_21, whose classes get it
// with their chunks): event 26 (a DWORD value in the fourth argument) kept in the quest data
// when m_w0A and m_w0C are both 0: the high WORD in m_w0A, the low WORD in m_w0C, then saved.
// The quest data is not checked for NULL. eax: the save result, else the quest data.
int CQNO_RM_OLDWOMAN_6::OnEvent26(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* pOther)
{
    sBasicQuestData* pData = (sBasicQuestData*)(DWORD_PTR)pPlayer->GetQuestData(m_dwID);
    if (pData->m_w0A || pData->m_w0C)
        return (int)(DWORD_PTR)pData;
    DWORD dwValue = (DWORD)(DWORD_PTR)pOther;
    pData->m_w0A = HIWORD(dwValue);
    pData->m_w0C = LOWORD(dwValue);
    return pPlayer->SaveQuestNow(m_dwID);
}
