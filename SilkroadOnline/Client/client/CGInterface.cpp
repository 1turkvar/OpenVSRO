#include "CGInterface.h"
#include "CCameraWorking.h"
#include "CMessageTipManager.h"
#include "ItemReuseDelayManager.h"
#include "CSOItem.h"
#include "CIFMessageBox.h"                      // g_CIFMessageBoxRuntimeClass
#include "CNInterfaceResource.h"                // g_NInterfaceResource: the NIF panels
#include "CNIFWnd.h"
#include "CCameraSlid.h"
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "SCharDependentDataView.h"             // g_charDependentDataView
#include "ClientOptions.h"                      // FillDefaultHotkeyVKs / LoadClientOptions
#include "CGame.h"                              // GetCurrentDisplayConfig, the option sets
#include "CControler.h"                         // g_pControler
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "SFrPvpWndView.h"
#include "SNIFCommunityWndView.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdlib.h>                             // free
#include <new>                                  // placement new
#include <stdio.h>                              // vswprintf_s
#include <stdarg.h>
#include <strsafe.h>                            // StringCchPrintfA (last: it deprecates the unsafe CRT names)

// --- unported owned objects (constructors / scalar deleting destructors) ---
extern CSkillCoolTimeManager* (__thiscall* CSkillCoolTimeManager_Construct)(void* pMemory);        // 0x9BB080
extern void (__thiscall* CSkillCoolTimeManager_ScalarDelete)(CSkillCoolTimeManager* p, unsigned int nFlags); // 0x9BB020
extern CSkillRunTimeManager* (__thiscall* CSkillRunTimeManager_Construct)(void* pMemory);          // 0x9C0320
extern void (__thiscall* CSkillRunTimeManager_ScalarDelete)(CSkillRunTimeManager* p, unsigned int nFlags);   // 0x9C03C0
extern CAutoPotion* (__thiscall* CAutoPotion_Construct)(void* pMemory);                            // 0x82D010
extern CObj* (__thiscall* CPreUseItem_Construct)(void* pMemory);                                   // 0x629ED0
extern void (__thiscall* CNavigationDeadreckon_Construct)(SNavDeadreckonView* pNav);               // 0x9EB200
extern void (__thiscall* CNavigationDeadreckon_Destruct)(SNavDeadreckonView* pNav);                // 0x9EB110

// --- other unported callees ---
extern void ToggleGlobalWndWithText(int nWnd, const wchar_t* pszText);                             // 0x77CB80
extern void (__thiscall* CCharacterDependentData_ClearPartyMembers)(SCharDependentDataView* pData); // 0x998BE0
extern void (__thiscall* CGlobalDataManager_ResetEntryValues)(CGlobalDataManager* pData);           // 0x9277F0
// CIFSystemMessage (control 68): the channel filter and the line append.
extern bool (__thiscall* CIFSystemMessage_IsMessageTypeEnabled)(CIFWnd* pWnd, int nType);          // 0x7B85F0
extern void (__thiscall* CIFSystemMessage_AppendFilteredMessage)(CIFWnd* pWnd, int nAlpha, DWORD dwColor,
                                                                 const wchar_t* pszText, int nArg4,
                                                                 int nArg5);                       // 0x7B89E0
extern void (__thiscall* CIFSystemMessage_DispatchSystemMessage)(CIFWnd* pWnd, char cType, int nTextId,
                                                                 DWORD dwColor, int nArg4, int nArg5); // 0x7B8B40
// CIFNotify (controls 35 / 42): show a notice line.
extern void (__thiscall* CIFNotify_ShowNotification)(CIFWnd* pWnd, const LWString* pText);         // 0x7B3EB0
// CIFPlayerMiniInfo (control 11): the Hwan gauge animation.
extern void (__thiscall* CIFPlayerMiniInfo_SetBerserkAnimation)(CIFWnd* pWnd, BYTE bAnimate);      // 0x7B4F40
// CAlramGuideMgrWnd (control 158): the guide icons by control id.
extern CGWnd* (__thiscall* CAlramGuideMgrWnd_GetOrCreateGuideWindow)(CGWnd* pManager, int nControlId); // 0x65C6F0
extern void (__thiscall* CAlramGuideMgrWnd_RemoveGuideWindow)(CGWnd* pManager, int nControlId);        // 0x65C870

