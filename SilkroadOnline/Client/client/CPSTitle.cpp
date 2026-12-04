#include "NavMesh_new/RegionManagerBody.h"   // (winsock2.h before windows.h, as the other window users)
#include "CPSTitle.h"
#include <new>                                  // placement new
#include <d3d9.h>                               // D3DRS_ZENABLE
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "SGWndRuntimeClass.h"
#include "CIFWnd.h"                             // the controls of the layout
#include "CCameraWorking.h"                     // the intro camera path (m_pCamera)
#include "CGFXMainFrame.h"                      // the main frame (0x0110F7D0): its camera, the next process
#include "CBufRender.h"                         // g_pGfxDevice_1112428 (the render-state wrapper)
#include "SClientNetView.h"                     // g_pClientNet: the gateway requests
#include "SWorldView.h"                         // g_World
#include "SIntroView.h"                         // g_Intro: the intro movie
#include "SIFScrollBarView.h"                   // the unity-server scroll bar position
#include "gfx/gfxmainframe/FrameTime.h"         // g_fElapsedTime
#include <stdio.h>                              // swprintf_s / sprintf_s / strcpy_s
#include <stdlib.h>                             // rand / _wtof
#include <string.h>                             // wcslen / wcsncmp
#include <string>                               // std::string (the ping endpoint host)
#include <shellapi.h>                           // ShellExecuteA
#include "GFXFileManager/FileManager.h"         // IFileManager (LoadServerList)
#include "gfx/gfxmainframe/StringLineReaderW.h" // CStringLineReaderW
#include "gfx/gfxmainframe/StringSeparatorsW.h" // STRING_SEPARATORS_W
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer (ProcessPacket)
#include "CIFStatic.h"                          // the overlay / text labels, the version label
#include "CLinkedScroll.h"
#include "CMsgHooker.h"                         // g_pMsgHooker
#include "CControler.h"                         // g_szScreenShotTag
#include "CNGFontCharManager.h"                 // SNGFont (the block-detail button font)
#include "StringConvert.h"                      // WideToLString / MultiToWide / MultiToLWString
#include "SClientSettingsView.h"                // g_clientSettings (accessor 0x4F9CA0 inlined)
#include "SDisplayConfigView.h"                 // GetCurrentDisplayConfig: the screen size
#include "SSoundManagerView.h"                  // g_pSoundManager
#include "SIFOListCtrlView.h"                   // the server list's row fields
#include "SIFLinkedScrollWndView.h"             // the unity text's CLinkedScroll part
#include "SConfirmCodeImageView.h"              // the confirmation-code picture (0x1002)
#include "Data/RefShopLookups.h"                // g_GlobalDataManager: the unity-server names

// Runtime-class records (defined with the class registration).
extern SGWndRuntimeClass g_CPSQuitRuntimeClass;              // 0x00EED894
extern SGWndRuntimeClass g_CPSCharacterSelectRuntimeClass;   // 0x00EED914

// 0xDD8A68: the CPSTitle message map {base map 0xE08E2C (CObjChild's), entries 0xEC34E0}; the entry
// table is filled by the dynamic initializer 0xD75890 and walked by the unported dispatcher 0xB92790
// (entries listed in CPSTitle.h).
extern BYTE g_CPSTitleMessageMap_DD8A68;

extern SWorldView  g_worldView;     // 0x01101950 (accessor 0x9EDD60 inlined)
extern SIntroView  g_Intro;         // 0x00EE7BE8 CIntro
// 0x00EED9B8: the unity-server window is active (LoadServerList found event\unity_server.txt).
extern int g_bUnityServer;

// --- foreign functions (thiscall members modelled as typed pointers; the first parameter is ECX) ------
// CInterfaceResource::FindValueByKey (unported): the child interface window with control id nKey.
extern CIFWnd* (__thiscall* CInterfaceResource_FindValueByKey)(CInterfaceResource* pResource, int nKey,
                                                               int nOne);                       // 0x8B51F0
// CUdpPingClient (unported; the object is m_pingClient).
extern void (__thiscall* CUdpPingClient_Construct)(SUdpPingClientView* pClient);                // 0x4AB180
extern void (__thiscall* CUdpPingClient_Destruct)(SUdpPingClientView* pClient);                 // 0x4AB2D0
extern void (__thiscall* CUdpPingClient_Close)(SUdpPingClientView* pClient);                    // 0x4AB380
extern void (__thiscall* CUdpPingClient_PingEndpoints)(SUdpPingClientView* pClient, WORD wId);  // 0x4AB5A0
// CCameraWorking::Advance (index UpdateCameraPath, unported): advance the path by fSeconds and sample it.
extern void (__thiscall* CCameraWorking_Advance)(CCameraWorking* pCamera, float fSeconds);       // 0x4E5BF0
// CIntro::ReleaseMovie (unported).
extern void (__thiscall* CIntro_ReleaseMovie)(SIntroView* pIntro);                               // 0x56A950
// CIFOListCtrl / CIFScrollBar / CIFSliderCtrl (unported).
extern int  (__thiscall* CIFOListCtrl_SetSelectedRow)(CIFWnd* pList, int nRow);                  // 0x80E320
extern int  (__thiscall* CIFOListCtrl_SetFirstVisibleRow)(CIFWnd* pList, int nRow);              // 0x80E3F0
extern int  (__thiscall* CIFScrollBar_SetPos)(CIFWnd* pScrollBar, int nPos);                     // 0x659150
extern void (__thiscall* CIFSliderCtrl_SetPos)(CIFWnd* pSlider, int nPos, int bNotify);           // 0x6598A0
// The cached render-state setter of the device wrapper.
extern int  (__thiscall* CachedRenderStateSet)(void* pWrapper, int nState, int nValue);          // 0x471360

// Free functions (unported).
// 0x834BC0: forward the camera frame to the sound listener at 0x00EED340 (its slot 4) when it exists.
extern void DispatchOptionalClientCallback(const D3DXVECTOR3* pPosition, const D3DXVECTOR3* pFront,
                                           const D3DXVECTOR3* pTop);

// --- login screen (ProcessPacket / OnCreate and their helpers) ---------------------------------------

// Runtime-class records (defined with the class registration).
extern SGWndRuntimeClass g_CIFButtonRuntimeClass;       // 0x00EE9828 (the "[Block Detail]" button)
extern SGWndRuntimeClass g_CIFMessageBoxRuntimeClass;   // 0x00EE95A0

extern SClientSettingsView g_clientSettings;    // 0x00EED578 (accessor 0x4F9CA0 inlined)
extern IFileManager*       g_pFileManager;      // 0x00EED344 (accessor 0x4F9C70 inlined)
// The text table of the UI strings (receiver of GetText).
extern char g_nameTextTable;                    // 0x00EEDE90
// 0x00EED310: a flag the outer screens write (0 / 1; setter 0x849C50); nothing in this client reads it.
extern int g_nOuterScreenFlag;
// 0x00EED9C0: the server name of the game (written by SelectServer; defined with the WinMain layer).
extern wchar_t g_szServerName[128];
// 0x00EED9BC: the shard of the last login request.
extern int g_nSelectedShardId;

extern void DebugLogPrintf(const char* pszFmt, ...);                                            // 0x49D640
extern const LWString* (__thiscall* TextTable_GetText)(void* pTable, const wchar_t* pszKey);    // 0x8C9C30

// CInterfaceResource (unported): the layout file of the screen, the controls of one of its layouts.
extern void (__thiscall* CInterfaceResource_SetResourceNameAndHash)(CInterfaceResource* pResource,
                                                                   const char* pszName);         // 0x8B50A0
extern void (__thiscall* CInterfaceResource_CreateControlsFromLayout)(CInterfaceResource* pResource,
                                                                     LString strLayout,
                                                                     CGWnd* pParent);            // 0x8B5580
// CUdpPingClient (unported; the object is m_pingClient).
extern void (__thiscall* CUdpPingClient_InitializeSocket)(SUdpPingClientView* pClient, HWND hWnd,
                                                          UINT nMessage);                         // 0x4AB350
extern void (__thiscall* CUdpPingClient_AddEndpoint)(SUdpPingClientView* pClient, WORD wId,
                                                     const std::string& strHost, WORD wPort);     // 0x4AB3F0
// CIFOListCtrl (unported): the server list.
extern int  (__thiscall* CIFOListCtrl_FindRowByText)(CIFWnd* pList, int nColumn, const wchar_t* pszText); // 0x80E640
extern void (__thiscall* CIFOListCtrl_GetCellText)(CIFWnd* pList, int nRow, int nColumn, LWString* pOut); // 0x80E260
extern void (__thiscall* CIFOListCtrl_GetCellData)(CIFWnd* pList, int nRow, int nColumn, int* pOut);      // 0x80E2C0
extern void (__thiscall* CIFOListCtrl_ClearRows)(CIFWnd* pList);                                           // 0x80DDC0
extern void (__thiscall* CIFOListCtrl_InsertRow)(CIFWnd* pList, int nRow, LWString strText, int nData,
                                                 DWORD dwColor);                                           // 0x80DE20
extern void (__thiscall* CIFOListCtrl_SetCellText)(CIFWnd* pList, int nRow, int nColumn, LWString strText,
                                                   int nData, DWORD dwColor);                              // 0x80E130
extern void (__thiscall* CIFOListCtrl_SetColumnTextStyleAlternate)(CIFWnd* pList, int nStyle);            // 0x80E4D0
extern void (__thiscall* CIFOListCtrl_AddColumn)(CIFWnd* pList, int nX, int nWidth);                       // 0x80EED0
extern void (__thiscall* CIFOListCtrl_SetHighlightRect)(CIFWnd* pList, int nX, int nY, int nCx, int nCy);  // 0x80CD50
extern void (__thiscall* CIFOListCtrl_SetSelectionTexture)(CIFWnd* pList, LString strTexture);             // 0x80D5D0
extern void (__thiscall* CIFOListCtrl_SetHoverTexture)(CIFWnd* pList, LString strTexture);                 // 0x80D690
extern void (__thiscall* CIFOListCtrl_SetColumnEnabled)(CIFWnd* pList, int nColumn, int nEnabled);        // 0x80E390
// CIFSliderCtrl (unported): the server list's and the unity window's sliders.
extern void (__thiscall* CIFSliderCtrl_SetOrientation)(CIFWnd* pSlider, BYTE byOrientation);              // 0x659850
extern void (__thiscall* CIFSliderCtrl_BindSliderControls)(CIFWnd* pSlider, CIFWnd* pFirst, CIFWnd* pSecond,
                                                           CIFWnd* pThumb);                                // 0x659620
