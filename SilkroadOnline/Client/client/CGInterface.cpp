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
#include "CIODecal.h"                           // the selection marker
#include "CCOSDataMgr.h"                        // the local player's COS list (SetSelectedTarget)
#include "CIItem.h"                             // g_CIItemRuntimeClass
#include "CICMonster.h"                         // g_CICMonsterRuntimeClass
#include "CICCos.h"                             // g_CICCosRuntimeClass
#include "CICUser.h"                            // g_CICUserRuntimeClass
#include "SFrPvpWndView.h"
#include "SNIFCommunityWndView.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "CIFStretchWnd.h"                      // the notice lines' frames (LoadEdgeTextures)
#include "CIFHelperBubbleWindow.h"
#include "CGFXVideo3d.h"                        // g_pCamera
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGameProcessView.h"                   // g_pGameProcess (0x00EED870)
#include <imm.h>                                // ImmGetContext / ImmSetConversionStatus
#include "GFXFileManager/FileManager.h"         // IFileManager (config\command.txt)
#include "gfx/gfxmainframe/StringLineReaderW.h" // CStringLineReaderW
#include "gfx/gfxmainframe/StringProcessW.h"    // CStringProcessW
#include "gfx/gfxmainframe/StringSeparatorsW.h" // STRING_SEPARATORS_W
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
// CIFMainPopup (control 25): its second panel, the equipment window (CIFEquipment).
extern CIFWnd* (__thiscall* CIFMainPopup_GetSecondPanel)(CIFMainPopup* pPopup);                    // 0x6A1D50
// CIFMainPopup: its first panel; OnCreate hands it windows 15 and 19 (+0x36C / +0x370).
struct SMainPopupFirstPanelView
{
    BYTE    abyIFWnd[0x36C];   // the CIFWnd base
    CIFWnd* pWnd15;            // +0x36C
    CIFWnd* pWnd19;            // +0x370
};
extern SMainPopupFirstPanelView* (__thiscall* CIFMainPopup_GetFirstPanel)(CIFMainPopup* pPopup);   // 0x6A1D20
// CIFFade (unported, record 0x00EECA34): the screen fade window; its colour at +0x36C.
extern SGWndRuntimeClass g_CIFFadeRuntimeClass;   // 0x00EECA34
struct SIFFadeView
{
    BYTE     abyIFWnd[0x36C];  // the CIFWnd base
    D3DCOLOR dwColor;          // +0x36C
};
// Window 83 keeps the main frame at +0x38C (set by OnCreate).
struct SMainFrameHolderView
{
    BYTE           abyIFWnd[0x38C];
    CGFXMainFrame* pMainFrame;  // +0x38C
};
// CIFNotify (controls 20 / 35 / 42): the line's vertical position and its text colour.
extern void (__thiscall* CIFNotify_SetVerticalPosition)(CIFWnd* pWnd, int y);                      // 0x7B3D40
extern void (__thiscall* CIFNotify_SetTextColor)(CIFWnd* pWnd, int nRed, int nGreen, int nBlue);    // 0x7B3D10
// CCharacterDependentData (unported; the static object g_charDependentDataView): the default camera.
extern void (__thiscall* CCharacterDependentData_SetDefaultCameraParameters)(SCharDependentDataView* pData); // 0x986FC0
// CIFEquipment: the slot object of equipment slot nSlot; its byte +0x28 is set while an item is in it.
struct SEquipSlotObjectView
{
    BYTE abyReserved[0x28];
    BYTE bHasItem;          // +0x28
};
extern SEquipSlotObjectView* (__thiscall* CIFEquipment_GetEquipSlotObject)(CIFWnd* pEquipment, int nSlot); // 0x6AB6E0
// CIFChatViewer (control 1): append a chat line.
extern void (__thiscall* CIFChatViewer_AppendChatMessage)(CIFWnd* pViewer, int nAlpha, DWORD dwColor,
                                                          const wchar_t* pszText, int nArg4, int nArg5); // 0x7ACA30
