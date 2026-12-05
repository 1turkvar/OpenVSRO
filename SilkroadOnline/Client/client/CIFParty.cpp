#include "CIFParty.h"
#include "CIFPartySlot.h"
#include "CIFStatic.h"
#include "CIFGauge.h"
#include "CIFButton.h"
#include "CIFSelectableArea.h"
#include "CIFMainPopup.h"                       // GetActionWnd
#include "CBufRender.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CCharacterDependentData.h"            // g_charDependentData, GetKindredIconPath
#include "SPartyInfo.h"
#include "SPartyMember.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "SInterfaceNetSenderView.h"            // g_InterfaceNetSender
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEADD0 (registered at 0xD6D150): "CIFParty", sizeof 0x3B4, base CIFWnd.
SGWndRuntimeClass g_CIFPartyRuntimeClass("CIFParty", CIFParty::CreateObject, CIFParty::DestroyObject,
                                         &g_CIFWndRuntimeClass, sizeof(CIFParty), 0);

// 0xDA8E90: the CIFParty message map, walked by the unported dispatcher.
extern BYTE g_CIFPartyMessageMap_DA8E90;

// --- unported callees ---
class CIFAction;
// CIFQuickPartyWnd / CIFQuickPartySlot (the quick party bar): the slots follow the party; the slot of
// a member, its face render.
extern void        (__thiscall* CIFQuickPartyWnd_RefreshQuickPartySlots)(CIFWnd* pQuickParty);            // 0x6DAE90
extern CIFWnd*     (__thiscall* CIFQuickPartyWnd_FindSlotByPlayerId)(CIFWnd* pQuickParty, DWORD dwPlayerId); // 0x6DAB10
extern CBufRender* (__thiscall* CIFQuickPartySlot_GetFaceRender)(CIFWnd* pSlot);                       // 0x6D7F30
// CIFPlayerMiniInfo (interface window 11, unported): the render buffer of the local character's face.
extern CBufRender* (__thiscall* CIFPlayerMiniInfo_GetFaceRender)(CGWnd* pMiniInfo);                    // 0x7B5410
// CIFAction (main popup panel 74, unported): the tooltip text of an action (copied from CNIFUnderMenuBar).
extern const LWString* (__thiscall* CIFAction_GetActionTooltip)(CIFAction* pAction, DWORD dwActionId); // 0x6A4760
// CIFSetPartyMode (the party-mode dialog, unported): its modes (0 share / 1 own for experience and
// items) and the anyone-may-join check.
extern SGWndRuntimeClass g_CIFSetPartyModeRuntimeClass;                                              // 0x00EEAE50
extern void (__thiscall* CIFSetPartyMode_SetPartyDistributionModes)(CIFWnd* pDlg, int nExpMode, int nItemMode); // 0x6DB770
extern void (__thiscall* CIFSetPartyMode_SetAutoJoin)(CIFWnd* pDlg, DWORD bAutoJoin);                  // 0x6DB7B0
extern int  (__thiscall* CIFSetPartyMode_GetExperienceMode)(CIFWnd* pDlg);                             // 0x6DB7C0
extern int  (__thiscall* CIFSetPartyMode_GetItemMode)(CIFWnd* pDlg);                                   // 0x6DB7E0
extern BYTE (__thiscall* CIFSetPartyMode_IsAutoJoinEnabled)(CIFWnd* pDlg);                             // 0x6DB800