extern void (__thiscall* CIFSliderCtrl_SetSliderValue)(CIFWnd* pSlider, int nValue);                       // 0x659840
extern void (__thiscall* CIFSliderCtrl_SetRange)(CIFWnd* pSlider, int nMin, int nMax, int nStep,
                                                 int bNotify);                                             // 0x6599E0
// CIFEdit (unported): the account / password edits.
extern HIMC (__thiscall* CIFEdit_AddEditStyle)(CIFWnd* pEdit, int nStyle);                                 // 0x635150
extern char (__thiscall* CIFEdit_IsFocused)(CIFWnd* pEdit);                                                // 0x634EA0
// CIFTextBox (unported; index name SetField0x39C): the log box (control 500) gets 15.
extern int  (__thiscall* CIFTextBox_SetField39C)(CIFWnd* pTextBox, int nValue);                            // 0x638C20
// CIFConfirmbox (unported): the confirmation-code box (control 47).
extern void (__thiscall* CIFConfirmbox_LoadConfirmationBitmap)(CIFWnd* pBox, int nWidth, int nHeight,
                                                               int nPackedSize, int nDataSize,
                                                               const BYTE* pData);                         // 0x62CAB0
extern void (__thiscall* CIFConfirmbox_ResetInput)(CIFWnd* pBox);                                          // 0x62CAF0
// CIFMessageBox (unported). pfnOnButton: the plain function a button of the box calls.
extern void (__thiscall* CIFMessageBox_SwitchBoxType)(CGWnd* pBox, int nType);                             // 0x643C20
extern void (__thiscall* CIFMessageBox_SetupMessageBox)(CGWnd* pBox, int nType, void (*pfnOnButton)());    // 0x644C90
// The embedded CGFontTexture of a CTextBoard (unported): every colour slot.
extern void (__thiscall* CGFontTexture_SetAllColorSlots)(void* pFont, DWORD dwColor);                      // 0x8B2B70
// SNGFont (font creation is foreign): build the GDI faces of a font record.
extern int  (__thiscall* SNGFont_CreateFaces)(SNGFont* pFont, int nHeight, short nPointSize,
                                              const char* pszName, char a, char b, char c);                // 0xBAA110
// CIntro (unported): the last key of the intro camera path (defaults kept when there is none).
extern void (__thiscall* CIntro_GetLastCameraKeyframe)(SIntroView* pIntro, WORD* pRegionId,
                                                       D3DXVECTOR3* pPosition, float* pTrack);             // 0x56BE40
// CCameraWorking::AddKey (index AddCameraKey, unported): a key of all five tracks at fTime.
extern void (__thiscall* CCameraWorking_AddKey)(CCameraWorking* pCamera, float fTime,
                                                const D3DXVECTOR3* pPosition, const float* pTrack);        // 0x4E67B0

// Free functions (unported).
extern SDisplayConfigView* GetCurrentDisplayConfig();                                                       // 0x4F9CD0
// 0x849C70: scale an interface window from the 1024x768 layout to the screen.
extern void ScaleInterfaceToViewport(CIFWnd* pWnd, int nZero);
// 0x4FB510: make wRegionId the active region and refresh the region list (the intro camera's region).
extern void SetActiveIdAndRefreshList(WORD wRegionId);
// 0xBB7930 / 0xBB79D0: read / write a registry string value (nonzero on success).
extern int  ReadRegistryString(HKEY hRoot, const char* pszKey, const char* pszValue, BYTE* pData,
                               DWORD* pcbData);
extern int  WriteRegistryString(HKEY hRoot, const char* pszKey, const char* pszValue, const BYTE* pData);
// 0x854790: the BYTE offset (not the character index) of the first pszFind in psz, -1 when none.
extern int  FindWideSubstring(const wchar_t* psz, const wchar_t* pszFind);

namespace
{
    const float kPingIntervalSec        = 3.0f;
    const float kServerListRefreshSec   = 5.0f;   // 0xE1B86C
}

// 0x86CF10
CPSTitle::CPSTitle()   // : CPSOuterInterface(); the maps, strings and the list empty
{
    CUdpPingClient_Construct(&m_pingClient);   // constructed between m_strSelectedChannel and m_pingServers
    m_dwPingStamp = 1;
    g_worldView.vfptr->SetOption(&g_worldView, WORLD_OPTION_TITLE, 2);
    m_pBlockDetailWnd = NULL;
    m_bBlockLinkOpened = 0;
    m_bLoginPending = 0;
}

// 0x86D070
CPSTitle* CPSTitle::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CPSTitle));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CPSTitle();
}

// 0x864720
void CPSTitle::DestroyObject(CPSTitle* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CPSTitle();
        MemCacheFree(pObject);
    }
}

// slot 2 real destructor body (0x86CD60): close the ping client, schedule the block-detail popup for
// deletion; then the members (the ping client between m_pingServers and m_strSelectedChannel in the
// original) and ~CPSOuterInterface.
CPSTitle::~CPSTitle()
{
    CUdpPingClient_Close(&m_pingClient);
    if ( m_pBlockDetailWnd )
    {
        CGWnd::ScheduleWindowDelete(m_pBlockDetailWnd);
        m_pBlockDetailWnd = NULL;
    }
    CUdpPingClient_Destruct(&m_pingClient);
}

// slot 0 (0x86CEF0)
void* CPSTitle::GetClassMetadataAddress()
{
    return &g_CPSTitleRuntimeClass;
}

// slot 1 (0x86CF00): the dword at record+0x0C (0x00EEDBD0).
int CPSTitle::GetClassMetadataValue()
{
    return (int)g_CPSTitleRuntimeClass.pParent;
}

// slot 3 (0x864800)
void* CPSTitle::GetSharedDispatchMetadata()
{
    return &g_CPSTitleMessageMap_DD8A68;
}

CIFWnd* CPSTitle::FindControl(int nControlId)
{
    return CInterfaceResource_FindValueByKey(&m_resource, nControlId, 1);
}

// slot 5 (0x864D40)
void CPSTitle::OnTimer(DWORD dwTimerId)
{
    CPSOuterInterface::OnTimer(dwTimerId);
    if ( dwTimerId == TIMER_BLOCK_DETAIL && m_pBlockDetailWnd )
    {
        m_pBlockDetailWnd->SetVisible(0);
        KillTimer(TIMER_BLOCK_DETAIL);
    }
}

// slot 11 (0x864810)
char CPSTitle::OnDestroy()
{
    g_worldView.vfptr->SetOption(&g_worldView, WORLD_OPTION_LOD, 1);
    CIntro_ReleaseMovie(&g_Intro);
    return 1;
}

// slot 12 (0x8691B0)
void CPSTitle::UpdateChildrenAndOrder()
{
    CPSOuterInterface::UpdateChildrenAndOrder();

    // Ping round: stamp every ping server, probe all endpoints.
    if ( g_pClientNet->nState == 1 )
    {
        m_fPingTimer -= g_fElapsedTime;
        if ( m_fPingTimer < 0.0f )
        {
            ++m_dwPingStamp;
            for ( LMap<DWORD, SPingServer>::Type::iterator it = m_pingServers.begin(); it != m_pingServers.end(); ++it )
                it->second.dwRefreshStamp = m_dwPingStamp;
            CUdpPingClient_PingEndpoints(&m_pingClient, PING_ALL_ENDPOINTS);
            m_fPingTimer = kPingIntervalSec;
        }
    }

    // Shard list refresh while the server list window is shown.
    if ( FindControl(CONTROL_SERVER_LIST_WINDOW)->IsVisible() )
    {
        m_fServerListRefresh -= g_fElapsedTime;
        if ( m_fServerListRefresh < 0.0f )
            RequestServerList(0);
    }

    m_fLoginCooldown -= g_fElapsedTime;

    // The intro camera path drives the main frame's camera.
    SGFXCamera& camera = g_pMainFrame->m_Camera;
    if ( m_pCamera->duration != 0.0f )
    {
        CCameraWorking_Advance(m_pCamera, g_fElapsedTime);
        camera.vLookAt.x = m_pCamera->pos[0];
        camera.vLookAt.y = m_pCamera->pos[1];
        camera.vLookAt.z = m_pCamera->pos[2];
        camera.fPitch    = m_pCamera->trackValue[0];
        camera.fYaw      = m_pCamera->trackValue[1];
        camera.fRoll     = m_pCamera->trackValue[2];
        camera.fDistance = m_pCamera->trackValue[3];
        DispatchOptionalClientCallback(&camera.vLookAt, &camera.vDirection, &camera.vUp);
    }
    g_worldView.vfptr->UpdateWorld(&g_worldView, &camera);

    // The intro camera reached its end: the login form.
    if ( m_nState == STATE_INTRO && m_pCamera->curTime == m_pCamera->duration )
        ShowLoginForm();

    if ( g_bUnityServer )
    {
        CIFWnd* pSlider = FindControl(CONTROL_UNITY_SLIDER);
        SIFScrollBarView* pScrollBar = reinterpret_cast<SIFScrollBarView*>(FindControl(CONTROL_UNITY_SCROLL));
        CIFSliderCtrl_SetPos(pSlider, pScrollBar->nPos, 1);
    }

    if ( g_Intro.pMovie )
        g_Intro.pMovie->vfptr->Update(g_Intro.pMovie);
}

// slot 13 (0x869430)
int CPSTitle::DispatchEnabledPhases()
{
    CPSOuterInterface::DispatchEnabledPhases();
    CachedRenderStateSet(&g_pGfxDevice_1112428, D3DRS_ZENABLE, 1);
    return g_worldView.vfptr->Draw(&g_worldView, 0);
}

// slot 17 (0x8658C0)
char CPSTitle::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message != WM_LBUTTONDOWN || m_nState != STATE_INTRO )
        return 0;
    ShowLoginForm();
    return 1;
}