// The message map of CGInterface (0xDB8D30; entries OnKeyDown 0x780610, OnKeyUp 0x78B660,
// HandleMessageBoxResult 0x788840).
extern BYTE g_CGInterfaceMessageMap_DB8D30;

CGInterface* g_pCGInterface = NULL;   // 0x0110F80C

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EEC014: "CGInterface", sizeof 0x854, base CIFWnd.
SGWndRuntimeClass g_CGInterfaceRuntimeClass("CGInterface",
                                            CGInterface::CreateObject,
                                            CGInterface::DestroyObject,
                                            &g_CIFWndRuntimeClass,
                                            sizeof(CGInterface), 0);

namespace
{
    const int  KEY_BINDING_COUNT       = 33;
    const int  CONTROL_SYSTEM_MESSAGE  = 68;
    const int  CONTROL_QUEST_INFO      = 45;
    const int  CONTROL_WINDOW_55       = 55;
    const int  CONTROL_WINDOW_98       = 98;
    const int  CONTROL_WINDOW_99       = 99;
    const int  CONTROL_CHECK_CONFIRM   = 101;
    const int  CONTROL_ALARM_GUIDE     = 158;
    const int  CONTROL_WINDOW_300      = 300;
    const int  CONTROL_WINDOW_301      = 301;
    const int  CONTROL_WINDOW_304      = 304;
    const DWORD NIF_WORLD_MAP          = 28;
    const DWORD NIF_COMMUNITY          = 176;
    const DWORD TIMER_11               = 11;
    const DWORD TIMER_CAMERA_TWEEN_A   = 4;
    const DWORD TIMER_CAMERA_TWEEN_B   = 5;
    const DWORD TIMER_22               = 22;
    const int  CONTROL_PLAYER_MINI_INFO = 11;
    const int  CONTROL_MAIN_POPUP      = 25;
    const int  CONTROL_NOTIFY          = 35;
    const int  CONTROL_NOTIFY_42       = 42;
    const int  GUIDE_LETTER_ALARM      = 55;
    const DWORD NIF_UNDER_MENU_BAR     = 175;
    const DWORD NIF_SERVER_EVENT       = 180;
    const DWORD NIF_FR_PVP             = 187;
    const DWORD NIF_OPEN_MARKET        = 197;
    const int  FR_PVP_RIGHT_MARGIN     = 207;
    const int  FR_PVP_TOP              = 77;
    const int  SYSTEM_MESSAGE_FORMAT_CHARS = 1024;

    const int   SYSTEM_MESSAGE_ALPHA   = 0xFF;
    const int   SYSTEM_MESSAGE_NOTICE  = 6;
    const DWORD COLOR_NOTICE           = 0xFFBACFF2;
    const DWORD COLOR_DEFAULT          = 0xFFDBC99B;

    const char* const s_szCreateSection = "Create";
}

