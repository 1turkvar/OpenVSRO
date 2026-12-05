#include "CIFExchange.h"
#include "CIFSlotWithHelp.h"
#include "CIFStatic.h"
#include "CIFButton.h"
#include "CIFTextBox.h"
#include "CIFSubFrame.h"
#include "CGInterface.h"                        // g_pCGInterface, s_vecHiddenWindows
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CICUser.h"                            // GetGuildName
#include "CCharacterDependentData.h"            // g_charDependentData: friends, guild, alliance
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.GetCharacterData
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "CNInterfaceResource.h"                // g_NInterfaceResource.GetInterface
#include "SInterfaceNetSenderView.h"            // g_InterfaceNetSender: the exchange requests
#include "CGFXMainFrame.h"                      // g_pMainFrame->m_pProcess
#include "CProcess.h"                           // DispatchToHandlers
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC1E8 (registered at 0xD71C20): "CIFExchange", sizeof 0x3738, base CIFMainFrame.
SGWndRuntimeClass g_CIFExchangeRuntimeClass("CIFExchange", CIFExchange::CreateObject, CIFExchange::DestroyObject,
                                            &g_CIFMainFrameRuntimeClass, sizeof(CIFExchange), 0);

// 0xDBCDE8: the CIFExchange message map, walked by the unported dispatcher.
extern BYTE g_CIFExchangeMessageMap_DBCDE8;

// --- unported callees ---
class CIFMainPopup;

// Code outside a function in the index (loc_4FFC50, cdecl): draw the model pModel into the window pFrame
// of pOwner, inset by *pInset.
extern void (__cdecl* sub_4FFC50)(CGWnd* pOwner, CIFWnd* pFrame, ICompoundObj* pModel, const RECT* pInset, int nArg);
// 0x5D3DF0 (free, index GetGoldAmountColor): the colour of a gold amount (by its size).
extern DWORD (__cdecl* GetGoldAmountColor)(__int64 n64Gold);                                          // 0x5D3DF0
// CIFMainPopup / CIFInventory (unported): the inventory panel; its slots released (1); the exchange
// dialog of an inventory slot; the gold input box of the exchange.
extern CGWnd* (__thiscall* CIFMainPopup_GetInventoryWnd)(CIFMainPopup* pPopup);                       // 0x6A1D20
extern void   (__thiscall* CIFInventory_SetAllSlotWndValue)(CGWnd* pInventory, int nValue);           // 0x6B3F40
extern void   (__thiscall* CIFInventory_OpenExchangeDialog)(CGWnd* pInventory, CGWnd* pSlot, int nSlot);   // 0x6B1980
extern void   (__thiscall* CIFInventory_OpenGoldInputDialogType8)(CGWnd* pInventory);                 // 0x6B2C30

namespace
{
    const char* const s_szLayout = "resinfo\\ifexchange.txt";

    const int   NIF_ENCHANT        = 168;
    const DWORD SLOT_KIND_INVENTORY = 70;
    const DWORD STATIC_GRAYED      = 0x80000000;   // the overlay of a locked gold line
    const DWORD COLOR_LOG          = 0xFFFFB541;
    const DWORD COLOR_WARNING      = 0xFFFF4A4A;

    // The client error message (0xB082 {2, wTextId}) posted for an empty exchange.
    const WORD  OP_EXCHANGE_ERROR  = 0xB082;
    const WORD  TEXT_NOTHING_TO_EXCHANGE = 6179;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    CGWnd* InventoryWnd()
    {
        return CIFMainPopup_GetInventoryWnd(g_pCGInterface->GetMainPopup());
    }

    void AddLogLine(CIFTextBox* pLog, const LWString& strText, DWORD dwColor)
    {
        pLog->AddTextW(strText, 0, dwColor, dwColor, dwColor, 0, 1);
    }
}

