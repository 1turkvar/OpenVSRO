#include "SR_GameServer/GObjPC.h"

#include <math.h>

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataQuest.h"
#include "ServerCommon/ReferenceData.h"
#include "SR_GameServer/GameNet.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/FleaMarket.h"
#include "SR_GameServer/GItemExpendable.h"
#include "SR_GameServer/GItemExpendableUse.h"
#include "SR_GameServer/GObjPC_Calls.h"
#include "SR_GameServer/Object/GObjPC_Requests.h"
#include "SR_GameServer/Party.h"

// GObjPC_Quest.cpp: the quest, spot and catch slots of CGObjPC (0x4ECE50 .. 0x4ED660, 0x4ED100
// .. 0x4ED160, 0x4EF030, 0x4F03B0 .. 0x4F0400). Most of them hand their arguments to the quest
// manager (+0x1D98), the spot manager (+0x1DE8) or the COS of the player (+0x1CE8).

namespace
{

// The guild member of a player (+0x1CBC): +0x48 the highest, +0x4C the average level of the
// members (read by the shared tails 0x5D0F40 / 0x5D0F30).
inline int GuildMember_GetInt(void* pGuildMember, int nOffset)
{
    return *(int*)((BYTE*)pGuildMember + nOffset);
}

// 57.29578018188477 (dbl_B45C38): radians to degrees.
const double RAD_TO_DEG = 57.29578018188477;

} // namespace

// 95 (0x4ECE50)
int CGObjPC::GetPCGuildMemberAverageLevel()
{
    return GuildMember_GetInt(m_pGuildMember, 0x4C);
}

// 96 (0x4ECE60)
int CGObjPC::GetPCGuildMemberHighestLevel()
{
    return GuildMember_GetInt(m_pGuildMember, 0x48);
}

// 97 (0x4ECE70): the quest data +0x11, NULL without the quest.
int CGObjPC::GetQuestData(DWORD dwArg1)
{
    BYTE* pData = QuestMgr_FindQuestData(&m_QuestManager, dwArg1);
    if (!pData)
        return 0;
    return (int)(pData + 0x11);
}

// 98 (0x4ECE90): the second and the third argument are not used.
int CGObjPC::PrepareQuestData(DWORD dwArg1, DWORD /*dwArg2*/, DWORD /*dwArg3*/)
{
    return QuestMgr_PrepareQuestData(&m_QuestManager, dwArg1);
}

// 99 (0x4ECEB0)
int CGObjPC::PrepareClosedQuestData(DWORD dwArg1)
{
    return QuestMgr_PrepareClosedQuestData(&m_QuestManager, dwArg1);
}

// 100 (0x4ECED0)
int CGObjPC::SaveClearQuestNow(DWORD dwArg1)
{
    return QuestMgr_SaveClearQuestNow(&m_QuestManager, dwArg1);
}

// 101 (0x4ECEF0)
BYTE CGObjPC::GetQuestStatus(DWORD dwArg1)
{
    return QuestMgr_GetQuestStatus(dwArg1, &m_QuestManager);
}

// 102 (0x4ECF10): the quest of the code name (asserted) gives the ID; the quest is used even
// when the assert fires.
BYTE CGObjPC::GetQuestStatusByName(DWORD dwArg1)
{
    if (!g_pQuestManager)
        BSAssertFail();
    const BYTE* pQuest = QuestManager_FindQuestByName((const char*)dwArg1, g_pQuestManager);
    if (!pQuest)
        BSAssertFail();
    return QuestMgr_GetQuestStatus(*(const DWORD*)(pQuest + 4), &m_QuestManager);
}

// 103 (0x4ECF50)
BOOL CGObjPC::UpdateQuestStatus(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4)
{
    return QuestMgr_UpdateQuestStatus(&m_QuestManager, dwArg1, dwArg2, dwArg3, dwArg4);
}

// 104 (0x4ECF80)
BOOL CGObjPC::SaveQuestNow(DWORD dwArg1)
{
    return QuestMgr_SaveQuestNow(dwArg1, &m_QuestManager);
}

// 105 (0x4ECFA0)
WORD CGObjPC::GetQuestAchievementCount(DWORD dwArg1)
{
    return QuestMgr_GetAchievementCount(dwArg1, &m_QuestManager);
}

// 106 (0x4ECFC0): the first argument is the buffer of the returned date (returned).
int CGObjPC::GetQuestEndDate(DWORD dwArg1, DWORD dwArg2)
{
    QuestMgr_GetQuestEndDate(dwArg2, (void*)dwArg1, &m_QuestManager);
    return (int)dwArg1;
}

