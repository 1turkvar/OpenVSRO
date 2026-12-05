// CNetProcessSecond.cpp: the second handler set of the game server's messages (see CNetProcessSecond.h).
#include "CNetProcessSecond.h"
#include <stdio.h>                      // swprintf_s
#include "MsgStreamBuffer.h"
#include "StringConvert.h"              // MultiToWide / MultiToLWString
#include "WStringFromQuotedLine.h"
#include "CTextStringManager.h"         // g_TextStringManager
#include "CGInterface.h"                // g_pCGInterface
#include "SInterfaceNetSenderView.h"    // g_InterfaceNetSender
#include "CNInterfaceResource.h"        // g_NInterfaceResource
#include "CGlobalDataManager.h"         // g_GlobalDataManager
#include "Data/CItemData.h"
#include "Data/CSkillData.h"
#include "CCharacterDependentData.h"    // g_charDependentData: the guild
#include "SGuildInfo.h"
#include "SGuildMember.h"
#include "CIGIDObject.h"
#include "CICUser.h"
#include "CICPlayer.h"                  // g_pLocalPlayer
#include "CSOItem.h"
#include "CIFInventory.h"
#include "CIFMainPopup.h"
#include "CIFStorageRoom.h"
#include "CIF_NPCWindow.h"
#include "CIF_NPCTalk.h"
#include "CNIFStallNetwork.h"
#include "CIFStallNetwork.h"
#include "CNIFPageManager.h"
#include "CNIFEventWord.h"
#include "CNIFLetter.h"
#include "ItemReuseDelayManager.h"
#include "SkillCoolTimeManager.h"
#include "CIFMentorMatch.h"
#include "CIFMessageBox.h"
#include "CMessageBoxManager.h"
#include "CMentorRegDataMgr.h"             // g_poolMentorRegData
#include "SMentorJoinRequest.h"
#include "Data/CCharacterData.h"           // SCharacterRecord (byCountry)
#include "gfx/gfxmainframe/FrameTime.h"     // g_dwFrameTime
#include "CNIFFreeBattlePvp.h"
#include "CNIFFreeBattlePvpSlot.h"
#include "CNIFUnderMenuBar.h"

// --- unported callees ---
class CIFAction;                        // unported
class CGuildManager;                    // unported
extern CGuildManager g_guildManager;     // 0x00EEEF70
// 0x6A2B40 (CIFAction, index StartCooldown): the cool down seconds (+0x390) and its timer 10.
extern void (__thiscall* CIFAction_StartCooldown)(CIFAction* pAction, int nSeconds);            // 0x6A2B40
// 0x6A3FB0 (CIFAction, unported): the action window's icon.
extern void (__thiscall* CIFAction_SetActionIcon)(CIFAction* pAction, int nIcon);               // 0x6A3FB0
// 0x748270 (CIFGhaCha, index ShowDrawResult): the draw outcome byResult in the gacha window.
extern void (__thiscall* CIFGhaCha_ShowDrawResult)(CIFWnd* pGhaCha, BYTE byResult);           // 0x748270
// 0x65FDA0 (CIFGuildSummonReq, index SetSummonRequest): the request's three values.
extern void (__thiscall* CIFGuildSummonReq_SetSummonRequest)(CIFWnd* pWnd, DWORD dwRequesterId,
                                                             DWORD dwGuildId, DWORD dwWaitTime); // 0x65FDA0
// CIFDelayGaugeBoard (unported; interface panel 40): the running delay gauges.
extern void  (__thiscall* CIFDelayGaugeBoard_AddDelay)(CIFWnd* pBoard, BYTE byKind, DWORD dwOperationId,
                                                       DWORD dwTime, int nArg);                    // 0x7B15A0
extern DWORD (__thiscall* CIFDelayGaugeBoard_GetOperationIdByType)(CIFWnd* pBoard, BYTE byKind);   // 0x7B1380
extern void  (__thiscall* CIFDelayGaugeBoard_RemoveDelay)(CIFWnd* pBoard, BYTE byKind);            // 0x7B1740
// CIFTradeInfoWnd (unported; interface panel 159): the quotation list and its slots.
extern void (__thiscall* CIFTradeInfoWnd_AddQuotation)(CIFWnd* pWnd, DWORD dwItemId, WORD wPrice);  // 0x56A3C0
extern void (__thiscall* CIFTradeInfoWnd_UpdateQuotationScroll)(CIFWnd* pWnd);                    // 0x5676C0
extern void (__thiscall* CIFTradeInfoWnd_FillStoreSlots)(CIFWnd* pWnd);                           // 0x5696C0
// 0x77B660 (CGInterface, index UpdateActionControllers): the group delay byGroup of the items and skills.
extern void (__thiscall* CGInterface_UpdateActionControllers)(CGInterface* pInterface, BYTE byGroup,
                                                              int nRemainTime, int nTotalTime);   // 0x77B660
// 0x9A4780 (CGuildManager, index UpdateGuildEmblems).
extern void (__thiscall* CGuildManager_UpdateGuildEmblems)(CGuildManager* pMgr, const LWString* pName, DWORD dwGuildId,
                                                           DWORD dwCrestRevision, DWORD dwUnionId,
                                                           DWORD dwUnionCrestRevision);         // 0x9A4780

namespace
{
    const DWORD kSystemMessageColor = 0xFFDBC99B;

    const BYTE  RESULT_OK               = 1;        // the result byte of most answers
    const BYTE  RESULT_ERROR            = 2;

    const int   CONTROL_DELAY_GAUGE_BOARD = 40;     // CGInterface panels (m_windows ids)
    const int   CONTROL_GUILD_SUMMON_REQ  = 132;
    const int   CONTROL_GHACHA            = 140;
    const int   CONTROL_GUILD_STORAGE     = 145;
    const int   CONTROL_TRADE_INFO        = 159;
    const DWORD NIF_STALL_NETWORK         = 150;    // CNInterfaceResource ids
    const DWORD NIF_EVENT_WORD            = 178;
    const int   STORAGE_SLOTS_PER_PAGE    = 30;     // CIFStorageRoom pages (SetItem)
    const DWORD INTERFACE_STATE_GUILD_STORAGE_OPEN = 2;   // CGInterface::m_dw644

    const BYTE  DELAY_GAUGE_OPERATION   = 1;        // CIFDelayGaugeBoard kinds
    const BYTE  DELAY_GAUGE_GUILD_SUMMON = 2;

    const BYTE  REUSE_INFO_ERROR        = 2;        // OnReuseDelayInfo kinds
    const BYTE  REUSE_INFO_CHAT         = 7;
    const BYTE  REUSE_INFO_ITEM         = 12;
    const BYTE  REUSE_ERROR_KIND_3      = 3;        // OnReuseDelayInfo error kinds
    const BYTE  REUSE_ERROR_KIND_4      = 4;
    const BYTE  REUSE_ERROR_ACTION      = 5;
    const BYTE  REUSE_ERROR_KIND_11     = 11;
    const DWORD REUSE_DELAY_KIND_29     = 29;       // CItemReuseDelayManager kinds
    const DWORD REUSE_DELAY_KIND_30     = 30;
    const int   REUSE_DELAY_KIND_29_MS  = 3600000;
    const int   REUSE_DELAY_KIND_30_MS  = 1200000;
    const DWORD TIMER_CHAT_DELAY        = 20;       // CGInterface timers
    const DWORD TIMER_ERROR_DELAY       = 21;
    const DWORD TIMER_LETTER_SEND       = 25;
    const int   INTERFACE_MESSAGE_CHAT_DELAY = 6;   // CGInterface::SendMessageByType
    const int   INTERFACE_MESSAGE_SAFE_TRADE = 11;

