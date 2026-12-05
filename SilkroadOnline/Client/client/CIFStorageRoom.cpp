#include "CIFStorageRoom.h"
#include "CIFSlotWithHelp.h"                    // g_CIFSlotWithHelpRuntimeClass
#include "CIFSpinButtonCtrl.h"
#include "CIFStatic.h"
#include "CIFInventory.h"
#include "CIF_NPCWindow.h"                      // the server storages of the NPC window
#include "CGInterface.h"                        // g_pCGInterface
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/CItemData.h"                     // SItemRecord
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdlib.h>                             // free
#include <new>                                  // placement new, operator new

// --- runtime-class record ---
// 0x00EEAD70 (registered at 0xD6CF20): "CIFStorageRoom", sizeof 0x808, base CIFMainFrame.
SGWndRuntimeClass g_CIFStorageRoomRuntimeClass("CIFStorageRoom", CIFStorageRoom::CreateObject,
                                               CIFStorageRoom::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                               sizeof(CIFStorageRoom), 0);

// 0xDA8960: the CIFStorageRoom message map, walked by the unported dispatcher.
extern BYTE g_CIFStorageRoomMessageMap_DA8960;

// --- unported callees ---
class CIFMainPopup;
extern SGWndRuntimeClass g_CIFDraggedStaticRuntimeClass;   // 0x00EE9518  CIFDraggedStatic
// CIFMainPopup (unported): the inventory panel.
extern CIFInventory* (__thiscall* CIFMainPopup_GetInventory)(CIFMainPopup* pPopup);                   // 0x6A1D20
// CIFDraggedStatic (unported, the drag picture window 99): the slot kind of the dragged picture.
extern int  (__thiscall* CIFDraggedStatic_GetDragId)(CGWnd* pDragged);                                // 0x634A40
extern void (__thiscall* CIFDraggedStatic_SetDragId)(CGWnd* pDragged, int nDragId);                   // 0x634A30
// The drag picture's source slot (+0x384).
struct SDraggedStaticView
{
    BYTE    reserved_000[0x384];
    CGWnd*  pDragSource;        // +0x384
};
C_ASSERT(offsetof(SDraggedStaticView, pDragSource) == 0x384);
// 0x8C1D50 (free): nValue in decimal with a separator every nGroupDigits digits into *pOut.
extern LWString* FormatInt64Grouped(LWString* pOut, __int64 nValue, int nGroupDigits, DWORD* pdwColor);
// 0x5D3DF0 (free, index GetGoldAmountColor): the colour of a gold amount (by its size).
extern DWORD (__cdecl* GetGoldAmountColor)(__int64 n64Gold);                                          // 0x5D3DF0

namespace
{
    const char* const s_szLayout       = "resinfo\\ifstorageroom.txt";
    const char* const s_szSourceFile   = "D:\\vss-od\\Silkroad\\Client\\client\\IFStorageRoom.cpp";
    const char* const s_szBlockedSlot  = "interface\\pet\\pt_block.ddj";

    const DWORD COLOR_SYSTEM_MSG = 0xFFDBC99B;   // CGInterface::ShowSystemMessage
    const int   AREA_INVENTORY   = 70;           // the slot kind of the inventory slots
    const DWORD STYLE_20         = 0x20;

    CIFWnd* InterfaceWindow(int nId)
    {
        return g_pCGInterface->m_windows.FindValueByKey(nId, true);
    }

    // The inventory through the main popup.
    CIFInventory* MainInventory()
    {
        return CIFMainPopup_GetInventory(g_pCGInterface->GetMainPopup());
    }

    // The slot shows pItem (NULL: empty).
    void ShowSlotItem(CIFSlotWithHelp* pSlot, CSOItem* pItem)
    {
        pSlot->SetSlotObject(pItem);
        if ( pItem )
            pSlot->SetPrimaryTextureName(LString(pItem->GetRefObjData()->strAssocFileIcon), 0, 0);
        else
            pSlot->SetPrimaryTextureName(LString(""), 0, 0);
    }

    // The slots of a partial last page past its items are blocked.
    void BlockSlot(CIFSlotWithHelp* pSlot)
    {
        pSlot->m_bSlotEnabled = 0;   // inlined 0x666810
        pSlot->SetPrimaryTextureName(LString(s_szBlockedSlot), 0, 0);
    }
}

