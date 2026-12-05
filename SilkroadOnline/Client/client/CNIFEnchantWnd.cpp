#include "CNIFEnchantWnd.h"
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "CGInterface.h"                        // g_pCGInterface
#include "CIFInventory.h"
#include "CSOItem.h"
#include "CNIFSocketWnd.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE82D4: "CNIFEnchantWnd", sizeof 0x7A4, base CNIFMainFrame (registered at 0xD66E90).
SGWndRuntimeClass g_CNIFEnchantWndRuntimeClass("CNIFEnchantWnd", CNIFEnchantWnd::CreateObject,
                                               CNIFEnchantWnd::DestroyObject, &g_CNIFMainFrameRuntimeClass,
                                               sizeof(CNIFEnchantWnd), 0);

// 0xD8ECDC: the CNIFEnchantWnd message map, walked by the unported dispatcher.
extern BYTE g_CNIFEnchantWndMessageMap_D8ECDC;

// 0x00EE82D0
BYTE CNIFEnchantWnd::s_bQuietSuccess;

// --- unported callees ---
class CIFMainPopup;
extern CIFInventory* (__thiscall* CIFMainPopup_GetInventory)(CIFMainPopup* pPopup);                  // 0x6A1D20
// CNIFAlchemyWnd (the alchemy page, unported): busy (+0x7AC), stop the operation, reset the active
// page, close its message box.
extern BYTE (__thiscall* GetByteField0x7AC)(CNIFWnd* pPane);                                          // 0x591520
extern void (__thiscall* CNIFAlchemyWnd_CancelOperation)(CNIFWnd* pPane);                             // 0x59D940
extern void (__thiscall* CNIFAlchemyWnd_ResetActiveSubwindow)(CNIFWnd* pPane);                        // 0x59DC70
extern void (__thiscall* CNIFAlchemyWnd_CloseSubWnd)(CNIFWnd* pPane);                                 // 0x591550

namespace
{
    const int kWindowX = 50;
    const int kWindowBottomOffset = 609;
}

// 0x591490
CNIFEnchantWnd::CNIFEnchantWnd()   // : CNIFMainFrame() (0x4799C0)
{
}

// 0x5914C0: ~CNIFMainFrame (0x479A30).
CNIFEnchantWnd::~CNIFEnchantWnd()
{
}

// 0x5920D0
CNIFEnchantWnd* CNIFEnchantWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFEnchantWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFEnchantWnd();
}

// 0x5913D0
void CNIFEnchantWnd::DestroyObject(CNIFEnchantWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFEnchantWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5914B0)
void* CNIFEnchantWnd::GetClassMetadataAddress()
{
    return &g_CNIFEnchantWndRuntimeClass;
}

// slot 1 (0x5920C0): the dword at record+0x0C (0xEE82E0).
int CNIFEnchantWnd::GetClassMetadataValue()
{
    return (int)g_CNIFEnchantWndRuntimeClass.pParent;
}

// slot 3 (0x591480)
void* CNIFEnchantWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFEnchantWndMessageMap_D8ECDC;
}

// slot 43 (0x5942A0)
char CNIFEnchantWnd::CloseWindow()
{
    CNIFSocketWnd* pSocket = static_cast<CNIFSocketWnd*>(m_pSocketWnd);
    if ( pSocket->m_bBusy && pSocket->m_nState == CNIFSocketWnd::STATE_INSERT )
        pSocket->ResetOperation();
    pSocket->CancelOperation();
    pSocket->ResetUi();
    g_pCGInterface->ToggleEnchantWnd(0);
    return 1;
}

// 0x592540
int CNIFEnchantWnd::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_by7A0 = 0;
    MoveTo(kWindowX, GetCurrentDisplayConfig()->nScreenHeight - kWindowBottomOffset);
    m_pTabWnd = static_cast<CNIFWnd*>(FindChildById(CONTROL_TAB_PAGE));
    m_pTabWnd->SetVisible(1);
    SetText(g_TextStringManager.GetText(L"UIIT_CTL_ALCHEMYBOX")->c_str());
    m_pSocketWnd = static_cast<CNIFWnd*>(FindChildById(CONTROL_SOCKET_PAGE));
    m_pSocketWnd->SetVisible(0);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_SOCKET_TAB))->SetStyle(CNIFWnd::STYLE_TOOLTIP);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_ALCHEMY_TAB))->SetStyle(CNIFWnd::STYLE_TOOLTIP);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_SOCKET_TAB))
        ->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_SOCKET_TAP"));
    static_cast<CNIFWnd*>(FindChildById(CONTROL_ALCHEMY_TAB))
        ->SetTooltipText(g_TextStringManager.GetText(L"SN_TAB_ALCHEMY"));
    g_pCGInterface->ShowInventoryPanel();
    return 1;
}