    const WORD  ERROR_GUILD_STORAGE_IN_USE = 0x4C48;    // OnGuildStorageOpened: the user's name follows
    const WORD  ERROR_STALL_NETWORK_CLOSED = 0x3C49;    // OnStallNetworkSearchResult: the window closes
    const WORD  STALL_ERROR_FIRST       = 1;        // OnStallNetworkBuyResult: system message 27
    const WORD  STALL_ERROR_LAST        = 5;
    const int   STALL_PAGE_GROUP        = 4;        // the page control shows the pages in groups of 4

    const BYTE  SAFE_TRADE_CANCELLED    = 0;        // OnSafeTradeState
    const BYTE  SAFE_TRADE_STARTED      = 1;
    const BYTE  SAFE_TRADE_PROGRESS     = 80;
    const BYTE  SAFE_TRADE_ERROR_COUNT_LIMIT = 65;

    const WORD  ERROR_FRPVP_ON                 = 0x8006;   // OnFreePvpCapeAnswer errors
    const WORD  ERROR_FRPVP_JOB_STATE          = 0x8007;
    const WORD  ERROR_FRPVP_OFF                = 0x8008;
    const WORD  ERROR_FRPVP_OFF_CANCEL         = 0x8009;
    const WORD  ERROR_FRPVP_CHANGE_TEAM        = 0x800A;
    const WORD  ERROR_FRPVP_CANCEL_CHANGE_TEAM = 0x800B;
    const DWORD FREE_PVP_CAPE_COUNT     = 5;        // the free-PVP capes 1 .. 5
    const BYTE  TIMER_FREE_PVP_CAPE_FIRST = 27;     // CGInterface timer of cape 1
    const BYTE  PVP_CAPE_NONE           = 0;        // CICUser::GetPvpCape
    const BYTE  PVP_CAPE_NONE_SPAWN     = 0xFF;
    const int   EFFECT_PVP_CAPE_FIRST   = (int)0x8000002C;   // CICharactor::SetAttachedEffect, cape 1
    const int   EFFECT_NAME_GUILD_WAR   = (int)0x80000028;
    const int   EFFECT_NAME_HOSTILE     = (int)0x8000001E;
    const int   ACTION_ICON_FREE_PVP_OFF = 84;      // CIFAction icons
    const int   ACTION_ICON_FREE_PVP_ON  = 85;

    const BYTE  EMBLEM_GUILD            = 1;        // OnGuildEmblemChanged kinds
    const BYTE  EMBLEM_UNION            = 2;
    const DWORD NO_EMBLEM               = (DWORD)-1;

    const int   MESSAGE_TYPE_NOTICE     = 4;        // CGInterface::ShowSystemMessageByType
    const int   SYSMSG_MENTOR_MATCH     = 29;       // CGInterface::ShowSystemMessage type of the mentor match
    const int   CONTROL_MENTOR_MATCH    = 153;      // CGInterface panel (0x7996C0)

    // The text of the UIIT_ key pszKey.
    const LWString* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey);
    }

    CIFWnd* InterfaceWindow(int nId)
    {
        return g_pCGInterface->m_windows.FindValueByKey(nId, true);
    }

    // The mentor match window, when open (inlined 0x7996C0).
    CIFMentorMatch* MentorMatchWnd()
    {
        return static_cast<CIFMentorMatch*>(InterfaceWindow(CONTROL_MENTOR_MATCH));
    }

    // The mentor match answers' result 2: a WORD text id (system message 29).
    void ShowMentorMatchError(CMsgStreamBuffer* pMsg)
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(SYSMSG_MENTOR_MATCH, wError, kSystemMessageColor, 0, 1);
    }

    // Result 2 carries a WORD text id shown as a system message of nType; other results nothing.
    void ShowResult2Error(CMsgStreamBuffer* pMsg, int nType)
    {
        BYTE byResult = 0;
        *pMsg >> byResult;
        if ( byResult != RESULT_ERROR )
            return;
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(nType, wError, kSystemMessageColor, 0, 1);
    }

    // The fortress title of byAuthority (as CCharacterDependentData::AddGuildMember): 0 none.
    void SetSiegeAuthorityTitle(SGuildMember* pMember, BYTE byAuthority)
    {
        const wchar_t* pszTitleKey = NULL;
        switch ( byAuthority )
        {
        case 0:  pMember->strSiegeAuthority = L"";                  break;
        case 1:  pszTitleKey = L"UIIT_STT_FORT_GUILD_COMMANDER";     break;
        case 2:  pszTitleKey = L"UIIT_STT_FORT_GUILD_SUBCOMMANDER";  break;
        case 4:  pszTitleKey = L"UIIT_STT_FORT_GUILD_BATTLEMANAGER"; break;
        case 8:  pszTitleKey = L"UIIT_STT_FORT_GUILD_PRODUCTMANAGER"; break;
        case 16: pszTitleKey = L"UIIT_STT_FORT_GUILD_TRAINERMANAGER"; break;
        case 32: pszTitleKey = L"UIIT_STT_FORT_GUILD_ENGINEER";      break;
        default: break;
        }
        if ( pszTitleKey )
            pMember->strSiegeAuthority = WStringFromQuotedLine(Text(pszTitleKey)->c_str());
    }

    // The user object named strName (NULL when it is none or not a user).
    CICUser* FindUserByName(const LWString& strName)
    {
        CIGIDObject* pObject = CIGIDObject::GetGidObjectByName(strName);
        if ( !pObject || !static_cast<CObj*>(pObject)->IsKindOf(&g_CICUserRuntimeClass) )
            return NULL;
        return static_cast<CICUser*>(pObject);
    }

    // RegisterPacketHandlers: the table of the original, in its insert order (a NULL handler is one of
    // the original's handlers not ported yet; its address follows).
    struct SPacketHandlerEntry
    {
        WORD wOpcode;
        CNetProcessSecond::PFN_PACKET_HANDLER pfnHandler;
    };
    const SPacketHandlerEntry kPacketHandlers[] =
    {
        { 0xB118, &CNetProcessSecond::OnGachaDrawResult },
        { 0xB119, &CNetProcessSecond::OnGachaPlayResult },
        { 0x3120, &CNetProcessSecond::OnGachaAnnounce },
        { 0x320C, &CNetProcessSecond::OnReuseDelayInfo },
        { 0x30DA, &CNetProcessSecond::OnDelayGaugeStart },
        { 0xB0DB, &CNetProcessSecond::OnDelayGaugeResult },
        { 0xB250, &CNetProcessSecond::OnGuildStorageOpened },
        { 0xB251, &CNetProcessSecond::OnGuildStorageClosed },
        { 0x3253, &CNetProcessSecond::OnGuildStorageBegin },
        { 0x3255, &CNetProcessSecond::OnAppendChunk },
        { 0x3254, &CNetProcessSecond::OnGuildStorageEnd },
        { 0xB252, &CNetProcessSecond::OnResult2SkipWord },
        { 0xB30C, &CNetProcessSecond::OnGuildLetterSent },
        { 0xB256, &CNetProcessSecond::OnGuildNickNameGranted },
        { 0x3256, &CNetProcessSecond::OnGuildNickNameChanged },
        { 0x3257, &CNetProcessSecond::OnGuildEmblemChanged },
        { 0xB258, &CNetProcessSecond::OnGuildPointsDonated },
        { 0xB259, &CNetProcessSecond::OnGuildSoldierAbilities },
        { 0xB25A, &CNetProcessSecond::OnResultError1 },
        { 0x7030, &CNetProcessSecond::OnGuildSummonRequest },
        { 0xB030, &CNetProcessSecond::OnResult2Error16 },
        { 0xB031, &CNetProcessSecond::OnGuildSummonResult },
        { 0xB461, &CNetProcessSecond::OnStallNetworkSearchResult },
        { 0xB463, &CNetProcessSecond::OnStallNetworkBuyResult },
        { 0xB462, &CNetProcessSecond::OnSkipByte },
        { 0xB47A, &CNetProcessSecond::OnMentorMatchRegistered },
        { 0xB47B, &CNetProcessSecond::OnMentorMatchModified },
        { 0xB47C, &CNetProcessSecond::OnMentorMatchDeleted },
        { 0xB47D, &CNetProcessSecond::OnMentorMatchList },
        { 0x747E, &CNetProcessSecond::OnMentorMatchJoinRequest },
        { 0xB47E, &CNetProcessSecond::OnMentorMatchJoinAnswer },
        { 0xB0FF, &CNetProcessSecond::OnFortressPositionGranted },
        { 0x3103, &CNetProcessSecond::OnFortressPositionChanged },
        { 0x385F, NULL },  // 0x895BB0
        { 0xB05D, &CNetProcessSecond::OnResult2Error31 },
        { 0x3077, &CNetProcessSecond::OnCooldownList },
        { 0xB4D4, &CNetProcessSecond::OnTradeQuotations },
        { 0x34D5, &CNetProcessSecond::OnSafeTradeState },
        { 0xB516, &CNetProcessSecond::OnFreePvpCapeAnswer },
    };
    C_ASSERT(sizeof(kPacketHandlers) / sizeof(kPacketHandlers[0]) == 39);
}