// 0x6CD780
CIFStorageRoom::CIFStorageRoom()   // : CIFMainFrame() (0x816F20)
    : m_bActive(0),
      m_n64Gold(0),
      m_dw7C8(0),
      m_nCurTab(0),
      m_by7E8(1),
      m_wServerId((WORD)-1),
      m_nSlotCount(0),
      m_nTabCount(0)
{
    // The control pointers, the slot array, the drag fields and m_nLastTabSlots are set later
    // (OnCreate / OnDragBegin / SetSlotCount).
}

// 0x6CC600 (scalar deleting 0x6CC6C0, CTextBoard thunk 0x6CC6A0): the slot array is freed; the items
// (compiler-emitted member destruction), then ~CIFMainFrame (0x816F60).
CIFStorageRoom::~CIFStorageRoom()
{
    if ( m_ppSlots )
    {
        // Allocated with operator new, which is malloc in this CRT.
        free(m_ppSlots);
        m_ppSlots = NULL;
    }
}

// 0x6CD820
CIFStorageRoom* CIFStorageRoom::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFStorageRoom));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFStorageRoom();
}

// 0x6CBFB0
void CIFStorageRoom::DestroyObject(CIFStorageRoom* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFStorageRoom();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6CC690)
void* CIFStorageRoom::GetClassMetadataAddress()
{
    return &g_CIFStorageRoomRuntimeClass;
}

// slot 1 (0x6CC6B0): the dword at record+0x0C (0xEEAD7C).
int CIFStorageRoom::GetClassMetadataValue()
{
    return (int)g_CIFStorageRoomRuntimeClass.pParent;
}

// slot 3 (0x6CC000)
void* CIFStorageRoom::GetSharedDispatchMetadata()
{
    return &g_CIFStorageRoomMessageMap_DA8960;
}

// slot 10 (0x6CC780)
char CIFStorageRoom::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pTabSpin    = static_cast<CIFSpinButtonCtrl*>(m_resource.FindValueByKey(CONTROL_TAB_SPIN, true));
    m_pGoldText   = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_GOLD_TEXT, true));
    m_pGoldButton = m_resource.FindValueByKey(CONTROL_GOLD_BUTTON, true);
    m_ppSlots = static_cast<CIFSlotWithHelp**>(::operator new(sizeof(CIFSlotWithHelp*) * SLOTS_PER_TAB));
    for ( int i = 0; i < SLOTS_PER_TAB; ++i )
    {
        m_ppSlots[i] = static_cast<CIFSlotWithHelp*>(m_resource.FindValueByKey(CONTROL_SLOT_BASE + i, true));
        CIFSlotWithHelp* pSlot = m_ppSlots[i];
        pSlot->SetSlotKind(GetControlId());   // the window's id is the slot kind (19 / 82 / 145)
        pSlot->m_bSlotEnabled = 1;            // inlined 0x666810
        pSlot->m_nSourceIndex = i;            // inlined 0x6667D0
        pSlot->SetSlotObject(NULL);
        pSlot->SetPrimaryTextureName(LString(""), 0, 0);
    }
    return 1;
}

// slot 12 (0x6CC030)
void CIFStorageRoom::UpdateChildrenAndOrder()
{
    IsVisible();   // read and dropped
    CIFMainFrame::UpdateChildrenAndOrder();
}

// slot 13 (0x6CC010)
int CIFStorageRoom::DispatchEnabledPhases()
{
    CIFMainFrame::DispatchEnabledPhases();
    return HasStyle(STYLE_20);
}

// slot 25 (0x6CC6E0)
char CIFStorageRoom::OnDragBegin(int nParam)
{
    CIFSlotWithHelp* pSlot = reinterpret_cast<CIFSlotWithHelp*>(nParam);
    if ( !pSlot )
        return 0;
    CIFWnd* pDragged = g_pCGInterface->GetWindow99();
    if ( pDragged != static_cast<CIFWnd*>(pSlot) )
    {
        m_nDragTab  = m_nCurTab;
        m_nDragSlot = pSlot->GetSourceIndex();
        g_pCGInterface->SetWindow99Texture(LString(pSlot->m_primaryTextureName, 0, LString::npos));
        CIFDraggedStatic_SetDragId(pDragged, GetControlId());
        reinterpret_cast<SDraggedStaticView*>(pDragged)->pDragSource = pSlot;
        CGWnd::SetDragWindow(pDragged);
    }
    return 1;
}