// 0x7B1FF0: the two models have no owner.
CIFExchange::CIFExchange()   // : CIFMainFrame() (0x816F20)
    : m_bConfirmed(0),
      m_bPartnerLocked(0),
      m_bSelfLocked(0),
      m_n64SelfGold(0),
      m_n64PartnerGold(0),
      m_pWarningIcon(NULL),
      m_pWarningText(NULL),
      m_pSelfPreviewFrame(NULL),
      m_pPartnerPreviewFrame(NULL),
      m_pPartnerTip(NULL),
      m_selfPreview(NULL),
      m_partnerPreview(NULL),
      m_pPartner(NULL),
      m_bKeepWhileHidden(0)
{
}

// 0x7B20F0 (scalar deleting 0x7B25E0): the models and the items destroy themselves; then
// ~CIFMainFrame (0x816F60).
CIFExchange::~CIFExchange()
{
}

// 0x7B2570
CIFExchange* CIFExchange::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFExchange));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFExchange();
}

// 0x7B1FC0
void CIFExchange::DestroyObject(CIFExchange* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFExchange();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7B20E0)
void* CIFExchange::GetClassMetadataAddress()
{
    return &g_CIFExchangeRuntimeClass;
}

// slot 1 (0x7B2560): the dword at record+0x0C (0xEEC1F4).
int CIFExchange::GetClassMetadataValue()
{
    return (int)g_CIFExchangeRuntimeClass.pParent;
}

// slot 3 (0x7B1FE0)
void* CIFExchange::GetSharedDispatchMetadata()
{
    return &g_CIFExchangeMessageMap_DBCDE8;
}

// slot 15 (0x7B21B0)
int CIFExchange::OnPhaseLast()
{
    RECT rcInset = { 2, 2, 4, 4 };
    sub_4FFC50(this, m_pSelfPreviewFrame, m_selfPreview.m_pAnim, &rcInset, 0);
    sub_4FFC50(this, m_pPartnerPreviewFrame, m_partnerPreview.m_pAnim, &rcInset, 0);
    return 0;
}

// slot 12 (0x7B2210)
void CIFExchange::UpdateChildrenAndOrder()
{
    CIFWnd::UpdateChildrenAndOrder();
    m_selfPreview.SetAnimationBlendTime(1, 0.0f);
    m_partnerPreview.SetAnimationBlendTime(1, 0.0f);
    m_pPartnerTip->SetVisible(m_pPartnerName->IsTitleHovered() ? 1 : 0);
}

// 0x7B2270
bool CIFExchange::IsTrustedPartner()
{
    if ( !m_pPartner || m_pPartner->GetObjectKind() != CICharactor::KIND_DEFAULT )
        return false;
    if ( g_charDependentData.HasFriendName(m_pPartner->m_strName) )
        return true;
    if ( g_charDependentData.HasGuildMemberName(m_pPartner->m_strName) )
        return true;
    return g_charDependentData.IsAllianceGuildName(*static_cast<CICUser*>(m_pPartner)->GetGuildName());
}

// 0x7B2320
CSOItem* CIFExchange::GetItem(bool bPartner, int nIndex)
{
    return bPartner ? &m_aPartnerItems[nIndex] : &m_aSelfItems[nIndex];
}

// 0x7B2350
void CIFExchange::SetSelfGold(__int64 n64Gold)
{
    m_pSelfGoldText->SetNumberText(n64Gold, true);
    m_pSelfGoldText->FontTexture().SetAllColorSlots(GetGoldAmountColor(n64Gold));
    m_n64SelfGold = n64Gold;
}

// 0x7B23A0
void CIFExchange::SetPartnerGold(__int64 n64Gold)
{
    m_pPartnerGoldText->SetNumberText(n64Gold, true);
    m_pPartnerGoldText->FontTexture().SetAllColorSlots(GetGoldAmountColor(n64Gold));
    m_n64PartnerGold = n64Gold;
}

// 0x7B2430
void CIFExchange::ConsumeItemCharges()
{
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        if ( m_aPartnerItems[i].ConsumeReinforceCharge() )
            m_apPartnerSlots[i]->RefreshQuantityState();
        if ( m_aSelfItems[i].ConsumeReinforceCharge() )
            m_apSelfSlots[i]->RefreshQuantityState();
    }
}