// 0x78D050
CGInterface::CGInterface()   // : CIFWnd() (0x654520)
{
    // The containers (+0x458 .. +0x848) construct themselves; the original then clears a few again.
    CNavigationDeadreckon_Construct(&m_navDeadreckon);

    m_afCameraOffset[0] = 0.0f;
    m_by664 = 0;
    m_afCameraOffset[1] = 0.0f;
    m_bInterfaceOption = 0;
    m_afCameraOffset[2] = 0.0f;
    m_dw4EC = 0;
    m_pMainPopupWnd = NULL;
    g_pCGInterface = this;
    m_f7D0 = 100.0f;
    m_by7CD = 0;
    m_afCameraMotion[0] = 0.0f;
    m_by7CC = 0;
    m_afCameraMotion[2] = 0.0f;
    m_nCameraMode = 0;
    m_afCameraMotion[3] = 0.0f;
    m_by7D4 = 0;
    m_afCameraMotion[4] = 0.0f;
    m_bCameraFlag3CE = 0;
    m_afCameraMotion[1] = 0.0f;
    m_dw7D8 = 0;
    m_bWheelEnabled = 1;
    m_bCameraFlag3CD = 0;
    m_pCameraWorking = new CCameraWorking();
    m_by7DC = 0;
    m_set4FC.clear();
    m_f418 = 0.0f;
    m_f41C = 0.0f;
    m_f3F0 = 0.0f;
    m_f3F8 = 50.0f;
    m_n7B0 = -1;
    m_by4F8 = 0;
    m_dw4AC = 0;
    m_dw4B0 = 0;
    m_dw73C = 0;
    m_by79C = 0;
    m_n7A0 = 64;
    m_dw7A4 = 0;
    m_dw7A8 = 0;
    m_dw790 = 0;
    m_bHideStatusBars = 0;
    m_n50C = -1;
    m_dw4F0 = 0;
    m_nMouseX = 0;
    m_nMouseY = 0;
    m_by3CC = 1;
    m_adwTimerState[0] = 0;
    m_dw420 = 0;
    m_adwTimerState[1] = 0;
    m_adwTimerState[2] = 0;
    m_adwTimerState[3] = 0;
    m_by424 = 0;
    m_by7B4 = 0;
    m_by7B5 = 0;
    m_by7B6 = 0;
    m_by508 = 0;
    m_dw738 = 0;
    m_dw510 = 0;
    m_by509 = 0;
    m_by50A = 0;
    m_pMessageBox = NULL;
    m_nScreenX = 200;
    m_nScreenY = 200;
    m_by3F4 = 0;
    m_by620 = 0;
    m_dw4F4 = 0;
    m_bCountdownActive = 0;
    m_dwCountdownDeadline = 0x7FFFFFFF;

    m_pSkillCoolTime = NULL;
    if ( void* pMemory = operator new(0x14) )
        m_pSkillCoolTime = CSkillCoolTimeManager_Construct(pMemory);
    m_pItemReuseDelay = new CItemReuseDelayManager();
    m_pSkillRunTime = NULL;
    if ( void* pMemory = operator new(0x24) )
        m_pSkillRunTime = CSkillRunTimeManager_Construct(pMemory);
    m_pTargetingObject = NULL;
    if ( void* pMemory = MemCacheAlloc(0x20) )
        m_pTargetingObject = CPreUseItem_Construct(pMemory);
    m_f63C = 20.0f;
    m_f638 = 40.0f;
    m_dw7C8 = 0;
    m_bTimer13Active = 0;
    m_pHelperBubble = NULL;
    m_pWnd103 = NULL;
    m_by648 = 0xFF;

    FillDefaultHotkeyVKs(m_adwPrimaryKeyBinding, KEY_BINDING_COUNT);
    FillDefaultHotkeyVKs(m_adwSecondaryKeyBinding, KEY_BINDING_COUNT);
    LoadControlSettings();

    m_pMessageTip = new CMessageTipManager();
    m_apWindowRef[0] = NULL;
    m_apWindowRef[1] = NULL;
    if ( !m_listChatHistory.empty() )
        m_listChatHistory.clear();
    m_nChatHistoryCount = 0;
    m_adwArrowKey[0] = 0;
    m_adwArrowKey[1] = 0;
    m_adwArrowKey[2] = 0;
    m_pAutoPotion = NULL;
    if ( void* pMemory = operator new(0x3C) )
        m_pAutoPotion = CAutoPotion_Construct(pMemory);
    for ( int i = 0; i < 3; ++i )
        m_alistTextA[i].clear();
    for ( int i = 0; i < 3; ++i )
        m_alistTextB[i].clear();
    m_dw700 = 0;
    m_listPendingActions.clear();
    m_listTransientItems.clear();
    m_by64B = 0;
    m_pWnd161 = NULL;
    m_pQuickStateWnd = NULL;
    m_pQuickStateHalfWnd = NULL;
    m_wInputState = 0;
    m_by704 = 0;
    m_nTargetingMode = 0;
    m_nTargetingContext = -1;
    m_by7B7 = 0;
    m_dw814 = 0;
    m_dwPendingResource = 0;
    m_pWnd410 = NULL;
    m_bInputLock = 0;
    m_dw400 = 0;
    m_bDragging = 0;
    m_bDragMoved = 0;
    m_nDragX = 0;
    m_nDragY = 0;
    m_pBattleArena = NULL;
    m_pOpenMarket = NULL;
    m_pOpenMarketRegister = NULL;
    m_pOpenMarketBalance = NULL;
    m_dw708 = 0;
    m_dw70C = 0;
}