// 0x864840
void CPSTitle::RequestServerList(BYTE bRequested)
{
    m_bServerListRequested = bRequested;
    g_pClientNet->vfptr->RequestShardList(g_pClientNet);
    m_fServerListRefresh = kServerListRefreshSec;
}

// 0x864C80 (command 44)
void CPSTitle::OnServerListOpen()
{
    SetServerListVisible(1, 0);
}

// 0x864CA0 (command 55)
void CPSTitle::OnServerListClose()
{
    SetServerListVisible(0, 0);
}

// 0x864C90 (command 12)
void CPSTitle::OnQuitClicked()
{
    ChangeProcess(&g_CPSQuitRuntimeClass);
}

// 0x869460 (command 11)
void CPSTitle::SubmitLogin()
{
    if ( !m_bLoginPending && m_nState == STATE_LOGIN )
        RequestLogin();
}

// 0x865210 (message 0x8064)
int CPSTitle::HandleLoginConfirmation(int /*wParam*/, int /*lParam*/)
{
    if ( m_nState == STATE_LOGIN_CONFIRM && CGWnd::GetMessageSenderControlId() == CONTROL_LOGIN_CONFIRM )
    {
        ChangeProcess(&g_CPSCharacterSelectRuntimeClass);
        static_cast<CPSOuterInterface*>(g_pMainFrame->m_pNextProcess)->m_nEntryMode = 0;
    }
    AdjustInputLockCount(0);
    return 0;
}

// 0x864CB0 (notify 0x806D from control 51)
int CPSTitle::OnServerListRowNotify(const SControlNotify* pNotify, int /*nUnused*/)
{
    return CIFOListCtrl_SetSelectedRow(FindControl(CONTROL_SERVER_LIST), pNotify->nValue);
}

// 0x864CE0 (notify 0x806B from control 54)
int CPSTitle::OnServerSliderScrolled(const SControlNotify* pNotify, int /*nUnused*/)
{
    return CIFOListCtrl_SetFirstVisibleRow(FindControl(CONTROL_SERVER_LIST), pNotify->nValue);
}

// 0x864D10 (notify 0x806B from control 76)
int CPSTitle::OnUnitySliderScrolled(const SControlNotify* pNotify, int /*nUnused*/)
{
    return CIFScrollBar_SetPos(FindControl(CONTROL_UNITY_SCROLL), pNotify->nValue);
}

// =====================================================================================================
// The login screen: packets, creation, the server list and the login form.
// =====================================================================================================

// 0x00EEDBC0
CPSTitle* CPSTitle::s_pNoAccountBoxOwner = NULL;

namespace
{
    const wchar_t kEmptyText[]          = L"";                            // 0xE17460
    const wchar_t kServerTag[]          = L"#$T";                         // marks a tagged server name
    const float   kFadeSeconds          = 0.5f;                           // 0xE1B7E0
    const float   kLoginCooldownSec     = 3.0f;
    const float   kNoPingYetSec         = 100000.0f;                      // 0xE1B8A8: no ping before 0xA106
    const float   kIntroFadeSeconds     = 3.0f;
    const float   kIntroFadeElapsed     = -15.0f;
    const double  kPercent              = 0.01f;                          // the float constant, promoted
    const double  kBlockButtonFactorX   = 0.4f;                           // 0xDD9260
    const double  kBlockButtonFactorY   = 0.3f;                           // 0xDD9258
    // The world's time of day for the title (0xDD8EF4, 0xDD8EF0, 0xDD8EEC, 0xDD8EE8): one at random.
    const float   kTitleTimesOfDay[4]   = { 0.20833333f, 0.58333331f, 0.75f, 0.95833331f };
    const char    kRegistryKey[]        = "Software\\Joymax\\Silkroad";
    const char    kRecentServerValue[]  = "RECENTSERVER";
    const char    kBrowser[]            = "IEXPLORE.EXE";

    // The default intro camera key (when the intro has none): region 0x694E.
    const WORD    kIntroRegionId        = 0x694E;

    // Server list colours.
    const DWORD   kRowColor             = 0xFFFFFFFF;
    const DWORD   kTaggedRowColor       = 0xFFFFDC50;
    const DWORD   kPingColor            = 0xFFC8C8C8;
    const DWORD   kTestServerColor      = 0xFFC0BDFF;
    const DWORD   kExcellentColor       = 0xFF6DFFEF;
    const DWORD   kCrowdedColor         = 0xFFFFDA49;
    const DWORD   kFullColor            = 0xFFFF5858;
    const DWORD   kFullServiceColor     = 0xFFFFB541;
    const DWORD   kVersionColor         = 0xFFFF8080;
    const DWORD   kBlackOverlay         = 0xFF000000;

    // Notification 0xFF1 (gateway connection) results.
    enum
    {
        CONNECT_OK              = 1,
        CONNECT_BAD_VERSION     = 2,
        CONNECT_NOT_SERVICE     = 3,
        CONNECT_FAILED          = 4,
    };
    // Notification 0xFF3 (login) results (the second dword); 3 has a sub-result (the first dword).
    enum
    {
        LOGIN_OK                    = 1,
        LOGIN_WRONG_PASSWORD        = 2,
        LOGIN_ACCOUNT_ERROR         = 3,
        LOGIN_ALREADY_CONNECTED     = 4,
        LOGIN_SERVER_ERROR_5        = 5,
        LOGIN_SERVER_BUSY           = 6,
        LOGIN_SERVER_ERROR_7        = 7,
        LOGIN_SERVER_ERROR_8        = 8,
        LOGIN_SERVER_ERROR_9        = 9,
        LOGIN_SERVER_ERROR_10       = 10,
        LOGIN_IP_LIMIT              = 11,
        LOGIN_BILLING_FAILED        = 12,
        LOGIN_BILLING_RELATED       = 13,
        LOGIN_ADULT_ONLY            = 14,
        LOGIN_TEEN_OVER_ONLY        = 15,
        LOGIN_TEEN_SERVER_ADULT     = 16,

        ACCOUNT_BLOCKED             = 1,
        ACCOUNT_CONNECT_IMPOSSIBLE  = 2,
        ACCOUNT_NO_INFO             = 3,
        ACCOUNT_FREE_USER_BLOCKED   = 4,

        CONFIRM_CODE_WRONG          = 2,   // 0x1003 detail
    };

    const wchar_t* GetUiText(const wchar_t* pszKey)
    {
        return TextTable_GetText(&g_nameTextTable, pszKey)->c_str();
    }

    SIFOListCtrlView* AsListView(CIFWnd* pList)
    {
        return reinterpret_cast<SIFOListCtrlView*>(pList);
    }

    int ClampToZero(int nValue)
    {
        return nValue < 0 ? 0 : nValue;
    }
}

// 0x867830
void CPSTitle::SServerEntry::AssignShard(const SShardInfo& shard)
{
    SShardInfo::operator=(shard);
    MultiToWide(strName.c_str(), &strDisplayName);
    int nTag = (int)strDisplayName.find(kServerTag, 0, 3);
    if ( nTag >= 0 )
    {
        bTaggedServer = 1;
        strDisplayName = strDisplayName.substr(0, nTag);
    }
    else
    {
        bTaggedServer = 0;
    }
}

// 0x864790
bool CPSTitle::EndsWithWideSubstring(const wchar_t* psz, const wchar_t* pszSuffix)
{
    const wchar_t* pCurrent = psz;
    const wchar_t* pNext = CharNextW(psz);
    size_t nSuffixLength = wcslen(pszSuffix);
    if ( !*psz )
        return false;
    while ( *pNext || wcsncmp(pCurrent, pszSuffix, nSuffixLength) )
    {
        pCurrent = CharNextW(pCurrent);
        pNext = CharNextW(pCurrent);
        if ( !*pCurrent )
            return false;
    }
    return true;
}

void CPSTitle::FadeControl(int nControlId, unsigned char byEndAlpha)
{
    CIFWnd* pWnd = FindControl(nControlId);
    pWnd->SetFadeMode(pWnd->m_currentAlpha, byEndAlpha, kFadeSeconds, 0.0f, 1);
}

