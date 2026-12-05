#include "CIFSystemWnd.h"
#include "CGInterface.h"                        // g_pCGInterface, CenterNifWnd
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CNIFWnd.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "SInterfaceNetSenderView.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB138 (registered at 0xD6E3A0): "CIFSystemWnd", sizeof 0x7DC, base CIFMainFrame.
SGWndRuntimeClass g_CIFSystemWndRuntimeClass("CIFSystemWnd", CIFSystemWnd::CreateObject,
                                             CIFSystemWnd::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                             sizeof(CIFSystemWnd), 0);

// 0xDAC468: the CIFSystemWnd message map, walked by the unported dispatcher.
extern BYTE g_CIFSystemWndMessageMap_DAC468;

// --- unported callees ---
// CGInterface (unported member): the help window (32) toggled.
extern void (__thiscall* CGInterface_ToggleHelpWindow)(CGInterface* pInterface);                     // 0x79F690
// CGlobalDataManager (+0xB6C controller, owner unresolved): the controller is switched off.
extern void (__thiscall* CGlobalDataManager_ClearControllerEnabled)(CGlobalDataManager* pMgr);       // 0x8CBC60
// The enchant window (NIF 168, unported; copied from CIFInventory): its busy flag, the enchant pane,
// the pane's busy flag and the pane's slot 40 (stop).
extern BYTE     (__thiscall* GetByteField0x7A0)(CNIFWnd* pWnd);                                    // 0x591500
extern CNIFWnd* (__thiscall* GetField0x798)(CNIFWnd* pWnd);                                        // 0x5914E0
extern BYTE     (__thiscall* GetByteField0x7AC)(CNIFWnd* pPane);                                   // 0x591520
extern void     (__thiscall* CallActiveTabVfn160)(CNIFWnd* pTab);                                  // 0x59C640 (owner free)

namespace
{
    const char* const s_szLayout     = "resinfo\\ifsystemwnd.txt";
    const char* const s_szOptionFile = "res_ui\\optionwnd.2dt";
    const int   KEY_ESCAPE     = 27;
    const DWORD NIF_ENCHANT    = 168;
    const int   ROW_X          = 31;    // the first button's place inside the window
    const int   ROW_Y          = 58;
    const int   ROW_STEP       = 34;    // per menu row: the next button, the frame
    const int   WINDOW_STEP    = 38;    //               the window height
    const int   SHADOW_STEP    = 28;    //               the shadow frame height
    const int   FRAME_BASE_CY  = 15;
    const int   WINDOW_BASE_CY = 60;

    // A running enchant (NIF 168) is stopped.
    void StopRunningEnchant()
    {
        CNIFWnd* pEnchant = g_NInterfaceResource.GetInterface(NIF_ENCHANT);   // inlined 0x799580
        if ( !pEnchant || GetByteField0x7A0(pEnchant) )
            return;
        CNIFWnd* pPane = GetField0x798(pEnchant);
        if ( pPane && GetByteField0x7AC(pPane) )
            CallActiveTabVfn160(pPane);
    }
}

// 0x6F6A70
CIFSystemWnd::CIFSystemWnd()   // : CIFMainFrame() (0x816F20)
{
    // The button pointers are set by OnCreate; the row map starts empty.
}

// 0x6F69A0 (scalar deleting 0x6F6B00, CTextBoard thunk 0x6F6A50): the row map (compiler-emitted member
// destruction), then ~CIFMainFrame (0x816F60).
CIFSystemWnd::~CIFSystemWnd()
{
}

// 0x6F6B20
CIFSystemWnd* CIFSystemWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSystemWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSystemWnd();
}

// 0x6F50D0
void CIFSystemWnd::DestroyObject(CIFSystemWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSystemWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6F6A40)
void* CIFSystemWnd::GetClassMetadataAddress()
{
    return &g_CIFSystemWndRuntimeClass;
}

// slot 1 (0x6F6A60): the dword at record+0x0C (0xEEB144).
int CIFSystemWnd::GetClassMetadataValue()
{
    return (int)g_CIFSystemWndRuntimeClass.pParent;
}

// slot 3 (0x6F50F0)
void* CIFSystemWnd::GetSharedDispatchMetadata()
{
    return &g_CIFSystemWndMessageMap_DAC468;
}