// 0x898600
CNetProcessSecond::CNetProcessSecond()
    : m_pChunkStream(NULL)
{
    RegisterPacketHandlers();
    RegisterWithCurrentProcess(1);
    m_pChunkStream = new CMsgStreamBuffer();
}

// 0x88F370 (deleting 0x88F610)
CNetProcessSecond::~CNetProcessSecond()
{
    UnregisterFromCurrentProcess();
    delete m_pChunkStream;
}

// 0x8980E0
void CNetProcessSecond::RegisterPacketHandlers()
{
    for ( size_t i = 0; i < sizeof(kPacketHandlers) / sizeof(kPacketHandlers[0]); ++i )
    {
        if ( !kPacketHandlers[i].pfnHandler )
            continue;
        m_hashHandlers.insert(LHashMap<WORD, PFN_PACKET_HANDLER>::Type::value_type(kPacketHandlers[i].wOpcode,
                                                                                   kPacketHandlers[i].pfnHandler));
    }
}

// 0x894A50
int CNetProcessSecond::ReturnZeroForArgument(void* pArg)
{
    CMsgStreamBuffer* pMsg = static_cast<CMsgStreamBuffer*>(pArg);
    LHashMap<WORD, PFN_PACKET_HANDLER>::Type::iterator it = m_hashHandlers.find(pMsg->m_wMsgID);
    if ( it == m_hashHandlers.end() )
        return 0;
    (this->*(it->second))(pMsg);
    return 1;
}

// 0x88D160 [0xB251]
void CNetProcessSecond::OnGuildStorageClosed(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        g_pCGInterface->SendNpcCloseRequest();
        // (a debug trace of the Korean "storage closed" text follows in the original; empty in release)
        return;
    }
    WORD wError = 0;
    *pMsg >> wError;
    g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
}

// 0x88D1D0 [0x3253]
void CNetProcessSecond::OnGuildStorageBegin(CMsgStreamBuffer* pMsg)
{
    m_pChunkStream->ResetCursors();
    m_pChunkStream->BeginWrite();
    __int64 nGold = 0;
    *pMsg >> nGold;
    if ( CIFStorageRoom* pStorage = static_cast<CIFStorageRoom*>(InterfaceWindow(CONTROL_GUILD_STORAGE)) )
        pStorage->SetGold(nGold);
}

// 0x88D240
void CNetProcessSecond::HandleGuildStorageItemList(CMsgStreamBuffer* pMsg)
{
    CIFStorageRoom* pStorage = static_cast<CIFStorageRoom*>(InterfaceWindow(CONTROL_GUILD_STORAGE));
    if ( !pStorage )
    {
        pMsg->m_nRead = pMsg->m_nWritten;       // the items are skipped
        return;
    }
    pStorage->ClearAllSlots();
    BYTE bySlotCount = 0;
    BYTE byItemCount = 0;
    *pMsg >> bySlotCount;
    *pMsg >> byItemCount;
    pStorage->SetSlotCount(bySlotCount);        // through the thunk 0x6CE9C0
    for ( int nLeft = byItemCount; nLeft > 0; --nLeft )
    {
        BYTE bySlot = 0;
        *pMsg >> bySlot;
        CSOItem item;
        item.m_bValid = 1;
        item.Read(pMsg, 1);
        pStorage->SetItem(bySlot / STORAGE_SLOTS_PER_PAGE, bySlot % STORAGE_SLOTS_PER_PAGE, &item);
    }
    pStorage->m_bActive = 1;                    // inline setter 0x6CC050
    pStorage->SetVisible(1);
    g_pCGInterface->m_dw644 = INTERFACE_STATE_GUILD_STORAGE_OPEN;   // inline setter 0x778C10
}

// 0x88D390 [0xB252]
void CNetProcessSecond::OnResult2SkipWord(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_ERROR )
    {
        WORD wError = 0;
        *pMsg >> wError;
    }
}

// 0x88D570 [0x30DA]
void CNetProcessSecond::OnDelayGaugeStart(CMsgStreamBuffer* pMsg)
{
    DWORD dwOperationId = 0;
    BYTE  bySeconds = 0;
    *pMsg >> dwOperationId;
    *pMsg >> bySeconds;
    CIFDelayGaugeBoard_AddDelay(InterfaceWindow(CONTROL_DELAY_GAUGE_BOARD), DELAY_GAUGE_OPERATION, dwOperationId,
                                bySeconds, 0);
}

// 0x88D5C0 [0xB0DB]
void CNetProcessSecond::OnDelayGaugeResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        DWORD dwOperationId = 0;
        *pMsg >> dwOperationId;
        if ( CIFDelayGaugeBoard_GetOperationIdByType(InterfaceWindow(CONTROL_DELAY_GAUGE_BOARD), DELAY_GAUGE_OPERATION)
             == dwOperationId )
        {
            g_pCGInterface->ShowNotificationIfNonEmpty(Text(L"UIIT_MSG_QUEST_GET_ITEM_FAILURE"));
            CIFDelayGaugeBoard_RemoveDelay(InterfaceWindow(CONTROL_DELAY_GAUGE_BOARD), DELAY_GAUGE_OPERATION);
        }
        return;
    }
    WORD wError = 0;
    *pMsg >> wError;
    g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIIT_STT_ERR_COMMON_NOT_ACCEPT")->c_str());
}

// 0x88D690 [0xB118]
void CNetProcessSecond::OnGachaDrawResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    BYTE byValue = 0;
    *pMsg >> byResult;
    *pMsg >> byValue;
    if ( byResult == RESULT_OK )
    {
        if ( CIFWnd* pGhaCha = InterfaceWindow(CONTROL_GHACHA) )
            CIFGhaCha_ShowDrawResult(pGhaCha, byValue);
        return;
    }
    g_pCGInterface->ShowSystemMessage(1, byValue, kSystemMessageColor, 0, 1);
}

// 0x88D700 [0xB119]
void CNetProcessSecond::OnGachaPlayResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    WORD wError = 0;
    *pMsg >> byResult;
    *pMsg >> wError;
    // BUG(CL-1933): the original shows text 2, not the error it read.
    if ( byResult == RESULT_ERROR )
        g_pCGInterface->ShowSystemMessage(1, 2, kSystemMessageColor, 0, 1);
}

// 0x88D750 [0xB258]
void CNetProcessSecond::OnGuildPointsDonated(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        DWORD dwPoints = 0;
        *pMsg >> dwPoints;
        wchar_t szText[256];
        swprintf_s(szText, 256, Text(L"UIIT_MSG_GUILD_GP_SUBSCRIPION_RESULT")->c_str(), dwPoints);
        g_pCGInterface->ShowSystemMessageByType(0, szText);
    }
    else if ( byResult == RESULT_ERROR )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x88D840 [0x7030]
