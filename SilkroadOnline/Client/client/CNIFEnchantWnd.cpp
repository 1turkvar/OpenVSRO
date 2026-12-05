#include "CNIFEnchantWnd.h"
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "CGInterface.h"                        // g_pCGInterface
#include "CSOItem.h"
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
extern CGWnd*   (__thiscall* CIFMainPopup_GetInventoryWnd)(CIFMainPopup* pPopup);                  // 0x6A1D20
extern CSOItem* (__thiscall* CIFInventory_GetItemAt)(CGWnd* pInventoryWnd, int nSlot);           // 0x6B3E50
// CNIFSocketWnd (the socket page): reset a pending operation, stop the running one, reset the page.
extern void (__thiscall* CNIFSocketWnd_ResetOperation)(CNIFWnd* pSocket);                         // 0x5918A0
extern void (__thiscall* CNIFSocketWnd_CancelOperation)(CNIFWnd* pSocket);                        // 0x592B70
extern void (__thiscall* CNIFSocketWnd_ResetUi)(CNIFWnd* pSocket);                                // 0x593630

namespace
{
    // The socket page's operation state (CNIFSocketWnd, unported).
    struct SNIFSocketWndView
    {
        BYTE  abyNIFWnd[0x78C];
        int   nOperation;       // +0x78C 3: the operation ResetOperation undoes
        DWORD dwPending;        // +0x790 an operation is pending
    };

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
    const SNIFSocketWndView* pSocket = reinterpret_cast<const SNIFSocketWndView*>(m_pSocketWnd);
    if ( pSocket->dwPending && pSocket->nOperation == 3 )
        CNIFSocketWnd_ResetOperation(m_pSocketWnd);
    CNIFSocketWnd_CancelOperation(m_pSocketWnd);
    CNIFSocketWnd_ResetUi(m_pSocketWnd);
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
    CSOItem* pItem = CIFInventory_GetItemAt(CIFMainPopup_GetInventoryWnd(g_pCGInterface->GetMainPopup()), bySlot);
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