// CIFCOSManager (control 39): make the COS dwCosId the active one of the COS panel.
extern void (__thiscall* CIFCOSManager_SetActiveCOS)(CIFWnd* pWnd, DWORD dwCosId);                 // 0x810FD0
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
// 0x00EB6A48 (initially 1): a plain left click on a pick-up window makes it the drag window; only
// while the default cursor shows (CGInterface::SetCursor).
int g_bClickToDrag = 1;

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
    const int  CONTROL_COS_MANAGER     = 39;
    const int  CONTROL_CHAT_VIEWER     = 1;
    const int  CONTROL_OVERLAY_20      = 20;
    const int  CONTROL_OVERLAY_32      = 32;
    const int  CONTROL_OVERLAY_97      = 97;
    const int  EQUIP_SLOT_6            = 6;
    const DWORD CACHED_INDEX_EMPTY     = 47;   // m_dw61C without an item in equipment slot 6
    const int  CHAT_FORMAT_CHARS       = 1024;
    // byte_DB9520 (CP949: "the same command already exists (%d,%s)").
    const char s_szDuplicateCommand[]  = "\xb0\xb0\xc0\xba \xc4\xbf\xb8\xc7\xb5\xe5\xb0\xa1 \xc1\xb8\xc0\xe7 "
                                         "\xc7\xd1\xb4\xd9(%d,%s)";
    const int  DUPLICATE_COMMAND_LINE  = 3946;   // GInterface.cpp line of that assert
    // OnCreate
    const int  ROOT_WIDTH              = 1600;
    const int  ROOT_HEIGHT             = 1200;
    const int  ROOT_CONTROL_ID         = 0x10000000;
    const D3DCOLOR ROOT_FADE_COLOR     = 0xFF000000;
    const int  MAIN_POPUP_ASSERT_LINE  = 747;
    const int  CREATE_AFTER_TELEPORT   = 2;
    const DWORD STARTING_MSG_COLOR     = 0xFFDBC99B;
    const int  NOTIFY_20_Y             = 100;
    const int  NOTIFY_35_Y             = 130;
    const int  NOTIFY_42_Y             = 160;
    const int  CONTROL_WINDOW_15       = 15;
    const int  CONTROL_WINDOW_16       = 16;
    const int  CONTROL_WINDOW_19       = 19;
    const int  CONTROL_WINDOW_23       = 23;
    const int  CONTROL_WINDOW_26       = 26;
    const int  CONTROL_WINDOW_30       = 30;
    const int  CONTROL_MESSAGE_BOX     = 31;
    const int  CONTROL_WINDOW_83       = 83;
    const int  CONTROL_WINDOW_103      = 103;
    const int  CONTROL_WINDOW_161      = 161;
    const int  CONTROL_WINDOW_410      = 410;
    const int  CONTROL_QUICK_STATE     = 420;
    const int  CONTROL_QUICK_STATE_HALF = 421;
    // Setting\wndpos.dat: version, a reserved dword, the resolution, then (x, y) of these windows.
    const DWORD WNDPOS_FILE_VERSION    = 3;
    const int  s_anSavedWndIds[]       = { 25, 15, 19, 26, 28, 120, 32, 44, 135, 133 };
    // The texture slots of the selection marker (InitializeGameWindows loads slots 0..3).
    const int  DECAL_SLOT_OBJECT       = 1;
    const int  DECAL_SLOT_USER         = 2;
    const int  DECAL_SLOT_MONSTER      = 3;
    const BYTE COS_TYPE_4              = 4;   // SCOSInfo::byType whose panel entry is CCOSDataMgr::m_dwField14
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
    const int  TEXT_ROW_LIST_COUNT     = 3;
    const DWORD NIF_QUEST_LIST         = 76;
    const DWORD NIF_REPUTATION         = 166;
    const DWORD NIF_WINDOW_177         = 177;
    const DWORD NIF_QUEST_RE           = 188;
    const int  WND177_CHILD_646        = 646;
    const int  WND177_CHILD_700        = 700;

    const char* const s_szSourceFile   = "D:\\vss-od\\Silkroad\\Client\\client\\GInterface.cpp";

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
    m_nCursorOverride = -1;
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
    m_nDefaultCursor = 0;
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
    if ( m_nCursorOverride == -1 && m_nDefaultCursor != nValue )
        g_pControler->SetCursorResource(nValue);
    m_nDefaultCursor = nValue;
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