// slot 6 (0x86BFC0)
int CPSTitle::ReturnZeroForArgument(void* pArg)
{
    CMsgStreamBuffer* pMsg = static_cast<CMsgStreamBuffer*>(pArg);
    DWORD dwResult = 0;
    DWORD dwDetail = 0;
    if ( pMsg->m_wMsgID != MSG_PING_SERVER_LIST )
    {
        if ( pMsg->m_nWritten < 8 )
        {
            pMsg->m_nRead = pMsg->m_nWritten;   // skip the body
            return 0;
        }
        pMsg->ReadBytes(&dwResult, sizeof(dwResult));
        pMsg->ReadBytes(&dwDetail, sizeof(dwDetail));
    }
    WORD wResultLow = LOWORD(dwResult);
    WORD wResultHigh = HIWORD(dwResult);

    switch ( pMsg->m_wMsgID )
    {
    case MSG_CONNECT_RESULT:
        switch ( dwResult )
        {
        case CONNECT_OK:
            RequestServerList(1);
            if ( g_pClientNet->nState == 1 )
                g_pClientNet->vfptr->RequestPingServerList(g_pClientNet);
            break;
        case CONNECT_BAD_VERSION:
            ShowLocalizedMessageBox(L"UIO_MSG_ERROR_VERSION");
            ChangeProcess(&g_CPSQuitRuntimeClass);
            break;
        case CONNECT_NOT_SERVICE:
            ShowLocalizedMessageBox(L"UIO_MSG_ERROR_NOT_SERVICE_TIME");
            ChangeProcess(&g_CPSQuitRuntimeClass);
            break;
        case CONNECT_FAILED:
            ShowCodedError(L"UIO_MSG_ERROR_SEVER_CONNECT", L'C', dwResult);
            ChangeProcess(&g_CPSQuitRuntimeClass);
            break;
        default:
            return 0;
        }
        break;

    case MSG_SHARD_LIST:
        PopulateServerList();
        break;

    case MSG_LOGIN_RESULT:
        AdjustInputLockCount(0);
        switch ( dwDetail )
        {
        case LOGIN_OK:
            if ( m_pBlockDetailWnd )
                m_pBlockDetailWnd->SetVisible(0);
            SelectServer();
            break;
        case LOGIN_WRONG_PASSWORD:
        {
            wchar_t szText[128];
            swprintf_s(szText, 128, GetUiText(L"UIIT_STT_GLOBAL_PASSWORD_INPUT_ERROR"), wResultLow, wResultHigh);
            ShowErrorMessage(szText, GetLogTextColor());
            break;
        }
        case LOGIN_ACCOUNT_ERROR:
            switch ( dwResult )
            {
            case ACCOUNT_BLOCKED:
            {
                std::string strReasonA;
                std::string strEndTimeA;
                g_pClientNet->vfptr->GetBlockInfo(g_pClientNet, &strReasonA, &strEndTimeA);
                LWString strReason = MultiToLWString(strReasonA.c_str());
                LWString strEndTime = MultiToLWString(strEndTimeA.c_str());
                if ( EndsWithWideSubstring(strReason.c_str(), L"#") )
                {
                    // "reason#link#": the link goes to the "[Block Detail]" button.
                    // BUG(CL-1203): FindWideSubstring returns a byte offset, used here as a character
                    // index (the split lands at twice the '#' position; past the middle it throws).
                    int nSplit = FindWideSubstring(strReason.c_str(), L"#");
                    if ( nSplit != (int)strReason.size() - 1 )
                    {
                        m_strBlockLink = strReason;
                        m_strBlockLink.erase(0, nSplit + 1);
                        m_strBlockLink.resize(m_strBlockLink.size() - 1);
                    }
                    strReason.erase(nSplit);

                    RECT rcTitle;
                    FindControl(CONTROL_TITLE_BOTTOM)->GetRect(&rcTitle);   // {x, y, cx, cy}
                    RECT rcButton;
                    rcButton.left   = (int)(rcTitle.right * kBlockButtonFactorX + rcTitle.left);
                    rcButton.top    = (int)(rcTitle.bottom * kBlockButtonFactorY + rcTitle.top);
                    rcButton.right  = 120;
                    rcButton.bottom = 30;
                    if ( m_pBlockDetailWnd )
                    {
                        m_pBlockDetailWnd->SetVisible(1);
                    }
                    else
                    {
                        m_pBlockDetailWnd = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFButtonRuntimeClass,
                                                                                  &rcButton, CONTROL_BLOCK_DETAIL, 0));
                        // BUG(CL-1202): the font record is a local: the button keeps a handle to it after
                        // it is gone (and its GDI faces are never released).
                        SNGFont font;
                        SNGFont_CreateFaces(&font, 2, 10, WideToLString(GetUiText(L"UIC_STT_FONTNAME")).c_str(),
                                            0, 0, 0);
                        m_pBlockDetailWnd->SetFontHandle((int)(INT_PTR)&font);
                        m_pBlockDetailWnd->SetLayoutValue1(0);
                        m_pBlockDetailWnd->SetText(L"[Block Detail]");
                    }
                    m_bBlockLinkOpened = 0;
                    KillTimer(TIMER_BLOCK_DETAIL);
                    AddTimer(TIMER_BLOCK_DETAIL, BLOCK_DETAIL_SHOW_MS);
                }
                wchar_t szText[512];
                swprintf_s(szText, 512, L"%s\n%s%s\n%s%s", GetUiText(L"UIO_MSG_ERROR_ACCOUNT_STOP"),
                           GetUiText(L"UIO_MSG_ERROR_ACCOUNT_STOP_BLOCK"), strReason.c_str(),
                           GetUiText(L"UIO_MSG_ERROR_ACCOUNT_BLOCK_TIME"), strEndTime.c_str());
                ShowErrorMessage(szText, GetLogTextColor());
                break;
            }
            case ACCOUNT_CONNECT_IMPOSSIBLE:
                ShowLocalizedMessageBox(L"UIO_MSG_ERROR_ACCOUNT_CONNECT_IMPOSSIBILE");
                break;
            case ACCOUNT_NO_INFO:
            {
                ShowLocalizedMessageBox(L"UIO_MSG_ERROR_THERE_IS_NO_ACCOUNT_INFO");
                m_nState = STATE_NO_ACCOUNT;
                RECT rcBox;
                rcBox.right  = 348;
                rcBox.bottom = 144;
                rcBox.left   = (GetCurrentDisplayConfig()->nScreenWidth - rcBox.right) / 2;
                rcBox.top    = (GetCurrentDisplayConfig()->nScreenHeight - rcBox.bottom) / 2;
                s_pNoAccountBoxOwner = this;
                CGWnd* pBox = CGWnd::CreateWnd(g_pMainFrame->m_pProcess, &g_CIFMessageBoxRuntimeClass, &rcBox,
                                               CONTROL_NO_ACCOUNT_BOX, 0);
                CIFMessageBox_SwitchBoxType(pBox, 1);
                CIFMessageBox_SetupMessageBox(pBox, 2, &CPSTitle::OpenUrlInBrowser);
                break;
            }
            case ACCOUNT_FREE_USER_BLOCKED:
                ShowLocalizedMessageBox(L"UIO_MSG_ERROR_GRATIS_USER_BLOCKED");
                break;
            default:
                return 0;
            }
            break;
        case LOGIN_ALREADY_CONNECTED:
            ShowLocalizedMessageBox(L"UIO_MSG_ERROR_OVERLAP");
            break;
        case LOGIN_SERVER_ERROR_5:
        case LOGIN_SERVER_ERROR_7:
        case LOGIN_SERVER_ERROR_8:
        case LOGIN_SERVER_ERROR_9:
        case LOGIN_SERVER_ERROR_10:
            ShowCodedError(L"UIO_MSG_ERROR_SEVER_CONNECT", L'C', dwDetail);
            break;
        case LOGIN_SERVER_BUSY:
            ShowLocalizedMessageBox(L"UIO_MSG_ERROR_SERVER_BUSY_CONNECT_IMPOSSIBILE");
            break;
        case LOGIN_IP_LIMIT:
            ShowLocalizedMessageBox(L"UIO_MSG_ERROR_CONTENT_FAIL_INSUFFICIENT_IP");
            break;
        case LOGIN_BILLING_FAILED:
            ShowLocalizedError(L"UIIO_CLIENT_START_CONTENT_FAIL_BILLING_FAILED", 0xFFFFFFFF);
            break;
        case LOGIN_BILLING_RELATED:
            ShowLocalizedError(L"UIIO_CLIENT_START_CONTENT_FAIL_BILLING_RELATED", 0xFFFFFFFF);
            break;
        case LOGIN_ADULT_ONLY:
            ShowLocalizedMessageBox(L"UIIO_SMERR_ADULT_ONLY_SERVER");
            break;
        case LOGIN_TEEN_OVER_ONLY:
            ShowLocalizedMessageBox(L"UIIO_SMERR_TEENOVER_ONLY_SERVER");
            break;
        case LOGIN_TEEN_SERVER_ADULT:
            ShowLocalizedMessageBox(L"UITT_TEENSERVER_ERRMGS_ADULT");
            break;
        default:
            return 0;
        }
        break;

    case MSG_SERVER_NOTICE:
        HandleDisconnect(pMsg);
        break;

    case MSG_CONFIRM_CODE:
        if ( g_pClientNet )
        {
            const SConfirmCodeImageView* pImage = g_pConfirmCodeImage;
            CIFConfirmbox_LoadConfirmationBitmap(FindControl(CONTROL_CONFIRM_CODE_BOX), pImage->wWidth,
                                                 pImage->wHeight, pImage->wPackedSize, pImage->wDataSize,
                                                 pImage->abyData);
            m_bLoginPending = 1;
            FindControl(CONTROL_CONFIRM_CODE_BOX)->SetVisible(1);
            FindControl(CONTROL_CONFIRM_CODE_BOX)->SetEnabled(1);
            CIFWnd* pBox = FindControl(CONTROL_CONFIRM_CODE_BOX);
            pBox->SetVisible(1);
            pBox->SetEnabled(1);
            CIFConfirmbox_ResetInput(pBox);
        }
        break;

    case MSG_CONFIRM_CODE_RESULT:
        AdjustInputLockCount(0);
        if ( dwDetail == CONFIRM_CODE_WRONG )
        {
            wchar_t szText[128];
            swprintf_s(szText, 128, GetUiText(L"UIIT_STT_GLOBAL_AUTHENTICATION_INPUT_ERROR"), wResultLow,
                       wResultHigh);
            ShowErrorMessage(szText, GetLogTextColor());
        }
        m_bLoginPending = 0;
        FindControl(CONTROL_CONFIRM_CODE_BOX)->SetVisible(m_bLoginPending);
        break;

    case MSG_PING_SERVER_LIST:
    {
        m_pingServers.clear();
        CUdpPingClient_Close(&m_pingClient);
        CUdpPingClient_InitializeSocket(&m_pingClient, g_pMainFrame->GetHWnd(), WM_PING_REPLY);
        BYTE byCount = 0;
        pMsg->ReadBytes(&byCount, sizeof(byCount));
        for ( int nIndex = 0; nIndex < byCount; ++nIndex )
        {
            BYTE  byId = 0;
            DWORD dwAddress = 0;
            pMsg->ReadBytes(&byId, sizeof(byId));
            pMsg->ReadBytes(&dwAddress, sizeof(dwAddress));
            SPingServer& server = m_pingServers[byId];
            server.wIndex = (WORD)nIndex;
            server.strLatency = L"N/A";
            char szHost[256];
            sprintf_s(szHost, 255, "%d.%d.%d.%d", dwAddress & 0xFF, (dwAddress >> 8) & 0xFF,
                      (dwAddress >> 16) & 0xFF, dwAddress >> 24);
            std::string strHost(szHost);
            CUdpPingClient_AddEndpoint(&m_pingClient, (WORD)nIndex, strHost, PING_SERVER_PORT);
        }
        m_fPingTimer = 0.0f;
        break;
    }

    default:
        pMsg->m_nRead = pMsg->m_nWritten;   // skip the body
        break;
    }
    return 0;
}