namespace
{
    const char* const s_szLayout      = "resinfo\\ifparty.txt";
    const char* const s_szFacePic     = "interface\\party\\pt_face.ddj";
    const char* const s_szHPPic       = "interface\\party\\pt_hp.ddj";
    const char* const s_szMPPic       = "interface\\party\\pt_mp.ddj";
    const char* const s_szHPDisabled  = "interface\\party\\pt_hp_disable.ddj";
    const char* const s_szMPDisabled  = "interface\\party\\pt_mp_disable.ddj";
    const int   WND_PLAYER_MINI_INFO  = 11;         // CGInterface child: CIFPlayerMiniInfo
    const int   WND_TARGET            = 16;         // CGInterface panel whose +0x36C dword is read
    const DWORD ACTION_PARTY_MATCH    = 1016;       // CIFAction id of the party-match toggle
    const DWORD STYLE_TOOLTIP         = 0x80;
    const int   ALIGN_LEFT            = 0;          // CTextBoard::SetLayoutValue1
    const int   ALIGN_CENTRE          = 1;
    const BOOL  KINDRED_ICON_SMALL    = 1;
    const int   MAX_PARTY_MEMBERS     = 8;

    const DWORD COLOR_GREY            = 0xFF999999;
    const DWORD COLOR_DISABLED        = 0xFFA79B7A;
    const DWORD COLOR_NAME            = 0xFFFFE194;
    const DWORD COLOR_MODE_TEXT       = 0xFFF0D9A5;
    const DWORD COLOR_DIALOG          = 0xFFFFFF94;
    const DWORD COLOR_BUTTON          = 0xFFFFF5DA;

    // 0x778120 (inline CGInterface getter): the dword at +0x36C of interface panel 16 (non-zero: a
    // character is selected for the party requests).
    struct STargetWnd16View { BYTE abyIFWnd[0x36C]; DWORD dwValue; };
    DWORD GetTargetWndValue()
    {
        return reinterpret_cast<STargetWnd16View*>(
            g_pCGInterface->m_windows.FindValueByKey(WND_TARGET, true))->dwValue;
    }

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    float Ratio(int nValue, int nMax)
    {
        return (float)((double)nValue / (double)nMax);
    }
}

// 0x6D5920
CIFParty::CIFParty()   // : CIFWnd() (0x654520)
    : m_pSettingsDlg(NULL)
{
    // The control pointers are set by OnCreate.
}

// 0x6D6560 (scalar deleting 0x6D6FA0, CTextBoard thunk 0x6D5B20): the face picture taken by OnCreate
// is released by name, then ~CIFWnd (0x653720).
CIFParty::~CIFParty()
{
    ReleaseCachedTextureByName(LString(s_szFacePic));
}

// 0x6D5B40
CIFParty* CIFParty::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFParty));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFParty();
}

// 0x6D58A0
void CIFParty::DestroyObject(CIFParty* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFParty();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6D5950)
void* CIFParty::GetClassMetadataAddress()
{
    return &g_CIFPartyRuntimeClass;
}

// slot 1 (0x6D5B30): the dword at record+0x0C (0xEEADDC).
int CIFParty::GetClassMetadataValue()
{
    return (int)g_CIFPartyRuntimeClass.pParent;
}

// slot 3 (0x6D58D0)
void* CIFParty::GetSharedDispatchMetadata()
{
    return &g_CIFPartyMessageMap_DA8E90;
}

// slot 4 (0x6D58E0)
int CIFParty::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)pId;
    for ( int i = 0; i < MEMBER_ROW_COUNT; ++i )
    {
        if ( m_apMemberSlots[i] && nId == m_apMemberSlots[i]->GetControlId() )
            return CONTROL_MEMBER_ROW;
    }
    return -1;
}