// --- small state members ---

// 0x777A00
void CGInterface::HideWnd161()
{
    m_pWnd161->SetVisible(0);
}

// 0x778C40
void CGInterface::SetActionFlag(BYTE bOn)
{
    if ( bOn )
        m_dw4F4 = GetTickCount();
    m_by4F8 = bOn;
}

// 0x778E50
void CGInterface::SetValues4AC(DWORD dwA, DWORD dwB, DWORD dwC)
{
    m_dw4AC = dwA;
    m_dw4B0 = dwB;
    m_dw4B4 = dwC;
}

// 0x778EF0
LList<SGInterfaceTextRowA>::Type* CGInterface::GetTextRowListA(BYTE byList)
{
    if ( byList < 1 || byList > TEXT_ROW_LIST_COUNT )
        return NULL;
    return &m_alistTextA[byList - 1];
}

// 0x778F20
LList<SGInterfaceTextRowB>::Type* CGInterface::GetTextRowListB(BYTE byList)
{
    if ( byList < 1 || byList > TEXT_ROW_LIST_COUNT )
        return NULL;
    return &m_alistTextB[byList - 1];
}

// 0x779680
void CGInterface::RestartTimer(BYTE byTimerId, BYTE byPeriod)
{
    KillTimer(byTimerId);
    m_dw708 = 1000 * byPeriod;
    // BUG(CL-1912): the timer runs with byPeriod milliseconds, not the byPeriod seconds kept at +0x708.
    AddTimer(byTimerId, byPeriod);
}

// 0x778650: select pTarget (NULL: clear the selection id only). The marker decal follows the target
// with a texture by its kind; a selected COS of the local player also becomes the COS panel's
// active entry.
void CGInterface::SetSelectedTarget(CIGIDObject* pTarget)
{
    if (!pTarget)
    {
        m_dwSelectedObjectId = 0;
        return;
    }

    DWORD dwGID = pTarget->m_dwGID;
    // (the original looks dwGID up with CIGIDObject::GetGidObject 0x9C3220 and drops the result)
    if (!pTarget->IsKindOf(&g_CIItemRuntimeClass) && m_dwSelectedObjectId != pTarget->m_dwGID)
        m_dwPrevSelectedObjectId = m_dwSelectedObjectId;
    m_dwSelectedObjectId = pTarget->m_dwGID;
    m_pSelectionDecal->Show(TRUE);

    if (pTarget->IsKindOf(&g_CICMonsterRuntimeClass) || pTarget->IsKindOf(&g_CICCosRuntimeClass))
        m_pSelectionDecal->SetTextureIndex(DECAL_SLOT_MONSTER);
    else if (pTarget->IsKindOf(&g_CICUserRuntimeClass))
        m_pSelectionDecal->SetTextureIndex(DECAL_SLOT_USER);
    else
        m_pSelectionDecal->SetTextureIndex(DECAL_SLOT_OBJECT);
    m_pSelectionDecal->SetTrackedObject(dwGID);
    m_pSelectionDecal->Show(TRUE);

    CCOSDataMgr* pCosData = g_pLocalPlayer->GetCosDataMgr();
    if (!pCosData->FindCos(dwGID))
        return;
    CIFWnd* pCosPanel = m_windows.FindValueByKey(CONTROL_COS_MANAGER, true);   // 0x799360 inlined
    if (pCosData->FindCos(dwGID)->byType == COS_TYPE_4)                        // 0x99DDB0 inlined
        CIFCOSManager_SetActiveCOS(pCosPanel, pCosData->m_dwField14);
    else
        CIFCOSManager_SetActiveCOS(pCosPanel, dwGID);
}

// 0x777E70
void CGInterface::SetCursor(int nCursor)
{
    if (nCursor == -1)
    {
        g_pControler->SetCursorResource(m_nDefaultCursor);
        g_bClickToDrag = 1;
    }
    else
    {
        g_pControler->SetCursorResource(nCursor);
        g_bClickToDrag = 0;
    }
    m_nCursorOverride = nCursor;
}