// 0x78C210 (scalar deleting 0x78D870, CTextBoard thunk 0x78C8F0)
CGInterface::~CGInterface()
{
    ToggleGlobalWndWithText(-1, NULL);
    g_pSoundBody->SelectEnvironmentSoundSet(NULL);
    delete m_pCameraWorking;
    g_pCGInterface = NULL;

    if ( m_pSkillCoolTime )
    {
        CSkillCoolTimeManager_ScalarDelete(m_pSkillCoolTime, 1);
        m_pSkillCoolTime = NULL;
    }
    delete m_pItemReuseDelay;
    m_pItemReuseDelay = NULL;
    if ( m_pSkillRunTime )
    {
        CSkillRunTimeManager_ScalarDelete(m_pSkillRunTime, 1);
        m_pSkillRunTime = NULL;
    }
    delete m_pMessageTip;
    m_pMessageTip = NULL;
    if ( m_pTargetingObject )
    {
        // Slot 2 of the CPreUseItem (scalar deleting, MemCacheFree).
        m_pTargetingObject->~CObj();
        MemCacheFree(m_pTargetingObject);
        m_pTargetingObject = NULL;
    }
    // BUG(CL-1911): the auto-potion settings (+0x6FC, operator new 0x3C) are never deleted.

    for ( LList<CSOItem*>::Type::iterator it = m_listTransientItems.begin();
          it != m_listTransientItems.end(); ++it )
    {
        delete *it;   // ~CSOItem (0x8BEDD0) + free
    }
    m_listTransientItems.clear();

    CNavigationDeadreckon_Destruct(&m_navDeadreckon);
    // The remaining containers, the message box manager, m_windows and CIFWnd destruct implicitly.
}

// 0x78D890
CGInterface* CGInterface::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CGInterface));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CGInterface();
}

// 0x777690
void CGInterface::DestroyObject(CGInterface* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CGInterface();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x78C8E0)
void* CGInterface::GetClassMetadataAddress()
{
    return &g_CGInterfaceRuntimeClass;
}

// slot 1 (0x78C900): the dword at record+0x0C (0xEEC020).
int CGInterface::GetClassMetadataValue()
{
    return (int)g_CGInterfaceRuntimeClass.pParent;
}

// slot 3 (0x7778A0)
void* CGInterface::GetSharedDispatchMetadata()
{
    return &g_CGInterfaceMessageMap_DB8D30;
}

// slot 11 (0x787B60): leave the game interface: clear the entry map, delete the object at +0x450,
// clear the party and the global entry values, and destroy the panels of the layout.
char CGInterface::OnDestroy()
{
    ClearEntryMap();
    delete m_pCameraSlid;   // vslot 0, flags 1; the pointer is not cleared
    CCharacterDependentData_ClearPartyMembers(&g_charDependentDataView);
    CGlobalDataManager_ResetEntryValues(&g_GlobalDataManager);
    m_windows.DestroyControlsFromLayout(LString(s_szCreateSection));
    return 1;
}

// --- panels by control id ---

// 0x798D10
CIFWnd* CGInterface::FindWindow98()
{
    return m_windows.FindValueByKey(CONTROL_WINDOW_98, true);
}

// 0x798D50
CIFWnd* CGInterface::GetWindow99()
{
    return m_windows.FindValueByKey(CONTROL_WINDOW_99, true);
}

// 0x799560
CIFWnd* CGInterface::GetWindow55()
{
    return m_windows.FindValueByKey(CONTROL_WINDOW_55, true);
}

// 0x7995A0
CIFWnd* CGInterface::GetQuestInfoWindow()
{
    return m_windows.FindValueByKey(CONTROL_QUEST_INFO, true);
}