// slot 10 (0x6D6FC0)
char CIFParty::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pFace        = reinterpret_cast<CIFSelectableArea*>(m_resource.FindValueByKey(CONTROL_FACE, true));
    m_pLeaveButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_LEAVE, true));
    m_pFrame       = m_resource.FindValueByKey(CONTROL_FRAME, true);
    m_pLevel       = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_LEVEL, true));
    m_pName        = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_NAME, true));
    m_pGuildName   = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_GUILD, true));
    m_pHPGauge     = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_HP, true));
    m_pMPGauge     = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_MP, true));
    m_pIconFrame   = m_resource.FindValueByKey(CONTROL_ICON_FRAME, true);
    m_pKindred     = m_resource.FindValueByKey(CONTROL_KINDRED, true);
    m_pLeaveButton->SetText(Text(L"UIIT_STT_PARTY_DISSOLVE"));
    m_pLeaveButton->SetEnabled(false);
    for ( int i = 0; i < MEMBER_ROW_COUNT; ++i )
        m_apMemberSlots[i] = static_cast<CIFPartySlot*>(m_resource.FindValueByKey(CONTROL_MEMBER_ROW + i, true));
    m_pFace->m_pSelectedTexture = AcquireCachedTextureByName(LString(s_szFacePic));
    m_pFace->SetVisible(0);

    LWString strTooltip = *g_TextStringManager.GetText(L"UIIT_STT_TOGGLE_PARTYMATCH");
    m_resource.FindValueByKey(CONTROL_PARTY_MATCH, true)->SetTooltipText(&strTooltip);
    m_resource.FindValueByKey(CONTROL_PARTY_MATCH, true)->AddStyle(STYLE_TOOLTIP);
    UpdatePartySettingText();
    ClearParty();
    return 1;
}

// slot 12 (0x6D5CA0)
void CIFParty::UpdateChildrenAndOrder()
{
    if ( !IsVisible() )
        return;
    if ( g_charDependentData.IsLocalPartyLeader() )
    {
        CICPlayer* pPlayer = g_pLocalPlayer;
        if ( pPlayer )
        {
            // The unsigned values convert as unsigned (the original's 2^32 fix-up).
            const DWORD dwMaxHealth = pPlayer->m_dwMaxHealth;
            const DWORD dwHealth = pPlayer->GetClampedHealth() >= dwMaxHealth ? pPlayer->m_dwMaxHealth
                                                                             : pPlayer->GetClampedHealth();
            m_pHPGauge->m_fTarget = (float)dwHealth / (float)pPlayer->m_dwMaxHealth;
            DWORD dwMana = pPlayer->m_dwMana;
            const DWORD dwMaxMana = pPlayer->m_dwMaxMana;
            if ( dwMana >= dwMaxMana )
                dwMana = dwMaxMana;
            m_pMPGauge->m_fTarget = (float)dwMana / (float)dwMaxMana;
            m_pHPGauge->m_fCurrent = m_pHPGauge->m_fTarget;
            m_pMPGauge->m_fCurrent = m_pMPGauge->m_fTarget;
            if ( CGWnd* pMiniInfo = g_pCGInterface->GetChildById(WND_PLAYER_MINI_INFO) )
                m_pFace->SetTexture(CIFPlayerMiniInfo_GetFaceRender(pMiniInfo)->m_pTexture);
        }
    }
    else if ( g_charDependentData.IsPartyActive() )
    {
        if ( SPartyInfo* pParty = g_charDependentData.GetParty() )
        {
            CIFWnd* pQuickSlot = CIFQuickPartyWnd_FindSlotByPlayerId(g_pCGInterface->GetQuickPartyWnd(),
                                                                     pParty->dwLeaderId);
            if ( pQuickSlot )
                m_pFace->SetTexture(CIFQuickPartySlot_GetFaceRender(pQuickSlot)->m_pTexture);
        }
    }

    LWString strTooltip;
    strTooltip.assign(*CIFAction_GetActionTooltip(g_pCGInterface->GetMainPopup()->GetActionWnd(),
                                                   ACTION_PARTY_MATCH), 0, LWString::npos);
    m_resource.FindValueByKey(CONTROL_PARTY_MATCH, true)->SetTooltipText(&strTooltip);
}

// 0x6D5970 (control 20)
void CIFParty::OnInviteButton()
{
    if ( !g_charDependentData.IsPartyActive() && GetTargetWndValue() )
        g_InterfaceNetSender.SendPartyCreateRequest(0);
    // SPartyInfo::dw08 1: anyone of the party may invite.
    if ( (g_charDependentData.IsLocalPartyLeader() || g_charDependentData.GetParty()->dw08)
         && GetTargetWndValue() && g_charDependentData.IsPartyActive() )
        g_InterfaceNetSender.SendPartyInviteRequest(0);
}