// slot 10 (0x86B190)
char CPSTitle::OnCreate(int nParam)
{
    DebugLogPrintf("CPSTitle::OnCreate (%d)", nParam);
    if ( g_pMsgHooker )
        g_pMsgHooker->Slot6();
    m_fPingTimer = kNoPingYetSec;
    if ( g_clientSettings.nServiceMode == 1 )
    {
        g_pClientNet->vfptr->SetConnectionMode(g_pClientNet, 1);
        g_pClientNet->vfptr->RequestPingServerList(g_pClientNet);
    }
    else if ( g_clientSettings.nServiceMode == 5 )
    {
        g_pClientNet->vfptr->SetConnectionMode(g_pClientNet, 4);
        g_pClientNet->vfptr->RequestPingServerList(g_pClientNet);
    }
    else
    {
        g_pClientNet->vfptr->SetConnectionMode(g_pClientNet, 4);
    }
    g_nOuterScreenFlag = 1;   // setter 0x849C50
    g_worldView.vfptr->SetOption(&g_worldView, WORLD_OPTION_LOD, 0);
    g_worldView.vfptr->SetTimeOfDay(&g_worldView, kTitleTimesOfDay[rand() % 4], 0);

    m_bChannelListShown = 0;
    m_strSelectedChannel = GetUiText(L"UILM_STT_CHANNEL_01");
    m_fLoginCooldown = 0.0f;
    m_bServerListPending = 0;
    m_bServerListReceived = 0;
    m_bServerListRequested = 0;

    // The layouts of resinfo\pstitle.txt.
    CInterfaceResource_SetResourceNameAndHash(&m_resource, "resinfo\\pstitle.txt");
    CInterfaceResource_CreateControlsFromLayout(&m_resource, LString("Title"), this);
    CInterfaceResource_CreateControlsFromLayout(&m_resource, LString("Login"), FindControl(CONTROL_LOGIN_WINDOW));
    CInterfaceResource_CreateControlsFromLayout(&m_resource, LString("Server"),
                                                FindControl(CONTROL_SERVER_LIST_WINDOW));
    CInterfaceResource_CreateControlsFromLayout(&m_resource, LString("Slider"), FindControl(CONTROL_SERVER_SLIDER));
    CInterfaceResource_CreateControlsFromLayout(&m_resource, LString("Channel"), FindControl(CONTROL_CHANNEL_LIST));
    CInterfaceResource_CreateControlsFromLayout(&m_resource, LString("ChannelList"),
                                                FindControl(CONTROL_CHANNEL_LIST_FRAME));
    CInterfaceResource_CreateControlsFromLayout(&m_resource, LString("Validate"), this);
    FindControl(CONTROL_UNITY_WINDOW)->SetVisible(0);

    // The unity-server window, when event\unity_server.txt opens it.
    LString strUnityPath(g_clientSettings.strMediaPath);
    strUnityPath += "event\\unity_server.txt";
    g_bUnityServer = LoadServerList(strUnityPath.c_str());
    if ( g_bUnityServer )
    {
        CInterfaceResource_CreateControlsFromLayout(&m_resource, LString("UnityServer"),
                                                    FindControl(CONTROL_UNITY_WINDOW));
        CInterfaceResource_CreateControlsFromLayout(&m_resource, LString("Unity_Slider"),
                                                    FindControl(CONTROL_UNITY_SLIDER));
        CIFWnd* pScrollBarWnd = FindControl(CONTROL_UNITY_SCROLL);
        CIFWnd* pSlider = FindControl(CONTROL_UNITY_SLIDER);
        CIFSliderCtrl_SetOrientation(pSlider, 0);
        CIFSliderCtrl_BindSliderControls(pSlider, FindControl(CONTROL_UNITY_SLIDER_UP),
                                         FindControl(CONTROL_UNITY_SLIDER_DOWN), FindControl(CONTROL_UNITY_SLIDER_THUMB));
        CIFSliderCtrl_SetSliderValue(pSlider, 234);
        pScrollBarWnd->SetVisible(0);
        CIFWnd* pText = FindControl(CONTROL_UNITY_TEXT);
        pText->SetText(GetUiText(L"UIO_STT_UNITY_SERVER_CHANGE_WINDOW"));
        CLinkedScroll* pLinkedScroll = static_cast<SIFLinkedScrollWndView*>(pText);
        pLinkedScroll->SetScrollBar(reinterpret_cast<CIFScrollBar*>(pScrollBarWnd));
        const SIFScrollBarView* pScrollBar = reinterpret_cast<const SIFScrollBarView*>(pScrollBarWnd);
        CIFSliderCtrl_SetPos(pSlider, pScrollBar->nPos, 1);
        CIFSliderCtrl_SetRange(pSlider, pScrollBar->nRangeMin, pScrollBar->nRangeMax - 4, pScrollBar->nLineStep, 1);
    }

    SetInputBlockExceptions(1, FindControl(CONTROL_QUIT_BUTTON));
    ScaleInterfaceToViewport(FindControl(CONTROL_TITLE_TOP), 0);
    ScaleInterfaceToViewport(FindControl(CONTROL_TITLE_BOTTOM), 0);
    ScaleInterfaceToViewport(FindControl(CONTROL_TITLE_FADE_1), 0);
    ScaleInterfaceToViewport(FindControl(CONTROL_TITLE_FADE_2), 0);
    ScaleInterfaceToViewport(FindControl(CONTROL_LOGIN_BACKGROUND), 0);
    ScaleInterfaceToViewport(FindControl(CONTROL_TITLE_LOGO), 0);
    ScaleInterfaceToViewport(FindControl(CONTROL_LOGIN_FRAME), 0);
    ScaleInterfaceToViewport(FindControl(CONTROL_LOGIN_CONFIRM), 0);
    LayoutLoginControls();
    CIFTextBox_SetField39C(FindControl(CONTROL_LOG_TEXTBOX), 15);

    // Start state: the title covered in black, the login parts hidden and transparent.
    CIFStatic* pFade1 = static_cast<CIFStatic*>(FindControl(CONTROL_TITLE_FADE_1));
    pFade1->SetOverlayColor(kBlackOverlay);
    pFade1->SetAlpha(255);
    CIFStatic* pFade2 = static_cast<CIFStatic*>(FindControl(CONTROL_TITLE_FADE_2));
    pFade2->SetOverlayColor(kBlackOverlay);
    pFade2->SetAlpha(255);
    FindControl(CONTROL_TITLE_LOGO)->SetAlpha(0);
    FindControl(CONTROL_LOGIN_WINDOW)->SetVisible(0);
    FindControl(CONTROL_SERVER_LIST_WINDOW)->SetVisible(0);
    if ( g_bUnityServer )
        FindControl(CONTROL_UNITY_WINDOW)->SetAlpha(0);
    FindControl(CONTROL_LOGIN_BUTTON)->SetVisible(0);
    FindControl(CONTROL_QUIT_BUTTON)->SetVisible(0);
    FindControl(CONTROL_SERVER_LIST_OK)->SetVisible(0);
    FindControl(CONTROL_SERVER_LIST_CANCEL)->SetVisible(0);
    FindControl(CONTROL_CHANNEL_LIST)->SetAlpha(0);
    FindControl(CONTROL_SERVER_LIST_WINDOW)->SetAlpha(0);
    FindControl(CONTROL_SERVER_LIST_OK)->SetAlpha(0);
    FindControl(CONTROL_SERVER_LIST_CANCEL)->SetAlpha(0);
    FindControl(CONTROL_LOGIN_FRAME)->SetAlpha(0);
    FindControl(CONTROL_LOGIN_WINDOW)->SetAlpha(0);
    FindControl(CONTROL_LOGIN_BUTTON)->SetAlpha(0);
    FindControl(CONTROL_QUIT_BUTTON)->SetAlpha(0);

    // The server list, its slider.
    CIFWnd* pServerSlider = FindControl(CONTROL_SERVER_SLIDER);
    CIFSliderCtrl_SetOrientation(pServerSlider, 0);
    CIFSliderCtrl_BindSliderControls(pServerSlider, FindControl(CONTROL_SERVER_SLIDER_UP),
                                     FindControl(CONTROL_SERVER_SLIDER_DOWN), FindControl(CONTROL_SERVER_SLIDER_THUMB));
    CIFSliderCtrl_SetSliderValue(pServerSlider, 246);
    CIFWnd* pList = FindControl(CONTROL_SERVER_LIST);
    CIFOListCtrl_SetColumnTextStyleAlternate(pList, 13);
    CIFOListCtrl_AddColumn(pList, 15, 120);    // server name
    CIFOListCtrl_AddColumn(pList, 100, 45);    // ping
    CIFOListCtrl_AddColumn(pList, 152, 45);    // status
    CIFOListCtrl_SetHighlightRect(pList, 0, 0, 204, 20);
    CIFOListCtrl_SetSelectionTexture(pList, LString("interface\\outer\\server_select.ddj"));
    CIFOListCtrl_SetHoverTexture(pList, LString("interface\\outer\\server_rollover.ddj"));
    CIFOListCtrl_SetColumnEnabled(pList, COLUMN_PING, 2);

    CIFStatic* pConfirm = static_cast<CIFStatic*>(FindControl(CONTROL_LOGIN_CONFIRM));
    pConfirm->SetOverlayColor(kBlackOverlay);
    pConfirm->SetFadeMode(255, 0, kFadeSeconds, 0.0f, 1);

    // The recent server (registry), the channel, the account.
    BYTE abyRecentServer[256];
    DWORD cbRecentServer = 255;
    if ( ReadRegistryString(HKEY_CURRENT_USER, kRegistryKey, kRecentServerValue, abyRecentServer, &cbRecentServer) )
        MultiToWide(reinterpret_cast<LPCSTR>(abyRecentServer), &g_clientSettings.strRecentServer);
    else
        g_clientSettings.strRecentServer.assign(kEmptyText, 0);
    FindControl(CONTROL_CHANNEL_TEXT)->SetText(m_strSelectedChannel.c_str());
    static_cast<CIFStatic*>(FindControl(CONTROL_CHANNEL_EXPLANATION))->SetTextFormatted(
        GetUiText(L"UILM_MSG_SELECTED_CHANNEL_EXPLANATION"), m_strSelectedChannel.c_str());
    CIFWnd* pAccount = FindControl(CONTROL_ACCOUNT_EDIT);
    CIFEdit_AddEditStyle(pAccount, 2);
    pAccount->SetText(g_clientSettings.strAccountId.c_str());
    CIFWnd* pPassword = FindControl(CONTROL_PASSWORD_EDIT);
    pPassword->AddStyle(2);
    CIFEdit_AddEditStyle(pPassword, 10);
    FindControl(CONTROL_SERVER_NAME)->SetText(g_clientSettings.strRecentServer.c_str());

    // The client version, bottom left.
    RECT rcVersion;
    rcVersion.left   = 5;
    rcVersion.top    = GetCurrentDisplayConfig()->nScreenHeight - 25;
    rcVersion.right  = 80;
    rcVersion.bottom = 20;
    CIFStatic* pVersion = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcVersion, 0, 0));
    DWORD dwVersion = g_clientSettings.dwClientVersion + 1000;
    CGFontTexture_SetAllColorSlots(&pVersion->m_fontTexture[0], kVersionColor);
    pVersion->SetTextFormatted(L"Ver %d.%03d", dwVersion / 1000, dwVersion % 1000);

    // Service mode 3: the Intel Centrino logo in the bottom title picture's corner.
    if ( g_clientSettings.nServiceMode == 3 )
    {
        SIZE sizeTitle;
        FindControl(CONTROL_TITLE_BOTTOM)->GetSize(&sizeTitle);
        RECT rcLogo;
        rcLogo.left   = sizeTitle.cx - 65;
        rcLogo.top    = sizeTitle.cy - 75;
        rcLogo.right  = 62;
        rcLogo.bottom = 72;
        CIFStatic* pLogo = static_cast<CIFStatic*>(CGWnd::CreateWnd(FindControl(CONTROL_TITLE_BOTTOM),
                                                                   &g_CIFStaticRuntimeClass, &rcLogo, 0, 0));
        pLogo->SetPrimaryTextureName(LString("interface\\outer\\intel_centrino.ddj"), 0, 0);
    }

    // The intro camera ends where the main frame's camera starts.
    m_pCamera->Reset();
    WORD wRegionId = kIntroRegionId;
    D3DXVECTOR3 vPosition(1035.6f, 126.8f, 2134.7f);              // 0xDD8D98 / 0xDD8D94 / 0xDD8D90
    float afTrack[4] = { -0.334f, 5.894f, 0.017f, 10.0f };        // 0xDD8D8C / 0xDD8D88 / 0xDD8D84 / 0xD81A88
    CIntro_GetLastCameraKeyframe(&g_Intro, &wRegionId, &vPosition, afTrack);
    SetActiveIdAndRefreshList(wRegionId);
    SGFXCamera& camera = g_pMainFrame->m_Camera;
    camera.vLookAt   = vPosition;
    camera.fPitch    = afTrack[0];
    camera.fYaw      = afTrack[1];
    camera.fRoll     = afTrack[2];
    camera.fDistance = afTrack[3];

    FindControl(CONTROL_CHANNEL_LIST)->SetVisible(0);
    FindControl(CONTROL_HIDDEN_104)->SetVisible(0);
    FindControl(CONTROL_CHANNEL_TEXT)->SetVisible(0);
    FindControl(CONTROL_CHANNEL_BUTTON)->SetVisible(0);
    FindControl(CONTROL_CHANNEL_EXPLANATION)->SetVisible(0);
    g_pSoundManager->vfptr->PlayLoop(g_pSoundManager, g_clientSettings.strTitleMusic.c_str(), 0, 1);

    // Entry mode 0 (from the logo screen): the intro; 1 (back from the character select): the form.
    if ( m_nEntryMode == 0 )
        ResetLoginView();
    else if ( m_nEntryMode == 1 )
        ShowLoginForm();

    m_strBlockLink = *TextTable_GetText(&g_nameTextTable, L"UIO_MSG_ERROR_ACCOUNT_BLOCK_LINK");

    // The confirmation-code box below the top title picture, hidden.
    CIFWnd* pCodeBox = FindControl(CONTROL_CONFIRM_CODE_BOX);
    SIZE sizeBox;
    pCodeBox->GetSize(&sizeBox);
    SIZE sizeTop;
    FindControl(CONTROL_TITLE_TOP)->GetSize(&sizeTop);
    pCodeBox->TranslateSubtree(0, sizeTop.cy - 2);
    SIZE sizeFade;
    FindControl(CONTROL_TITLE_FADE_2)->GetSize(&sizeFade);
    FindControl(CONTROL_TITLE_TOP)->GetSize(&sizeTop);
    pCodeBox->SetExtentAlias(sizeBox.cx, sizeBox.cy - sizeFade.cy - sizeTop.cy + 2);
    pCodeBox->SetVisible(0);
    return 1;
}

