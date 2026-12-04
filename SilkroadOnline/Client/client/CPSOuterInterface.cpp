#include "NavMesh_new/RegionManagerBody.h"   // (winsock2.h before windows.h, as the other window users)
#include "CPSOuterInterface.h"
#include <new>                                  // placement new
#include <stdarg.h>                             // va_list (SetInputBlockExceptions)
#include <stdio.h>                              // swprintf_s
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "SGWndRuntimeClass.h"
#include "CCameraWorking.h"
#include "CIFWnd.h"                             // the log text box (a CIFWnd-derived CIFTextBox)
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer (HandleDisconnect)
#include "CGFXMainFrame.h"                      // the main frame (0x0110F7D0): window, current process
#include "SDisplayConfigView.h"                 // GetCurrentDisplayConfig: the screen resolution
#include "SSoundManagerView.h"                  // g_pSoundManager (snd_error)
#include "SClientNetView.h"                     // g_pClientNet (the server notice)
#include "SServerNotice.h"
#include "SPerFrameObjectView.h"                // entity / terrain manager per-frame slots
#include "gfx/gfxmainframe/FrameTime.h"   // g_dwElapsedTime / g_fElapsedTime / g_dwFrameTime

// 0x00EED954 (registered at 0xD750D0): "CPSOuterInterface", sizeof 0x10C, base CPSilkroad.
SGWndRuntimeClass g_CPSOuterInterfaceRuntimeClass("CPSOuterInterface", CPSOuterInterface::CreateObject, CPSOuterInterface::DestroyObject,
                                                  &g_CPSilkroadRuntimeClass, sizeof(CPSOuterInterface), 0);

// Runtime-class records (built by the unported class-registration code).
extern SGWndRuntimeClass g_CPSQuitRuntimeClass;   // 0x00EED894
extern SGWndRuntimeClass g_CPSRestartRuntimeClass;   // 0x00EED994
extern SGWndRuntimeClass g_CPSVersionCheckRuntimeClass;   // 0x00EEDBE4
extern SGWndRuntimeClass g_CIFMessageBoxRuntimeClass;   // 0x00EE95A0

// Engine singletons driven by Update / Render (unported).
extern SPerFrameObjectView* g_pEntityManagerFrameView;   // 0x0110F7D8 CEntityManager
extern SPerFrameObjectView* g_pTerrainManagerFrameView;  // 0x0110F810 terrain / region manager
extern BYTE  g_soundManager;                              // 0x011123CC (receiver of the frame clock)

// The text table of the UI strings (receiver of GetText).
extern char g_nameTextTable;                              // 0x00EEDE90

// --- foreign functions (thiscall members modelled as typed pointers; the first parameter is ECX) ------
extern const LWString* (__thiscall* TextTable_GetText)(void* pTable, const wchar_t* pszKey);    // 0x8C9C30
// CInterfaceResource::FindValueByKey (unported): the child interface window with control id nKey.
extern CIFWnd* (__thiscall* CInterfaceResource_FindValueByKey)(CInterfaceResource* pResource, int nKey,
                                                               int nOne);                       // 0x8B51F0
// CIFTextBox (unported): clear the text, append a line in a colour.
extern void (__thiscall* CIFTextBox_Clear)(CIFWnd* pTextBox);                                    // 0x64EE40
extern void (__thiscall* CIFTextBox_AddTextDefaultColors)(CIFWnd* pTextBox, const LWString* pText,
                                                          int nZero, DWORD dwColor, int nOne);  // 0x64FA10
// CIFMessageBox (unported): box type and button setup of a fresh message box.
extern void (__thiscall* CIFMessageBox_SwitchBoxType)(CGWnd* pBox, int nType);                  // 0x643C20
// pfnOnButton: the plain function a button of the box calls (NULL: none; CPSTitle passes its URL opener).
extern void (__thiscall* CIFMessageBox_SetupMessageBox)(CGWnd* pBox, int nType, void (*pfnOnButton)());  // 0x644C90
// The frame clock of the renderer / sound facade (free, unported; the receiver is ECX).
extern void (__thiscall* FrameClock_Advance)(void* pOwner, DWORD dwElapsedMs);                  // 0xBBDA80

// Free functions (unported).
extern SDisplayConfigView* GetCurrentDisplayConfig();                                           // 0x4F9CD0
// Format the notice text of *pNotice (string-table formats, localtime); cdecl, result by value.
extern LWString FormatTimeNoticeMessage(const SServerNotice* pNotice);                          // 0x84A7F0