// slot 28 (0x6CD350)
char CIFStorageRoom::DefaultReject(CGWnd* pSource, int arg2, int /*nDepth*/)
{
    CIFSlotWithHelp* pTarget = reinterpret_cast<CIFSlotWithHelp*>(arg2);
    if ( !pTarget )
        return 1;

    int nSourceKind;
    if ( pSource->IsKindOf(&g_CIFSlotWithHelpRuntimeClass) )
        nSourceKind = (int)static_cast<CIFSlotWithHelp*>(pSource)->GetSlotKind();
    else if ( pSource->IsKindOf(&g_CIFDraggedStaticRuntimeClass) )
        nSourceKind = CIFDraggedStatic_GetDragId(pSource);
    else
    {
        static_cast<CIFWnd*>(pSource)->SetAlpha(255);
        return 1;
    }

    const int nTargetSlot = pTarget->m_nSourceIndex + SLOTS_PER_TAB * m_nCurTab;
    switch ( nSourceKind )
    {
    case AREA_INVENTORY:
    {
        // An inventory item: deposited through the inventory's dialog (a server storage refuses).
        if ( GetControlId() == WND_SERVER_STORAGE )
        {
            g_pCGInterface->ShowSystemMessageByType(0,
                g_TextStringManager.GetText(L"UIIT_STT_UNITY_SERVER_USE_STORAGEROOM_ERROR_ITEM_MOVE")->c_str());
            return 1;
        }
        CIFSlotWithHelp* pSourceSlot = static_cast<CIFSlotWithHelp*>(pSource);
        if ( CanStoreItem(pSourceSlot->GetSlotObject()) == 1 )
        {
            MainInventory()->OpenStorageDepositDialog(pSourceSlot, pTarget);
        }
        else
        {
            g_pCGInterface->ShowSystemMessage(1, 6211, COLOR_SYSTEM_MSG, 0, 1);
            pSourceSlot->SetAlpha(255);
        }
        return 1;
    }
    case WND_STORAGE:
        // Moved inside the storage.
        if ( GetControlId() == WND_STORAGE )
        {
            InterfaceWindow(WND_STORAGE);   // read and dropped
            g_pCGInterface->SendItemMovePacket(WND_STORAGE, m_nDragSlot + SLOTS_PER_TAB * m_nDragTab,
                                               (int)pTarget->GetSlotKind(), nTargetSlot, 1, 0);
        }
        else if ( GetControlId() == WND_SERVER_STORAGE )
        {
            g_pCGInterface->ShowSystemMessageByType(0,
                g_TextStringManager.GetText(L"UIIT_STT_UNITY_SERVER_USE_STORAGEROOM_ERROR_MOVE")->c_str());
        }
        return 1;
    case WND_SERVER_STORAGE:
        // From the shown server storage into this server's storage: the whole stack.
        if ( GetControlId() == WND_STORAGE )
        {
            InterfaceWindow(WND_STORAGE);   // read and dropped
            CIF_NPCWindow* pNpcWindow = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow());
            CIFStorageRoom* pServerStorage = static_cast<CIFStorageRoom*>(pNpcWindow->FindVisibleStorageWindow());
            const WORD wCount =
                (WORD)pServerStorage->GetItem(pServerStorage->m_nDragTab, pServerStorage->m_nDragSlot)->GetOverlapCount();
            g_pCGInterface->SendItemMovePacket(WND_SERVER_STORAGE,
                                               pServerStorage->m_nDragSlot + SLOTS_PER_TAB * pServerStorage->m_nDragTab,
                                               (int)pTarget->GetSlotKind(), nTargetSlot, wCount,
                                               pServerStorage->m_wServerId);
        }
        else
        {
            g_pCGInterface->ShowSystemMessageByType(0,
                g_TextStringManager.GetText(L"UIIT_STT_UNITY_SERVER_USE_STORAGEROOM_ERROR_MOVE")->c_str());
        }
        return 1;
    case WND_GUILD_STORAGE:
        // Moved inside the guild storage.
        if ( GetControlId() == WND_GUILD_STORAGE )
        {
            InterfaceWindow(WND_GUILD_STORAGE);   // read and dropped (inlined 0x799640)
            g_pCGInterface->SendItemMovePacket(WND_GUILD_STORAGE, m_nDragSlot + SLOTS_PER_TAB * m_nDragTab,
                                               (int)pTarget->GetSlotKind(), nTargetSlot, 1, 0);
        }
        return 1;
    default:
        static_cast<CIFWnd*>(pSource)->SetAlpha(255);
        return 1;
    }
}