void CNetProcessSecond::OnGuildSummonRequest(CMsgStreamBuffer* pMsg)
{
    DWORD dwRequesterId = 0;
    DWORD dwGuildId = 0;
    DWORD dwWaitTime = 0;
    *pMsg >> dwRequesterId;
    *pMsg >> dwGuildId;
    *pMsg >> dwWaitTime;
    g_pCGInterface->ToggleGuildSummonReqWnd(1);
    if ( CIFWnd* pRequest = InterfaceWindow(CONTROL_GUILD_SUMMON_REQ) )
        CIFGuildSummonReq_SetSummonRequest(pRequest, dwRequesterId, dwGuildId, dwWaitTime);
}

// 0x88D8C0 [0xB030]
void CNetProcessSecond::OnResult2Error16(CMsgStreamBuffer* pMsg)
{
    ShowResult2Error(pMsg, 16);
}

// 0x88D910 [0xB031]
void CNetProcessSecond::OnGuildSummonResult(CMsgStreamBuffer* pMsg)
{
    // CIFGuildSummonReq (unported): the wait time of the request (+0x7BC, SetSummonRequest's third value).
    struct SGuildSummonReqView { BYTE abyIFMainFrame[0x7BC]; DWORD dwWaitTime; };
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        CIFWnd* pBoard = InterfaceWindow(CONTROL_DELAY_GAUGE_BOARD);
        if ( CIFWnd* pRequest = InterfaceWindow(CONTROL_GUILD_SUMMON_REQ) )
            CIFDelayGaugeBoard_AddDelay(pBoard, DELAY_GAUGE_GUILD_SUMMON, 0,
                                        reinterpret_cast<SGuildSummonReqView*>(pRequest)->dwWaitTime, 0);
    }
    else if ( byResult == RESULT_ERROR )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(1, wError, kSystemMessageColor, 0, 1);
    }
    g_pCGInterface->ToggleGuildSummonReqWnd(0);
}

// 0x88D9C0 [0xB259]
void CNetProcessSecond::OnGuildSoldierAbilities(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        BYTE byAbilities = 0;
        *pMsg >> byAbilities;
        SGuildInfo* pGuild = g_charDependentData.GetGuild();
        if ( byAbilities )
            pGuild->bySoldierAbilities |= byAbilities;
        else
            pGuild->bySoldierAbilities = 0;
        CIF_NPCTalk* pTalk = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetTalk();
        if ( pTalk->IsVisible() )
        {
            int nIndex = 1;
            static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetTalk()->ShowGuildSoldierAbilityMenu(&nIndex);
        }
    }
    else if ( byResult == RESULT_ERROR )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x88DA80 [0xB25A]
void CNetProcessSecond::OnResultError1(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
        return;
    WORD wError = 0;
    *pMsg >> wError;
    g_pCGInterface->ShowSystemMessage(1, wError, kSystemMessageColor, 0, 1);
}

// 0x88DAD0 [0x320C]
void CNetProcessSecond::OnReuseDelayInfo(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    *pMsg >> byKind;
    if ( byKind == REUSE_INFO_CHAT )
    {
        int nSeconds = 0;
        *pMsg >> nSeconds;
        if ( nSeconds > 0 )
        {
            g_pCGInterface->AddTimer(TIMER_CHAT_DELAY, 1000 * nSeconds);
            g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_CHAT_DELAY, 0, 1, nSeconds, 0, 1, 0);
        }
        return;
    }
    if ( byKind == REUSE_INFO_ITEM )
    {
        DWORD dwItemId = 0;
        int   nValue = 0;
        *pMsg >> dwItemId;
        *pMsg >> nValue;
        if ( nValue > 0 )
            g_pCGInterface->SendMessageType14ForItem(dwItemId, nValue);
        return;
    }
    if ( byKind != REUSE_INFO_ERROR )
        return;

    BYTE byError = 0;
    *pMsg >> byError;
    int nSeconds = 0;
    switch ( byError )
    {
    case REUSE_ERROR_KIND_4:
        *pMsg >> nSeconds;
        if ( nSeconds <= 0 )
            return;
        if ( !g_pCGInterface->m_pItemReuseDelay->HasDelay(REUSE_DELAY_KIND_30) )
            g_pCGInterface->AddReuseDelayByType(REUSE_DELAY_KIND_30, REUSE_DELAY_KIND_30_MS, NULL);
        g_pCGInterface->m_pItemReuseDelay->SetRemainTime(REUSE_DELAY_KIND_30, 1000 * nSeconds);
        break;
    case REUSE_ERROR_KIND_3:
        *pMsg >> nSeconds;
        if ( nSeconds <= 0 )
            return;
        g_pCGInterface->AddReuseDelayByType(REUSE_DELAY_KIND_29, REUSE_DELAY_KIND_29_MS, NULL);
        g_pCGInterface->m_pItemReuseDelay->SetRemainTime(REUSE_DELAY_KIND_29, 1000 * nSeconds);
        break;
    case REUSE_ERROR_KIND_11:
        *pMsg >> nSeconds;
        if ( nSeconds > 0 )
        {
            g_pCGInterface->AddTimer(TIMER_ERROR_DELAY, 1000 * nSeconds);
            g_pCGInterface->m_by64B = 1;
        }
        break;
    case REUSE_ERROR_ACTION:
        *pMsg >> nSeconds;
        if ( nSeconds > 0 )
            CIFAction_StartCooldown(g_pCGInterface->GetMainPopup()->GetActionWnd(), nSeconds);
        break;
    default:
        break;
    }
}

// 0x88DCA0 [0xB461]
void CNetProcessSecond::OnStallNetworkSearchResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult != RESULT_OK )
    {
        WORD wError = 0;
        *pMsg >> wError;
        if ( wError == ERROR_STALL_NETWORK_CLOSED )
        {
            CIFStallNetwork::SetSearchRequested(0);     // inlined 0x6BC890
            CNIFStallNetwork::SetSearchRequested(0);    // inlined 0x6BC6A0
            g_pCGInterface->ToggleStallNetworkWnd(0);
        }
        g_pCGInterface->ShowSystemMessage(10, wError, kSystemMessageColor, 0, 1);
        return;
    }
    CNIFStallNetwork* pWnd = static_cast<CNIFStallNetwork*>(g_NInterfaceResource.GetInterface(NIF_STALL_NETWORK));
    if ( !pWnd )
    {
        pMsg->m_nRead = pMsg->m_nWritten;           // the entries are skipped
        return;
    }
    BYTE byEntryCount = 0;
    BYTE byPageCount = 0;
    *pMsg >> byEntryCount;
    *pMsg >> byPageCount;
    if ( !byPageCount )
        return;
    pWnd->ResizePages(byPageCount);
    const BYTE byCurrentPage = pWnd->GetCurrentPage();
    pWnd->SetPageCount(byPageCount);
    // The page control shows one group of 4 pages: in the last, incomplete group only its pages.
    const int nPage = byCurrentPage + 1;
    BYTE byShownPages = byPageCount;
    if ( nPage >= STALL_PAGE_GROUP && (byShownPages % STALL_PAGE_GROUP) != 0 && (nPage % STALL_PAGE_GROUP) != 0
         && (BYTE)(nPage / STALL_PAGE_GROUP) == byShownPages / STALL_PAGE_GROUP )
        byShownPages %= STALL_PAGE_GROUP;
    pWnd->GetPageManager()->SetPages(byCurrentPage, byShownPages);
    pWnd->GetPageManager()->SetVisible(1);
    pWnd->GetPageManager()->LayoutButtons(1);
    if ( pWnd->GetCurrentPageEntryCount() )
        pWnd->ClearCurrentPage();
    for ( int i = 0; i < byEntryCount; ++i )
        pWnd->ReceiveEntry(pMsg, i + 1);
    pWnd->RefreshPage(0);
    pWnd->SetSearchPending(0);
}