// 0x7B2480
bool CIFExchange::HasOffer()
{
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        if ( m_aPartnerItems[i].IsValid() || m_aSelfItems[i].IsValid() )
            return true;
    }
    // BUG(CL-2127): the gold test compares the two amounts, so equal non-zero offers count as empty.
    return m_n64PartnerGold != m_n64SelfGold;
}

// 0x7B24D0
void CIFExchange::OnCancelClicked()
{
    CIFInventory_SetAllSlotWndValue(InventoryWnd(), 1);
    CGWnd::SetDragWindow(NULL);
    g_InterfaceNetSender.SendExchangeCancel();
}

// 0x7B2500
void CIFExchange::OnGoldClicked()
{
    if ( !IsPartnerLocked() )
        CIFInventory_OpenGoldInputDialogType8(InventoryWnd());
}

// slot 28 (0x7B2600): the target and the depth are not used.
char CIFExchange::DefaultReject(CGWnd* pSource, int /*arg2*/, int /*nDepth*/)
{
    if ( !IsPartnerLocked() )
    {
        CIFSlotWithHelp* pSlot = static_cast<CIFSlotWithHelp*>(pSource);
        if ( pSlot->GetSlotKind() == SLOT_KIND_INVENTORY && pSlot->GetSlotObject()->CanTrade(1) == 1 )
            CIFInventory_OpenExchangeDialog(InventoryWnd(), pSource, pSlot->GetSourceIndex());
    }
    return 1;
}

// slot 43 (0x7B2660)
char CIFExchange::CloseWindow()
{
    OnCancelClicked();
    return 1;
}

// 0x7B2670
void CIFExchange::SetSelfLocked(BYTE bLocked)
{
    m_pSelfGoldText->SetOverlayColor(STATIC_GRAYED);
    m_bSelfLocked = bLocked;
    if ( IsPartnerLocked() )
        m_pConfirmButton->SetEnabled(true);
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        m_apSelfSlots[i]->SetExchangeMarked(bLocked ? 1 : 0);
        m_apSelfSlots[i]->SetFlag64(bLocked ? 0 : 1);
    }
}

// 0x7B2700
void CIFExchange::SetPartnerLocked(BYTE bLocked)
{
    m_pPartnerGoldText->SetOverlayColor(STATIC_GRAYED);
    m_bPartnerLocked = bLocked;
    SetConfirmed(0);
    m_pConfirmButton->SetEnabled(IsSelfLocked() != 0);
    if ( bLocked )
        m_pConfirmButton->SetText(Text(L"UIIT_CTL_ACKNOWLEDGMENT"));
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        m_apPartnerSlots[i]->SetExchangeMarked(bLocked ? 1 : 0);
        m_apPartnerSlots[i]->SetFlag64(bLocked ? 0 : 1);
    }
}

// slot 10 (0x7B27D0)
char CIFExchange::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pSelfName        = m_resource.FindValueByKey(CONTROL_SELF_NAME, true);
    m_pPartnerName     = static_cast<CIFSubFrame*>(m_resource.FindValueByKey(CONTROL_PARTNER_NAME, true));
    m_pConfirmButton   = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_CONFIRM, true));
    m_pCtl12           = m_resource.FindValueByKey(CONTROL_12, true);
    m_pPartnerGoldText = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_PARTNER_GOLD, true));
    m_pSelfGoldText    = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_SELF_GOLD, true));
    m_pCtl15           = m_resource.FindValueByKey(CONTROL_15, true);

    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        m_apSelfSlots[i] = static_cast<CIFSlotWithHelp*>(m_resource.FindValueByKey(CONTROL_SELF_SLOT + i, true));
        m_apSelfSlots[i]->SetSlotKind(GetControlId());
        m_apSelfSlots[i]->m_bSlotEnabled = 1;    // 0x666810
        m_apSelfSlots[i]->m_nSourceIndex = i;    // 0x6667D0
        m_apSelfSlots[i]->SetHelpKind(0);
    }
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        m_apPartnerSlots[i] = static_cast<CIFSlotWithHelp*>(m_resource.FindValueByKey(CONTROL_PARTNER_SLOT + i, true));
        m_apPartnerSlots[i]->SetSlotKind(GetControlId());
        m_apPartnerSlots[i]->m_bSlotEnabled = 1;
        m_apPartnerSlots[i]->m_nSourceIndex = i;
        m_apPartnerSlots[i]->SetHelpKind(0);
    }
    SetSelfGold(0);
    SetPartnerGold(0);

    m_pSelfPreviewFrame    = m_resource.FindValueByKey(CONTROL_SELF_PREVIEW, true);
    m_pPartnerPreviewFrame = m_resource.FindValueByKey(CONTROL_PARTNER_PREVIEW, true);
    m_pWarningIcon         = m_resource.FindValueByKey(CONTROL_WARNING_ICON, true);
    m_pWarningText         = m_resource.FindValueByKey(CONTROL_WARNING_TEXT, true);
    m_pWarningText->FontTexture().AddMaskSlot(5, 1);
    m_pWarningText->AddStyle(STYLE_TOOLTIP);
    m_pPartnerTip = m_resource.FindValueByKey(CONTROL_PARTNER_TIP, true);
    m_pPartnerTip->SetVisible(0);
    m_pLog = static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_LOG, true));
    m_pLog->SetRowHeight(14);
    m_pLog->SetFullRowHeightRect(1);
    return 1;
}