// 0x7996E0
CIFWnd* CGInterface::GetCheckConfirmWindow()
{
    return m_windows.FindValueByKey(CONTROL_CHECK_CONFIRM, true);
}

// 0x799770
CIFWnd* CGInterface::GetWnd300()
{
    return m_windows.FindValueByKey(CONTROL_WINDOW_300, true);
}

// 0x799750
CIFWnd* CGInterface::GetWnd301()
{
    return m_windows.FindValueByKey(CONTROL_WINDOW_301, true);
}

// 0x7997D0
CIFWnd* CGInterface::GetWnd304()
{
    return m_windows.FindValueByKey(CONTROL_WINDOW_304, true);
}

// 0x799900
CGWnd* CGInterface::GetAlarmGuideManager()
{
    return m_windows.FindValueByKey(CONTROL_ALARM_GUIDE, true);
}

// 0x799920: the NIF world map (interface 28).
CGWnd* CGInterface::GetWorldMapWnd()
{
    return g_NInterfaceResource.GetInterface(NIF_WORLD_MAP);
}

// 0x799510: the NIF community window (interface 176).
CGWnd* CGInterface::GetCommunityWnd()
{
    return g_NInterfaceResource.GetInterface(NIF_COMMUNITY);
}

// --- small members ---

// 0x7789F0
BYTE CGInterface::SetWindowReference(CGWnd* pWnd, BYTE byIndex)
{
    m_apWindowRef[byIndex] = pWnd;
    return byIndex;
}

// 0x7787E0
void CGInterface::ClearMessageBoxReference(CObj* pWnd)
{
    if ( pWnd->IsKindOf(&g_CIFMessageBoxRuntimeClass) )
        m_pMessageBox = NULL;
}

// 0x779390
BOOL CGInterface::SetPendingResource(DWORD dwResource)
{
    if ( m_dwPendingResource || !dwResource )
        return FALSE;
    m_dwPendingResource = dwResource;
    return TRUE;
}

// 0x778DC0
void CGInterface::StartTimer11(DWORD dwPeriod)
{
    AddTimer(TIMER_11, dwPeriod);
}

// 0x77E0A0
void CGInterface::ClearPendingActions()
{
    m_listPendingActions.clear();
}

// 0x77E0B0
void CGInterface::ClearQueuedActions()
{
    m_listQueuedActions.clear();
}

// 0x783BC0
void CGInterface::AddPendingAction(int nAction, int nParam)
{
    SGInterfaceValuePair entry;
    entry.nFirst = nAction;
    entry.nSecond = nParam;
    m_listPendingActions.push_back(entry);
}

// 0x783C10
BOOL CGInterface::HasPendingAction(int nAction)
{
    for ( LList<SGInterfaceValuePair>::Type::const_iterator it = m_listPendingActions.begin();
          it != m_listPendingActions.end(); ++it )
    {
        if ( it->nFirst == nAction )
            return TRUE;
    }
    return FALSE;
}

// 0x789380: 0 when the key is taken.
BOOL CGInterface::RegisterOwnedData(DWORD dwKey, void* pData)
{
    if ( m_mapOwnedData.find(dwKey) != m_mapOwnedData.end() )
        return FALSE;
    m_mapOwnedData.insert(LMap<DWORD, void*>::Type::value_type(dwKey, pData));
    return TRUE;
}

// 0x7893F0
void* CGInterface::FindOwnedData(DWORD dwKey)
{
    LMap<DWORD, void*>::Type::iterator it = m_mapOwnedData.find(dwKey);
    if ( it == m_mapOwnedData.end() )
        return NULL;
    return it->second;
}

// 0x789450: free the data block (malloc'ed by its producer) and drop the key.
void CGInterface::RemoveOwnedData(DWORD dwKey)
{
    LMap<DWORD, void*>::Type::iterator it = m_mapOwnedData.find(dwKey);
    if ( it != m_mapOwnedData.end() )
    {
        free(it->second);
        m_mapOwnedData.erase(it);
    }
}