// 0x88DEC0 [0xB463]
void CNetProcessSecond::OnStallNetworkBuyResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        if ( CNIFStallNetwork* pWnd = static_cast<CNIFStallNetwork*>(g_NInterfaceResource.GetInterface(NIF_STALL_NETWORK)) )
            pWnd->OnBuySucceeded();
        else
            CIFStallNetwork::ShowBoughtItemInInventory();
    }
    else
    {
        WORD wError = 0;
        *pMsg >> wError;
        if ( wError >= STALL_ERROR_FIRST && wError <= STALL_ERROR_LAST )
            g_pCGInterface->ShowSystemMessage(27, wError, kSystemMessageColor, 0, 1);
        else
            g_pCGInterface->ShowSystemMessage(10, wError, kSystemMessageColor, 0, 1);
    }
    static_cast<CNIFEventWord*>(g_NInterfaceResource.GetInterface(NIF_EVENT_WORD))->RebuildFromInventory();
}

// 0x88DF60 [0xB462]
void CNetProcessSecond::OnSkipByte(CMsgStreamBuffer* pMsg)
{
    BYTE byValue = 0;
    *pMsg >> byValue;
}

// 0x88DF80 [0xB47C]
void CNetProcessSecond::OnMentorMatchDeleted(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        DWORD dwRegId = 0;
        *pMsg >> dwRegId;
        CMentorRegDataMgr& mentorReg = g_charDependentData.m_mentorReg;
        if ( mentorReg.GetEntry()->dwRegId == dwRegId )
            mentorReg.SetEntry(NULL);
        else if ( CMentorRegData* pPage = mentorReg.GetCurrentPageRegistrations() )
            pPage->RemoveEntry(dwRegId);
        else
            g_InterfaceNetSender.SendMentorMatchListRequest(mentorReg.m_byPage);
        if ( CIFMentorMatch* pMentorMatch = MentorMatchWnd() )
        {
            pMentorMatch->RemoveMatchId(dwRegId);
            pMentorMatch->RefreshMemberRows();
            pMentorMatch->RefreshButtonStates();
        }
        // A delete made because the camp is full (CIFMentorMatch::DeleteRegistrationIfCampFull) reports
        // its own text.
        const BYTE byPullKind = CIFMentorMatch::s_byPullDeleteKind;
        g_pCGInterface->ShowNotificationIfNonEmpty(Text(byPullKind == 1 || byPullKind == 2
                                                            ? L"UIIT_STT_TC_MACHING_PULL_DELETE"
                                                            : L"UIIT_STT_TC_MACHING_DELETE"));
        CIFMentorMatch::s_byPullDeleteKind = 0;
    }
    else if ( byResult == RESULT_ERROR )
    {
        ShowMentorMatchError(pMsg);
    }
}

// 0x88E090 [0x3077]
void CNetProcessSecond::OnCooldownList(CMsgStreamBuffer* pMsg)
{
    BYTE byItemCount = 0;
    *pMsg >> byItemCount;
    for ( int nLeft = byItemCount; nLeft > 0; --nLeft )
    {
        DWORD dwItemId = 0;
        int   nRemainTime = 0;
        *pMsg >> dwItemId;
        *pMsg >> nRemainTime;
        SItemRecord* pItem = g_GlobalDataManager.GetItemData(dwItemId);
        const BYTE byGroup = pItem->byCoolTime;
        const int  nTotalTime = (int)pItem->dwCoolTimeParamId;
        if ( byGroup )
            CGInterface_UpdateActionControllers(g_pCGInterface, byGroup, nRemainTime, nTotalTime);
        else
            g_pCGInterface->m_pItemReuseDelay->AddItemDelay(dwItemId, nRemainTime, nTotalTime);
    }
    BYTE bySkillCount = 0;
    *pMsg >> bySkillCount;
    for ( int nLeft = bySkillCount; nLeft > 0; --nLeft )
    {
        DWORD dwSkillId = 0;
        int   nRemainTime = 0;
        *pMsg >> dwSkillId;
        *pMsg >> nRemainTime;
        SSkillRecord* pSkill = g_GlobalDataManager.GetSkillData(dwSkillId);
        const BYTE byGroup = pSkill->byCoolTimeGroup;
        if ( byGroup )
            CGInterface_UpdateActionControllers(g_pCGInterface, byGroup, nRemainTime, pSkill->nActionReuseDelay);
        else
            g_pCGInterface->m_pSkillCoolTime->AddSkillCooldownWithRemaining(dwSkillId, nRemainTime);
    }
}

// 0x88E1C0 [0xB05D]
void CNetProcessSecond::OnResult2Error31(CMsgStreamBuffer* pMsg)
{
    ShowResult2Error(pMsg, 31);
}

// 0x88E210 [0xB4D4]
void CNetProcessSecond::OnTradeQuotations(CMsgStreamBuffer* pMsg)
{
    WORD wCount = 0;
    *pMsg >> wCount;
    if ( !wCount )
        return;
    for ( int nLeft = wCount; nLeft > 0; --nLeft )
    {
        DWORD dwItemId = 0;
        WORD  wPrice = 0;
        *pMsg >> dwItemId;
        *pMsg >> wPrice;
        if ( CIFWnd* pTradeInfo = InterfaceWindow(CONTROL_TRADE_INFO) )
            CIFTradeInfoWnd_AddQuotation(pTradeInfo, dwItemId, wPrice);
    }
    if ( CIFWnd* pTradeInfo = InterfaceWindow(CONTROL_TRADE_INFO) )
    {
        CIFTradeInfoWnd_UpdateQuotationScroll(pTradeInfo);
        CIFTradeInfoWnd_FillStoreSlots(pTradeInfo);
    }
}

// 0x88E690 [0x3254]
void CNetProcessSecond::OnGuildStorageEnd(CMsgStreamBuffer* /*pMsg*/)
{
    m_pChunkStream->BeginRead();
    HandleGuildStorageItemList(m_pChunkStream);
}

// 0x88EB10 [0x3255]
void CNetProcessSecond::OnAppendChunk(CMsgStreamBuffer* pMsg)
{
    m_pChunkStream->AppendRemaining(pMsg);
}

// 0x88F630 [0xB250]
void CNetProcessSecond::OnGuildStorageOpened(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        g_pCGInterface->ToggleGuildStorageRoomWnd(1);
        g_pCGInterface->GetMainPopup()->GetInventory()->CacheGuildStorageWnd();
        g_pCGInterface->ShowInventoryPanel();
        g_pCGInterface->m_by7B6 = 1;            // inline setter 0x799310
        static_cast<CIFStorageRoom*>(InterfaceWindow(CONTROL_GUILD_STORAGE))->m_dw7C8 =
            g_pCGInterface->GetSelectedObjectId();
        g_InterfaceNetSender.SendOp7252();
        // (a debug trace of the Korean "guild storage" text follows in the original; empty in release)
        return;
    }
    WORD wError = 0;
    *pMsg >> wError;
    if ( wError == ERROR_GUILD_STORAGE_IN_USE )
    {
        LString  strUser;
        LWString strWideUser;
        *pMsg >> strUser;
        MultiToWide(strUser.c_str(), &strWideUser);
        wchar_t szText[256];
        swprintf_s(szText, 256, Text(L"UIIT_MSG_GUILD_WAREHOUSE_USE")->c_str(), strWideUser.c_str());
        g_pCGInterface->ShowSystemMessageByType(0, szText);
    }
    else
    {
        g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
    }
    g_pCGInterface->SendNpcCloseRequest();
}

// 0x88F880 [0x3120]
void CNetProcessSecond::OnGachaAnnounce(CMsgStreamBuffer* pMsg)
{
    DWORD dwItemId = 0;
    WORD  wCount = 0;
    *pMsg >> dwItemId;
    *pMsg >> wCount;
    SItemRecord* pItem = g_GlobalDataManager.FindItemDataOnDemand(dwItemId)->GetRecord();
    wchar_t szText[256];
    swprintf_s(szText, 256, Text(L"UIIT_MSG_GACHA_ANNOUNCE")->c_str(),
               g_TextStringManager.GetText(pItem->strNameStrID)->c_str(), wCount);
    LWString strText(szText);
    g_pCGInterface->ShowNotificationIfNonEmpty(&strText);
}

