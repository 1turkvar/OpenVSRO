// NetProcessInInterface.cpp (D:\vss-od\Silkroad\Client\client\NetProcessInInterface.cpp): the CNetProcessIn
// handlers that mostly drive interface windows.
#include "client/ClientNet.h"            // g_pClientNet: the server notice (winsock2.h before windows.h)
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
#include "SGuildVote.h"
#include "CNIFHostileGuild.h"
#include "CNIFLetter.h"
#include "CIFStoreForPackage.h"
#include "SServerNotice.h"
#include "CSOItem.h"
#include "CIFInventory.h"
#include "CGlobalDataManager.h"         // g_GlobalDataManager
#include "SCharacterDerivedStats.h"
#include <stdio.h>                      // swprintf_s
#include "CICharactor.h"
#include "CGEffSoundBody.h"             // g_pSoundBody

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
// 0x7B3EB0 (CIFNotify, index ShowNotification): the notify line pText.
extern void (__thiscall* CIFNotify_ShowNotification)(CIFWnd* pWnd, const LWString* pText);         // 0x7B3EB0
// 0x6A1D20 (CIFMainPopup): the inventory panel of the main popup.
extern CIFInventory* (__thiscall* CIFMainPopup_GetInventory)(CIFMainPopup* pPopup);             // 0x6A1D20
// 0x7B60A0 (CIFPlayerMiniInfo, index RefreshPkPenaltyTooltip): the PK tooltip of the player window (11).
extern void (__thiscall* CIFPlayerMiniInfo_RefreshPkPenaltyTooltip)(CGWnd* pPlayerMiniInfo);       // 0x7B60A0
// The NPC window (CIF_NPCWindow, interface 30) and its talk panel (CIF_NPCTalk).
class CIF_NPCTalk;
extern CIF_NPCTalk* (__thiscall* CIF_NPCWindow_GetTalk)(CIFWnd* pWnd);                      // 0x703FC0 (inline)
extern void (__thiscall* CIF_NPCTalk_ShowNpcMenu)(CIF_NPCTalk* pTalk);                     // 0x701540
extern BOOL (__thiscall* CIF_NPCTalk_HasMenu)(CIF_NPCTalk* pTalk, BYTE byMenu);            // 0x5B9180
// 0x6F9510 (CIF_NPCTalk, index ShowCountMsgBoxAndNotify): the count message box of dwCount.
extern void (__thiscall* CIF_NPCTalk_ShowCountMsgBoxAndNotify)(CIF_NPCTalk* pTalk, DWORD dwCount);  // 0x6F9510
// 0x8CBA40 (CGlobalDataManager, index NotifyKind5): the job type change notification.
extern void (__thiscall* CGlobalDataManager_NotifyKind5)(CGlobalDataManager* pData, DWORD dwJobType); // 0x8CBA40
// 0x79E350 (CGInterface, index OnEscapeCloseWnds): close the windows an escape closes.
extern void (__thiscall* CGInterface_OnEscapeCloseWnds)(CGInterface* pInterface);              // 0x79E350
class CGuildManager;                    // unported
extern CGuildManager g_guildManager;     // 0x00EEEF70
// 0x9A4450 (CGuildManager, index UpdateGuildNameColors): recolour the guild names (hostile / allied / own).
extern void (__thiscall* CGuildManager_UpdateGuildNameColors)(CGuildManager* pMgr);                 // 0x9A4450

namespace
{
    const DWORD kSystemMessageColor = 0xFFDBC99B;
    const char  kSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\NetProcessInInterface.cpp";
    const int   ASSERT_LINE_EXCHANGE_PARTNER = 1549;   // OnExchangeStarted: GetGidObjectChecked
    const int   CONTROL_PLAYER_MINI_INFO = 11;      // CGInterface child: CIFPlayerMiniInfo
    const UINT  CONTROL_SPECIALTY_STORE = 15;       // CGInterface panel: CIFStoreForPackage
    const WORD  ERROR_GUILD_INVITATION_CLOSED = 0x4C10;   // OnGuildDataRefresh: closes the invitation box
    const int   MSGBOX_GUILD_INVITATION = 15;       // CMessageBoxManager::CloseMessageBox
    const WORD  ERROR_NOT_VOTE_TIME     = 0x4C33;   // OnMasterReleaseVote: a message box instead
    const WORD  ERROR_GUILD_WAR_NO_COMPENSATION = 0x4C45;   // OnGuildWarCompensation: likewise
    const BYTE  NPC_MENU_GUILD          = 15;       // CIF_NPCTalk menus
    const BYTE  NPC_MENU_JOB_FIRST      = 20;       // the job menus 20 .. 22
    const BYTE  NPC_MENU_JOB_LAST       = 22;