// 107 (0x4ECFE0)
WORD CGObjPC::GetQuestAchievementCountByName(DWORD dwArg1)
{
    return QuestMgr_GetAchievementCountByName(dwArg1, &m_QuestManager);
}

// 108 (0x4ED000)
BOOL CGObjPC::AddQuestAchievementCount(DWORD dwArg1)
{
    return QuestMgr_AddAchievementCount(dwArg1, &m_QuestManager);
}

// 109 (0x4ED030)
BOOL CGObjPC::SetQuestAchievementCount(DWORD dwArg1, DWORD dwArg2)
{
    return QuestMgr_SetAchievementCount(dwArg1, &m_QuestManager, (BYTE)dwArg2);
}

// 110 (0x4ED020)
BYTE CGObjPC::GetRecvQuestCount()
{
    return QuestMgr_GetRecvQuestCount(&m_QuestManager);
}

// 111 (0x4ED050)
BOOL CGObjPC::UpdateQuestContentsString(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4,
                                        DWORD dwArg5, DWORD dwArg6, DWORD dwArg7, DWORD dwArg8,
                                        DWORD dwArg9)
{
    return QuestMgr_UpdateContentsString(&m_QuestManager, dwArg1, dwArg2, dwArg3, dwArg4,
                                         dwArg5, dwArg6, dwArg7, dwArg8, dwArg9);
}

// 112 (0x4ED0C0)
BOOL CGObjPC::UpdateQuestStartDataAll(DWORD dwArg1)
{
    return QuestMgr_UpdateStartDataAll(dwArg1, &m_QuestManager);
}

// 113 (0x4ED090)
BOOL CGObjPC::UpdateQuestTimeLimit(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4)
{
    return QuestMgr_UpdateTimeLimit(dwArg1, dwArg3, &m_QuestManager, dwArg2, dwArg4);
}

// 114 (0x4ED0E0)
BOOL CGObjPC::UpdateQuestNpcID(DWORD dwArg1, DWORD dwArg2)
{
    return QuestMgr_UpdateNpcID(&m_QuestManager, dwArg1, dwArg2);
}

// 115 (0x4ED4A0): 0x30EC with the text; the other two arguments are not used. 0 without a
// message.
BOOL CGObjPC::SendQuestEventMessage(DWORD dwArg1, DWORD /*dwArg2*/, DWORD /*dwArg3*/)
{
    CMsg* pMsg = AllocMsgForPeer(0x30EC);
    if (!pMsg)
        return FALSE;
    *pMsg << (const char*)dwArg1;
    return SendMsgToPeer(pMsg);
}

// 116 (0x4ED180): 0x3026 kind 0x0C (the game ID of the speaking object, the text) to the
// region of the player.
BOOL CGObjPC::SendQuestNpcChat(DWORD dwArg1, DWORD dwArg2)
{
    DWORD dwGameID = ((CGObj*)dwArg1)->GetGameID();
    CMsg* pMsg = GameMsg_Alloc(0x3026);
    BYTE byKind = 0x0C;
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&dwGameID, 4);
    *pMsg << (const char*)dwArg2;
    GObj_SendToRegion(this, pMsg);
    // The original returns what sub_484D90 leaves in eax.
    return TRUE;
}

// 117 (0x4ED1F0): 0x30DA (DWORD, BYTE).
BOOL CGObjPC::SendQuestStartTimeBar(DWORD dwArg1, DWORD dwArg2)
{
    CMsg* pMsg = AllocMsgForPeer(0x30DA);
    pMsg->WriteBytes(&dwArg1, 4);
    pMsg->WriteBytes(&dwArg2, 1);
    return SendMsgToPeer(pMsg);
}

// 118 (0x4ED240): 0x30DC (DWORD, BYTE).
BOOL CGObjPC::SendQuestCatchMobResult(DWORD dwArg1, DWORD dwArg2)
{
    CMsg* pMsg = AllocMsgForPeer(0x30DC);
    pMsg->WriteBytes(&dwArg1, 4);
    pMsg->WriteBytes(&dwArg2, 1);
    return SendMsgToPeer(pMsg);
}

// 119 (0x4ED290): the first target is a monster with the code name.
int CGObjPC::IsCatchMob(DWORD dwArg1)
{
    CGObj* pTarget = GObjChar_GetFirstTarget(this);
    if (!pTarget || !pTarget->IsMonster())
        return 0;
    const char* pszCodeName = pTarget->GetCodeName();
    LPCSTR pszName = (LPCSTR)dwArg1;
    return CompareStringA(0x400, 0, pszCodeName, lstrlenA(pszCodeName), pszName,
                          lstrlenA(pszName)) == CSTR_EQUAL;
}