namespace
{
    const DWORD   kNoticeTextColor  = 0xFFDBC99B;
    const wchar_t kNetErrorCaption[] = L"NetError";                  // 0xDD8330
    const wchar_t kQuitNetOffKey[]   = L"UIIT_MSG_MSGBOX_NETOFF";    // 0xD9D7F8
    const int     kQuitBoxWidth  = 308;
    const int     kQuitBoxHeight = 148;

    const wchar_t* GetUiText(const wchar_t* pszKey)
    {
        return TextTable_GetText(&g_nameTextTable, pszKey)->c_str();
    }
}

// 0x8629A0
CPSOuterInterface::CPSOuterInterface()   // : CPSilkroad(); m_unusedList and m_inputBlockExceptions empty
{
    m_nInputLockCount = 0;
    m_nInputBlockDepth = 0;
    m_nState = -1;
    m_nEntryMode = -1;
    // Plain operator new (0x118 bytes); the original stores NULL when that allocation returns NULL.
    m_pCamera = new CCameraWorking();
}

// 0x862AC0
CPSOuterInterface* CPSOuterInterface::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CPSOuterInterface));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CPSOuterInterface();
}

// 0x860C40
void CPSOuterInterface::DestroyObject(CPSOuterInterface* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CPSOuterInterface();
        MemCacheFree(pObject);
    }
}

// slot 2 real destructor body (0x8628B0): the camera through its deleting destructor, then the
// exception set and the list (the inlined member destructors), then ~CPSilkroad.
CPSOuterInterface::~CPSOuterInterface()
{
    if ( m_pCamera )
        delete m_pCamera;
}

// slot 0 (0x862980)
void* CPSOuterInterface::GetClassMetadataAddress()
{
    return &g_CPSOuterInterfaceRuntimeClass;
}

// slot 1 (0x862990): the dword at record+0x0C (0x00EED960).
int CPSOuterInterface::GetClassMetadataValue()
{
    return (int)g_CPSOuterInterfaceRuntimeClass.pParent;
}

CIFWnd* CPSOuterInterface::FindLogTextBox()
{
    return CInterfaceResource_FindValueByKey(&m_resource, LOG_TEXTBOX_ID, 1);
}

// 0x860CA0
DWORD CPSOuterInterface::GetLogTextColor()
{
    CIFWnd* pLog = FindLogTextBox();
    if ( !pLog )
        return 0;
    return pLog->FontTextureView().dwColorDefault;
}

// slot 5 (0x860C60)
void CPSOuterInterface::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_LOG_CLEAR )
    {
        KillTimer(dwTimerId);
        CIFWnd* pLog = FindLogTextBox();
        if ( pLog )
            CIFTextBox_Clear(pLog);
    }
    CPSilkroad::OnTimer(dwTimerId);
}

// slot 12 (0x860CC0)
void CPSOuterInterface::UpdateChildrenAndOrder()
{
    if ( g_pEntityManagerFrameView )
        g_pEntityManagerFrameView->vfptr->Update(g_pEntityManagerFrameView);
    if ( g_pTerrainManagerFrameView )
        g_pTerrainManagerFrameView->vfptr->Update(g_pTerrainManagerFrameView);
    CPSilkroad::UpdateChildrenAndOrder();
    FrameClock_Advance(&g_soundManager, g_dwElapsedTime);
}

// slot 13 (0x860ED0)
int CPSOuterInterface::DispatchEnabledPhases()
{
    if ( g_pEntityManagerFrameView )
        return g_pEntityManagerFrameView->vfptr->Render(g_pEntityManagerFrameView);
    return 0;   // the original leaves EAX untouched here
}

// slot 40 (0x862450)
void CPSOuterInterface::ShowQuitDialog()
{
    SDisplayConfigView* pDisplay = GetCurrentDisplayConfig();
    RECT rcBox;   // {x, y, cx, cy} as CGWnd::CreateWnd takes it
    rcBox.left = pDisplay->nScreenWidth / 2 - 150;
    rcBox.top = GetCurrentDisplayConfig()->nScreenHeight / 2 - 72;
    rcBox.right = kQuitBoxWidth;
    rcBox.bottom = kQuitBoxHeight;

    if ( IsExactKindOf(&g_CPSRestartRuntimeClass) )
        return;

    if ( IsExactKindOf(&g_CPSVersionCheckRuntimeClass) )
    {
        MessageBoxW(g_pMainFrame->m_hWnd, GetUiText(kQuitNetOffKey), kNetErrorCaption, MB_OK);
        ChangeProcess(&g_CPSQuitRuntimeClass);
    }
    else
    {
        CGWnd* pBox = CGWnd::CreateWnd(g_pMainFrame->m_pProcess, &g_CIFMessageBoxRuntimeClass, &rcBox, 0, 0);
        CIFMessageBox_SwitchBoxType(pBox, 1);
        CIFMessageBox_SetupMessageBox(pBox, 1, NULL);
    }
    if ( m_nInputBlockDepth > 0 )
        AdjustInputLockCount(0);
}