// 0x6D59F0 (control 22)
void CIFParty::OnPartyMatchButton()
{
    g_pCGInterface->TogglePartyMatchWnd(1);
}

// 0x6D5A00 (control 48)
void CIFParty::OnLeaveButton()
{
    if ( g_charDependentData.IsPartyActive() )
        g_InterfaceNetSender.SendPartyLeaveRequest();
}

// 0x6D5A40 (control 30)
void CIFParty::OnMemberButton()
{
    if ( !g_charDependentData.IsLocalPartyLeader() )
    {
        OnLeaveButton();
        return;
    }
    const int nSenderId = CGWnd::GetMessageSenderControlId();
    for ( int i = 0; i < MEMBER_ROW_COUNT; ++i )
    {
        if ( nSenderId == m_apMemberSlots[i]->GetControlId() )
        {
            // The row i shows the member of window slot i + 1 (slot 0 is the leader's head).
            SPartyMember* pMember = g_charDependentData.FindPartyPlayerByIndex(i + 1);
            g_InterfaceNetSender.SendPartyBanRequest(pMember->dwPlayerId);
            return;
        }
    }
}

// 0x6D5AB0
void CIFParty::SetSettingsButtonEnabled(BYTE bEnabled)
{
    CIFButton* pButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_SETTINGS, true));
    if ( pButton )
        pButton->SetEnabled(bEnabled != 0);
}

// 0x6D5AF0
void CIFParty::DestroySettingsDialog()
{
    if ( m_pSettingsDlg )
    {
        CGWnd::ScheduleWindowDelete(m_pSettingsDlg);
        m_pSettingsDlg = NULL;
    }
}

// The party information text (control 1), shared by UpdatePartySettingText and OpenSettingsDialog.
void CIFParty::UpdatePartyInfoText()
{
    CIFWnd* pInfo = m_resource.FindValueByKey(CONTROL_INFO, true);
    if ( g_charDependentData.GetParty()->dw08 == 1 )
    {
        const LWString strInfo = *g_TextStringManager.GetText(L"UIIT_STT_PARTY_INFO") + L" ("
                               + *g_TextStringManager.GetText(L"UIIT_STT_PARTY_JOIN_ANYONE") + L")";
        pInfo->SetText(strInfo.c_str());
    }
    else
    {
        pInfo->SetText(Text(L"UIIT_STT_PARTY_INFO"));
    }
}

// 0x6D5EF0
void CIFParty::UpdatePartySettingText()
{
    // SPartyInfo::dw00 / dw04: the experience / items are shared (non-zero) or kept.
    LWString strExp;
    LWString strItem;
    strExp.assign(*g_TextStringManager.GetText(g_charDependentData.GetParty()->dw00 ? L"UIIT_STT_PARTY_EXP_SHARE"
                                                                                    : L"UIIT_STT_PARTY_EXP_SELF"),
                  0, LWString::npos);
    strItem.assign(*g_TextStringManager.GetText(g_charDependentData.GetParty()->dw04 ? L"UIIT_STT_PARTY_ITEM_SHARE"
                                                                                     : L"UIIT_STT_PARTY_ITEM_SELF"),
                   0, LWString::npos);
    m_resource.FindValueByKey(CONTROL_EXP_MODE, true)->SetText(strExp.c_str());
    m_resource.FindValueByKey(CONTROL_ITEM_MODE, true)->SetText(strItem.c_str());
    UpdatePartyInfoText();
}