// 120 (0x4ED310): the place and the angle (degrees, truncated) of the targeted monster, which
// then dies (life state 3). 0 without a monster target.
int CGObjPC::DeleteMobForCatchQuest(DWORD dwArg1, DWORD dwArg2)
{
    CGObj* pTarget = GObjChar_GetFirstTarget(this);
    if (!pTarget || !pTarget->IsMonster())
        return 0;
    *(GOBJ_PLACE*)dwArg1 = GObj_Place(pTarget);
    float fAngle = (float)atan2(pTarget->m_vDir[2], pTarget->m_vDir[0]);
    *(WORD*)dwArg2 = (WORD)(int)(fAngle * RAD_TO_DEG);
    pTarget->SetLifeState(3, 0xFF, 0.0f);
    return 1;
}

// 121 (0x4ED3F0): the second argument is not used.
int CGObjPC::SpawnCatchCOSForCatchQuest(DWORD dwArg1, DWORD /*dwArg2*/)
{
    CGObj* pCOS = (CGObj*)dwArg1;
    if (pCOS && pCOS->IsCOS())
        return CGObjPC_COSManager::AddMonster((CGObjCOS*)pCOS, &m_COSManager);
    BSAssertFail();
    return 0;
}

// 122 (0x4ED430)
int CGObjPC::SearchHaveCatchMob(DWORD dwArg1)
{
    return m_COSManager.FindMonster(dwArg1) != NULL;
}

// 123 (0x4ED450)
BOOL CGObjPC::DeleteCatchCOS(DWORD dwArg1)
{
    return m_COSManager.RemoveMonster(dwArg1);
}

// 126 (0x4ED460)
BOOL CGObjPC::SetInsDungeonInfo(DWORD dwArg1, DWORD dwArg2)
{
    return QuestMgr_SetInsDungeonInfo(&m_QuestManager, dwArg1, dwArg2);
}

// 127 (0x4ED470)
int CGObjPC::GetInsDungeonInfo(DWORD dwArg1)
{
    return QuestMgr_GetInsDungeonInfo(&m_QuestManager, dwArg1);
}

// 128 (0x4ED480)
BOOL CGObjPC::SetEventResultInfo(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3)
{
    return QuestMgr_SetEventResultInfo(&m_QuestManager, dwArg1, dwArg2, dwArg3);
}

// 129 (0x4ED490)
BYTE CGObjPC::GetEventResultInfo(DWORD dwArg1, DWORD dwArg2)
{
    return QuestMgr_GetEventResultInfo(&m_QuestManager, dwArg1, dwArg2);
}

// 131 (0x4ED4E0)
int CGObjPC::GetVolatileQuestData(DWORD dwArg1)
{
    // BUG(GS-710): no test of the quest data; an unknown quest gives the pointer 0x21.
    return (int)(QuestMgr_FindQuestData(&m_QuestManager, dwArg1) + 0x21);
}

// 132 (0x4ED500)
int CGObjPC::GetVolatileEventData(DWORD dwArg1)
{
    // BUG(GS-710): as slot 131 (the pointer 5).
    return (int)(QuestMgr_FindVolatileEventData(&m_QuestManager, dwArg1) + 5);
}

// 133 (0x4ED520): a spot on the object of the ID (kind 0x82 with the flag, else 2) at its place
// (the WORD +0x0A of the copy is left unset by the original). 0 without the object.
int CGObjPC::RegisterSpot_Object(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4,
                                 DWORD dwArg5)
{
    CGObjChar* pObj = Game_FindObjectByID(dwArg2);
    if (!pObj)
        return 0;
    const GOBJ_PLACE& src = GObj_Place(pObj);
    GOBJ_PLACE place;
    place.dw00 = src.dw00;
    place.dw04 = src.dw04;
    place.wRegionID = src.wRegionID;
    place.w0A = 0;
    place.x = src.x;
    place.y = src.y;
    place.z = src.z;
    BYTE byKind = 2;
    if (dwArg3)
        byKind = 0x82;
    return SpotMgr_RegisterSpot(dwArg1, &m_SpotManager, byKind, dwArg4, dwArg2, dwArg5, place);
}