// 0x789300
DWORD CGInterface::GetActionBindingValue(int nSide, WORD wActionId)
{
    if ( !wActionId )
        return 0;
    LMap<DWORD, SGInterfaceActionBinding*>::Type::iterator it = m_mapActionBindings.find(wActionId);
    if ( it == m_mapActionBindings.end() )
        return 0;
    if ( nSide == 0 )
        return it->second->dwPrimaryValue;
    if ( nSide == 1 )
        return it->second->dwSecondaryValue;
    return 0;
}

// 0x7781B0: a line in the system message window (control 68) when its channel nType is enabled;
// notices (6) in light blue, the rest in beige.
void CGInterface::ShowSystemMessageByType(int nType, const wchar_t* pszText)
{
    CIFWnd* pWnd = m_windows.FindValueByKey(CONTROL_SYSTEM_MESSAGE, true);
    if ( !CIFSystemMessage_IsMessageTypeEnabled(pWnd, nType) )
        return;
    const DWORD dwColor = ( nType == SYSTEM_MESSAGE_NOTICE ) ? COLOR_NOTICE : COLOR_DEFAULT;
    CIFSystemMessage_AppendFilteredMessage(pWnd, SYSTEM_MESSAGE_ALPHA, dwColor, pszText, 0, 1);
}

// --- system messages and notices ---

// 0x778190
void CGInterface::ShowSystemMessage(int nType, int nTextId, DWORD dwColor, int nArg4, int nArg5)
{
    if ( CIFWnd* pWnd = m_windows.FindValueByKey(CONTROL_SYSTEM_MESSAGE, true) )
        CIFSystemMessage_DispatchSystemMessage(pWnd, (char)nType, nTextId, dwColor, nArg4, nArg5);
}

// 0x778280
void __cdecl CGInterface::ShowSystemMessageColorFormat(int nAlpha, DWORD dwColor, int nArg5,
                                                       const wchar_t* pszFormat, ...)
{
    wchar_t szText[SYSTEM_MESSAGE_FORMAT_CHARS];
    va_list args;
    va_start(args, pszFormat);
    vswprintf_s(szText, SYSTEM_MESSAGE_FORMAT_CHARS, pszFormat, args);
    va_end(args);
    if ( CIFWnd* pWnd = m_windows.FindValueByKey(CONTROL_SYSTEM_MESSAGE, true) )
        CIFSystemMessage_AppendFilteredMessage(pWnd, nAlpha, dwColor, szText, 0, nArg5);
}

// 0x77B580
void CGInterface::ShowNotificationIfNonEmpty(const LWString* pText)
{
    if ( pText->empty() )
        return;
    CIFNotify_ShowNotification(m_windows.FindValueByKey(CONTROL_NOTIFY, true), pText);
}

// 0x77B5B0
void CGInterface::ShowNotificationIfNonEmpty42(const LWString* pText)
{
    if ( pText->empty() )
        return;
    CIFNotify_ShowNotification(m_windows.FindValueByKey(CONTROL_NOTIFY_42, true), pText);
}

// 0x778AE0: the count goes into the local player; the gauge animates when forced, else a nonzero
// count shows it still and 0 leaves the window alone.
void CGInterface::SetAutoFlagNotifyWnd11(BYTE byHwanCount, int bForce)
{
    g_pLocalPlayer->m_byHwanCount = byHwanCount;
    BYTE bAnimate;
    if ( bForce )
        bAnimate = 1;
    else if ( byHwanCount )
        bAnimate = 0;
    else
        return;
    CIFPlayerMiniInfo_SetBerserkAnimation(m_windows.FindValueByKey(CONTROL_PLAYER_MINI_INFO, true), bAnimate);
}

// --- timers, cursor, camera tween ---

// 0x778DA0
void CGInterface::StopTimer22()
{
    m_dwCountdownValue = 0;
    KillTimer(TIMER_22);
}

// 0x777EC0
void CGInterface::SetBaseValue(int nValue)
{
    if ( m_n50C == -1 && (int)m_dw510 != nValue )
        g_pControler->SetCursorResource(nValue);
    m_dw510 = nValue;
}