// 0x88F9E0 [0xB256]
void CNetProcessSecond::OnGuildNickNameGranted(CMsgStreamBuffer* pMsg)
{
    LWString strNickName;
    LString  strNarrowNick;
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        DWORD dwMemberId = 0;
        *pMsg >> dwMemberId;                    // a DWORD first, overwritten by the member id
        *pMsg >> dwMemberId;
        *pMsg >> strNarrowNick;
        MultiToWide(strNarrowNick.c_str(), &strNickName);
        SGuildMember* pMember = g_charDependentData.FindGuildMember(dwMemberId);
        pMember->strNickName = strNickName;
        wchar_t szText[260];
        swprintf_s(szText, 260, Text(L"UIIT_MSG_GUILD_NAME_GRANT_RESULT")->c_str(), pMember->strName.c_str(),
                   strNickName.c_str());
        g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface, LWString(szText), LWString(L"UIIT_STT_CONFIRM_BOX"), 0, NULL);
        if ( pMember->strName == g_pLocalPlayer->GetCharName() )
        {
            if ( CICUser* pUser = FindUserByName(pMember->strName) )
                pUser->SetGrantName(strNickName);
        }
    }
    else if ( byResult == RESULT_ERROR )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x88FD00 [0xB0FF]
void CNetProcessSecond::OnFortressPositionGranted(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult != RESULT_OK )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(16, wError, kSystemMessageColor, 0, 1);
        return;
    }
    DWORD dwMemberId = 0;
    BYTE  byAuthority = 0;
    *pMsg >> dwMemberId;                        // a DWORD first, overwritten by the member id
    *pMsg >> dwMemberId;
    *pMsg >> byAuthority;
    SGuildMember* pMember = g_charDependentData.FindGuildMember(dwMemberId);
    pMember->byAuthority = byAuthority;
    SetSiegeAuthorityTitle(pMember, byAuthority);
    wchar_t szText[260];
    if ( !pMember->strSiegeAuthority.empty() )
        swprintf_s(szText, 260, Text(L"UIIT_MSG_FORT_POSITION_GRANT_COMPLETE")->c_str(), pMember->strName.c_str(),
                   pMember->strSiegeAuthority.c_str());
    else
        swprintf_s(szText, 260, Text(L"UIIT_MSG_FORT_POSITION_REMOVE_COMPLETE")->c_str(), pMember->strName.c_str());
    g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface, LWString(szText), LWString(L"UIIT_STT_CONFIRM_BOX"), 0, NULL);
    if ( pMember->strName == g_pLocalPlayer->GetCharName() )
    {
        if ( CICUser* pUser = FindUserByName(pMember->strName) )
            pUser->SetSiegeAuthority(pMember->byAuthority);
    }
}

// 0x890210 [0x3103]
void CNetProcessSecond::OnFortressPositionChanged(CMsgStreamBuffer* pMsg)
{
    DWORD   dwUnused = 0;
    LString strName;
    BYTE    byAuthority = 0;
    *pMsg >> dwUnused;
    *pMsg >> strName;
    *pMsg >> byAuthority;
    LWString strWideName = MultiToLWString(strName);
    if ( CICUser* pUser = FindUserByName(strWideName) )
        pUser->SetSiegeAuthority(byAuthority);
    if ( SGuildMember* pMember = g_charDependentData.FindGuildMemberByName(strWideName) )
    {
        pMember->byAuthority = byAuthority;
        SetSiegeAuthorityTitle(pMember, byAuthority);
    }
}

// 0x8905D0 [0x3256]
void CNetProcessSecond::OnGuildNickNameChanged(CMsgStreamBuffer* pMsg)
{
    DWORD    dwUnused = 0;
    LString  strName;
    LString  strNickName;
    LWString strWideName;
    LWString strWideNick;
    *pMsg >> dwUnused;
    *pMsg >> strName;
    *pMsg >> strNickName;
    MultiToWide(strName.c_str(), &strWideName);
    MultiToWide(strNickName.c_str(), &strWideNick);
    if ( CICUser* pUser = FindUserByName(strWideName) )
        pUser->SetGrantName(strWideNick);
    if ( SGuildMember* pMember = g_charDependentData.FindGuildMemberByName(strWideName) )
        pMember->strNickName = strWideNick;
}

// 0x8907F0 [0xB47A]
void CNetProcessSecond::OnMentorMatchRegistered(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        SMentorRegPacket packet;
        *pMsg >> packet.dwRegId >> packet.dwCampId >> packet.byRecruitKind >> packet.strMessage;
        DWORD dwValue14 = 0;
        *pMsg >> dwValue14;
        CMentorRegDataMgr& mentorReg = g_charDependentData.m_mentorReg;
        mentorReg.SetRegistration(&packet);
        mentorReg.SetEntryValue14(dwValue14);
        if ( CIFMentorMatch* pMentorMatch = MentorMatchWnd() )
        {
            pMentorMatch->RefreshMemberRows();
            pMentorMatch->RefreshButtonStates();
        }
        g_pCGInterface->ShowNotificationIfNonEmpty(Text(L"UIIT_STT_TC_MACHING_ENTRY"));
    }
    else if ( byResult == RESULT_ERROR )
    {
        ShowMentorMatchError(pMsg);
    }
}

// 0x890960 [0xB47B]
void CNetProcessSecond::OnMentorMatchModified(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        SMentorRegPacket packet;
        *pMsg >> packet.dwRegId >> packet.dwCampId >> packet.byRecruitKind >> packet.strMessage;
        g_charDependentData.m_mentorReg.SetRegistration(&packet);
        if ( CIFMentorMatch* pMentorMatch = MentorMatchWnd() )
        {
            pMentorMatch->RefreshMemberRows();
            pMentorMatch->RefreshButtonStates();
        }
        g_pCGInterface->ShowNotificationIfNonEmpty(Text(L"UIIT_STT_TC_MACHING_CORRECT"));
    }
    else if ( byResult == RESULT_ERROR )
    {
        ShowMentorMatchError(pMsg);
    }
}

// 0x890AB0 [0xB47D]
void CNetProcessSecond::OnMentorMatchList(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        BYTE byPageCount = 0;
        BYTE byPage = 0;
        BYTE byCount = 0;
        *pMsg >> byPageCount >> byPage >> byCount;
        CMentorRegDataMgr& mentorReg = g_charDependentData.m_mentorReg;
        mentorReg.SetPageInfo(byPage, byPageCount);

        const LWString strOwnName = g_pLocalPlayer->GetCharName();
        CMentorRegData* pPage = NULL;
        if ( byCount )
        {
            pPage = g_poolMentorRegData.New();                  // 0x88E2D0
            pPage->m_dwArrivalTime = g_dwFrameTime;
        }
        SMentorRegEntry entry;
        bool bOwnFound = false;
        for ( int i = 0; i < byCount; ++i )
        {
            SMentorRegPacket packet;
            LString strName;
            *pMsg >> packet.dwRegId >> packet.dwCampId >> packet.byRecruitKind >> packet.strMessage;
            *pMsg >> entry.dwCampId >> entry.byLevel >> entry.byMaxLevel >> entry.dwRefObjId >> strName;
            *pMsg >> entry.dwValue14 >> entry.byHonorLevel >> entry.dwGuardianCount >> entry.dwStudentCount;
            MultiToWide(strName.c_str(), &entry.strName);
            entry.dwRegId = packet.dwRegId;
            entry.byRecruitKind = packet.byRecruitKind;
            MultiToWide(packet.strMessage.c_str(), &entry.strMessage);
            entry.byCountry = g_GlobalDataManager.GetCharacterData(entry.dwRefObjId)->byCountry;
            // Only the first registration can be the own one; it is kept apart from the page.
            if ( i == 0 && entry.strName == strOwnName )
            {
                mentorReg.SetEntry(&entry);
                bOwnFound = true;
            }
            else if ( !bOwnFound || entry.strName != strOwnName )
            {
                pPage->AddEntry(&entry);
            }
        }
        mentorReg.SetPageRegistrations(byPage, pPage);
        if ( CIFMentorMatch* pMentorMatch = MentorMatchWnd() )
        {
            pMentorMatch->OnMatchListReceived();
            pMentorMatch->RefreshButtonStates();
        }
    }
    else if ( byResult == RESULT_ERROR )
    {
        ShowMentorMatchError(pMsg);
    }
}