// 0x777B50
void CGInterface::UpdateCachedIndex()
{
    CIFWnd* pEquipment = CIFMainPopup_GetSecondPanel(GetMainPopup());
    m_dw61C = CACHED_INDEX_EMPTY - (CIFEquipment_GetEquipSlotObject(pEquipment, EQUIP_SLOT_6)->bHasItem != 0);
}

// 0x777C60
void CGInterface::PrintFormattedChat(int nAlpha, DWORD dwColor, int nArg, const wchar_t* pszFormat, ...)
{
    wchar_t szText[CHAT_FORMAT_CHARS];
    va_list args;
    va_start(args, pszFormat);
    vswprintf_s(szText, CHAT_FORMAT_CHARS, pszFormat, args);
    va_end(args);
    CIFChatViewer_AppendChatMessage(m_windows.FindValueByKey(CONTROL_CHAT_VIEWER, true), nAlpha, dwColor,
                                    szText, 0, nArg);
}

// 0x78BB50
bool CGInterface::LoadCommandDefinitions()
{
    IFileManager* pFM = g_Game.m_pMediaFM;   // 0x4F9C70
    HANDLE hFile = pFM->Open("config\\command.txt", GENERIC_READ, 0);    // slot 11
    if (hFile == INVALID_HANDLE_VALUE)
        return false;

    DWORD dwSize = pFM->GetFileSize(hFile, NULL);                         // slot 35
    // operator new maps to the CRT malloc in this build, so both buffers are released with free().
    char* pszAnsi = (char*)::operator new(dwSize + 1);
    pszAnsi[dwSize] = 0;
    DWORD dwRead = 0;
    pFM->Read(hFile, pszAnsi, dwSize, &dwRead);                           // slot 18
    pFM->Close(hFile);                                                    // slot 17

    int nChars = MultiByteToWideChar(CP_ACP, 0, pszAnsi, -1, NULL, 0);
    wchar_t* pszText = (wchar_t*)::operator new(2 * (nChars + 1));
    MultiByteToWideChar(CP_ACP, 0, pszAnsi, -1, pszText, nChars);
    pszText[nChars] = 0;
    free(pszAnsi);

    CStringLineReaderW reader(TRUE, TRUE);
    reader.Attach(pszText, nChars);
    STRING_SEPARATORS_W separators;
    separators.Add(L'"', 0);
    separators.Add(L' ', 0);
    LWString strName;
    while (CStringProcessW* pLine = reader.NextNonEmptyLine())
    {
        int nId = pLine->ReadInt(NULL, true);
        pLine->SkipTo(L'"', true);
        pLine->ReadToken(&strName, &separators, true, false);
        pLine->SkipTo(L'"', true);
        if (m_hashCommandIds.find(strName) != m_hashCommandIds.end()
            && !BSAssertDialog(DUPLICATE_COMMAND_LINE, s_szSourceFile, s_szDuplicateCommand, nId, strName.c_str()))
        {
            __debugbreak();
        }
        m_hashCommandIds[strName] = (DWORD)nId;
    }
    free(pszText);
    return true;
}

// 0x79A620
void CGInterface::RaiseOverlayWindows()
{
    m_windows.FindValueByKey(CONTROL_WINDOW_98, true)->RequestTailReorder();
    if (m_windows.FindValueByKey(CONTROL_WINDOW_98, true)->IsVisible())
    {
        CIFWnd* pWnd32 = m_windows.FindValueByKey(CONTROL_OVERLAY_32, true);
        if (pWnd32 && pWnd32->IsVisible())
            pWnd32->RequestTailReorder();
    }
    m_windows.FindValueByKey(CONTROL_OVERLAY_97, true)->RequestTailReorder();
    m_windows.FindValueByKey(CONTROL_OVERLAY_20, true)->RequestTailReorder();
    m_windows.FindValueByKey(CONTROL_NOTIFY, true)->RequestTailReorder();
    m_windows.FindValueByKey(CONTROL_NOTIFY_42, true)->RequestTailReorder();

    LVector<int>::Type vecIds;
    CollectChildControlIds(&vecIds);
    for (LVector<int>::Type::iterator it = vecIds.begin(); it != vecIds.end(); ++it)
    {
        CGWnd* pChild = GetChildById(*it);
        if (pChild && pChild->IsKindOf(&g_CIFMessageBoxRuntimeClass))
            pChild->RequestTailReorder();
    }
}