// 0x78DB50: restart timers 4 and 5 with the new periods; the tween progress starts at 0.
void CGInterface::StartCameraTween(int nKind, int nRange, int nTimer4Period, int nTimer5Period)
{
    m_adwTimerState[0] = nKind;
    m_adwTimerState[1] = nTimer4Period;
    m_dw420 = nRange;
    m_adwTimerState[3] = nRange;
    m_adwTimerState[2] = nTimer5Period;
    if ( HasTimer(TIMER_CAMERA_TWEEN_A) )
        KillTimer(TIMER_CAMERA_TWEEN_A);
    if ( HasTimer(TIMER_CAMERA_TWEEN_B) )
        KillTimer(TIMER_CAMERA_TWEEN_B);
    m_f418 = 0.0f;
    m_f41C = 0.0f;
    AddTimer(TIMER_CAMERA_TWEEN_A, m_adwTimerState[1]);
    AddTimer(TIMER_CAMERA_TWEEN_B, m_adwTimerState[2]);
    m_by424 = 1;
}

// --- option file ---

// 0x77C190: only the hotkey table and the option byte are kept; the other option sets are read into
// defaults and dropped.
BOOL CGInterface::LoadControlSettings()
{
    SDisplaySettings displaySettings;
    SGameOptions gameOptions;
    SAudioOptions audioOptions;
    audioOptions.anVolume[SAudioOptions::CHANNEL_MUSIC] = 30;
    audioOptions.anVolume[SAudioOptions::CHANNEL_EFFECT] = 50;
    audioOptions.anVolume[SAudioOptions::CHANNEL_ENVIRONMENT] = 50;
    audioOptions.abMute[SAudioOptions::CHANNEL_MUSIC] = 0;
    audioOptions.abMute[SAudioOptions::CHANNEL_EFFECT] = 0;
    audioOptions.abMute[SAudioOptions::CHANNEL_ENVIRONMENT] = 0;
    BYTE byOptionFlag = 0;

    char szPath[512];
    StringCchPrintfA(szPath, sizeof(szPath), "%s\\Setting\\%s", g_pMainFrame->m_szProgramDir, "SROptionSet.dat");
    if ( !LoadClientOptions(szPath, &displaySettings, &audioOptions, &gameOptions, m_adwPrimaryKeyBinding,
                            &byOptionFlag) )
        return FALSE;
    WriteInterfaceOptionByte((char)byOptionFlag);
    return TRUE;
}

// --- window helpers ---

// 0x798D00
CIFMainPopup* CGInterface::GetMainPopup()
{
    // A CIFMainPopup (unported) registered as control 25.
    return reinterpret_cast<CIFMainPopup*>(m_windows.FindValueByKey(CONTROL_MAIN_POPUP, true));
}

// 0x7994E0
CNIFUnderMenuBar* CGInterface::GetUnderMenuBar()
{
    // A CNIFUnderMenuBar (unported) registered as NIF interface 175.
    return reinterpret_cast<CNIFUnderMenuBar*>(g_NInterfaceResource.GetInterface(NIF_UNDER_MENU_BAR));
}

// 0x799A10
SFrPvpWndView* CGInterface::GetFrPvpWnd()
{
    // The free-PVP window (unported) registered as NIF interface 187.
    return reinterpret_cast<SFrPvpWndView*>(g_NInterfaceResource.GetInterface(NIF_FR_PVP));
}

// 0x7994F0: the tab window of the community window (no NULL test, as the original).
CGWnd* CGInterface::GetCommunityTabWnd()
{
    return reinterpret_cast<SNIFCommunityWndView*>(g_NInterfaceResource.GetInterface(NIF_COMMUNITY))->pTabWnd;
}

// 0x798B70
void CGInterface::CenterWndOnScreen(CGWnd* pWnd, int nUnused)
{
    const SDisplayConfig* pDisplay = GetCurrentDisplayConfig();
    const int nCenterX = pDisplay->nScreenWidth / 2;
    const int nCenterY = pDisplay->nScreenHeight / 2;
    RECT rc;
    pWnd->GetRect(&rc);   // {x, y, cx, cy}
    static_cast<CIFWnd*>(pWnd)->MoveToAlias(nCenterX - rc.right / 2, nCenterY - rc.bottom / 2);   // slot 39
}