// 0x88F4D0
void SMentorJoinRequest::Read(CMsgStreamBuffer* pMsg)
{
    *pMsg >> dwValue00 >> dwValue04 >> byLevel >> byMaxLevel >> dwRefObjId >> strName;
}

// 0x890FA0 [0x747E]
void CNetProcessSecond::OnMentorMatchJoinRequest(CMsgStreamBuffer* pMsg)
{
    SMentorJoinRequest request;
    *pMsg >> request.dwRequestParam1 >> request.dwRequestParam2;
    request.Read(pMsg);
    // The box reads the request at once (CIFMessageBox::SetupMessageBox); the address does not outlive
    // the call.
    g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(g_pCGInterface, CIFMessageBox::MSGBOX_PARTYMATCH_JOIN,
                                                             (DWORD)&request, 0,
                                                             MultiToLWString(request.strName));   // 0x77F0A0
}

// 0x891080 [0x34D5]
void CNetProcessSecond::OnSafeTradeState(CMsgStreamBuffer* pMsg)
{
    BYTE byState = 0;
    *pMsg >> byState;
    if ( byState == SAFE_TRADE_STARTED )
    {
        g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_SAFE_TRADE, 0, 1, 0, 0, 1, 0);
        BYTE byKind = 0;
        BYTE byValue1 = 0;
        BYTE byValue2 = 0;
        *pMsg >> byKind;
        *pMsg >> byValue1;
        *pMsg >> byValue2;
        // The progress shows unless the local player is in a dungeon (its dungeon state's first byte).
        if ( byKind == SAFE_TRADE_PROGRESS && (!g_pLocalPlayer || !g_pLocalPlayer->m_dungeonState.byUnknown0) )
        {
            wchar_t szText[255];
            swprintf_s(szText, 255, Text(L"UIIT_MSG_SAFETRADE_PROGRESS")->c_str(), byValue1, byValue2);
            LWString strText(szText);
            g_pCGInterface->ShowNotificationIfNonEmpty(&strText);
        }
    }
    else if ( byState == SAFE_TRADE_CANCELLED )
    {
        BYTE byError = 0;
        *pMsg >> byError;
        g_pCGInterface->SendMessageByType(INTERFACE_MESSAGE_SAFE_TRADE, 0, 0, 0, 0, 1, 0);
        if ( byError == SAFE_TRADE_ERROR_COUNT_LIMIT )
            g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIIT_MSG_SAFETRADE_NUMBER_ERR_LIMIT")->c_str());
    }
}

namespace
{
    // The cape check boxes of the free-PVP window (NULL without the window or its boxes).
    CNIFFreeBattlePvpSlot* FreePvpCapeButtons()
    {
        CNIFFreeBattlePvp* pFreePvp = g_pCGInterface->GetFrPvpWnd();
        return pFreePvp ? pFreePvp->GetCapeButtons() : NULL;
    }

    // The five cape checks: only cape byCape (1 .. 5; 0 none) checked.
    void SetCapeChecks(CNIFFreeBattlePvpSlot* pCapes, BYTE byCape)
    {
        pCapes->SetRedCapeChecked(byCape == 1);
        pCapes->SetGrayCapeChecked(byCape == 2);
        pCapes->SetBlueCapeChecked(byCape == 3);
        pCapes->SetWhiteCapeChecked(byCape == 4);
        pCapes->SetYellowCapeChecked(byCape == 5);
    }

    // The name effect of byFlags on pUser: guild war, else hostile, else none.
    void ApplyNameEffect(CICUser* pUser, BYTE byFlags)
    {
        if ( byFlags & CICUser::NAME_GUILD_WAR )
            pUser->SetAttachedEffect(EFFECT_NAME_GUILD_WAR);
        else if ( byFlags & CICUser::NAME_HOSTILE )
            pUser->SetAttachedEffect(EFFECT_NAME_HOSTILE);
        else
            pUser->ClearAttachedEffect();
    }

    // The action window's icon and the under-menu bar's action shortcuts.
    void SetFreePvpActionIcon(int nIcon)
    {
        CIFAction_SetActionIcon(g_pCGInterface->GetMainPopup()->GetActionWnd(), nIcon);
        g_pCGInterface->GetUnderMenuBar()->UpdateActionShortcutIcons((BYTE)nIcon);
    }

    // The own character's cape byCape (0x891250, result 1).
    void ApplyOwnPvpCape(BYTE byCape)
    {
        g_pLocalPlayer->SetPvpCape(byCape);
        CNIFFreeBattlePvpSlot* pCapes = FreePvpCapeButtons();
        if ( pCapes )
        {
            pCapes->SetCapeChecksEnabled(1);
            pCapes->m_bCapeTakenOff = 0;                                        // inline 0x5A5430
        }
        g_pCGInterface->m_dw70C = 0;                                            // inline 0x7796C0
        if ( byCape == PVP_CAPE_NONE || byCape == PVP_CAPE_NONE_SPAWN )
        {
            // The cape is off: the free-PVP action icon goes, the checks clear, the window follows the mode,
            // the name effects of the spawn come back.
            if ( !g_pLocalPlayer->IsFreePvpMode() )
                SetFreePvpActionIcon(ACTION_ICON_FREE_PVP_OFF);
            if ( (pCapes = FreePvpCapeButtons()) != NULL )
                SetCapeChecks(pCapes, 0);
            g_pCGInterface->ToggleFrPvpWnd(g_pLocalPlayer->IsFreePvpMode());
            CICUser::s_bySpawnNameFlags = (BYTE)(g_pLocalPlayer->GetNameEffects() & ~CICUser::NAME_PVP_CAPE);
            g_pLocalPlayer->ApplyHostileAndNameFlags(CICUser::s_bySpawnNameFlags);
            ApplyNameEffect(g_pLocalPlayer, CICUser::s_bySpawnNameFlags);
            g_pLocalPlayer->SetUnknown828(0);
            return;
        }
        if ( byCape > FREE_PVP_CAPE_COUNT )
        {
            g_pLocalPlayer->SetUnknown828(0);
            return;
        }
        // Cape 1 .. 5: the free-PVP action icon, the cape timer stops, only its check stays, its effect.
        if ( g_pLocalPlayer->IsFreePvpMode() == 1 )
            SetFreePvpActionIcon(ACTION_ICON_FREE_PVP_ON);
        g_pCGInterface->KillTimer((BYTE)(TIMER_FREE_PVP_CAPE_FIRST + (byCape - 1)));
        if ( (pCapes = FreePvpCapeButtons()) != NULL )
        {
            for ( int nCape = 1; nCape <= (int)FREE_PVP_CAPE_COUNT; ++nCape )
                pCapes->SetCapeRequested(nCape, FALSE);
            SetCapeChecks(pCapes, byCape);
        }
        g_pLocalPlayer->SetAttachedEffect(EFFECT_PVP_CAPE_FIRST + (byCape - 1));
        g_pLocalPlayer->SetUnknown828(0);
    }