// 134 (0x4ED5D0): a spot of kind 1 at the region (WORD) and the position of the arguments.
int CGObjPC::RegisterSpot_Position(DWORD dwArg1, DWORD dwArg2, DWORD dwArg3, DWORD dwArg4,
                                   DWORD dwArg5, DWORD dwArg6, DWORD dwArg7)
{
    GOBJ_PLACE place;
    place.dw00 = 0;
    place.dw04 = 0;
    place.wRegionID = (WORD)dwArg2;
    place.w0A = 0;
    place.x = *(float*)&dwArg3;
    place.y = *(float*)&dwArg4;
    place.z = *(float*)&dwArg5;
    return SpotMgr_RegisterSpot(dwArg1, &m_SpotManager, 1, 0, (BYTE)dwArg6, dwArg7, place);
}

// 135 (0x4ED640)
BOOL CGObjPC::UnregisterSpot(DWORD dwArg1)
{
    return SpotMgr_UnregisterSpot(dwArg1, &m_SpotManager);
}

// 136 (0x4ED660)
BOOL CGObjPC::UnregisterSpotByQuest(DWORD dwArg1)
{
    return SpotMgr_UnregisterSpotByQuest(&m_SpotManager, dwArg1);
}

// 155 (0x4EF030): 0x30EB with the eight bytes +0x11 of the quest data of QEVENT_GUIDE (the
// quest and its data are not tested).
void CGObjPC::RefreshEventGuideData()
{
    if (!g_pQuestManager)
        BSAssertFail();
    const BYTE* pQuest = QuestManager_FindQuestByName("QEVENT_GUIDE", g_pQuestManager);
    if (!pQuest)
        BSAssertFail();
    BYTE* pData = QuestMgr_FindQuestData(&m_QuestManager, *(const DWORD*)(pQuest + 4));
    DWORD adwGuide[2];
    adwGuide[0] = *(DWORD*)(pData + 0x11);
    adwGuide[1] = *(DWORD*)(pData + 0x15);
    CMsg* pMsg = AllocMsgForPeer(0x30EB);
    pMsg->WriteBytes(adwGuide, 8);
    SendMsgToPeer(pMsg);
}

// 165 (0x4F03B0)
void CGObjPC::ResetQuestBlock()
{
    QuestMgr_ResetQuestBlock(&m_QuestManager);
}

// 166 (0x4F03C0)
int CGObjPC::RegisterNPCInteractionBlock(DWORD dwArg1, DWORD dwArg2)
{
    return QuestMgr_RegisterNPCInteractionBlock(dwArg1, &m_QuestManager, dwArg2);
}

// 167 (0x4F03E0)
int CGObjPC::UnregisterNPCInteractionBlock(DWORD dwArg1, DWORD dwArg2)
{
    return QuestMgr_UnregisterNPCInteractionBlock(dwArg1, &m_QuestManager, dwArg2);
}

// 168 (0x4F0400)
int CGObjPC::IsInteractionAble(DWORD dwArg1)
{
    return QuestMgr_IsInteractionAble(&m_QuestManager, dwArg1);
}

// 185 (0x4ED300)
int CGObjPC::GetCurSelectedObj()
{
    return (int)GObjChar_GetFirstTarget(this);
}

// 423 (0x4ED100)
int CGObjPC::vf423(DWORD dwArg1)
{
    if (!g_pQuestManager)
        BSAssertFail();
    return QuestManager_Sub580AB0(dwArg1, g_pQuestManager);
}

// 424 (0x4ED120): the public quest count of the party; logged without a party.
void CGObjPC::vf424(DWORD dwEventID, BYTE byNext, DWORD dwShare02)
{
    if (m_pParty)
    {
        ((CParty*)m_pParty)->SetShareNext(dwEventID, byNext, dwShare02);
        return;
    }
    LogPrintf(0x2000001, "SetAddCountByPublicQuest (%d, %d, %d)", dwEventID, byNext, dwShare02);
}

// 425 (0x4ED160): the share of the party (asserted).
BOOL CGObjPC::vf425(GOBJ_PARTY_SHARE* pShare, DWORD dwEventID)
{
    if (!m_pParty)
    {
        BSAssertFail();
        return FALSE;
    }
    return ((CParty*)m_pParty)->FillShare(pShare, dwEventID);
}

void PCQuest_StoreQuestData(PC_QUEST_DATA_HEAD* pQuest)
{
    CInstanceQuest* pRecord = pQuest->pRecord;
    pRecord->SetColumn(&InstanceQuestData::QuestData1, pQuest->nQuestData1);
    pRecord = pQuest->pRecord;
    pRecord->SetColumn(&InstanceQuestData::QuestData2, pQuest->nQuestData2);
}

// ---------------------------------------------------------------------------------------------
// Part 42