// 0x8611D0
void CPSOuterInterface::HandleDisconnect(CMsgStreamBuffer* pMsg)
{
    pMsg->m_nRead = pMsg->m_nWritten;   // the packet body is not read

    SServerNotice notice;
    notice.byType = 0;
    notice.byKind = 0;
    notice.dwValue = 0;
    g_pClientNet->vfptr->GetServerNotice(g_pClientNet, &notice);
    LWString strNotice = FormatTimeNoticeMessage(&notice);

    CIFWnd* pLog = FindLogTextBox();
    if ( pLog )
    {
        CIFTextBox_AddTextDefaultColors(pLog, &strNotice, 0, kNoticeTextColor, 1);
        KillTimer(TIMER_LOG_CLEAR);
        AddTimer(TIMER_LOG_CLEAR, LOG_CLEAR_DELAY_MS);
    }
}

// 0x8613B0
void CPSOuterInterface::ShowErrorMessage(const wchar_t* pszText, DWORD dwColor)
{
    CIFWnd* pLog = FindLogTextBox();
    if ( pLog && !IsExactKindOf(&g_CPSVersionCheckRuntimeClass) )
    {
        LWString strText(pszText);
        CIFTextBox_AddTextDefaultColors(pLog, &strText, 0, dwColor, 1);
        g_pSoundManager->vfptr->PlayUiSound(g_pSoundManager, L"snd_error");
        KillTimer(TIMER_LOG_CLEAR);
        AddTimer(TIMER_LOG_CLEAR, LOG_CLEAR_DELAY_MS);
        return;
    }

    // MessageBox path: the escape "\n" / "\N" becomes a line break.
    LWString strSource(pszText);
    LWString strText;
    LWString::size_type nStart = 0;
    LWString::size_type nSlash = strSource.find(L'\\', 0);
    while ( nSlash != LWString::npos )
    {
        strText.append(strSource.substr(nStart, nSlash - nStart));
        wchar_t chNext = strSource.c_str()[nSlash + 1];   // the terminator when the slash is last
        if ( chNext == L'n' || chNext == L'N' )
        {
            strText.append(1, L'\n');
            nStart = nSlash + 2;
        }
        else
        {
            // BUG(CL-1042): the scan restarts AT the same backslash, which is found again forever.
            nStart = nSlash;
        }
        nSlash = strSource.find(L'\\', nStart);
    }
    strText.append(strSource.substr(nStart));
    MessageBoxW(g_pMainFrame->m_hWnd, strText.c_str(), kNetErrorCaption, MB_OK);
}

// 0x861850
void CPSOuterInterface::ShowLocalizedMessageBox(const wchar_t* pszKey)
{
    const wchar_t* pszText = GetUiText(pszKey);
    ShowErrorMessage(pszText, GetLogTextColor());
}

// 0x861890
void CPSOuterInterface::ShowCodedError(const wchar_t* pszKey, wchar_t chPrefix, int nCode)
{
    LWString strText(GetUiText(pszKey));
    wchar_t szSuffix[256];
    swprintf_s(szSuffix, 256, L"(%c%d)", chPrefix, nCode);
    strText.append(szSuffix);
    ShowErrorMessage(strText.c_str(), GetLogTextColor());
}

// 0x8619E0
void CPSOuterInterface::ShowLocalizedError(const wchar_t* pszKey, DWORD dwColor)
{
    ShowErrorMessage(GetUiText(pszKey), dwColor);
}

// 0x861A20
void CPSOuterInterface::ShowMessage(const wchar_t* pszText)
{
    ShowErrorMessage(pszText, GetLogTextColor());
}