    // The NPC talk menu again when the talk offers a job menu (20 .. 22; the original finds 20 in the
    // talk's menu map inline, then asks HasMenu for 21 and 22).
    void ShowNpcJobMenu()
    {
        CIF_NPCTalk* pTalk = CIF_NPCWindow_GetTalk(g_pCGInterface->GetNpcWindow());
        for ( BYTE byMenu = NPC_MENU_JOB_FIRST; byMenu <= NPC_MENU_JOB_LAST; ++byMenu )
        {
            if ( CIF_NPCTalk_HasMenu(pTalk, byMenu) )
            {
                CIF_NPCTalk_ShowNpcMenu(pTalk);
                return;
            }
        }
    }
    const BYTE  EXCHANGE_OFFER_ITEM     = 1;        // OnExchangeOwnOffer kinds
    const int   EQUIPMENT_SLOT_COUNT    = 13;       // inventory slots of the messages count the equipment
    const BYTE  SILK_RESULT_FAILURE     = 0xFF;     // OnSilkResult
    const UINT  CONTROL_NOTIFY          = 20;       // CGInterface panel: CIFNotify (inline 0x777BF0)
    const WORD  ERROR_GUILD_SECESSION_PENALTY = 0x4C3C;   // OnGuildCreated: the remaining penalty follows
    const BYTE  EXCHANGE_OFFER_GOLD     = 2;
    const BYTE  GUILD_WAR_LIST_ADD      = 0;        // OnGuildWarListChange operations
    const BYTE  GUILD_WAR_LIST_REMOVE   = 1;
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

// 0x880330 [0xB081]
void CNetProcessIn::OnExchangeStarted(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    g_pCGInterface->m_by509 = 0;                 // inline setter 0x777BD0
    if ( byResult == 1 )
    {
        DWORD dwPartnerGID = 0;
        *pMsg >> dwPartnerGID;
        CICharactor* pPartner = static_cast<CICharactor*>(
            CIGIDObject::GetGidObjectChecked(dwPartnerGID, kSourceFile, ASSERT_LINE_EXCHANGE_PARTNER));
        if ( pPartner )
            GetExchangeWnd()->SetPartner(pPartner);
        GetExchangeWnd()->SetKeepWhileHidden(1);
        g_pCGInterface->ToggleExchangeWnd(1);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(1, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8803F0 [0x3085]
void CNetProcessIn::OnExchangeRequested(CMsgStreamBuffer* pMsg)
{
    DWORD dwRequesterGID = 0;
    *pMsg >> dwRequesterGID;
    GetExchangeWnd()->SetKeepWhileHidden(1);
    g_pCGInterface->ToggleExchangeWnd(1);
}

// 0x880B10 [0xB051]
void CNetProcessIn::OnStatPointReturned(CMsgStreamBuffer* pMsg)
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
        *pMsg >> wError;
    }
}

// 0x881090 [0x30CD]
void CNetProcessIn::OnPkPenaltyPoint(CMsgStreamBuffer* pMsg)
{
    DWORD dwSeconds = 0;
    *pMsg >> dwSeconds;
    g_pLocalPlayer->SetPKPenaltyPoint(dwSeconds);
    if ( !g_pCGInterface )
        return;
    CIFPlayerMiniInfo_RefreshPkPenaltyTooltip(g_pCGInterface->GetChildById(CONTROL_PLAYER_MINI_INFO));
    if ( g_pLocalPlayer->GetAccountFlag0() )
        g_pCGInterface->ShowSystemMessageColorFormat(0xFF, kSystemMessageColor, 1, L"(Test_GM)PK Penalties:%dseconds", dwSeconds);
}

// 0x881100 [0x30CE]
void CNetProcessIn::OnDailyPkCount(CMsgStreamBuffer* pMsg)
{
    BYTE byCount = 0;
    *pMsg >> byCount;
    g_pLocalPlayer->SetDailyPK(byCount);
    if ( !g_pCGInterface )
        return;
    CIFPlayerMiniInfo_RefreshPkPenaltyTooltip(g_pCGInterface->GetChildById(CONTROL_PLAYER_MINI_INFO));
    if ( g_pLocalPlayer->GetAccountFlag0() )
        g_pCGInterface->ShowSystemMessageColorFormat(0xFF, kSystemMessageColor, 1, L"(Test_GM)PKCnt D:%d", byCount);
}

// 0x881170 [0x30D3]
void CNetProcessIn::OnTotalPkCount(CMsgStreamBuffer* pMsg)
{
    WORD wCount = 0;
    *pMsg >> wCount;
    g_pLocalPlayer->SetTotalPK(wCount);
    if ( !g_pCGInterface )
        return;
    CIFPlayerMiniInfo_RefreshPkPenaltyTooltip(g_pCGInterface->GetChildById(CONTROL_PLAYER_MINI_INFO));
    if ( g_pLocalPlayer->GetAccountFlag0() )
        g_pCGInterface->ShowSystemMessageColorFormat(0xFF, kSystemMessageColor, 1, L"(Test_GM)PKLevel L:%d", wCount);
}

// 0x881450 [0xB0D8]
void CNetProcessIn::OnQuestStarted(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        DWORD dwQuestId = 0;
        *pMsg >> dwQuestId;
        g_pSoundBody->PlayUiSound(L"snd_quest");
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
    }
}

// 0x881820 [0xB0F1]
void CNetProcessIn::OnGuildNpcMenuResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        CIF_NPCTalk_ShowNpcMenu(CIF_NPCWindow_GetTalk(g_pCGInterface->GetNpcWindow()));
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x881A70 [0xB0F9]
void CNetProcessIn::OnGuildNoticeUpdated(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(L"UIIT_MSG_GUILD_COMMON_KNOW_REMIND_UPDATE"));
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x881D00 [0xB106]
void CNetProcessIn::OnGuildVoteResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        g_charDependentData.ReadVoteResult(pMsg);
        if ( SGuildVote* pVote = g_charDependentData.FindVoteByType(0) )
            g_pCGInterface->ToggleGuildMasterElectionWnd(1, pVote->dwVoteId, pVote->dwValue0C);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(21, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x881D80 [0xB107]
void CNetProcessIn::OnResult2Error21(CMsgStreamBuffer* pMsg)
{
    ShowResult2Error(pMsg, 21);
}

// 0x881EC0 [0xB110]
void CNetProcessIn::OnHostileGuildResult(CMsgStreamBuffer* pMsg)
{
    ShowResult2Error(pMsg, 16);
    static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->GetHostileGuildWnd()->m_by78C = 0;   // setter 0x5BBF60
}

// 0x881FD0 [0xB304]
void CNetProcessIn::OnResultDwordError19(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        DWORD dwValue = 0;
        *pMsg >> dwValue;
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(19, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x882030 [0xB30B]
void CNetProcessIn::OnLetterList(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        g_charDependentData.ClearStoredEntries();
        g_charDependentData.ReadStoredEntries(pMsg);
        static_cast<CNIFLetter*>(g_pCGInterface->FindWnd177Child700())->RebuildLetterList();
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(20, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x881600 [0x30E0]
void CNetProcessIn::OnSpecialtyPrices(CMsgStreamBuffer* pMsg)
{
    CIFStoreForPackage* pStore = static_cast<CIFStoreForPackage*>(
        g_pCGInterface->m_windows.FindValueByKey(CONTROL_SPECIALTY_STORE, true));   // 0x7994B0
    BYTE byCount = 0;
    *pMsg >> byCount;
    for ( int nLeft = byCount; nLeft > 0; --nLeft )
    {
        DWORD dwRefItemId = 0;
        DWORD dwPrice = 0;
        *pMsg >> dwRefItemId;
        *pMsg >> dwPrice;
        pStore->SetItemPrice(dwRefItemId, dwPrice);
    }
}

// 0x8819E0 [0xB0F2], 0x881BD0 [0xB0FA] (two copies)
void CNetProcessIn::OnGuildNpcMenuResultChecked(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        if ( CIFWnd* pNpcWnd = g_pCGInterface->GetNpcWindow() )
        {
            if ( CIF_NPCTalk* pTalk = CIF_NPCWindow_GetTalk(pNpcWnd) )
                CIF_NPCTalk_ShowNpcMenu(pTalk);
        }
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8820B0 [0xB309]
void CNetProcessIn::OnLetterSent(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(L"UIIT_MSG_LETTER_SENDOK"));
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(20, wError, kSystemMessageColor, 0, 1);
    }
    else
    {
        return;
    }
    static_cast<CNIFLetter*>(g_pCGInterface->FindWnd177Child700())->UpdateGuildLetterButtons();
}

// 0x882130 [0xB30A]
void CNetProcessIn::OnLetterDeleted(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        BYTE byIndex = 0;
        *pMsg >> byIndex;
        g_charDependentData.RemoveStoredEntry(byIndex);
        static_cast<CNIFLetter*>(g_pCGInterface->FindWnd177Child700())->RebuildLetterList();
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(20, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x886AC0 [0xB04B]
void CNetProcessIn::OnEscapeResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    CGInterface_OnEscapeCloseWnds(g_pCGInterface);
    if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
    }
    // (The original also assigns "" to an unused local string here.)
}

// 0x881740 [0xB0E6]
void CNetProcessIn::OnPrevJobInfo(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        BYTE byJobA = 0, byJobC = 0, byJobB = 0;
        int  nValueA = 0, nValueC = 0, nValueB = 0;
        *pMsg >> byJobA;
        *pMsg >> nValueA;
        *pMsg >> byJobC;
        *pMsg >> nValueC;
        *pMsg >> byJobB;
        *pMsg >> nValueB;
        g_pCGInterface->TogglePrevJobInfoWnd(1, byJobA, nValueA, byJobB, nValueB, byJobC, nValueC);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(24, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x881890 [0xB0F8]
void CNetProcessIn::OnGuildDataRefresh(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        g_charDependentData.ReadGuildData(pMsg);
        g_charDependentData.RecomputeGuildMemberRanks();
        static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->RefreshGuildInfo();
        static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->RebuildMemberList();
        CIFMainPopup_RefreshParty(g_pCGInterface->GetMainPopup());
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        if ( wError == ERROR_GUILD_INVITATION_CLOSED )
            g_pCGInterface->GetMessageBoxManager()->CloseMessageBox(MSGBOX_GUILD_INVITATION);
        else
            g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8832A0 [0x0FFC]
void CNetProcessIn::OnServerNotice(CMsgStreamBuffer* pMsg)
{
    pMsg->m_nRead = pMsg->m_nWritten;          // the message itself is not read
    SServerNotice notice;
    notice.byType = 0;
    notice.byKind = 0;
    notice.dwValue = 0;
    g_pClientNet->GetServerNotice(&notice);
    LWString strNotice = FormatTimeNoticeMessage(&notice);
    if ( g_pCGInterface )
        g_pCGInterface->ShowSystemMessageByType(0, strNotice.c_str());
}

// 0x88A770 [0x30EF]
void CNetProcessIn::OnGuildWarListChange(CMsgStreamBuffer* pMsg)
{
    BYTE  byOperation = 0;
    DWORD dwGuildId = 0;
    *pMsg >> byOperation;
    *pMsg >> dwGuildId;
    if ( byOperation == GUILD_WAR_LIST_ADD )
        g_guildWarMap.insert(dwGuildId);
    else if ( byOperation == GUILD_WAR_LIST_REMOVE )
        g_guildWarMap.erase(dwGuildId);
}

// 0x880590 [0x3089]
void CNetProcessIn::OnExchangeOwnOffer(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    *pMsg >> byKind;
    if ( byKind == EXCHANGE_OFFER_ITEM )
    {
        CSOItem item;
        BYTE bySlot = 0;
        *pMsg >> bySlot;
        item.Read(pMsg, 1);
        GetExchangeWnd()->SetSlotItem(false, bySlot, &item);
    }
    else if ( byKind == EXCHANGE_OFFER_GOLD )
    {
        __int64 n64Gold = 0;
        *pMsg >> n64Gold;
        GetExchangeWnd()->SetSelfGold(n64Gold);
    }
}

// 0x880F80 [0x303D]
void CNetProcessIn::OnDerivedStats(CMsgStreamBuffer* pMsg)
{
    SCharacterDerivedStats* pStats = g_charDependentData.GetDerivedStats();
    *pMsg >> pStats->dwValue00;
    *pMsg >> pStats->dwValue04;
    *pMsg >> pStats->dwValue08;
    *pMsg >> pStats->dwValue0C;
    pMsg->ReadBytes(&pStats->dwValue10, 8);      // four WORDs (+0x10 .. +0x16)
    *pMsg >> pStats->dwMaxHealth;
    *pMsg >> pStats->dwMaxMana;
    *pMsg >> pStats->wStrength;
    *pMsg >> pStats->wIntellect;
    if ( !g_pLocalPlayer )
        return;
    g_pLocalPlayer->SetMaxHealth(pStats->dwMaxHealth);
    g_pLocalPlayer->SetMaxMana(pStats->dwMaxMana);
    g_pLocalPlayer->SetStrength(pStats->wStrength);
    g_pLocalPlayer->SetIntellect(pStats->wIntellect);
}

// 0x881AE0 [0xB0F6]
void CNetProcessIn::OnGuildPointsDonated(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        DWORD dwPoints = 0;
        *pMsg >> dwPoints;
        wchar_t szText[256];
        swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_GUILD_GP_SUBSCRIPION_RESULT")->c_str(), dwPoints);
        g_pCGInterface->ShowSystemMessageByType(0, szText);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8857B0 [0xB105]
void CNetProcessIn::OnMasterReleaseVote(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface, LWString(*g_TextStringManager.GetText(L"UIIT_MSG_MRELEASE_VOTING")),
                                           LWString(L"UIIT_STT_EVENTGUIDE"), 0, NULL);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        if ( wError == ERROR_NOT_VOTE_TIME )
            g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface,
                                               LWString(*g_TextStringManager.GetText(L"UIIT_MSG_MRELEASEERR_NOTVOTETIME")),
                                               LWString(L"UIIT_STT_EVENTGUIDE"), 0, NULL);
        else
            g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x885AE0 [0xB114]
void CNetProcessIn::OnGuildWarCompensation(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        DWORD dwCount = 0;
        *pMsg >> dwCount;
        CIF_NPCTalk_ShowCountMsgBoxAndNotify(CIF_NPCWindow_GetTalk(g_pCGInterface->GetNpcWindow()), dwCount);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        if ( wError == ERROR_GUILD_WAR_NO_COMPENSATION )
            g_pCGInterface->CreateSimpleMsgBox(NULL, LWString(*g_TextStringManager.GetText(L"UIIT_CTL_GUILDWAR_NOTCOMPENSATION")),
                                               LWString(L"UIIT_STT_EVENTGUIDE"), 0, NULL);
        else
            g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8890B0 [0xB0E1]
void CNetProcessIn::OnJobGuildJoined(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        BYTE  byJobType = 0;
        BYTE  byJobLevel = 0;
        DWORD dwJobData = 0;
        *pMsg >> byJobType;
        *pMsg >> byJobLevel;
        *pMsg >> dwJobData;
        g_pLocalPlayer->SetJobType(byJobType);
        g_pLocalPlayer->UpdateJobLevel(byJobLevel, dwJobData);
        ShowNpcJobMenu();
        CGlobalDataManager_NotifyKind5(&g_GlobalDataManager, byJobType);
        g_pCGInterface->ShowSystemMessageByType(5, g_TextStringManager.GetText(L"UIIT_MSG_JOBGUILD_JOIN_COMPELET")->c_str());
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(24, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x889210 [0xB0E2]
void CNetProcessIn::OnJobGuildLeft(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        g_pLocalPlayer->SetJobType(0);
        g_pLocalPlayer->UpdateJobLevel(0, 0);
        g_pLocalPlayer->SetJobAlias(LWString(L""));
        ShowNpcJobMenu();
        g_pCGInterface->ShowSystemMessageByType(5, g_TextStringManager.GetText(L"UIIT_MSG_JOBGUILD_WITHD_COMPELET")->c_str());
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(24, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x889680 [0xB103]
void CNetProcessIn::OnGuildLeft(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        CIFWnd* pNpcWnd = g_pCGInterface->GetNpcWindow();
        CIF_NPCTalk* pTalk = CIF_NPCWindow_GetTalk(pNpcWnd);
        if ( pNpcWnd->IsVisible() && CIF_NPCTalk_HasMenu(pTalk, NPC_MENU_GUILD) )
            CIF_NPCTalk_ShowNpcMenu(pTalk);
        g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface, LWString(*g_TextStringManager.GetText(L"UIIT_MSG_MLEAVE_SUCCESS")),
                                           LWString(L"UIIT_STT_EVENTGUIDE"), 0, NULL);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8806B0 [0x308C]
void CNetProcessIn::OnExchangeItems(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    BYTE  byCount = 0;
    *pMsg >> dwGID;
    *pMsg >> byCount;
    CIFExchange* pExchange = GetExchangeWnd();
    CIFInventory* pInventory = CIFMainPopup_GetInventory(g_pCGInterface->GetMainPopup());
    // The own character's list carries the inventory slot of each item (the slots are locked).
    bool bOwnList;
    if ( dwGID == g_dwLocalPlayerGID )
    {
        bOwnList = true;
        pInventory->SetAllSlotsEnabled(1);
        pExchange->ClearPartnerSlots();
    }
    else
    {
        bOwnList = false;
        pExchange->ClearSelfSlots();
    }
    for ( int nLeft = byCount; nLeft > 0; --nLeft )
    {
        int nInventorySlot = 0;
        if ( bOwnList )
        {
            BYTE bySlot = 0;
            *pMsg >> bySlot;
            nInventorySlot = static_cast<BYTE>(bySlot - EQUIPMENT_SLOT_COUNT);
            pInventory->SetSlotEnabled(nInventorySlot, 0);
        }
        BYTE byIndex = 0;
        *pMsg >> byIndex;
        CSOItem item;
        item.Read(pMsg, 1);
        item.SetSlot(nInventorySlot);
        pExchange->SetSlotItem(bOwnList, byIndex, &item);
    }
}

// 0x882E50 [0x3154]
void CNetProcessIn::OnSilkResult(CMsgStreamBuffer* pMsg)
{
    BYTE  byKind = 0;
    BYTE  byUnused = 0;
    DWORD dwAmount = 0;
    *pMsg >> byKind;
    *pMsg >> byUnused;
    *pMsg >> dwAmount;
    if ( byKind == SILK_RESULT_FAILURE )
    {
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_STRGERR_TRADE_FAILURE")->c_str());
        return;
    }
    static const wchar_t* const s_apszSilkTexts[] =
    {
        L"UIIT_STT_SILK_BUY_RESULT",          // 0
        L"UIIT_STT_SILK_BUY_CANCLE",          // 1
        L"UIIT_STT_SILK_BUY_RECEIVE",         // 2
        L"UIIT_STT_SILK_SEND_RESULT",         // 3
        L"UIIT_STT_SILK_POINT_BUY_RECEIVE",   // 4
        L"UIIT_STT_SILK_POINT_USE_RECEIVE",   // 5
    };
    if ( byKind >= sizeof(s_apszSilkTexts) / sizeof(s_apszSilkTexts[0]) )
        return;
    wchar_t szText[256];
    swprintf_s(szText, 256, g_TextStringManager.GetText(s_apszSilkTexts[byKind])->c_str(), dwAmount);
    g_pCGInterface->ShowSystemMessageByType(0, szText);
}

// 0x8852C0 [0xB0F0]
void CNetProcessIn::OnGuildCreated(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        g_charDependentData.ReadGuildData(pMsg);
        CIF_NPCTalk_ShowNpcMenu(CIF_NPCWindow_GetTalk(g_pCGInterface->GetNpcWindow()));
        static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->RefreshGuildInfo();
        static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->RebuildMemberList();
        wchar_t szText[256];
        swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_GUILD_CREATE_RESULT")->c_str(),
                   g_charDependentData.GetGuild()->strName.c_str());
        g_pCGInterface->ShowSystemMessageByType(0, szText);
        LWString strNotice(szText, wcslen(szText));
        // inline 0x777BF0: the notify window (20) shows the text.
        CIFNotify_ShowNotification(g_pCGInterface->m_windows.FindValueByKey(CONTROL_NOTIFY, true), &strNotice);
        CIFMainPopup_RefreshParty(g_pCGInterface->GetMainPopup());
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        if ( wError == ERROR_GUILD_SECESSION_PENALTY )
        {
            // The remaining penalty time: days, hours, minutes.
            DWORD dwSeconds = 0;
            *pMsg >> dwSeconds;
            DWORD dwHours = dwSeconds / 60 / 60;
            wchar_t szText[256];
            swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_GUILD_SECESSION_PENALTY")->c_str(),
                       dwHours / 24, dwHours % 24, dwSeconds / 60 % 60);
            g_pCGInterface->ShowSystemMessageByType(0, szText);
        }
        else
        {
            g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
        }
    }
}