// slot 43 (0x6CC080)
char CIFStorageRoom::CloseWindow()
{
    if ( GetControlId() == WND_STORAGE )
    {
        if ( g_pCGInterface->m_by7B4 )   // inlined 0x7992E0
            static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->HideStorageWindows();
    }
    else if ( GetControlId() == WND_GUILD_STORAGE )
    {
        g_pCGInterface->ToggleGuildStorageRoomWnd(0);
        g_pCGInterface->m_by7B6 = 0;     // inlined 0x799310
    }
    else
    {
        SetVisible(0);
    }
    if ( g_pCGInterface->m_by7B4 )
    {
        g_pSoundBody->PlayUiSound(L"snd_window_close");
        g_pCGInterface->ToggleNpcTradeWnd(0, 0);
    }
    return 1;
}

// 0x6CC060 (control 11)
void CIFStorageRoom::OnGoldButtonClicked()
{
    MainInventory()->OpenGoldWithdrawDialog();
}

// 0x6CCF80 (control 13)
void CIFStorageRoom::OnTabChanged()
{
    const int nTab = m_pTabSpin->GetValue();
    if ( nTab == m_nCurTab )
        return;
    m_nCurTab = nTab;
    int nShown = SLOTS_PER_TAB;
    if ( nTab == m_nTabCount && m_nLastTabSlots )
    {
        // The partial last page: its slots past the items are blocked (the original blocks the
        // last m_nLastTabSlots slots; this branch needs the page index to equal the page count).
        nShown = m_nLastTabSlots;
        const int nFirstBlocked = SLOTS_PER_TAB - m_nLastTabSlots;
        for ( int i = 0; i < SLOTS_PER_TAB; ++i )
        {
            if ( i >= nFirstBlocked )
                BlockSlot(m_ppSlots[i]);
            else if ( !m_ppSlots[i]->m_bEnabled )
                m_ppSlots[i]->m_bSlotEnabled = 1;
        }
    }
    for ( int i = 0; i < nShown; ++i )
    {
        CSOItem& item = m_vecItems.at(i + SLOTS_PER_TAB * m_nCurTab);
        ShowSlotItem(m_ppSlots[i], item.IsValid() ? &item : NULL);
    }
}

// 0x6CE720
char CIFStorageRoom::SetSlotCount(BYTE bySlotCount)
{
    const int nOldCount = (int)m_vecItems.size();
    if ( bySlotCount == nOldCount || !bySlotCount )
        return 1;
    m_nSlotCount = nOldCount;
    if ( nOldCount > bySlotCount
         && !BSAssertDialog(549, s_szSourceFile, "StorageRoomSlotNum Dec(before:%d, after:%d)!!", nOldCount,
                            bySlotCount) )
        __debugbreak();
    OnDragBegin(0);   // the original calls its own slot 25 with no slot (it returns at once)
    m_nSlotCount    = bySlotCount;
    m_nLastTabSlots = bySlotCount % SLOTS_PER_TAB;
    m_nTabCount     = bySlotCount / SLOTS_PER_TAB + (m_nLastTabSlots != 0);

    CSOItem emptyItem;
    emptyItem.m_bValid = 0;
    emptyItem.SetState24(0);
    for ( int n = (int)m_vecItems.size(); n < m_nSlotCount; ++n )
        m_vecItems.push_back(emptyItem);

    if ( m_nCurTab == m_nTabCount && m_nLastTabSlots < SLOTS_PER_TAB )
    {
        const int nFirstBlocked = SLOTS_PER_TAB - m_nLastTabSlots;
        for ( int i = 0; i < SLOTS_PER_TAB; ++i )
        {
            if ( i >= nFirstBlocked )
            {
                BlockSlot(m_ppSlots[i]);
            }
            else if ( !m_ppSlots[i]->m_bEnabled )
            {
                m_ppSlots[i]->m_bSlotEnabled = 1;
                m_ppSlots[i]->SetPrimaryTextureName(LString(""), 0, 0);
            }
        }
    }
    m_pTabSpin->SetMaximum(m_nTabCount - 1);
    return 1;
}