// 0x78C910 (slot 10): build the in-game interface from resinfo\ginterface.txt. nParam 0: a fresh
// login (the default camera is set); 2: a teleport (the warp sound plays).
char CGInterface::OnCreate(int nParam)
{
    if (!g_Game.m_settings.dwLanguage)
    {
        HIMC hImc = ImmGetContext(g_pMainFrame->GetHWnd());
        ImmSetConversionStatus(hImc, IME_CMODE_NATIVE, 0);
        ImmReleaseContext(g_pMainFrame->GetHWnd(), hImc);
    }
    SetVisible(0);
    LoadCommandDefinitions();
    if (!nParam)
        CCharacterDependentData_SetDefaultCameraParameters(&g_charDependentDataView);

    m_fCameraDistance = g_pMainFrame->m_Camera.fDistance;
    m_fCameraZoom     = m_fCameraDistance;
    g_pCamera->GetResolution();   // result unused (as in the original)

    m_windows.SetResourceNameAndHash("resinfo\\ginterface.txt");
    m_windows.CreateControlsFromLayout(LString("Create"), this);
    LoadWindowPositions();

    // The 1600x1200 black fade window over the game process.
    RECT rcRoot = { 0, 0, ROOT_WIDTH, ROOT_HEIGHT };
    m_pRootWnd = CGWnd::CreateWnd(reinterpret_cast<CGWnd*>(g_pGameProcess), &g_CIFFadeRuntimeClass, &rcRoot,
                                  ROOT_CONTROL_ID, 0);
    reinterpret_cast<SIFFadeView*>(m_pRootWnd)->dwColor = ROOT_FADE_COLOR;
    m_pRootWnd->SetVisible(0);

    m_windows.FindValueByKey(CONTROL_PLAYER_MINI_INFO, true);   // results unused
    m_windows.FindValueByKey(CONTROL_CHAT_VIEWER, true);
    m_pMainPopupWnd = m_windows.FindValueByKey(CONTROL_MAIN_POPUP, true);
    m_pWnd30        = m_windows.FindValueByKey(CONTROL_WINDOW_30, true);
    if (!m_pMainPopupWnd && !BSAssertDialog(MAIN_POPUP_ASSERT_LINE, s_szSourceFile, "Main Popup Window is not made"))
        __debugbreak();
    m_pMainPopupWnd->SetVisible(0);
    m_pMessageBox = static_cast<CIFMessageBox*>(m_windows.FindValueByKey(CONTROL_MESSAGE_BOX, true));
    m_pMessageBox->SetVisible(0);

    m_windows.FindValueByKey(CONTROL_PLAYER_MINI_INFO, true)->SetVisible(1);
    m_windows.FindValueByKey(CONTROL_WINDOW_16, true)->SetVisible(1);
    m_windows.FindValueByKey(CONTROL_WINDOW_98, true)->SetVisible(0);
    m_windows.FindValueByKey(CONTROL_WINDOW_23, true)->SetVisible(0);
    m_windows.FindValueByKey(CONTROL_WINDOW_26, true)->SetVisible(0);

    CIFMainPopup* pMainPopup = reinterpret_cast<CIFMainPopup*>(m_pMainPopupWnd);
    CIFWnd* pWnd15 = m_windows.FindValueByKey(CONTROL_WINDOW_15, true);
    CIFMainPopup_GetFirstPanel(pMainPopup)->pWnd15 = pWnd15;
    CIFWnd* pWnd19 = m_windows.FindValueByKey(CONTROL_WINDOW_19, true);
    CIFMainPopup_GetFirstPanel(pMainPopup)->pWnd19 = pWnd19;

    m_windows.FindValueByKey(CONTROL_WINDOW_99, true)->SetAlpha(0xFF);   // CTextBoard slot 9
    m_windows.FindValueByKey(CONTROL_WINDOW_99, true)->SetVisible(0);

    // The three notice lines: positions, frames and text colours.
    CIFNotify_SetVerticalPosition(m_windows.FindValueByKey(CONTROL_OVERLAY_20, true), NOTIFY_20_Y);
    CIFNotify_SetTextColor(m_windows.FindValueByKey(CONTROL_OVERLAY_20, true), 128, 45, 67);
    CIFNotify_SetVerticalPosition(m_windows.FindValueByKey(CONTROL_NOTIFY, true), NOTIFY_35_Y);
    static_cast<CIFStretchWnd*>(m_windows.FindValueByKey(CONTROL_NOTIFY, true))->LoadEdgeTextures(
        LString("interface\\ifcommon\\com_warning_edge2.ddj"), LString("interface\\ifcommon\\com_warning_edge.ddj"),
        LString("interface\\ifcommon\\com_warning_edge2.ddj"), LString("interface\\ifcommon\\com_warning_edge.ddj"));
    static_cast<CIFStretchWnd*>(m_windows.FindValueByKey(CONTROL_NOTIFY, true))->LoadSharedCornerTexture(
        LString("interface\\ifcommon\\com_warning_corner.ddj"));
    CIFNotify_SetTextColor(m_windows.FindValueByKey(CONTROL_NOTIFY, true), 0, 52, 92);
    CIFNotify_SetVerticalPosition(m_windows.FindValueByKey(CONTROL_NOTIFY_42, true), NOTIFY_42_Y);
    static_cast<CIFStretchWnd*>(m_windows.FindValueByKey(CONTROL_NOTIFY_42, true))->LoadEdgeTextures(
        LString("interface\\ifcommon\\com_quest_edge2.ddj"), LString("interface\\ifcommon\\com_quest_edge.ddj"),
        LString("interface\\ifcommon\\com_quest_edge2.ddj"), LString("interface\\ifcommon\\com_quest_edge.ddj"));
    static_cast<CIFStretchWnd*>(m_windows.FindValueByKey(CONTROL_NOTIFY_42, true))->LoadSharedCornerTexture(
        LString("interface\\ifcommon\\com_quest_corner.ddj"));
    CIFNotify_SetTextColor(m_windows.FindValueByKey(CONTROL_NOTIFY_42, true), 0, 91, 66);

    m_pWnd161 = m_windows.FindValueByKey(CONTROL_WINDOW_161, true);
    m_pWnd161->SetVisible(0);
    m_pWnd410 = m_windows.FindValueByKey(CONTROL_WINDOW_410, true);
    m_pWnd410->SetVisible(0);
    m_pQuickStateWnd = m_windows.FindValueByKey(CONTROL_QUICK_STATE, true);
    m_pQuickStateWnd->m_byPhaseGate = 0;       // inline setter 0xB9DAD0
    m_pQuickStateHalfWnd = m_windows.FindValueByKey(CONTROL_QUICK_STATE_HALF, true);
    m_pQuickStateHalfWnd->m_byPhaseGate = 0;
    m_pHelperBubble = static_cast<CIFHelperBubbleWindow*>(m_windows.FindValueByKey(CONTROL_OVERLAY_97, true));
    m_pHelperBubble->SetVisible(0);
    m_pWnd103 = m_windows.FindValueByKey(CONTROL_WINDOW_103, true);
    m_pWnd103->SetVisible(0);

    UpdateCachedIndex();
    if (nParam == CREATE_AFTER_TELEPORT)
        g_pSoundBody->PlayUiSound(L"snd_warp");
    m_wInputState = 0;
    ArrangeWindows();

    // BUG(CL-1913): the start-up text is passed as the format string (a '%' in it is expanded).
    PrintFormattedChat(0xFF, STARTING_MSG_COLOR, 1, g_TextStringManager.GetText(L"UIIT_STT_STARTING_MSG")->c_str());
    SetCursor(-1);
    SetVisible(0);
    RefreshCameraAndWorldMap(1, 1);
    FindWindowsAtPoint(g_pControler->m_nMouseX, g_pControler->m_nMouseY, &m_listHoverWindows);
    SetExtentAlias(GetCurrentDisplayConfig()->nScreenWidth, GetCurrentDisplayConfig()->nScreenHeight);

    m_afCameraTarget[0] = g_pMainFrame->m_Camera.vLookAt.x;
    m_afCameraTarget[1] = g_pMainFrame->m_Camera.vLookAt.y;
    m_afCameraTarget[2] = g_pMainFrame->m_Camera.vLookAt.z;
    m_dwSubstituteRefObjId = g_Game.GetEventRefObjId(0);
    m_pCameraSlid = new CCameraSlid();
    m_pCameraSlid->m_pCamera = &g_pMainFrame->m_Camera;
    reinterpret_cast<SMainFrameHolderView*>(m_windows.FindValueByKey(CONTROL_WINDOW_83, true))->pMainFrame = g_pMainFrame;
    return 1;
}

