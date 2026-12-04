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