void CIFExchange::DressPreview(CCObjCharacter& preview, CICharactor* pCharacter)
{
    SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(pCharacter->GetRefObjId());
    if ( !pRecord )
        return;

    // 0xA61C30 (inline): the model of the record, dressed like the character (its transformation
    // when it has an override reference).
    preview.LoadCopiedCharacterAppearance(&pRecord->strModelFile,
                                          static_cast<CCObjCharacter*>(pCharacter->m_pAnimation),
                                          pCharacter->m_pCharRecord,
                                          pCharacter->GetOverrideReferenceId() ? 1 : 0);
    preview.PlayDefaultAnimation(0, 0, 0, 0, 1.0f, 1.0f);

    // Frame the head: the node's height places the model.
    const D3DXMATRIX* pHead = static_cast<const D3DXMATRIX*>(preview.FindNodeTransform(LString("Bip01 Head")));
    const float fHeadHeight = pHead->_42;
    D3DXVECTOR3 vPosition(0.0f,
                          (float)-(fHeadHeight / 17.0 * (fHeadHeight * 0.5)),
                          (float)-(17.0 / fHeadHeight * 25.0));
    preview.SetModelPosition(&vPosition);
    preview.m_pAnim->Update(1, 1, 0.0f);
}

// 0x7B2A20
void CIFExchange::RefreshPreviews()
{
    if ( g_pLocalPlayer )
        DressPreview(m_selfPreview, g_pLocalPlayer);
    if ( m_pPartner )
        DressPreview(m_partnerPreview, m_pPartner);
}

void CIFExchange::BuildNameLine(CICharactor* pCharacter, LWString& strName, wchar_t* szLine)
{
    strName.assign(pCharacter->m_strName, 0, LWString::npos);
    if ( pCharacter->GetObjectKind() == CICharactor::KIND_DEFAULT )
    {
        LWString strGuild;
        const LWString* pGuild = static_cast<CICUser*>(pCharacter)->GetGuildName();
        if ( pGuild->compare(0, pGuild->size(), L"", 0) )
            strGuild.assign(*pGuild, 0, LWString::npos);
        else
            strGuild.assign(Text(L"UIIT_STT_WITH_OUT_GUILD"));
        swprintf_s(szLine, 128, Text(L"UIIT_STT_SOMEONESITEM_GUILD"), strName.c_str(), strGuild.c_str());
    }
    else
    {
        strName.assign(LWString(L"*") + strName, 0, LWString::npos);
        swprintf_s(szLine, 128, Text(L"UIIT_STT_SOMEONESITEM"), strName.c_str());
    }
}