// 0x6D61E0
void CIFParty::OpenSettingsDialog()
{
    RECT rcDialog = { 32, 85, 300, 200 };   // {x, y, cx, cy}
    m_pSettingsDlg = static_cast<CIFWnd*>(CGWnd::CreateWnd(GetParent(), &g_CIFSetPartyModeRuntimeClass,
                                                           &rcDialog, CONTROL_SETTINGS_DLG, 0));
    m_pSettingsDlg->AddToTopLevelList();

    // The dialog's modes: 0 share, 1 own (the settings hold 1 for shared). The original leaves the
    // mode unset for any other setting value.
    SPartyInfo* pParty = g_charDependentData.GetParty();
    const int nExpMode  = pParty->dw00 == 0 ? 1 : 0;
    const int nItemMode = pParty->dw04 == 0 ? 1 : 0;
    UpdatePartyInfoText();
    CIFSetPartyMode_SetPartyDistributionModes(m_pSettingsDlg, nExpMode, nItemMode);
    CIFSetPartyMode_SetAutoJoin(m_pSettingsDlg, g_charDependentData.GetParty()->dw08);
}

// 0x6D6470 (message 200)
int CIFParty::OnSettingsDialogClosed(int /*wParam*/, int lParam)
{
    if ( !m_pSettingsDlg )
        return 1;
    if ( lParam == 1 )
    {
        const int  nExpMode  = CIFSetPartyMode_GetExperienceMode(m_pSettingsDlg);
        const int  nItemMode = CIFSetPartyMode_GetItemMode(m_pSettingsDlg);
        const BYTE bAutoJoin = CIFSetPartyMode_IsAutoJoinEnabled(m_pSettingsDlg);
        if ( nExpMode == 0 )
            g_charDependentData.GetParty()->dw00 = 1;
        else if ( nExpMode == 1 )
            g_charDependentData.GetParty()->dw00 = 0;
        if ( nItemMode == 0 )
            g_charDependentData.GetParty()->dw04 = 1;
        else if ( nItemMode == 1 )
            g_charDependentData.GetParty()->dw04 = 0;
        g_charDependentData.GetParty()->dw08 = bAutoJoin ? 1 : 0;
        UpdatePartySettingText();
    }
    CGWnd::ScheduleWindowDelete(m_pSettingsDlg);
    m_pSettingsDlg = NULL;
    return 1;
}

// 0x6D6620 (control 21)
void CIFParty::OnSettingsButton()
{
    if ( !g_charDependentData.IsPartyActive() )
        OpenSettingsDialog();
}

