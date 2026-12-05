// NetProcessInInterface.cpp (D:\vss-od\Silkroad\Client\client\NetProcessInInterface.cpp): the CNetProcessIn
// handlers that mostly drive interface windows.
#include "CNetProcessIn.h"
#include "MsgStreamBuffer.h"
#include "CIGIDObject.h"
#include "CICUser.h"
#include "CICPlayer.h"                  // g_pLocalPlayer
#include "CGInterface.h"                // g_pCGInterface
#include "CIFCOS.h"
#include "CIFCOSInventory.h"
#include "CIFExchange.h"
#include "CIFButton.h"
#include "CCharacterDependentData.h"     // g_charDependentData: the party
#include "SPartyInfo.h"
#include "CMessageBoxManager.h"
#include "CTextStringManager.h"         // g_TextStringManager
#include "BSLib/BSDebug.h"              // BSDebugOutput
#include "CNIFGuildWnd.h"
#include "CNIFGuildWar.h"
#include "SGuildInfo.h"
#include "SGuildMember.h"

// --- unported callees ---
class CIFMainPopup;                     // unported
// 0x6A1D50 (CIFMainPopup): its second panel, the equipment window.
extern CIFWnd* (__thiscall* CIFMainPopup_GetSecondPanel)(CIFMainPopup* pPopup);                    // 0x6A1D50
// 0x6AB830 (CIFEquipment, index CopySlot7To): the equipment window's slot 7 value.
extern void (__thiscall* CIFEquipment_CopySlot7To)(CIFWnd* pEquipment, WORD wValue);              // 0x6AB830
// 0x778860 (CGInterface, index RefreshHudAfterAction): refresh the character window pages.
extern void (__thiscall* CGInterface_RefreshHudAfterAction)(CGInterface* pInterface);           // 0x778860
// 0x6AE4E0 (CIFEquipment, index ConsumeEquippedItem).
extern void (__thiscall* CIFEquipment_ConsumeEquippedItem)(CIFWnd* pEquipment, int nParam);       // 0x6AE4E0
// 0x6A1EA0 (CIFMainPopup): refresh its party panel (+0x7CC, CIFParty::RefreshParty 0x6D6640).
extern void (__thiscall* CIFMainPopup_RefreshParty)(CIFMainPopup* pPopup);                         // 0x6A1EA0
class CGuildManager;                    // unported
extern CGuildManager g_guildManager;     // 0x00EEEF70
// 0x9A4450 (CGuildManager, index UpdateGuildNameColors): recolour the guild names (hostile / allied / own).
extern void (__thiscall* CGuildManager_UpdateGuildNameColors)(CGuildManager* pMgr);                 // 0x9A4450

namespace
{
    const DWORD kSystemMessageColor = 0xFFDBC99B;
    const UINT  CONTROL_COS         = 120;      // CGInterface panel: CIFCOS
    const UINT  CONTROL_EXCHANGE    = 26;       // CGInterface panel: CIFExchange
    const WORD  ERROR_PARTY_JOIN_CANCELLED = 0x2C10;   // OnJoinPartyAck: closes the invitation box instead
    const int   MSGBOX_PARTY_INVITATION    = 6;        // CMessageBoxManager::CloseMessageBox
    const BYTE  ACTION_LOCK_MODE    = 2;        // CGInterface::m_by620 values from 2 keep the action flag