// 0x7B2D00
void CIFExchange::RefreshNames()
{
    LWString strName;
    wchar_t szLine[128];
    if ( g_pLocalPlayer )
    {
        BuildNameLine(g_pLocalPlayer, strName, szLine);
        m_pSelfName->SetText(szLine);
    }
    else
    {
        m_pSelfName->SetText(L"");
    }

    if ( m_pPartner )
    {
        BuildNameLine(m_pPartner, strName, szLine);
        m_pPartnerName->SetText(szLine);
        m_pPartnerTip->SetText(strName.c_str());
    }
    else
    {
        m_pPartnerName->SetText(L"");
    }
}

// 0x7B3180
void CIFExchange::SetPartner(CICharactor* pPartner)
{
    m_pPartner = pPartner;
    RefreshPreviews();
}

// 0x7B31A0
LWString* CIFExchange::GetPartnerName(LWString* pOut)
{
    pOut->assign(L"");
    if ( m_pPartner )
    {
        if ( m_pPartner->GetObjectKind() == CICharactor::KIND_DEFAULT )
            pOut->assign(m_pPartner->m_strName, 0, LWString::npos);
        else
            pOut->assign(LWString(L"*") + m_pPartner->m_strName, 0, LWString::npos);
    }
    return pOut;
}

// 0x7B32A0
void CIFExchange::ClearAllSlots()
{
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        m_aSelfItems[i].m_bValid = 0;
        m_aSelfItems[i].SetState24(0);
        m_apSelfSlots[i]->SetSlotObject(NULL);
        m_apSelfSlots[i]->SetPrimaryTextureName(LString(), 0, 0);
        m_apSelfSlots[i]->SetFlag64(1);

        m_aPartnerItems[i].m_bValid = 0;
        m_aPartnerItems[i].SetState24(0);
        m_apPartnerSlots[i]->SetSlotObject(NULL);
        m_apPartnerSlots[i]->SetPrimaryTextureName(LString(), 0, 0);
        m_apPartnerSlots[i]->SetFlag64(1);
    }
}

// 0x7B3380
void CIFExchange::ClearPartnerSlots()
{
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        m_aPartnerItems[i].m_bValid = 0;
        m_aPartnerItems[i].SetState24(0);
        m_apPartnerSlots[i]->SetSlotObject(NULL);
        m_apPartnerSlots[i]->SetPrimaryTextureName(LString(), 0, 0);
    }
}

// 0x7B3400
void CIFExchange::ClearSelfSlots()
{
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        m_aSelfItems[i].m_bValid = 0;
        m_aSelfItems[i].SetState24(0);
        m_apSelfSlots[i]->SetSlotObject(NULL);
        m_apSelfSlots[i]->SetPrimaryTextureName(LString(), 0, 0);
    }
}

// 0x7B3480
void CIFExchange::OnConfirmClicked()
{
    if ( !HasOffer() )
    {
        CMsgStreamBuffer msg(OP_EXCHANGE_ERROR);
        msg.BeginWrite();
        BYTE byType = 2;
        WORD wTextId = TEXT_NOTHING_TO_EXCHANGE;
        msg << byType << wTextId;
        msg.BeginRead();
        g_pMainFrame->m_pProcess->DispatchToHandlers(&msg);
        return;
    }
    if ( IsConfirmed() )
        return;
    SetConfirmed(1);

    if ( !IsPartnerLocked() )
    {
        const LWString strText(Text(L"UIIT_MSG_EXCHANGE_DECEPTION_REAFFIRM"));
        g_pCGInterface->ShowNotificationIfNonEmpty(&strText);
        g_pCGInterface->ShowSystemMessageByType(0, strText.c_str());
        AddLogLine(m_pLog, strText, COLOR_LOG);
        g_InterfaceNetSender.SendExchangeLock();
        return;
    }
    if ( !IsSelfLocked() || !IsPartnerLocked() )
        return;
    const LWString strText(Text(L"UIIT_MSG_EXCHANGE_AGREEMENT_WAIT"));
    AddLogLine(m_pLog, strText, COLOR_LOG);
    g_InterfaceNetSender.SendExchangeAgree();
}