// slot 10 (0x6F6610)
char CIFSystemWnd::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pOptionButton  = m_resource.FindValueByKey(CONTROL_OPTION, true);
    m_pHelpButton    = m_resource.FindValueByKey(CONTROL_HELP, true);
    m_pRestartButton = m_resource.FindValueByKey(CONTROL_RESTART, true);
    m_pExitButton    = m_resource.FindValueByKey(CONTROL_EXIT, true);
    m_pOptionButton->SetVisible(0);
    m_pHelpButton->SetVisible(0);
    m_pRestartButton->SetVisible(0);
    m_pExitButton->SetVisible(0);
    m_mapRows[0] = CONTROL_OPTION;
    m_mapRows[1] = CONTROL_HELP;
    m_mapRows[3] = CONTROL_RESTART;
    m_mapRows[4] = CONTROL_EXIT;
    m_pUnusedButton = m_resource.FindValueByKey(CONTROL_UNUSED, true);
    if ( m_pUnusedButton )
        CGWnd::ScheduleWindowDelete(m_pUnusedButton);

    // The buttons of the rows one under the other; the frames and the window grow with them.
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    int nY = rcWindow.top + ROW_Y;
    const int nX = rcWindow.left + ROW_X;
    CIFWnd* pFrame = m_resource.FindValueByKey(CONTROL_FRAME, true);
    SIZE sizeFrame;
    pFrame->GetSize(&sizeFrame);
    CIFWnd* pShadow = m_resource.FindValueByKey(CONTROL_SHADOW_FRAME, true);
    SIZE sizeShadow;
    pShadow->GetSize(&sizeShadow);
    SIZE sizeWindow;
    GetSize(&sizeWindow);
    sizeFrame.cy  = FRAME_BASE_CY;
    sizeWindow.cy = WINDOW_BASE_CY;
    sizeShadow.cy = 0;
    for ( int i = 0; i < MENU_ROW_COUNT; ++i )
    {
        RowMap::iterator it = m_mapRows.find((BYTE)i);
        if ( it == m_mapRows.end() )
            continue;
        CIFWnd* pButton = m_resource.FindValueByKey(it->second, true);
        if ( !pButton )
            continue;
        pButton->MoveToAlias(nX, nY);
        pButton->SetVisible(1);
        sizeWindow.cy += WINDOW_STEP;
        nY            += ROW_STEP;
        sizeFrame.cy  += ROW_STEP;
        sizeShadow.cy += SHADOW_STEP;
    }
    pShadow->SetExtentAlias(sizeShadow.cx, sizeShadow.cy);
    pFrame->SetExtentAlias(sizeFrame.cx, sizeFrame.cy);
    SetExtentAlias(sizeWindow.cx, sizeWindow.cy);
    return 1;
}

// 0x6F5160 (WM_CHAR)
int CIFSystemWnd::OnChar(int nChar, int /*nRepeat*/, int /*nFlags*/)
{
    if ( nChar == KEY_ESCAPE )
        SetVisible(0);
    else
        CGWndBase::s_nInputSkipOnce = 1;   // inlined 0xB9DC20
    return 1;
}

// 0x6F5190 (control 10)
void CIFSystemWnd::OnOptionButton()
{
    ToggleOptionWnd(g_NInterfaceResource.GetInterface(NIF_OPTION) ? 0 : 1);
}

// 0x6F51C0 (control 11)
void CIFSystemWnd::OnHelpButton()
{
    SetVisible(0);
    CGInterface_ToggleHelpWindow(g_pCGInterface);
}

// 0x6F51F0 (control 13)
void CIFSystemWnd::OnRestartButton()
{
    CGlobalDataManager_ClearControllerEnabled(&g_GlobalDataManager);
    StopRunningEnchant();
    SetVisible(0);
    g_InterfaceNetSender.SendRestartRequest(RESTART_TO_SELECT);
}

// 0x6F5260 (control 14)
void CIFSystemWnd::OnExitButton()
{
    StopRunningEnchant();
    SetVisible(0);
    g_InterfaceNetSender.SendRestartRequest(RESTART_TO_EXIT);
}

// 0x6F5100
void CIFSystemWnd::ToggleOptionWnd(char bShow)
{
    if ( !bShow )
    {
        g_NInterfaceResource.RemoveInterface(NIF_OPTION);
        return;
    }
    CNIFWnd* pOption = g_NInterfaceResource.LoadInterfaceFile(s_szOptionFile, g_pCGInterface, false);
    CGInterface::CenterNifWnd(NIF_OPTION);
    pOption->RequestTailReorder();
    SetVisible(0);
}