// sub_5167D0 (player in esi, request pushed): the quest of the ID goes to the quest manager of
// the player (sub_571B80; no answer here).
void GObjPC_OnQuestReq5167D0(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwQuestID;
    *pMsg >> dwQuestID;
    QuestMgr_Sub571B80(&pPC->m_QuestManager, dwQuestID);
}

// sub_516870 (__thiscall player): the bits of the QWORD go into QuestData1 of the player's
// QEVENT_GUIDE quest (stored at once; 0xB1EA {1, the bits}); without the quest {2, 0x5C01}.
void GObjPC_OnEventGuideReq(CGObjPC* pPC, CMsg* pMsg)
{
    unsigned __int64 nBits;
    *pMsg >> nBits;
    CMsg* pAck = pPC->AllocMsgForPeer(0xB1EA);
    const BYTE* pQuest = QuestManager_FindQuestByName("QEVENT_GUIDE", GetSingleton_CQuestManager());
    PC_QUEST_DATA_HEAD* pData = NULL;
    if (pQuest)
        pData = (PC_QUEST_DATA_HEAD*)QuestMgr_FindQuestData(&pPC->m_QuestManager,
                                                            *(const DWORD*)(pQuest + 4));
    BYTE byResult;
    WORD wLen;
    if (pData)
    {
        pData->nQuestData1 |= nBits;
        PCQuest_StoreQuestData(pData);
        byResult = 1;
        pAck->WriteBytes(&byResult, 1);
        wLen = 8;
    }
    else
    {
        *(DWORD*)&nBits = 0x5C01;
        byResult = 2;
        pAck->WriteBytes(&byResult, 1);
        wLen = 2;
    }
    pAck->WriteBytes(&nBits, wLen);
    pPC->SendMsgToPeer(pAck);
}

// ---------------------------------------------------------------------------------------------
// Part 43: the reward selection

// sub_51B370 (__thiscall player, request pushed): {ID, count, count x item ID}: the reward items
// chosen for the quest (ID below 10000) or event reward (10000 and up) of the ID go to the NPC
// the player talks to (state 5): slot 80 (ID, 60, item, player) per item, then slot 83 with the
// running menu event or slot 81 (1, 2, player). The menu ends; 0xB515 {1}, or {2, 1} for an
// unknown ID and {2, 2} for a count other than the reward's (+5).
void GObjPC_OnRewardSelectReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwID;
    BYTE byCount;
    *pMsg >> dwID;
    *pMsg >> byCount;
    BYTE byResult = 1;
    BYTE byError = 0;
    BYTE byRewardCount;
    BOOL bFound;
    if (dwID < 10000)
    {
        if (!g_pGameReferenceData)
            BSAssertFail();
        RefQuestReward* pReward =
            RefData_FindQuestReward((CReferenceData*)g_pGameReferenceData, dwID);
        bFound = pReward != NULL;
        byRewardCount = pReward ? pReward->b05 : 0;
    }
    else
    {
        if (!g_pGameReferenceData)
            BSAssertFail();
        RefEventRewardRow* pReward =
            RefData_FindEventReward((CReferenceData*)g_pGameReferenceData, dwID);
        bFound = pReward != NULL;
        byRewardCount = pReward ? pReward->b05 : 0;
    }
    if (!bFound)
    {
        byResult = 2;
        byError = 1;
    }
    else if (byCount != byRewardCount)
    {
        byResult = 2;
        byError = 2;
    }
    else
    {
        CGObj* pNPC = GObjChar_GetFirstTarget(pPC);
        if (pNPC && pPC->m_pLifeState[6] == 5)
        {
            DWORD dwItem = 0;
            for (int i = byCount; i; --i)
            {
                *pMsg >> dwItem;
                pNPC->RaiseEvent(dwID, 60, dwItem, (DWORD)pPC);
            }
            DWORD dwMenuEvent = pPC->m_adw2018[4];
            if (dwMenuEvent)
                pNPC->RaiseEventSingle(dwMenuEvent, 2, (DWORD)pPC);
            else
                pNPC->RaiseEvent2(1, 2, pPC);
        }
    }
    GObjPC_TerminateMenu(pPC);
    CMsg* pAck = pPC->AllocMsgForPeer(0xB515);
    if (byResult == 2)
    {
        pAck->WriteBytes(&byResult, 1);
        pAck->WriteBytes(&byError, 1);
    }
    else
    {
        BYTE byOk = 1;
        pAck->WriteBytes(&byOk, 1);
    }
    pPC->SendMsgToPeer(pAck);
}