// 0x7B36B0
void CIFExchange::Reset()
{
    m_pPartnerGoldText->SetOverlayColor(0);
    m_pSelfGoldText->SetOverlayColor(0);
    ClearAllSlots();
    m_bPartnerLocked = 0;
    m_bSelfLocked    = 0;
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        m_apSelfSlots[i]->SetExchangeMarked(0);
        m_apPartnerSlots[i]->SetExchangeMarked(0);
    }
    SetSelfGold(0);
    SetPartnerGold(0);
    m_pConfirmButton->SetText(Text(L"UIIT_CTL_CONFIRM"));
    m_pConfirmButton->SetEnabled(true);
    m_bConfirmed = 0;
    CIFInventory_SetAllSlotWndValue(InventoryWnd(), 1);
    CGWnd::SetDragWindow(NULL);
}

// slot 23 (0x7B3790)
int CIFExchange::SetVisible(unsigned char bVisible)
{
    if ( !IsKeepWhileHidden() && !CGInterface::s_vecHiddenWindows.empty() )
        return CIFWnd::SetVisible(bVisible);

    if ( bVisible )
    {
        if ( m_pPartner )
        {
            LWString strPartner;
            GetPartnerName(&strPartner);
            wchar_t szLine[128];
            swprintf_s(szLine, 128, Text(L"UIIT_MSG_EXCHANGE_START"), strPartner.c_str());
            g_pCGInterface->ShowSystemMessageByType(0, szLine);
            AddLogLine(m_pLog, LWString(szLine), COLOR_LOG);
            RefreshNames();
            if ( IsTrustedPartner() )
            {
                m_pWarningText->SetVisible(0);
                m_pWarningIcon->SetVisible(0);
                m_pWarningIcon->StopAnimationTimers();
            }
            else
            {
                LWString strWarning;
                if ( m_pPartner->GetObjectKind() == CICharactor::KIND_DEFAULT )
                    strWarning.assign(Text(L"UIIT_MSG_EXCHANGE_DECEPTION_COMPARE"));
                else
                    strWarning.assign(Text(L"UIIT_MSG_EXCHANGE_NAME_WARNING"));
                g_pCGInterface->ShowNotificationIfNonEmpty(&strWarning);
                g_pCGInterface->ShowSystemMessageByType(0, strWarning.c_str());
                m_pWarningText->SetVisible(1);
                m_pWarningText->SetTooltipText(&strWarning);
                m_pWarningIcon->SetVisible(1);
                m_pWarningIcon->SeekAnimationTime(0);
                AddLogLine(m_pLog, strWarning, COLOR_WARNING);
            }
        }
        if ( g_NInterfaceResource.GetInterface(NIF_ENCHANT) )   // 0x799580
            g_pCGInterface->ToggleEnchantWnd(0);
        Reset();
    }
    else
    {
        CIFInventory_SetAllSlotWndValue(InventoryWnd(), 1);
        CGWnd::SetDragWindow(NULL);
        m_pLog->Clear();
    }
    return CIFWnd::SetVisible(bVisible);
}

// 0x7B3AD0
void CIFExchange::SetSlotItem(bool bPartner, int nIndex, const CSOItem* pSource)
{
    CSOItem* aItems = bPartner ? m_aPartnerItems : m_aSelfItems;
    CIFSlotWithHelp** apSlots = bPartner ? m_apPartnerSlots : m_apSelfSlots;
    if ( nIndex == -1 )
    {
        // BUG(CL-2127): with every slot taken the index stays -1 (the slot before the row is written).
        for ( int i = 0; i < SLOT_COUNT; ++i )
        {
            if ( !aItems[i].IsValid() )
            {
                nIndex = i;
                break;
            }
        }
    }
    CSOItem& item = aItems[nIndex];
    CIFSlotWithHelp* pSlot = apSlots[nIndex];
    item = *pSource;
    if ( item.IsValid() )
    {
        item.SetRefItemId(pSource->GetRefItemId());
        pSlot->SetPrimaryTextureName(item.GetRefObjData()->strAssocFileIcon, 0, 0);
        pSlot->SetSlotObject(&item);
    }
    else
    {
        pSlot->SetPrimaryTextureName(LString(), 0, 0);
        pSlot->SetSlotObject(NULL);
    }
}