// 0x79A840
void CGInterface::SaveWndPosition(DWORD nControlId, int x, int y)
{
    POINT pt;
    pt.x = x;
    pt.y = y;
    m_mapWndPositions[nControlId] = pt;
}

// 0x79EB20
void CGInterface::LoadWindowPositions()
{
    char szPath[512];
    sprintf_s(szPath, sizeof(szPath), "%s\\Setting\\wndpos.dat", g_pMainFrame->m_szProgramDir);
    FILE* pFile = NULL;
    fopen_s(&pFile, szPath, "rb+");
    if (!pFile)
        return;

    DWORD dwVersion = 0;
    DWORD dwReserved = 0;
    int nWidth = 0;
    int nHeight = 0;
    fread(&dwVersion, sizeof(dwVersion), 1, pFile);
    if (dwVersion == WNDPOS_FILE_VERSION)
    {
        fread(&dwReserved, sizeof(dwReserved), 1, pFile);
        fread(&nWidth, sizeof(nWidth), 1, pFile);
        fread(&nHeight, sizeof(nHeight), 1, pFile);
    }
    if (dwVersion != WNDPOS_FILE_VERSION
        || nWidth != GetCurrentDisplayConfig()->nScreenWidth
        || nHeight != GetCurrentDisplayConfig()->nScreenHeight)
    {
        fclose(pFile);
        SaveWindowPositions();
        return;
    }

    for (int i = 0; i < _countof(s_anSavedWndIds); ++i)
    {
        int x = 0;
        int y = 0;
        fread(&x, sizeof(x), 1, pFile);
        fread(&y, sizeof(y), 1, pFile);
        if (CIFWnd* pWnd = m_windows.FindValueByKey(s_anSavedWndIds[i], true))
            pWnd->MoveTo(x, y);
        SaveWndPosition(s_anSavedWndIds[i], x, y);
    }
    fclose(pFile);
}

