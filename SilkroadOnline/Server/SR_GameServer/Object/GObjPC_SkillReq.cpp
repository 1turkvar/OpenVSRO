// GObjPC_SkillReq.cpp: the skill block requests of a player (part 42): the mastery request, the
// berserk request and the two skill restoration item requests. The work is done by the skill
// block of the player (CGCharSkillBlock +0xA30, GS62 / GS63).

#include "SR_GameServer/Object/GObjPC_SkillReq.h"

#include <windows.h>
#include <string>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/GameExtern.h"          // GameReferenceData_FindObj
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"     // GObjPC_SendError
#include "SR_GameServer/GItemExpendableUse.h"  // GObjPC_4E4D00
#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GParamKeeper.h"

namespace
{

const WORD MSG_BERSERK_ACK          = 0xB0A7;
const WORD MSG_SKILL_RESTORE_ACK    = 0xB202;
const WORD MSG_SKILL_RESTORE2_ACK   = 0xB203;

// The result of the skill block that posted the skill job (no answer here).
const WORD SKILL_RESULT_POSTED      = 0x7800;

// The body modes of slot 64.
const BYTE BODY_MODE_1              = 1;
const BYTE BODY_MODE_BERSERK        = 2;
const BYTE BODY_MODE_3              = 3;
const BYTE BODY_MODE_4              = 4;
const BYTE BODY_MODE_6              = 6;
const BYTE BODY_MODE_7              = 7;

// The berserk gauge needed (RemainHwanCount) and the parameters of the berserk time.
const BYTE BERSERK_GAUGE_FULL       = 5;
const WORD PARAM_BERSERK_TIME       = 60;
const WORD PARAM_BERSERK_TIME_BONUS = 195;

// The kinds of the restoration items for the skill block.
const int SKILL_RESTORE_KIND_QSP    = 3;
const int SKILL_RESTORE_KIND_MALL   = 6;

// The notice bit of slot 323 after a skill change.
const DWORD NOTIFY_SKILLS           = 0x20;

// CompareStringA with the flags of the restoration item checks (the item code name first).
inline BOOL CodeNameEquals(const char* pszCode, const char* pszName)
{
    int nLenName = lstrlenA(pszName);
    int nLenCode = lstrlenA(pszCode);
    return CompareStringA(0x400, NORM_IGNORECASE | NORM_IGNOREKANATYPE, pszCode, nLenCode,
                          pszName, nLenName) == CSTR_EQUAL;
}

// The kind of a restoration item for the skill block: 3 for the QSP potion, 6 for the skill
// restoration potion of the item mall and the quest item, 0 for other items.
int GetRestoreKind(const char* pszCode)
{
    if (CodeNameEquals(pszCode, "ITEM_QSP_ALL_POTION_1_01"))
        return SKILL_RESTORE_KIND_QSP;
    if (CodeNameEquals(pszCode, "ITEM_MALL_SKILL_RESTORATION_POTION") ||
        CodeNameEquals(pszCode, "ITEM_QNO_RM_OLDWOMAN_2_02"))
        return SKILL_RESTORE_KIND_MALL;
    return 0;
}

// The code name of a reference object (std::string +0x10).
inline const char* RefObj_GetCodeName(const BYTE* pRef)
{
    return ((const std::string*)(pRef + 0x10))->c_str();
}

// The answer {2, error} of a refused restoration.
void SendRestoreError(CGObjPC* pPC, WORD wOpcode, WORD wError)
{
    CMsg* pAck = pPC->AllocMsgForPeer(wOpcode);
    BYTE byResult = 2;
    pAck->WriteBytes(&byResult, 1);
    pAck->WriteBytes(&wError, 2);
    pPC->SendMsgToPeer(pAck);
}

// The type of the skill the skill block runs (+0x1F0 -> +0x18 -> +8 -> the reference skill
// +0x4A4 -> DWORD), 0 without one.
DWORD SkillBlock_GetRunningSkillType(CGCharSkillBlock* pBlock)
{
    BYTE* pRunning = *(BYTE**)((BYTE*)pBlock + 0x1F0);
    if (!pRunning)
        return 0;
    BYTE* pSkill = *(BYTE**)(pRunning + 0x18);
    if (!pSkill)
        return 0;
    BYTE* pRef = *(BYTE**)(pSkill + 8);
    return **(DWORD**)(pRef + 0x4A4);
}

} // namespace