// 0x864870
void CPSTitle::SetServerListVisible(BYTE bShow, BYTE bQuiet)
{
    if ( m_bChannelListShown )
        return;
    if ( m_bServerListPending )
    {
        bShow = 1;
        m_bServerListPending = 0;
    }
    if ( FindControl(CONTROL_SERVER_LIST_WINDOW)->IsVisible() == bShow && !bQuiet )
        return;

    AdjustInputLockCount(1);
    if ( bShow )
    {
        RequestServerList(1);
        CIFWnd* pList = FindControl(CONTROL_SERVER_LIST);
        CIFOListCtrl_SetSelectedRow(pList, CIFOListCtrl_FindRowByText(pList, COLUMN_NAME,
                                                                      FindControl(CONTROL_SERVER_NAME)->GetText()));
        FadeControl(CONTROL_SERVER_LIST_WINDOW, 255);
        FadeControl(CONTROL_SERVER_LIST_OK, 255);
        FadeControl(CONTROL_SERVER_LIST_CANCEL, 255);
        if ( g_bUnityServer )
            FadeControl(CONTROL_UNITY_WINDOW, 255);
        FadeControl(CONTROL_LOGIN_FRAME, 0);
        FadeControl(CONTROL_LOGIN_WINDOW, 0);
        FadeControl(CONTROL_LOGIN_BUTTON, 0);
        FadeControl(CONTROL_QUIT_BUTTON, 0);
        if ( !bQuiet )
            g_pSoundManager->vfptr->PlayUiSound(g_pSoundManager, L"snd_window_open");
    }
    else
    {
        FadeControl(CONTROL_SERVER_LIST_WINDOW, 0);
        FadeControl(CONTROL_SERVER_LIST_OK, 0);
        FadeControl(CONTROL_SERVER_LIST_CANCEL, 0);
        FadeControl(CONTROL_LOGIN_FRAME, 255);
        FadeControl(CONTROL_LOGIN_WINDOW, 255);
        FadeControl(CONTROL_LOGIN_BUTTON, 255);
        FadeControl(CONTROL_QUIT_BUTTON, 255);
        if ( g_bUnityServer )
            FadeControl(CONTROL_UNITY_WINDOW, 255);
        if ( !bQuiet )
            g_pSoundManager->vfptr->PlayUiSound(g_pSoundManager, L"snd_window_close");
    }
}

// 0x865490 (command 57)
void CPSTitle::UpdateSelectedChannel()
{
    FindControl(CONTROL_CHANNEL_TEXT)->SetText(m_strSelectedChannel.c_str());
    FadeControl(CONTROL_CHANNEL_LIST, 0);
    m_bChannelListShown = 0;
    static_cast<CIFStatic*>(FindControl(CONTROL_CHANNEL_EXPLANATION))->SetTextFormatted(
        GetUiText(L"UILM_MSG_SELECTED_CHANNEL_EXPLANATION"), m_strSelectedChannel.c_str());
}

// 0x865630
void CPSTitle::ShowLoginForm()
{
    FadeControl(CONTROL_TITLE_FADE_1, 0);
    FadeControl(CONTROL_TITLE_FADE_2, 0);
    FadeControl(CONTROL_TITLE_LOGO, 0);
    FadeControl(CONTROL_LOGIN_BACKGROUND, 255);
    SetServerListVisible(g_clientSettings.strRecentServer.empty(), 1);
    FindControl(CONTROL_ACCOUNT_EDIT)->SetFocusWindow();
    m_nState = STATE_LOGIN;
}

// 0x865750 (command 46)
void CPSTitle::ShowChannelSelection()
{
    if ( m_bChannelListShown )
        return;
    // The marker moves to the chosen channel's button unless the channel is the first button's text.
    if ( m_strSelectedChannel.compare(FindControl(CONTROL_CHANNEL_1)->GetText()) != 0 )
    {
        int nButton = 0;
        if ( m_strSelectedChannel.compare(GetUiText(L"UILM_STT_CHANNEL_01")) == 0 )
            nButton = CONTROL_CHANNEL_1;
        else if ( m_strSelectedChannel.compare(GetUiText(L"UILM_STT_CHANNEL_02")) == 0 )
            nButton = CONTROL_CHANNEL_2;
        if ( nButton )
        {
            POINT ptButton;
            FindControl(nButton)->GetPosition(&ptButton);
            FindControl(CONTROL_CHANNEL_MARKER)->MoveTo(ptButton.x, ptButton.y);
        }
    }
    FadeControl(CONTROL_CHANNEL_LIST, 255);
    m_bChannelListShown = 1;
}

// 0x865B10
void CPSTitle::SelectServer()
{
    const wchar_t* pszServer = FindControl(CONTROL_SERVER_NAME)->GetText();
    const wchar_t* pszAccount = FindControl(CONTROL_ACCOUNT_EDIT)->GetText();
    // BUG(CL-1204): the server name is used as the format string.
    swprintf_s(g_szServerName, 128, pszServer);
    strcpy_s(g_szScreenShotTag, 128, WideToLString(pszServer).c_str());
    if ( g_pMsgHooker )
        g_pMsgHooker->Slot5((DWORD)(DWORD_PTR)pszAccount);
    WriteRegistryString(HKEY_CURRENT_USER, kRegistryKey, kRecentServerValue,
                        reinterpret_cast<const BYTE*>(WideToLString(pszServer).c_str()));
    m_nState = STATE_LOGIN_CONFIRM;
    FindControl(CONTROL_LOGIN_CONFIRM)->SetFadeMode(0, 255, kFadeSeconds, 0.0f, 1);
    AdjustInputLockCount(1);
}