// 0x592650
void CNIFEnchantWnd::ShowReinforceResult(BYTE bySlot, BYTE byFlags, int nPrevDurability, int nPrevOptLevel)
{
    CSOItem* pItem = CIFMainPopup_GetInventory(g_pCGInterface->GetMainPopup())->GetItemAt(bySlot);
    if ( !pItem )
        return;

    if ( byFlags & RESULT_SUCCESS )
    {
        if ( !s_bQuietSuccess )
            g_pCGInterface->ShowSystemMessageFormat(0, g_TextStringManager.GetText(L"UIIT_MSG_REINFORCERR_SUCCESS")->c_str(),
                                                    (int)pItem->GetOptLevel());
        return;
    }
    if ( !(byFlags & RESULT_FAIL) )
    {
        if ( byFlags & RESULT_BREAKDOWN )
            g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_REINFORCERR_BREAKDOWN")->c_str());
        return;
    }
    if ( !(byFlags & RESULT_LOSS_MASK) )
    {
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_REINFORCERR_FAIL")->c_str());
        return;
    }
    if ( byFlags & RESULT_OPTLEVEL_DOWN )
    {
        const int nOptLevel = pItem->GetOptLevel();
        if ( nOptLevel )
            g_pCGInterface->ShowSystemMessageFormat(0,
                g_TextStringManager.GetText(L"UIIT_MSG_REINFORCERR_FAIL_RESULT_OPTLV_DOWN")->c_str(),
                nOptLevel, nPrevOptLevel - nOptLevel);
        else
            g_pCGInterface->ShowSystemMessageByType(0,
                g_TextStringManager.GetText(L"UIIT_MSG_REINFORCERR_FAIL_RESULT_OPTLV_ZERO")->c_str());
    }
    if ( byFlags & RESULT_DURABILITY_DOWN )
    {
        const int nDurability = pItem->GetStats()->nDurability;
        g_pCGInterface->ShowSystemMessageFormat(0,
            g_TextStringManager.GetText(L"UIIT_MSG_REINFORCERR_FAILDOWN_DURABILITY")->c_str(),
            nDurability, nPrevDurability - nDurability);
    }
}

// 0x5942F0
void CNIFEnchantWnd::OnAlchemyTab(const int* /*pInfo*/, const void* /*pArgument*/)
{
    CNIFSocketWnd* pSocket = static_cast<CNIFSocketWnd*>(m_pSocketWnd);
    if ( pSocket->m_bBusy && pSocket->m_nState == CNIFSocketWnd::STATE_INSERT )
        pSocket->ResetOperation();
    pSocket->CancelOperation();
    pSocket->ResetUi();
    SetText(g_TextStringManager.GetText(L"UIIT_CTL_WK_ALCHEMY")->c_str());
    m_pTabWnd->SetVisible(1);
    m_pSocketWnd->SetVisible(0);
    m_by7A0 = 0;
}

// 0x59E2D0
void CNIFEnchantWnd::OnSocketTab(const int* /*pInfo*/, const void* /*pArgument*/)
{
    if ( m_pSocketWnd->IsVisible() && m_by7A0 == 1 )
        return;
    if ( GetByteField0x7AC(m_pTabWnd) == 1 )
        CNIFAlchemyWnd_CancelOperation(m_pTabWnd);
    m_pTabWnd->SetVisible(0);
    CNIFAlchemyWnd_ResetActiveSubwindow(m_pTabWnd);
    CNIFAlchemyWnd_CloseSubWnd(m_pTabWnd);
    CNIFSocketWnd* pSocket = static_cast<CNIFSocketWnd*>(m_pSocketWnd);
    pSocket->SetVisible(1);
    pSocket->ResetUi();
    pSocket->SetStatusMessage(CNIFSocketWnd::STATUS_DEFAULT);
    SetText(g_TextStringManager.GetText(L"UIIT_CTL_SOCKET_TAP_TITLE")->c_str());
    m_by7A0 = 1;
}