// 0x6D6640
void CIFParty::RefreshParty()
{
    CIFQuickPartyWnd_RefreshQuickPartySlots(g_pCGInterface->GetQuickPartyWnd());
    if ( !g_charDependentData.IsPartyActive() )
    {
        m_pIconFrame->SetVisible(0);
        m_pKindred->SetVisible(0);
        return;
    }
    m_pIconFrame->SetVisible(1);
    m_pKindred->SetVisible(1);
    if ( m_pSettingsDlg )
        m_pSettingsDlg->FontTexture().SetAllColorSlots(COLOR_DIALOG);
    m_resource.FindValueByKey(CONTROL_ITEM_MODE, true)->FontTexture().SetAllColorSlots(COLOR_NAME);
    m_resource.FindValueByKey(CONTROL_EXP_MODE, true)->FontTexture().SetAllColorSlots(COLOR_MODE_TEXT);
    m_resource.FindValueByKey(CONTROL_ITEM_MODE, true)->FontTexture().SetAllColorSlots(COLOR_MODE_TEXT);
    m_resource.FindValueByKey(CONTROL_MODE_FRAME1, true)->m_textureFactorColor = COLOR_MODE_TEXT;
    m_resource.FindValueByKey(CONTROL_MODE_FRAME2, true)->m_textureFactorColor = COLOR_MODE_TEXT;

    // The leader may dissolve; the others may invite only into an open party.
    SPartyInfo* pParty = g_charDependentData.GetParty();
    bool bCanInvite;
    if ( pParty->dwLeaderId == pParty->dw18 )
    {
        m_pLeaveButton->SetEnabled(true);
        m_pLeaveButton->FontTexture().SetAllColorSlots(COLOR_BUTTON);
        bCanInvite = true;
    }
    else
    {
        m_pLeaveButton->SetEnabled(false);
        bCanInvite = g_charDependentData.GetParty()->dw08 == 1;
    }
    static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_INVITE, true))->SetEnabled(bCanInvite);
    static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_SETTINGS, true))->SetEnabled(false);

    SPartyMember* pLeader = g_charDependentData.FindPartyPlayerById(g_charDependentData.GetParty()->dwLeaderId);
    if ( !pLeader )
        return;

    // The head: the leader.
    m_pLevel->SetTextFormatted(L"%d", pLeader->dwLevel);
    SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(pLeader->dwModelId);
    m_pKindred->SetPrimaryTextureName(GetKindredIconPath(pRecord->byCountry, KINDRED_ICON_SMALL), 0, 0);
    m_pName->FontTexture().SetAllColorSlots(COLOR_NAME);
    m_pName->SetLayoutValue1(ALIGN_LEFT);
    // SPartyInfo::by0C marks a party-match party: the names carry a "*".
    if ( g_charDependentData.GetParty()->by0C )
        m_pName->SetTextFormatted(L"*%s", pLeader->strName.c_str());
    else
        m_pName->SetTextFormatted(L"%s", pLeader->strName.c_str());
    m_pFace->SetVisible(1);
    m_pFrame->SetVisible(1);
    m_pLevel->SetVisible(1);

    bool bGuild = false;
    if ( !g_charDependentData.GetParty()->by0C )
    {
        if ( pLeader->dwPlayerId == g_pLocalPlayer->GetAccountId() )
        {
            if ( !g_charDependentData.GetGuild()->strName.empty() )
            {
                m_pGuildName->FontTexture().SetAllColorSlots(COLOR_NAME);
                m_pGuildName->SetTextFormatted(L"%s", g_charDependentData.GetGuild()->strName.c_str());
                bGuild = true;
            }
        }
        else if ( !pLeader->strGuildName.empty() )
        {
            m_pGuildName->FontTexture().SetAllColorSlots(COLOR_NAME);
            m_pGuildName->SetTextFormatted(L"%s", pLeader->strGuildName.c_str());
            bGuild = true;
        }
    }
    if ( !bGuild )
    {
        m_pGuildName->FontTexture().SetAllColorSlots(COLOR_GREY);
        m_pGuildName->SetText(Text(L"UIIT_STT_NO_GUILD"));
    }

    if ( g_charDependentData.IsLocalPartyLeader() )
    {
        // The unsigned values convert as unsigned (the original's 2^32 fix-up).
        CICPlayer* pPlayer = g_pLocalPlayer;
        const DWORD dwMaxHealth = pPlayer->m_dwMaxHealth;
        const DWORD dwHealth = pPlayer->GetClampedHealth() >= dwMaxHealth ? pPlayer->m_dwMaxHealth
                                                                         : pPlayer->GetClampedHealth();
        m_pHPGauge->m_fTarget = (float)dwHealth / (float)pPlayer->m_dwMaxHealth;
        DWORD dwMana = pPlayer->m_dwMana;
        const DWORD dwMaxMana = pPlayer->m_dwMaxMana;
        if ( dwMana >= dwMaxMana )
            dwMana = dwMaxMana;
        m_pMPGauge->m_fTarget = (float)dwMana / (float)dwMaxMana;
    }
    else
    {
        m_pHPGauge->m_fTarget = Ratio(pLeader->nHealth, pLeader->nMaxHealth);
        m_pMPGauge->m_fTarget = Ratio(pLeader->nMana, pLeader->nMaxMana);
    }
    m_pHPGauge->m_fCurrent = m_pHPGauge->m_fTarget;
    m_pMPGauge->m_fCurrent = m_pMPGauge->m_fTarget;
    m_pHPGauge->SetPrimaryTextureName(LString(s_szHPPic), 0, 0);
    m_pMPGauge->SetPrimaryTextureName(LString(s_szMPPic), 0, 0);

    // The rows: every member but the leader, in list order; the rest are emptied.
    const int nMembers = g_charDependentData.GetParty()->nMemberCount;
    if ( nMembers > MAX_PARTY_MEMBERS
         && !BSAssertDialog(500, "D:\\vss-od\\Silkroad\\Client\\client\\IFParty.cpp", "Party Memeber N - Error") )
    {
        __debugbreak();
    }
    int nRow = 0;
    for ( int i = 0; i < nMembers; ++i )
    {
        SPartyMember* pMember = g_charDependentData.GetPartyMemberByIndex(i);
        if ( pMember->dwPlayerId != g_charDependentData.GetParty()->dwLeaderId )
            m_apMemberSlots[nRow++]->SetMember(pMember);
    }
    // BUG(CL-1939): the original empties the rows from nMembers - 1 on, i.e. row -1 (the field before
    // the row array) for an active party without members; the port starts at row 0 then.
    if ( nMembers < MAX_PARTY_MEMBERS )
    {
        for ( int i = nMembers > 0 ? nMembers - 1 : 0; i < MEMBER_ROW_COUNT; ++i )
            m_apMemberSlots[i]->Reset();
    }
}