    CIFExchange* GetExchangeWnd()
    {
        return static_cast<CIFExchange*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_EXCHANGE, true));
    }
    const BYTE  QUEST_STATE_REMOVED = 1;        // CICPlayer::UpdateQuestState kind

    // Result 2 carries a WORD text id shown as a system message of nType; other results nothing.
    void ShowResult2Error(CMsgStreamBuffer* pMsg, int nType)
    {
        BYTE byResult = 0;
        *pMsg >> byResult;
        if ( byResult != 2 )
            return;
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(nType, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x880010 [0xB060]
void CNetProcessIn::OnCreatePartyAck(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    BSDebugOutput("OnCreatePartyAck[%d]", byResult);
    g_pCGInterface->m_by509 = 0;                 // inline setter 0x777BD0
    if ( byResult == 1 )
    {
        DWORD dwPartyNumber = 0;
        *pMsg >> dwPartyNumber;
        g_charDependentData.GetParty()->dw18 = dwPartyNumber;
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(2, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8800B0 [0xB062]
void CNetProcessIn::OnInvitePartyMemberAck(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    BSDebugOutput("OnInvitePartymemberAck[%d]", byResult);
    if ( byResult == 2 )
    {
        g_pCGInterface->m_by509 = 0;
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(2, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x880120 [0xB067]
void CNetProcessIn::OnJoinPartyAck(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    BSDebugOutput("OnJoinPartyAck[%d]", byResult);
    if ( g_charDependentData.IsLocalPartyLeader() )
        g_pCGInterface->m_by509 = 0;
    if ( byResult == 1 )
    {
        DWORD dwPartyNumber = 0;
        *pMsg >> dwPartyNumber;
        g_charDependentData.GetParty()->dw18 = dwPartyNumber;
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        if ( wError == ERROR_PARTY_JOIN_CANCELLED )
            g_pCGInterface->GetMessageBoxManager()->CloseMessageBox(MSGBOX_PARTY_INVITATION);
        else
            g_pCGInterface->ShowSystemMessage(2, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x880430 [0xB082]
void CNetProcessIn::OnExchangePartnerLocked(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        GetExchangeWnd()->SetPartnerLocked(1);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(1, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8804A0 [0xB083]
void CNetProcessIn::OnExchangeConfirmed(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    GetExchangeWnd()->SetConfirmed(1);
    if ( byResult == 1 )
    {
        GetExchangeWnd()->m_pConfirmButton->SetEnabled(false);     // inline 0x7B22F0
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(1, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x880520 [0xB084]
void CNetProcessIn::OnExchangeClosed(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        GetExchangeWnd()->CIFWnd::CloseWindow();     // a direct call in the original
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(1, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x880970 [0x30E8]
void CNetProcessIn::OnCosGrade(CMsgStreamBuffer* pMsg)
{
    BYTE byGrade = 0;
    *pMsg >> byGrade;
    g_pLocalPlayer->m_byUnknown50E = byGrade;     // inline setter 0x9C7A70
    CIFCOS* pCosWnd = static_cast<CIFCOS*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_COS, true));
    if ( pCosWnd && pCosWnd->GetInventoryWnd() )
        pCosWnd->GetInventoryWnd()->SetGradeStars(byGrade);
}

// 0x8809D0 [0xB05A]
void CNetProcessIn::OnResult2Error13(CMsgStreamBuffer* pMsg)
{
    ShowResult2Error(pMsg, 13);
}

// 0x880A70 [0xB03F]
void CNetProcessIn::OnResultError13(CMsgStreamBuffer* pMsg)
{
    ShowResultError(pMsg, 13);
}

// 0x880AC0 [0xB050]
void CNetProcessIn::OnStatPointUsed(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        --g_pLocalPlayer->m_wStatPoints;
        CGInterface_RefreshHudAfterAction(g_pCGInterface);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;                         // dropped
    }
}

// 0x880B60 [0xB074]
void CNetProcessIn::OnActionLockMode(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    BYTE byMode = 0;
    *pMsg >> byResult;
    *pMsg >> byMode;
    g_pCGInterface->m_by620 = byMode;           // inline setter 0x778C30
    if ( byMode < ACTION_LOCK_MODE )
        g_pCGInterface->SetActionFlag(0);
    if ( byResult == 3 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(25, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x881280 [0x30D7]
void CNetProcessIn::OnQuestRemoved(CMsgStreamBuffer* pMsg)
{
    DWORD dwQuestId = 0;
    *pMsg >> dwQuestId;
    g_pLocalPlayer->UpdateQuestState(QUEST_STATE_REMOVED, dwQuestId, NULL);
}

// 0x8814B0 [0xB0D9]
void CNetProcessIn::OnQuestAbortResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        DWORD dwQuestId = 0;
        *pMsg >> dwQuestId;                      // dropped
        return;
    }
    if ( byResult != 2 )
        return;
    BYTE byError = 0;
    *pMsg >> byError;
    if ( byError == 4 )
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_SR_ABORT_QUEST_ERROR_NOT_ALLOWED")->c_str());
    else if ( byError == 5 )
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_STT_QUEST_GIVEUP_1")->c_str());
}

// 0x881570 [0xB515]
void CNetProcessIn::OnQuestRewardResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult != 2 )
        return;
    BYTE byError = 0;
    *pMsg >> byError;
    if ( byError == 2 )
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_STT_QUESTREWARD_ERROR")->c_str());
}

// 0x881670 [0x30EB]
void CNetProcessIn::OnSkipDword(CMsgStreamBuffer* pMsg)
{
    DWORD dwUnused = 0;
    *pMsg >> dwUnused;
}

// 0x881950 [0xB0F3]
void CNetProcessIn::OnResult2Error16ClearWait(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult != 2 )
        return;
    g_pCGInterface->m_by509 = 0;                 // inline setter 0x777BD0
    WORD wError = 0;
    *pMsg >> wError;
    g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
}

// 0x8819B0 [0x3100]
void CNetProcessIn::OnGuildDataReleased(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    *pMsg >> dwGID;
    static_cast<CICUser*>(CIGIDObject::GetGidObject(dwGID))->ReleaseGuildData();
}

// 0x881F30 [0xB112]
void CNetProcessIn::OnResult2Error16(CMsgStreamBuffer* pMsg)
{
    ShowResult2Error(pMsg, 16);
}

// 0x882280 [0x3201]
void CNetProcessIn::OnEquipmentSlot7(CMsgStreamBuffer* pMsg)
{
    WORD wValue = 0;
    *pMsg >> wValue;
    CIFWnd* pEquipment = CIFMainPopup_GetSecondPanel(g_pCGInterface->GetMainPopup());
    CIFEquipment_CopySlot7To(pEquipment, wValue);
    CIFEquipment_ConsumeEquippedItem(pEquipment, 0);
}

// 0x882DE0 [0x3153]
void CNetProcessIn::OnInterfaceValues4AC(CMsgStreamBuffer* pMsg)
{
    DWORD dwA = 0;
    DWORD dwB = 0;
    DWORD dwC = 0;
    *pMsg >> dwA;
    *pMsg >> dwB;
    *pMsg >> dwC;
    g_pCGInterface->SetValues4AC(dwA, dwB, dwC);
}

// 0x885550
void CNetProcessIn::ApplyGuildInfoBlock(CMsgStreamBuffer* pMsg)
{
    g_charDependentData.ClearAllGuildData();
    g_charDependentData.ReadGuildData(pMsg);
    static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->RefreshGuildInfo();
    static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->RebuildMemberList();
    CIFMainPopup_RefreshParty(g_pCGInterface->GetMainPopup());

    SGuildInfo* pGuild = g_charDependentData.GetGuild();
    SGuildMember* pMember = g_charDependentData.FindGuildMemberByName(g_pLocalPlayer->GetCharName());
    if ( !pGuild->strName.empty() )
    {
        g_pLocalPlayer->SetGuildByName(&pGuild->strName, pGuild->dwGuildId, pGuild->dw08,
                                       g_charDependentData.m_dw248, g_charDependentData.m_dwAllianceId);
        if ( !pMember->strNickName.empty() )
            g_pLocalPlayer->SetGrantName(pMember->strNickName);
        if ( pMember->byAuthority )
            g_pLocalPlayer->SetSiegeAuthority(pMember->byAuthority);
    }
    g_charDependentData.RecomputeGuildMemberRanks();
    if ( CNIFGuildWar* pGuildWar = static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->GetGuildWarWnd() )
        pGuildWar->SortContributions(0);
    if ( g_charDependentData.GetPendingVoteValue() )
    {
        g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface,
                                           LWString(*g_TextStringManager.GetText(L"UIIT_CTL_MASTERRELEASE_NOTICE")),
                                           LWString(L"UIIT_STT_EVENTGUIDE"), 0, NULL);
    }
    CGuildManager_UpdateGuildNameColors(&g_guildManager);
}