// 0x861A40
void CPSOuterInterface::HandleCharacterCreationError(WORD wErrorCode)
{
    switch ( wErrorCode )
    {
    case 0x401:
        break;
    case 0x402: case 0x407: case 0x408: case 0x40A: case 0x40B:
    case 0x40E: case 0x413: case 0x416: case 0x417: case 0x418:
        ShowCodedError(L"UIO_MSG_ERROR_SEVER_CONNECT", ERROR_CODE_PREFIX, wErrorCode);
        break;
    case 0x403:
        ShowCodedError(L"UIO_SMERR_INVALID_CHARGEN_INFO", ERROR_CODE_PREFIX, wErrorCode);
        break;
    case 0x404:
        ShowLocalizedMessageBox(L"UIO_MSG_ERROR_CHARACTER_SELECTWEAPON");
        break;
    case 0x405:
        ShowLocalizedMessageBox(L"UIO_MSG_ERROR_CHARACTER_OVER_3");
        break;
    case 0x406:
        ShowCodedError(L"UIO_SMERR_FAILED_TO_CREATE_CHARACTER", ERROR_CODE_PREFIX, wErrorCode);
        break;
    case 0x409:
        ShowCodedError(L"UIO_SMERR_CANT_FIND_GAMESERVER", ERROR_CODE_PREFIX, wErrorCode);
        break;
    case 0x40C:
        ShowLocalizedMessageBox(L"UIO_MSG_ERROR_CHARACTER_NAME_STRING");
        break;
    case 0x40D:
        ShowLocalizedMessageBox(L"UIO_SMERR_NOT_ALLOWED_CHARNAME");
        break;
    case 0x40F:
        ShowCodedError(L"UIO_SMERR_CANT_ACCESS_PARENT_SERVER", ERROR_CODE_PREFIX, wErrorCode);
        break;
    case 0x410:
        ShowLocalizedMessageBox(L"UIO_MSG_ERROR_ID");
        break;
    case 0x411:
        ShowLocalizedMessageBox(L"UIO_MSG_ERROR_OVERLAP");
        break;
    case 0x412:
        ShowCodedError(L"UIO_SMERR_FAILED_TO_CREATE_NEW_USER", ERROR_CODE_PREFIX, wErrorCode);
        break;
    case 0x414:
        ShowLocalizedMessageBox(L"UIO_SMERR_MAX_USER_EXCEEDED");
        break;
    case 0x415:
        ShowCodedError(L"UIO_SMERR_FAILED_TO_ENTERLOBBY", ERROR_CODE_PREFIX, wErrorCode);
        break;
    default:
        ShowCodedError(L"", ERROR_CODE_PREFIX, wErrorCode);   // word_E17460: empty key
        break;
    }
}

// 0x8622A0
void CPSOuterInterface::SetInputBlocked(BYTE bBlock)
{
    // Only the transitions act: the first block (depth 0 -> 1) and the last unblock (-> 0).
    bool bEnable;
    if ( bBlock )
    {
        bool bFirst = m_nInputBlockDepth == 0;
        ++m_nInputBlockDepth;
        if ( !bFirst )
            return;
        bEnable = false;
    }
    else
    {
        if ( m_nInputBlockDepth > 0 )
            --m_nInputBlockDepth;
        if ( m_nInputBlockDepth != 0 )
            return;
        bEnable = true;
    }

    if ( m_inputBlockExceptions.size() == 0 )
    {
        SetEnabled(bEnable);
        return;
    }

    LVector<int>::Type controlIds;
    CollectChildControlIds(&controlIds);
    for ( LVector<int>::Type::iterator it = controlIds.begin(); it != controlIds.end(); ++it )
    {
        CGWnd* pChild = GetChildById(*it);
        if ( m_inputBlockExceptions.find(pChild) == m_inputBlockExceptions.end() )
            pChild->SetEnabled(bEnable);
    }
}

// 0x862410
void CPSOuterInterface::AdjustInputLockCount(BYTE bLock)
{
    if ( bLock )
        ++m_nInputLockCount;
    else
        --m_nInputLockCount;
    if ( m_nInputLockCount < 0 )
        m_nInputLockCount = 0;
    SetInputBlocked(bLock);
}

// 0x8626E0
void CPSOuterInterface::SetInputBlockExceptions(int nCount, ...)
{
    m_inputBlockExceptions.clear();
    va_list args;
    va_start(args, nCount);
    for ( ; nCount != 0; --nCount )
        m_inputBlockExceptions.insert(va_arg(args, CGWnd*));
    va_end(args);
}