// 0x865CC0 (command 800)
void CPSTitle::OnBlockDetailClicked()
{
    char szBrowser[MAX_PATH];
    sprintf_s(szBrowser, MAX_PATH, kBrowser);
    wchar_t szLink[MAX_PATH];
    // BUG(CL-1204): the link is used as the format string.
    swprintf_s(szLink, MAX_PATH, m_strBlockLink.c_str());
    if ( m_strBlockLink.empty() )
        return;
    // BUG(CL-1201): a second click tests an uninitialised result in the original; the link counts as
    // opened here.
    if ( m_bBlockLinkOpened )
        return;
    HINSTANCE hResult = ShellExecuteA(NULL, "open", szBrowser, WideToLString(szLink).c_str(), NULL, SW_SHOWNORMAL);
    if ( (INT_PTR)hResult >= 32 )
    {
        m_bBlockLinkOpened = 1;
    }
    else
    {
        m_bBlockLinkOpened = 0;
        MessageBoxA(NULL, "Explorer Execute ERROR", "Silkroad Online", MB_OK);
    }
}

// 0x866760
void CPSTitle::LayoutLoginControls()
{
    RECT rcTop;
    FindControl(CONTROL_TITLE_TOP)->GetRect(&rcTop);         // {x, y, cx, cy}
    RECT rcBottom;
    FindControl(CONTROL_TITLE_BOTTOM)->GetRect(&rcBottom);
    int nCentreX = GetCurrentDisplayConfig()->nScreenWidth >> 1;
    int nCentreY = ((rcBottom.top - rcTop.bottom) >> 1) + rcTop.bottom;   // between the two pictures
    int nFormX = nCentreX - 144;
    int nFormY = nCentreY + 6;

    CIFWnd* pFrame = FindControl(CONTROL_LOGIN_FRAME);
    SIZE sizeFrame;
    pFrame->GetSize(&sizeFrame);
    pFrame->MoveTo(nCentreX - (sizeFrame.cx >> 1), nFormY - 120);
    CIFWnd* pLogin = FindControl(CONTROL_LOGIN_WINDOW);
    pLogin->SetPrimaryTextureName(LString("interface\\outer\\login_window_europe.ddj"), 0, 0);
    pLogin->MoveTo(nFormX, nFormY);
    FindControl(CONTROL_LOGIN_BUTTON)->MoveTo(nFormX + 44, nFormY + 150);
    FindControl(CONTROL_QUIT_BUTTON)->MoveTo(nFormX + 153, nFormY + 150);
    FindControl(CONTROL_CHANNEL_EXPLANATION)->SetVisible(0);

    int nListX = ClampToZero(nCentreX - 120);
    int nListY = ClampToZero(nCentreY - 175);
    FindControl(CONTROL_SERVER_LIST_WINDOW)->MoveTo(nListX, nListY);
    FindControl(CONTROL_SERVER_LIST_OK)->MoveTo(nListX + 21, nListY + 350);
    FindControl(CONTROL_SERVER_LIST_CANCEL)->MoveTo(nListX + 130, nListY + 350);

    FindControl(CONTROL_LOG_TEXTBOX)->MoveTo(rcBottom.left + 9, rcBottom.top + 24);
    FindControl(CONTROL_LOG_TEXTBOX)->SetExtentAlias(GetCurrentDisplayConfig()->nScreenWidth, 73);
    FindControl(CONTROL_UNITY_WINDOW)->MoveTo(ClampToZero(nFormX - 319), ClampToZero(nFormY - 169));
}

// 0x866C30
void CPSTitle::SelectServerByName(const wchar_t* pszName)
{
    CIFWnd* pList = FindControl(CONTROL_SERVER_LIST);
    int nOperating = 0;
    int nRow = CIFOListCtrl_FindRowByText(pList, COLUMN_NAME, pszName);
    CIFOListCtrl_GetCellData(pList, nRow, COLUMN_STATUS, &nOperating);
    if ( nOperating )
    {
        LWString strName;
        CIFOListCtrl_GetCellText(pList, nRow, COLUMN_NAME, &strName);
        FindControl(CONTROL_SERVER_NAME)->SetText(strName.c_str());
        g_clientSettings.strRecentServer = strName;
        CIFOListCtrl_SetSelectedRow(pList, nRow);
    }
    else
    {
        FindControl(CONTROL_SERVER_NAME)->SetText(kEmptyText);
        g_clientSettings.strRecentServer.assign(kEmptyText, 0);
        CIFOListCtrl_SetSelectedRow(pList, -1);
    }
}

// 0x866D90 (command 58)
void CPSTitle::SelectFirstChannel()
{
    POINT ptButton;
    FindControl(CONTROL_CHANNEL_1)->GetPosition(&ptButton);
    FindControl(CONTROL_CHANNEL_MARKER)->MoveTo(ptButton.x, ptButton.y);
    m_strSelectedChannel = GetUiText(L"UILM_STT_CHANNEL_01");
}

// 0x866E20 (command 59)
void CPSTitle::SelectSecondChannel()
{
    POINT ptButton;
    FindControl(CONTROL_CHANNEL_2)->GetPosition(&ptButton);
    FindControl(CONTROL_CHANNEL_MARKER)->MoveTo(ptButton.x, ptButton.y);
    m_strSelectedChannel = GetUiText(L"UILM_STT_CHANNEL_02");
}

// 0x866EB0 (command 56)
void CPSTitle::ConfirmServerSelection()
{
    CIFWnd* pList = FindControl(CONTROL_SERVER_LIST);
    LWString strName;
    CIFOListCtrl_GetCellText(pList, AsListView(pList)->nSelectedRow, COLUMN_NAME, &strName);
    SelectServerByName(strName.c_str());
    SetServerListVisible(0, 0);
}

// 0x866F80 (notify 0x806E from control 51)
int CPSTitle::HandleServerSelection(int /*wParam*/, int /*lParam*/)
{
    CIFWnd* pList = FindControl(CONTROL_SERVER_LIST);
    if ( m_nState == STATE_LOGIN )
    {
        g_pSoundManager->vfptr->PlayUiSound(g_pSoundManager, L"snd_button_click");
        int nRow = AsListView(pList)->nSelectedRow;
        if ( nRow != -1 )
        {
            LWString strName;
            CIFOListCtrl_GetCellText(pList, nRow, COLUMN_NAME, &strName);
            SelectServerByName(strName.c_str());
            SetServerListVisible(0, 0);
        }
    }
    // The original returns an incidental register value (nonzero on every path).
    return 1;
}

// 0x867930
bool CPSTitle::LoadServerList(const char* pszPath)
{
    IFileManager* pFM = g_pFileManager;
    HANDLE hFile = pFM->Open(pszPath, GENERIC_READ, 0);                 // slot 11
    if ( hFile == INVALID_HANDLE_VALUE )
        return false;
    g_GlobalDataManager.GetUnityServerMap()->clear();

    DWORD dwSize = pFM->GetFileSize(hFile, NULL);                      // slot 35
    DWORD nChars = dwSize >> 1;                                        // UTF-16LE
    // BUG(CL-1205): the buffer holds nChars characters and the terminator is written one past it; the
    // buffer is never freed, and the reader gets the byte count as its character count.
    wchar_t* pszText = static_cast<wchar_t*>(::operator new(2 * nChars));
    pszText[nChars] = 0;
    DWORD dwRead = 0;
    pFM->Read(hFile, pszText, dwSize, &dwRead);                        // slot 18
    pFM->Close(hFile);                                                 // slot 17

    CStringLineReaderW reader(TRUE, TRUE);
    reader.Attach(pszText + 1, (int)dwSize - 1);                      // past the byte-order mark
    LWString strToken;
    STRING_SEPARATORS_W separators;
    separators.AddSeparator(L'{').AddSeparator(L'}').AddSeparator(L',').AddSeparator(L' ').AddSeparator(L'"');

    while ( CStringProcessW* pLine = reader.NextNonEmptyLine() )
    {
        pLine->ReadToken(&strToken, &separators, true, false);
        if ( strToken.compare(L"Open") == 0 )
        {
            // Open "<0|1>": 0 keeps the unity-server window closed.
            pLine->SkipTo(L'"', true);
            int bOpen = pLine->ReadInt(NULL, true);
            pLine->SkipTo(L'"', true);
            if ( !bOpen )
                return false;
        }
        else if ( strToken.compare(L"ServerID") == 0 )
        {
            // ServerID = <id> "<name>"
            pLine->SkipTo(L'=', true);
            pLine->SkipTo(L' ', true);
            WORD wServerId = (WORD)pLine->ReadInt(NULL, true);
            pLine->SkipTo(L'"', true);
            pLine->ReadToken(&strToken, &separators, true, false);
            pLine->SkipTo(L'"', true);
            g_GlobalDataManager.AddUnityServer(wServerId, strToken);
        }
    }
    return true;
}

// 0x8688F0
void CPSTitle::RequestLogin()
{
    if ( m_fLoginCooldown > 0.0f )
        return;
    LWString strServer(FindControl(CONTROL_SERVER_NAME)->GetText());
    LWString strAccount(FindControl(CONTROL_ACCOUNT_EDIT)->GetText());
    LWString strPassword(FindControl(CONTROL_PASSWORD_EDIT)->GetText());
    LString strPasswordA = WideToLString(strPassword);
    if ( strAccount.empty() || strPasswordA.empty() || strServer.empty() )
        return;

    // The shard of the server name (the last match wins).
    WORD wShardId = 0;
    for ( LList<SServerEntry>::Type::iterator it = m_servers.begin(); it != m_servers.end(); ++it )
    {
        if ( it->strDisplayName != strServer )
            continue;
        wShardId = it->wShardId;
        if ( g_clientSettings.nServiceMode == 0 )
        {
            g_clientSettings.bTaggedServerLogin = it->bTaggedServer;
            BYTE byOption = g_clientSettings.bTaggedServerLogin ? 0 : 1;
            g_clientSettings.byLoginOption129 = byOption;
            g_clientSettings.byLoginOption12D = byOption;
            g_clientSettings.byLoginOption12E = byOption;
        }
        g_clientSettings.bShardSelected = 1;
        g_clientSettings.dwSelectedShardId = wShardId;
    }
    if ( !wShardId )
        return;

    ShowLocalizedMessageBox(L"UIO_MSG_ERROR_CITATION");
    AdjustInputLockCount(1);
    bool bSent = g_pClientNet->vfptr->RequestLogin(g_pClientNet, WideToLString(strAccount).c_str(),
                                                   strPasswordA.c_str(), wShardId, 0);
    if ( !bSent )
        ShowLocalizedMessageBox(L"UIO_MSG_ERROR_SEVER_CONNECT");
    g_nSelectedShardId = wShardId;
    m_fLoginCooldown = kLoginCooldownSec;
}

