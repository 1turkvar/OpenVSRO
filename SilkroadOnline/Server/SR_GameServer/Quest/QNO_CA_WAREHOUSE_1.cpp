#include "SR_GameServer/Quest/QNO_CA_WAREHOUSE_1.h"

#include "SR_GameServer/Quest/QuestTemplates.h"
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GObjPC.h"                  // CGObjPC
#include "SR_GameServer/Quest/QNO_CA_WAREHOUSE_3.h" // CQNO_CA_WAREHOUSE_3 (slot 3, C127)
#include "SR_GameServer/Quest/QNO_EU_EASTEU_1.h"   // CQNO_EU_EASTEU_1 (slot 3, C127)
#include "SR_GameServer/Quest/QuestScriptUtil.h"  // QuestScript::ResumeWithoutTimeBar

// QNO_CA_WAREHOUSE_1.cpp: the quest objects of this .obj.

// sub_8C7DA0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CA_WAREHOUSE_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CA_WAREHOUSE_1, g_QNO_CA_WAREHOUSE_1, "QNO_CA_WAREHOUSE_1")

// sub_8C8620 (C127; slot 3 of CQNO_EU_EASTEU_1, the address is in this .obj): the body is
// QuestScript::ResumeWithoutTimeBar (QuestScriptUtil.h), shared by identical code folding with
// slot 3 of CQNO_CA_WAREHOUSE_1 / 3, CQNO_EU_EASTEU_19, CQNO_EU_IVY_2, CQNO_TQ_ORNAMENT_3.
int CQNO_EU_EASTEU_1::OnAccepted(CGObjPC* pPC)
{
    return QuestScript::ResumeWithoutTimeBar(this, pPC);
}

// sub_8C8620: slot 3 of CQNO_CA_WAREHOUSE_3 (C127; the same folded body).
int CQNO_CA_WAREHOUSE_3::OnAccepted(CGObjPC* pPC)
{
    return QuestScript::ResumeWithoutTimeBar(this, pPC);
}