void GObjPC_OnMasteryReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwMasteryID;
    BYTE byValue;
    *pMsg >> dwMasteryID;
    *pMsg >> byValue;
    if (pPC->m_SkillBlock.RaiseMastery(dwMasteryID, byValue) == 1)
        pPC->NotifyRelations(NOTIFY_SKILLS);
}

void GObjPC_OnBerserkReq(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byKind;
    *pMsg >> byKind;
    if (pPC->GetBodyMode() == BODY_MODE_BERSERK)
    {
        GObjPC_SendError(pPC, MSG_BERSERK_ACK, 4);
        return;
    }
    if (byKind == 0)
    {
        GObjPC_SendError(pPC, MSG_BERSERK_ACK, 3);
        return;
    }
    if (byKind == 1)
    {
        DWORD dwType = SkillBlock_GetRunningSkillType(&pPC->m_SkillBlock);
        if (dwType == 1 || dwType == 2 || dwType == 3 || dwType == 4)
        {
            GObjPC_SendError(pPC, MSG_BERSERK_ACK, 5);
            return;
        }
        if (pPC->GetBodyMode() == BODY_MODE_6 || pPC->GetBodyMode() == BODY_MODE_7)
        {
            GObjPC_SendError(pPC, MSG_BERSERK_ACK, 5);
            return;
        }
        if (pPC->GetBodyMode() == BODY_MODE_1)
        {
            GObjPC_SendError(pPC, MSG_BERSERK_ACK, 3);
            return;
        }
    }
    if (((CInstancePC*)pPC->m_pRecord)->RemainHwanCount < BERSERK_GAUGE_FULL)
    {
        GObjPC_SendError(pPC, MSG_BERSERK_ACK, 1);
        return;
    }
    if (pPC->GetBodyMode() == BODY_MODE_3 || pPC->GetBodyMode() == BODY_MODE_4)
    {
        GObjPC_SendError(pPC, MSG_BERSERK_ACK, 3);
        return;
    }
    if (byKind != 1)
    {
        BSAssertFail();
        pPC->SetBodyMode(byKind, 0xFF, 0.0f, 0);
        return;
    }
    pPC->m_SkillBlock.EndBuffsByFlags(4, NULL);
    GObjPC_4E4D00(pPC, -5, 0);
    float fTime = pPC->m_Param.GetValue(PARAM_BERSERK_TIME);
    float fBonus = pPC->m_Param.GetValue(PARAM_BERSERK_TIME_BONUS);
    if (fBonus >= 0.0f && (fBonus >= 100.0 || fBonus != 0.0f))
        fTime = pPC->m_Param.GetValue(PARAM_BERSERK_TIME_BONUS) + fTime;
    pPC->SetBodyMode(1, 0, fTime, 0);
}

void GObjPC_OnSkillRestoreReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwRefItemID;
    DWORD dwValue;
    BYTE byValue;
    *pMsg >> dwRefItemID;
    *pMsg >> dwValue;
    *pMsg >> byValue;
    const BYTE* pRef = GameReferenceData_FindObj(GetSingleton_CGameReferenceData(), dwRefItemID);
    if (!pRef)
        return;
    int nKind = GetRestoreKind(RefObj_GetCodeName(pRef));
    if (!nKind)
        return;
    WORD wResult = pPC->m_SkillBlock.WithdrawSkill(RefObj_GetCodeName(pRef), dwValue, byValue,
                                                   (DWORD)nKind);
    if (wResult != SKILL_RESULT_POSTED)
        SendRestoreError(pPC, MSG_SKILL_RESTORE_ACK, wResult);
}

void GObjPC_OnSkillRestore2Req(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwRefItemID;
    DWORD dwValue;
    BYTE byValue;
    *pMsg >> dwRefItemID;
    *pMsg >> dwValue;
    *pMsg >> byValue;
    const BYTE* pRef = GameReferenceData_FindObj(GetSingleton_CGameReferenceData(), dwRefItemID);
    if (!pRef)
        return;
    int nKind = GetRestoreKind(RefObj_GetCodeName(pRef));
    if (!nKind)
        return;
    WORD wResult = pPC->m_SkillBlock.WithdrawMastery((DWORD)nKind, RefObj_GetCodeName(pRef),
                                                     dwValue, byValue);
    if (wResult == SKILL_RESULT_POSTED)
        pPC->NotifyRelations(NOTIFY_SKILLS);
    else
        SendRestoreError(pPC, MSG_SKILL_RESTORE2_ACK, wResult);
}