    // The cape byCape of the user dwGID (0x891250, result 1).
    void ApplyUserPvpCape(DWORD dwGID, BYTE byCape)
    {
        // (The original does not check the object for NULL.)
        CIGIDObject* pObject = CIGIDObject::GetGidObject(dwGID);
        if ( !pObject->IsKindOf(&g_CICUserRuntimeClass) )
            return;
        CICUser* pUser = static_cast<CICUser*>(pObject);
        pUser->SetPvpCape(byCape);
        if ( byCape == PVP_CAPE_NONE || byCape == PVP_CAPE_NONE_SPAWN )
        {
            CICUser::s_bySpawnNameFlags = (BYTE)(pUser->GetNameEffects() & ~CICUser::NAME_PVP_CAPE);
            pUser->ApplyHostileAndNameFlags(CICUser::s_bySpawnNameFlags);
            ApplyNameEffect(pUser, CICUser::s_bySpawnNameFlags);
        }
        else if ( byCape <= FREE_PVP_CAPE_COUNT )
        {
            pUser->SetAttachedEffect(EFFECT_PVP_CAPE_FIRST + (byCape - 1));
        }
    }
}

// 0x891250 [0xB516] (stdcall in the original)
void CNetProcessSecond::OnFreePvpCapeAnswer(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        DWORD dwGID = 0;
        BYTE byCape = 0;
        *pMsg >> dwGID;
        *pMsg >> byCape;
        if ( g_pLocalPlayer->m_dwGID == dwGID )
            ApplyOwnPvpCape(byCape);
        else
            ApplyUserPvpCape(dwGID, byCape);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        LWString strKey;
        switch ( wError )
        {
        case ERROR_FRPVP_ON:                 strKey = L"UIIT_MGS_ERR_FRPVP_ON";                break;   // 0xDDCB88
        case ERROR_FRPVP_JOB_STATE:          strKey = L"UIIT_MGS_ERR_FRPVP_JOB_STATE";         break;   // 0xD91678
        case ERROR_FRPVP_OFF:                strKey = L"UIIT_MGS_ERR_FRPVP_OFF";               break;   // 0xD91704
        case ERROR_FRPVP_OFF_CANCEL:         strKey = L"UIIT_MGS_ERR_FRPVP_OFF_CANCEL";        break;   // 0xDDB7BC
        case ERROR_FRPVP_CHANGE_TEAM:        strKey = L"UIIT_MGS_ERR_FRPVP_CHANGE_TEAM";       break;   // 0xDDCB48
        case ERROR_FRPVP_CANCEL_CHANGE_TEAM:
            strKey = L"UIIT_MGS_ERR_FRPVP_CANCEL_CHANGE_TEAM";                                          // 0xDDB770
            g_pLocalPlayer->StartEquipCooldown(0);
            break;
        }
        wchar_t szText[128];
        swprintf_s(szText, 128, g_TextStringManager.GetText(strKey)->c_str());
        g_pCGInterface->ShowSystemMessageByType(0, szText);

        CNIFFreeBattlePvpSlot* pCapes = FreePvpCapeButtons();
        if ( pCapes )
        {
            for ( int nCape = 1; nCape <= (int)FREE_PVP_CAPE_COUNT; ++nCape )
                pCapes->SetCapeRequested(nCape, FALSE);
        }
        g_pLocalPlayer->SetUnknown828(0);
        for ( BYTE byTimer = TIMER_FREE_PVP_CAPE_FIRST; byTimer < TIMER_FREE_PVP_CAPE_FIRST + FREE_PVP_CAPE_COUNT; ++byTimer )
            g_pCGInterface->KillTimer(byTimer);
        pCapes = FreePvpCapeButtons();
        if ( pCapes )
            pCapes->SetCapeChecksEnabled(1);
        // The checks follow the cape the own character wears.
        const BYTE byCape = g_pLocalPlayer->GetPvpCape();
        if ( byCape == PVP_CAPE_NONE || byCape == PVP_CAPE_NONE_SPAWN || byCape <= FREE_PVP_CAPE_COUNT )
        {
            if ( (pCapes = FreePvpCapeButtons()) != NULL )
                SetCapeChecks(pCapes, byCape == PVP_CAPE_NONE_SPAWN ? 0 : byCape);
        }
    }
}


// 0x892C50 [0xB47E]
void CNetProcessSecond::OnMentorMatchJoinAnswer(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        BYTE byAnswer = 0;
        *pMsg >> byAnswer;
        if ( byAnswer == 1 )
            g_pCGInterface->ShowNotificationIfNonEmpty(Text(L"UIIT_STT_TC_MACHING_COMPLETE"));
        else if ( byAnswer == 0 )
            g_pCGInterface->ShowSystemMessageByType(MESSAGE_TYPE_NOTICE, Text(L"UIIT_MSG_TC_JOIN_CANCEL")->c_str());
        else if ( byAnswer == 2 )
            g_pCGInterface->ShowSystemMessageByType(MESSAGE_TYPE_NOTICE, Text(L"UIIT_MSG_TC_JOIN_NOREPLY")->c_str());
    }
    else if ( byResult == RESULT_ERROR )
    {
        ShowMentorMatchError(pMsg);
    }
    if ( CIFMentorMatch* pMentorMatch = MentorMatchWnd() )
        pMentorMatch->ShowJoinProgress(0, LString(""), LString(""));
}

// 0x895530 [0xB30C]
void CNetProcessSecond::OnGuildLetterSent(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == RESULT_OK )
    {
        BYTE byCount = 0;
        *pMsg >> byCount;
        // The recipients the server lists (name, WORD) are collected into a local map the original
        // never reads.
        LHashMap<LWString, WORD>::Type mapRecipients;
        for ( int nLeft = byCount; nLeft > 0; --nLeft )
        {
            LString  strName;
            LWString strWideName;
            WORD     wValue = 0;
            *pMsg >> strName;
            *pMsg >> wValue;
            MultiToWide(strName.c_str(), &strWideName);
            mapRecipients.insert(LHashMap<LWString, WORD>::Type::value_type(strWideName, wValue));
        }
        if ( byCount )
            return;
        g_pCGInterface->ShowNotificationIfNonEmpty(Text(L"UIIT_MSG_LETTER_SENDOK"));
    }
    else if ( byResult == RESULT_ERROR )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(20, wError, kSystemMessageColor, 0, 1);
    }
    else
    {
        return;
    }
    g_pCGInterface->KillTimer(TIMER_LETTER_SEND);
    static_cast<CNIFLetter*>(g_pCGInterface->FindWnd177Child700())->EnableSendButtons(1);
}

// 0x895810 [0x3257]
void CNetProcessSecond::OnGuildEmblemChanged(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    *pMsg >> byKind;
    if ( byKind == EMBLEM_GUILD )
    {
        DWORD    dwGuildId = 0;
        LString  strName;
        DWORD    dwCrestRevision = 0;
        LWString strWideName;
        *pMsg >> dwGuildId;
        *pMsg >> strName;
        *pMsg >> dwCrestRevision;
        MultiToWide(strName.c_str(), &strWideName);
        CGuildManager_UpdateGuildEmblems(&g_guildManager, &strWideName, dwGuildId, dwCrestRevision, NO_EMBLEM, NO_EMBLEM);
        SGuildInfo* pGuild = g_charDependentData.GetGuild();
        if ( pGuild->strName == strWideName )
            pGuild->dw08 = dwCrestRevision;
    }
    else if ( byKind == EMBLEM_UNION )
    {
        DWORD dwUnionId = 0;
        BYTE  byCount = 0;
        *pMsg >> dwUnionId;
        *pMsg >> byCount;
        LVector<LWString>::Type vecGuildNames;
        for ( int nLeft = byCount; nLeft > 0; --nLeft )
        {
            LString  strName;
            LWString strWideName;
            *pMsg >> strName;
            MultiToWide(strName.c_str(), &strWideName);
            vecGuildNames.push_back(strWideName);
        }
        DWORD dwCrestRevision = 0;
        *pMsg >> dwCrestRevision;
        if ( g_charDependentData.m_dw248 == dwUnionId )
            g_charDependentData.m_dwAllianceId = dwCrestRevision;
        for ( LVector<LWString>::Type::iterator it = vecGuildNames.begin(); it != vecGuildNames.end(); ++it )
            CGuildManager_UpdateGuildEmblems(&g_guildManager, &*it, NO_EMBLEM, NO_EMBLEM, dwUnionId, dwCrestRevision);
    }
}