// 0x6D6D00
void CIFParty::ClearParty()
{
    if ( m_pSettingsDlg )
        m_pSettingsDlg->FontTexture().SetAllColorSlots(COLOR_DISABLED);
    m_resource.FindValueByKey(CONTROL_ITEM_MODE, true)->FontTexture().SetAllColorSlots(COLOR_DISABLED);
    static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_SETTINGS, true))->SetEnabled(true);
    static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_INVITE, true))->SetEnabled(true);
    m_resource.FindValueByKey(CONTROL_EXP_MODE, true)->FontTexture().SetAllColorSlots(COLOR_DISABLED);
    m_resource.FindValueByKey(CONTROL_ITEM_MODE, true)->FontTexture().SetAllColorSlots(COLOR_DISABLED);
    m_resource.FindValueByKey(CONTROL_MODE_FRAME1, true)->m_textureFactorColor = COLOR_DISABLED;
    m_resource.FindValueByKey(CONTROL_MODE_FRAME2, true)->m_textureFactorColor = COLOR_DISABLED;
    m_pLeaveButton->FontTexture().SetAllColorSlots(COLOR_GREY);
    m_pFrame->SetVisible(0);
    m_pLevel->SetVisible(0);
    m_pName->SetLayoutValue1(ALIGN_CENTRE);
    m_pName->FontTexture().SetAllColorSlots(COLOR_DISABLED);
    m_pName->SetText(Text(L"UIIT_STT_NO_PARTY_LEADER"));
    m_pGuildName->FontTexture().SetAllColorSlots(COLOR_DISABLED);
    m_pGuildName->SetText(Text(L"UIIT_STT_NO_GUILD"));
    m_pFace->SetVisible(0);
    m_pHPGauge->m_fCurrent = 1.0f;
    m_pHPGauge->m_fTarget = 1.0f;
    m_pMPGauge->m_fCurrent = 1.0f;
    m_pMPGauge->m_fTarget = 1.0f;
    m_pHPGauge->SetPrimaryTextureName(LString(s_szHPDisabled), 0, 0);
    m_pMPGauge->SetPrimaryTextureName(LString(s_szMPDisabled), 0, 0);
    m_pLeaveButton->SetEnabled(false);
    for ( int i = 0; i < MEMBER_ROW_COUNT; ++i )
        m_apMemberSlots[i]->Reset();
    CIFQuickPartyWnd_RefreshQuickPartySlots(g_pCGInterface->GetQuickPartyWnd());
}