// --- queued actions ---

// 0x783B70
void CGInterface::AddQueuedAction(int nAction, int nParam)
{
    SGInterfaceValuePair entry;
    entry.nFirst = nAction;
    entry.nSecond = nParam;
    m_listQueuedActions.push_back(entry);
}

// 0x783CB0: every entry of nAction takes nParam.
void CGInterface::UpdateQueuedAction(int nAction, int nParam)
{
    for ( LList<SGInterfaceValuePair>::Type::iterator it = m_listQueuedActions.begin();
          it != m_listQueuedActions.end(); ++it )
    {
        if ( it->nFirst == nAction )
            it->nSecond = nParam;
    }
}

// 0x784F70: the first entry of nAction only.
void CGInterface::RemoveQueuedAction(int nAction)
{
    for ( LList<SGInterfaceValuePair>::Type::iterator it = m_listQueuedActions.begin();
          it != m_listQueuedActions.end(); ++it )
    {
        if ( it->nFirst == nAction )
        {
            m_listQueuedActions.erase(it);
            return;
        }
    }
}

// --- transient items ---

// 0x783D00
CSOItem* CGInterface::GetTransientItem(BYTE byIndex)
{
    int nIndex = 0;
    for ( LList<CSOItem*>::Type::iterator it = m_listTransientItems.begin();
          it != m_listTransientItems.end(); ++it, ++nIndex )
    {
        if ( nIndex == byIndex )
            return *it;
    }
    return NULL;
}