// 0x798FE0
void CGInterface::ToggleLetterAlarmIcon(BYTE bOn)
{
    CGWnd* pManager = GetAlarmGuideManager();
    if ( bOn )
        CAlramGuideMgrWnd_GetOrCreateGuideWindow(pManager, GUIDE_LETTER_ALARM);
    else
        CAlramGuideMgrWnd_RemoveGuideWindow(pManager, GUIDE_LETTER_ALARM);
}

// 0x799C30
void CGInterface::ToggleOpenMarketResources(BYTE bOpen)
{
    CNIFWnd* pWnd = g_NInterfaceResource.GetInterface(NIF_OPEN_MARKET);   // inlined 0x7999A0
    if ( bOpen )
    {
        if ( !pWnd )
            g_NInterfaceResource.LoadInterfaceFile("res_ui\\open_market_2.2dt", this, false);
    }
    else if ( pWnd )
    {
        g_NInterfaceResource.RemoveInterface(NIF_OPEN_MARKET);
    }
}

// 0x799CC0
void CGInterface::ToggleFrPvpWnd(BYTE bOpen)
{
    CNIFWnd* pWnd = g_NInterfaceResource.GetInterface(NIF_FR_PVP);
    if ( bOpen )
    {
        if ( !pWnd )
            g_NInterfaceResource.LoadInterfaceFile("res_ui\\frpvp.2dt", this, false);
        if ( g_NInterfaceResource.GetInterface(NIF_FR_PVP) )
            PositionFrPvpWnd();
    }
    else if ( pWnd )
    {
        g_NInterfaceResource.RemoveInterface(NIF_FR_PVP);
    }
}

// 0x799A20
void CGInterface::PositionFrPvpWnd()
{
    if ( !g_NInterfaceResource.GetInterface(NIF_FR_PVP) )
        return;
    const int x = GetCurrentDisplayConfig()->nScreenWidth - FR_PVP_RIGHT_MARGIN;
    if ( CNIFWnd* pWnd = g_NInterfaceResource.GetInterface(NIF_FR_PVP) )
        pWnd->MoveTo(x, FR_PVP_TOP);   // slot 38
}

// 0x79E5E0
void CGInterface::FocusServerEventWnd()
{
    if ( !g_NInterfaceResource.GetInterface(NIF_SERVER_EVENT) )   // inlined 0x799490
        return;
    g_NInterfaceResource.GetInterface(NIF_SERVER_EVENT)->ToggleVisible();
    OnWndToggled(g_NInterfaceResource.GetInterface(NIF_SERVER_EVENT));   // the twin 0x79AB80
}

// 0x79A7E0
void CGInterface::OnWndToggled(CGWnd* pWnd)
{
    if ( !IsVisible() )
        return;
    if ( pWnd->IsVisible() )
    {
        pWnd->RequestTailReorder();   // slot 20
        RaiseOverlayWindows();
        g_pSoundBody->PlayUiSound(L"snd_window_open");
    }
    else
    {
        g_pSoundBody->PlayUiSound(L"snd_window_close");
    }
}

// --- the open-market windows ---

// 0x7795E0
void CGInterface::DestroyWindow520()
{
    if ( m_pOpenMarket )
    {
        m_pOpenMarket->~CNIFWnd();   // slot 2, flags 1: then MemCacheFree
        MemCacheFree(m_pOpenMarket);
        m_pOpenMarket = NULL;
    }
}

// 0x779610
void CGInterface::DestroyWindow521()
{
    if ( m_pOpenMarketRegister )
    {
        m_pOpenMarketRegister->~CNIFWnd();
        MemCacheFree(m_pOpenMarketRegister);
        m_pOpenMarketRegister = NULL;
    }
}

// 0x779640
void CGInterface::DestroyWindow522()
{
    if ( m_pOpenMarketBalance )
    {
        m_pOpenMarketBalance->~CNIFWnd();
        MemCacheFree(m_pOpenMarketBalance);
        m_pOpenMarketBalance = NULL;
    }
}