// 0x869480 (window message 1174)
int CPSTitle::UpdateServerStatus(int wParam, int lParam)
{
    WORD wIndex = LOWORD(wParam);
    bool bFailed = HIWORD(wParam) != 0;
    for ( LMap<DWORD, SPingServer>::Type::iterator it = m_pingServers.begin(); it != m_pingServers.end(); ++it )
    {
        if ( it->second.wIndex != wIndex )
            continue;
        wchar_t szText[256];
        if ( bFailed )
            swprintf_s(szText, 255, L"N/A", lParam);
        else
            swprintf_s(szText, 255, L"%d ms", lParam);
        it->second.strLatency = szText;
        break;
    }
    return 0;
}

// 0x869B50
void CPSTitle::ResetLoginView()
{
    FindControl(CONTROL_LOGIN_BACKGROUND)->SetVisible(0);
    FindControl(CONTROL_TITLE_LOGO)->SetFadeMode(0, 255, kIntroFadeSeconds, kIntroFadeElapsed, 0);
    FindControl(CONTROL_LOGIN_FRAME)->SetVisible(0);
    FindControl(CONTROL_LOGIN_WINDOW)->SetVisible(0);
    if ( g_bUnityServer )
        FindControl(CONTROL_UNITY_WINDOW)->SetVisible(0);
    FindControl(CONTROL_LOGIN_BUTTON)->SetVisible(0);
    FindControl(CONTROL_QUIT_BUTTON)->SetVisible(0);

    // The intro camera path; its last key ends it.
    LVector<SIntroView::SCameraKey*>::Type& keys = g_Intro.cameraKeys;
    for ( size_t i = 0; i < keys.size(); ++i )
    {
        const SIntroView::SCameraKey* pKey = keys[i];
        CCameraWorking_AddKey(m_pCamera, pKey->fTime, &pKey->vPosition, pKey->afTrack);
        if ( i == keys.size() - 1 )
            m_pCamera->duration = pKey->fTime;
    }
    m_nState = STATE_INTRO;
    RequestServerList(1);
}

// 0x869CD0 (notification 0xFF2)
void CPSTitle::PopulateServerList()
{
    CIFWnd* pList = FindControl(CONTROL_SERVER_LIST);
    SIFOListCtrlView* pListView = AsListView(pList);
    LWString strSelected;
    if ( pListView->nSelectedRow != -1 )
        CIFOListCtrl_GetCellText(pList, pListView->nSelectedRow, COLUMN_NAME, &strSelected);

    // m_servers = the gateway's shards.
    const LList<SShardInfo>::Type* pShards = g_pClientNet->vfptr->GetShardList(g_pClientNet);
    m_servers.clear();
    for ( LList<SShardInfo>::Type::const_iterator it = pShards->begin(); it != pShards->end(); ++it )
    {
        SServerEntry entry;
        entry.AssignShard(*it);
        m_servers.push_back(entry);
    }

    // The rows in display order.
    LList<SServerEntry>::Type rows;
    if ( pListView->nRowCount == 0 )
    {
        // First fill: ascending by current users (equal loads keep their order) ...
        for ( LList<SServerEntry>::Type::iterator itServer = m_servers.begin(); itServer != m_servers.end();
              ++itServer )
        {
            LList<SServerEntry>::Type::iterator itPos = rows.begin();
            while ( itPos != rows.end() && !(itServer->wCurrentUsers < itPos->wCurrentUsers) )
                ++itPos;
            rows.insert(itPos, *itServer);
        }
        // ... the second row moves to the end ...
        if ( rows.size() > 1 )
        {
            LList<SServerEntry>::Type::iterator itSecond = ++rows.begin();
            SServerEntry moved = *itSecond;
            rows.erase(itSecond);
            rows.push_back(moved);
        }
        // ... and the recent server goes first.
        LString strRecent = WideToLString(g_clientSettings.strRecentServer);
        for ( LList<SServerEntry>::Type::iterator itRow = rows.begin(); itRow != rows.end(); ++itRow )
        {
            if ( itRow->strName.compare(strRecent.c_str()) == 0 )
            {
                SServerEntry recent = *itRow;
                rows.erase(itRow);
                rows.push_front(recent);
                break;
            }
        }
    }
    else
    {
        // A refresh keeps the shown order: the rows' names, then each shard's values into its row.
        for ( int nRow = 0; nRow < pListView->nRowCount; ++nRow )
        {
            SServerEntry row;
            CIFOListCtrl_GetCellText(pList, nRow, COLUMN_NAME, &row.strDisplayName);
            rows.push_back(row);
        }
        for ( LList<SServerEntry>::Type::iterator itServer = m_servers.begin(); itServer != m_servers.end();
              ++itServer )
        {
            for ( LList<SServerEntry>::Type::iterator itRow = rows.begin(); itRow != rows.end(); ++itRow )
            {
                if ( itRow->strDisplayName == itServer->strDisplayName )
                {
                    *itRow = *itServer;
                    break;
                }
            }
        }
    }

    // Load thresholds (percent texts of the text table).
    double dExcellentBelow = _wtof(LWString(GetUiText(L"UIO_STT_SERVER_35")).c_str()) * kPercent;
    double dCrowdedBelow = _wtof(LWString(GetUiText(L"UIO_STT_SERVER_75")).c_str()) * kPercent;

    CIFOListCtrl_ClearRows(pList);
    for ( LList<SServerEntry>::Type::iterator itRow = rows.begin(); itRow != rows.end(); ++itRow )
    {
        const SServerEntry& row = *itRow;
        int nRow = pListView->nRowCount;
        CIFOListCtrl_InsertRow(pList, nRow, row.strDisplayName, 0, row.bTaggedServer ? kTaggedRowColor : kRowColor);

        if ( g_pClientNet->nState == 1 )
        {
            LMap<DWORD, SPingServer>::Type::iterator itPing = m_pingServers.find(row.byFarmId);
            if ( itPing != m_pingServers.end() )
                CIFOListCtrl_SetCellText(pList, nRow, COLUMN_PING, itPing->second.strLatency, 0, kPingColor);
        }

        const wchar_t* pszStatusKey;
        int   nOperating;
        DWORD dwStatusColor;
        if ( !row.bOperating )
        {
            pszStatusKey = L"UIO_STT_SERVER_TEST";
            nOperating = 0;
            dwStatusColor = kTestServerColor;
        }
        else
        {
            nOperating = 1;
            float fLoad = (float)((double)row.wCurrentUsers / (double)row.wMaxUsers);
            if ( fLoad < dExcellentBelow )
            {
                pszStatusKey = L"UIO_STT_EXCELLENT";
                dwStatusColor = kExcellentColor;
            }
            else if ( fLoad < dCrowdedBelow )
            {
                pszStatusKey = L"UIO_STT_CROWDEDNESS";
                dwStatusColor = kCrowdedColor;
            }
            else if ( fLoad < 1.0 )
            {
                pszStatusKey = L"UIO_STT_SERVER_FULL";
                dwStatusColor = g_clientSettings.nServiceMode ? kFullColor : kFullServiceColor;
            }
            else
            {
                pszStatusKey = g_clientSettings.nServiceMode ? L"UIO_STT_SERVER_FULL" : L"UIO_STT_SERVER_MAX_FULL";
                dwStatusColor = kFullColor;
            }
        }
        CIFOListCtrl_SetCellText(pList, nRow, COLUMN_STATUS, LWString(GetUiText(pszStatusKey)), nOperating,
                                 dwStatusColor);
    }

    // Keep the selected row; the first list after a request selects the recent server.
    CIFOListCtrl_SetSelectedRow(pList, CIFOListCtrl_FindRowByText(pList, COLUMN_NAME, strSelected.c_str()));
    if ( m_bServerListRequested )
    {
        m_bServerListRequested = 0;
        SelectServerByName(g_clientSettings.strRecentServer.c_str());
    }
    if ( !FindControl(CONTROL_SERVER_NAME)->IsVisible() && !m_bServerListReceived && pListView->nSelectedRow == -1 )
        FindControl(CONTROL_SERVER_NAME)->SetText(kEmptyText);
    m_bServerListReceived = 1;

    int nHiddenRows = pListView->nRowCount - pListView->nVisibleRows;
    CIFSliderCtrl_SetRange(FindControl(CONTROL_SERVER_SLIDER), 0, ClampToZero(nHiddenRows), 1, 1);
}

// 0x86AE50 (WM_CHAR)
int CPSTitle::HandleKey(UINT nChar, UINT /*nRepeat*/, UINT /*nFlags*/)
{
    if ( m_nState == STATE_INTRO )
        ShowLoginForm();
    if ( nChar == VK_TAB )
    {
        int nNext = CIFEdit_IsFocused(FindControl(CONTROL_ACCOUNT_EDIT)) ? CONTROL_PASSWORD_EDIT : CONTROL_ACCOUNT_EDIT;
        FindControl(nNext)->SetFocusWindow();
        return 1;
    }
    if ( nChar == VK_RETURN )
    {
        SubmitLogin();
        SetFocusWindow();
        return 1;
    }
    return 0;
}

// 0x866A00
void CPSTitle::OpenUrlInBrowser()
{
    ShowWindow(g_pMainFrame->GetHWnd(), SW_HIDE);
    s_pNoAccountBoxOwner->ChangeProcess(&g_CPSQuitRuntimeClass);
    LWString strUrl(L"HTTP://", 7);
    strUrl += GetUiText(L"UIO_MSG_GOTO_URL");
    ShellExecuteA(NULL, "open", kBrowser, WideToLString(strUrl).c_str(), NULL, SW_SHOWNORMAL);
}