// 0x784FE0: a NULL entry stays in the list.
void CGInterface::DeleteTransientItem(BYTE byIndex)
{
    int nIndex = 0;
    for ( LList<CSOItem*>::Type::iterator it = m_listTransientItems.begin();
          it != m_listTransientItems.end(); ++it, ++nIndex )
    {
        if ( nIndex == byIndex )
        {
            if ( CSOItem* pItem = *it )
            {
                m_listTransientItems.erase(it);
                delete pItem;   // ~CSOItem (0x8BEDD0) + free
            }
            return;
        }
    }
}

// --- camera ---

// 0x78DB20
void CGInterface::SetCameraDistanceBoth(float fDistance)
{
    m_fCameraDistance = fDistance;
    m_fCameraZoom = fDistance;
}

// --- panels ---

// 0x799140
BOOL CGInterface::IsWndVisible(int nId)
{
    CIFWnd* pWnd = m_windows.FindValueByKey(nId, true);
    return pWnd && pWnd->IsVisible();
}

// 0x7992C0
void CGInterface::HideMainPopupWnd()
{
    m_pMainPopupWnd->SetVisible(0);
}

// 0x799520
CGWndBase* CGInterface::FindWnd177Child646()
{
    return g_NInterfaceResource.GetInterface(NIF_WINDOW_177)->FindChildById(WND177_CHILD_646);
}

// 0x799540 (the inlined 0x58EEA0)
CGWndBase* CGInterface::FindWnd177Child700()
{
    return g_NInterfaceResource.GetInterface(NIF_WINDOW_177)->FindChildById(WND177_CHILD_700);
}

// 0x799B70
void CGInterface::CloseServerEventWnd()
{
    if ( g_NInterfaceResource.GetInterface(NIF_SERVER_EVENT) )
        g_NInterfaceResource.RemoveInterface(NIF_SERVER_EVENT);
}

// 0x799BC0
void CGInterface::ToggleReputationWnd(BYTE bOpen)
{
    CNIFWnd* pWnd = g_NInterfaceResource.GetInterface(NIF_REPUTATION);   // inlined 0x799970
    if ( bOpen )
    {
        if ( !pWnd )
            g_NInterfaceResource.LoadInterfaceFile("res_ui\\reputation.2dt", this, false);
    }
    else if ( pWnd )
    {
        g_NInterfaceResource.RemoveInterface(NIF_REPUTATION);
    }
}

// 0x799C80
void CGInterface::ToggleQuestReWnd(BYTE bOpen)
{
    CNIFWnd* pWnd = g_NInterfaceResource.GetInterface(NIF_QUEST_RE);   // inlined 0x7995B0
    if ( bOpen )
    {
        if ( !pWnd )
            g_NInterfaceResource.LoadInterfaceFile("res_ui\\quest_re.2dt", this, false);
    }
    else if ( pWnd )
    {
        g_NInterfaceResource.RemoveInterface(NIF_QUEST_RE);
    }
}

// 0x7990E0
void CGInterface::ToggleQuestListWindow()
{
    if ( g_NInterfaceResource.GetInterface(NIF_QUEST_LIST)->IsVisible() )
        g_NInterfaceResource.GetInterface(NIF_QUEST_LIST)->SetVisible(0);
    else
        g_NInterfaceResource.GetInterface(NIF_QUEST_LIST)->SetVisible(1);
}

// --- simple message boxes ---

// 0x7887E0
CGWnd* CGInterface::GetSimpleMsgBox(BYTE byKind)
{
    LMap<BYTE, CGWnd*>::Type::iterator it = m_mapSimpleMsgBox.find(byKind);
    if ( it == m_mapSimpleMsgBox.end() )
        return NULL;
    return it->second;
}

// 0x788750
void CGInterface::CloseSimpleMsgBox(BYTE byKind)
{
    LMap<BYTE, CGWnd*>::Type::iterator it = m_mapSimpleMsgBox.find(byKind);
    if ( it == m_mapSimpleMsgBox.end() )
    {
        if ( !BSAssertDialog(5826, s_szSourceFile, "it != m_mapSimpleMsgBox.end()") )
            __debugbreak();
    }
    CGWnd::ScheduleWindowDelete(it->second);
    m_mapSimpleMsgBox.erase(it);
}