// 0x6CDA30
void CIFStorageRoom::SetItem(int nTab, int nSlot, CSOItem* pItem)
{
    CSOItem& item = m_vecItems.at(nSlot + SLOTS_PER_TAB * nTab);
    item = *pItem;   // operator= 0x579DA0
    if ( item.IsValid() )
    {
        item.SetRefItemId(pItem->GetRefItemId());
        if ( nTab != m_nCurTab )
            return;
        CSOItem* pShown = &m_vecItems.at(nSlot + SLOTS_PER_TAB * m_nCurTab);
        m_ppSlots[nSlot]->SetPrimaryTextureName(LString(pShown->GetRefObjData()->strAssocFileIcon), 0, 0);
        m_ppSlots[nSlot]->SetSlotObject(pShown);
    }
    else
    {
        if ( nTab != m_nCurTab )
            return;
        m_ppSlots[nSlot]->SetPrimaryTextureName(LString(""), 0, 0);
        m_ppSlots[nSlot]->SetSlotObject(NULL);
    }
}

// 0x6CCD00
CSOItem* CIFStorageRoom::GetItem(int nTab, int nSlot)
{
    return &m_vecItems.at(nSlot + SLOTS_PER_TAB * nTab);
}

// 0x6CCBF0
void CIFStorageRoom::ClearAllSlots()
{
    for ( int i = 0; i < m_nSlotCount; ++i )
    {
        m_vecItems.at(i).m_bValid = 0;
        m_vecItems.at(i).SetState24(0);
    }
    for ( int i = 0; i < SLOTS_PER_TAB; ++i )
    {
        m_ppSlots[i]->SetSlotObject(NULL);
        m_ppSlots[i]->SetPrimaryTextureName(LString(""), 0, 0);
    }
}

// 0x6CCD60
int CIFStorageRoom::FindEmptySlot(int nTab)
{
    if ( nTab >= m_nTabCount )
        return -1;
    for ( int i = 0; i < SLOTS_PER_TAB; ++i )
    {
        if ( !m_vecItems.at(SLOTS_PER_TAB * nTab + i).IsValid() )
            return SLOTS_PER_TAB * nTab + i;
    }
    return -1;
}

// 0x6CCE10
unsigned int CIFStorageRoom::FindEmptySlotNear(unsigned int nSlot)
{
    if ( !m_vecItems.at(nSlot).IsValid() )
        return nSlot;
    const int nFirst = SLOTS_PER_TAB * ((int)nSlot / SLOTS_PER_TAB);
    for ( int i = 0; i < SLOTS_PER_TAB; ++i )
    {
        if ( !m_vecItems.at(nFirst + i).IsValid() )
            return nFirst + i;
    }
    return nSlot;
}

// 0x6CD220
char CIFStorageRoom::IsEmpty()
{
    for ( int i = 0; i < m_nSlotCount; ++i )
    {
        if ( m_vecItems.at(i).IsValid() )
            return 0;
    }
    return 1;
}

// 0x6CCF00
void CIFStorageRoom::RefreshChangedItems()
{
    for ( int i = 0; i < m_nSlotCount; ++i )
    {
        // BUG(CL-2139): the storage index is compared with the page shown, and its slot window
        // refreshed only then (the slot of that index on the shown page).
        if ( m_vecItems.at(i).ConsumeReinforceCharge() && i == m_nCurTab )
            m_ppSlots[i]->RefreshQuantityState();
    }
}

// 0x6CC470
void CIFStorageRoom::SetGold(__int64 n64Gold)
{
    m_n64Gold = n64Gold;
    LWString strGold;
    FormatInt64Grouped(&strGold, n64Gold, 3, NULL);
    m_pGoldText->SetTextFormatted(L"%s", strGold.c_str());
    m_pGoldText->FontTexture().SetAllColorSlots(GetGoldAmountColor(m_n64Gold));
}

// 0x6CC120
void CIFStorageRoom::HidePageControls()
{
    m_resource.FindValueByKey(CONTROL_GOLD_TEXT, true)->SetVisible(0);
    m_resource.FindValueByKey(CONTROL_GOLD_BUTTON, true)->SetVisible(0);
    m_resource.FindValueByKey(CONTROL_12, true)->SetVisible(0);
    m_resource.FindValueByKey(CONTROL_14, true)->SetVisible(0);
}

// 0x6CC190
char CIFStorageRoom::CanStoreItem(CSOItem* pItem)
{
    if ( !pItem )
        return 0;
    return (char)(pItem->GetRefObjData()->byCanBorrow >> 7);
}
