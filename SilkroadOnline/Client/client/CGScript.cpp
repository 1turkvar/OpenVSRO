#include "Landscape/MapEngine/SWorld.h"          // g_World (accessor 0x9EDD60 inlined; first: winsock2.h)
#include "CGScript.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime / g_fElapsedTime / g_dwFrameTime
#include "CObjChild.h"                          // STimerEntry (the running timer)
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "CGFXMainFrame.h"                      // g_pMainFrame: the game camera
#include "CGInterface.h"                        // g_pCGInterface: the camera zoom
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CIObject.h"
#include "CEntityManager.h"                     // g_pEntityManager
#include "ICScriptObjManager.h"                 // g_ICScriptObjManager
#include "CGlobalObj.h"                         // g_GlobalObj: the resource manager
#include "IResourceMgr.h"
#include "CIFTextBox.h"                         // the script log window
#include "sIFStaticFade.h"

// --- runtime-class record (built by the unported class-registration code) ---
SGWndRuntimeClass g_CGScriptRuntimeClass("CGScript",
                                         CGScript::CreateObject,
                                         CGScript::DestroyObject,
                                         &g_CGWndRuntimeClass,
                                         sizeof(CGScript), 0);

LSet<CGScript*>::Type CGScript::s_setInstances;               // 0x00EE7648
LHashMap<LWString, void*>::Type CGScript::s_hashScriptFunctions;   // 0x00EE7654

// 0x00EE785C: the text box every run command is echoed to ("Time : N, FunName: Name"); none by default.
CIFTextBox* g_pScriptLogTextBox = NULL;

// The message map of CGScript (0xD82F84).
extern BYTE g_CGScriptMessageMap_D82F84;

// --- unported callees ---
// 0x529580 (index RegisterScriptFunctions): fill s_hashScriptFunctions once (106 entries).
extern void (__cdecl* CGScript_RegisterScriptFunctions)();                                          // 0x529580
// 0x503C70 (free, index SetUiModeActive): show (bActive 0) / hide the game interface for a script.
extern void (__thiscall* CGScript_SetUiModeActive)(CGScript* pScript, BYTE bActive);                // 0x503C70
// 0x5161F0 (free, index SetPlayerObjectsVisible): show / hide the script's player objects.
extern void (__thiscall* CGScript_SetPlayerObjectsVisible)(CGScript* pScript, BYTE bVisible);       // 0x5161F0
// 0x506AD0 (free, index EndCinematicMode): leave the cinema mode (the saved game state back).
extern void (__thiscall* CGScript_EndCinematicMode)(CGScript* pScript);                             // 0x506AD0
// 0x513680 (free, index SetObjectsHiddenFlag): hide / show the world objects for a script.
extern void (__cdecl* SetObjectsHiddenFlag)(int bShow);                                             // 0x513680
// 0x518250 (free, index FormatScriptCommand): "Time : N, FunName: Name" of pCommand.
extern LWString (__cdecl* FormatScriptCommand)(CScriptCommandBase* pCommand);                       // 0x518250
// 0x4E5E00 (CCameraWorking, index EvaluateCameraTrack): the track's camera at fTime into *pvLookAt and
// the pitch / yaw / roll / distance at pfAngles.
extern void (__thiscall* CCameraWorking_EvaluateCameraTrack)(CCameraWorking* pTrack, float fTime,
                                                             CGScript** ppScript, D3DXVECTOR3* pvLookAt,
                                                             float* pfAngles);                      // 0x4E5E00
// 0xA55B70 (CIDecoStopObj, index FinishEffect): play the end effect and release the object.
extern void (__thiscall* CIDecoStopObj_FinishEffect)(CIEntity* pStopObj);                           // 0xA55B70

namespace
{
    const DWORD TIMER_CAMERA_END   = 1;
    const DWORD TIMER_CAMERA_SHAKE = 2;
    const UINT  WORLD_OPTION_BGM   = 8;     // SWorld::SetOption: stop the background music handle
    const DWORD FLAG_CAMERA_TRACK  = 0x01;  // m_dwFlags: the camera follows m_pCameraTrack
    const DWORD STOP_EFFECT_NONE   = (DWORD)-1;
    const int   SCRIPT_STOP        = -1;    // PFN_SCRIPT_PROCESS results
    const int   SCRIPT_YIELD       = 2;

    // UpdateCameraTarget: the camera lift for the game camera's zoom.
    const float kLiftBase          = 14.2f;
    const float kLiftZoomRange     = 140.0f;
    const float kLiftZoomBase      = 150.0f;
    const float kRiderHeightScale  = 0.25f;
    const float kWalkerHeightDrop  = 3.8f;

    // CIDecoStopObj (unported; RTTI .?AVCIDecoStopObj@@, sizeof 0x134): its effect at +0xE4 (an
    // unidentified interface; the stop is its slot 4, argument 0).
    struct SStopEffectView
    {
        virtual void Slot0() = 0;
        virtual void Slot1() = 0;
        virtual void Slot2() = 0;
        virtual void Slot3() = 0;
        virtual void Stop(int nArg) = 0;
    };
    struct SDecoStopObjView
    {
        BYTE             abyObject[0xE4];
        SStopEffectView* pEffect;          // +0xE4
    };
    C_ASSERT(offsetof(SDecoStopObjView, pEffect) == 0xE4);
}

// 0x52C960
CGScript::CGScript()
{
    s_setInstances.insert(this);
    CGScript_RegisterScriptFunctions();
    m_pCameraTrack = NULL;
    m_dwFlags = 0;
    m_dwScriptTimeMs = 0;
    m_by1B8 = 0;
    m_dw1BC = 0;
    m_dw1C0 = 0;
    m_bObjectsHidden = 0;
    m_bCameraActive = 0;
    m_pCameraTarget = NULL;
    m_bGameStateSaved = 0;
    m_bCustomCamera = 0;
    m_nBgmHandle = -1;
    m_dwNextObjectId = 0;
}

// 0x528D10 (scalar deleting 0x529560)
CGScript::~CGScript()
{
    s_setInstances.erase(this);
    ClearAll(0);
    if ( m_bGameStateSaved == 1 )
        RestoreGameState();
    if ( s_setInstances.empty() )
        CGScript_SetUiModeActive(this, 0);
    if ( m_nBgmHandle != -1 )
        g_World.SetOption(WORLD_OPTION_BGM, m_nBgmHandle);
    // The containers and CGWnd destruct implicitly.
}

// 0x52CFC0
CGScript* CGScript::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CGScript));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CGScript();
}

// 0x503AB0 (inline): the scalar deleting destructor with flags 1.
void CGScript::DestroyObject(CGScript* pObject)
{
    if ( pObject )
    {
        pObject->~CGScript();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5290B0)
void* CGScript::GetClassMetadataAddress()
{
    return &g_CGScriptRuntimeClass;
}

// slot 1 (0x5290C0): the record's +0x0C dword (0xEE7688).
int CGScript::GetClassMetadataValue()
{
    return (int)g_CGScriptRuntimeClass.pParent;
}

// slot 3 (0x503CC0)
void* CGScript::GetSharedDispatchMetadata()
{
    return &g_CGScriptMessageMap_D82F84;
}

// slot 5 (0x506DB0)
void CGScript::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_CAMERA_END )
    {
        KillTimer(TIMER_CAMERA_END);
        KillTimer(TIMER_CAMERA_SHAKE);
        m_cameraShake.Reset();
    }
    else if ( dwTimerId == TIMER_CAMERA_SHAKE && m_cameraShake.bActive == 1 )
    {
        SScriptCameraShake_Update(&m_cameraShake, g_dwFrameTime - CObjChild::s_pCurrentTimer->dwLastFireTime);
    }
}

// slot 10 (0x503CD0)
char CGScript::OnCreate(int /*nParam*/)
{
    m_nScreenWidth = GetCurrentDisplayConfig()->nScreenWidth;
    m_nScreenHeight = GetCurrentDisplayConfig()->nScreenHeight;
    return 1;
}

// slot 11 (0x503D00)
char CGScript::OnDestroy()
{
    return 1;
}

// slot 12 (0x51D6B0)
void CGScript::UpdateChildrenAndOrder()
{
    const DWORD dwPrevMs = m_dwScriptTimeMs;
    m_dwScriptTimeMs = dwPrevMs + g_dwElapsedTime;
    ExecuteCommands(dwPrevMs, m_dwScriptTimeMs);

    if ( !m_lstStaticFades.empty() )
    {
        LList<sIFStaticFade*>::Type::iterator it = m_lstStaticFades.begin();
        while ( it != m_lstStaticFades.end() )
        {
            sIFStaticFade* pFade = *it;
            if ( pFade->Update(g_dwElapsedTime) )
            {
                ++it;
                continue;
            }
            pFade->OnFinished();
            delete pFade;   // the original: ~sIFStaticFade, then free
            it = m_lstStaticFades.erase(it);
        }
    }

    SScriptLetterbox_Update(&m_letterbox, g_dwElapsedTime);
    if ( m_bCameraActive != 1 )
        return;

    if ( m_dwFlags & FLAG_CAMERA_TRACK )
        UpdateCameraPath();
    else if ( !m_bCustomCamera )
        UpdateCameraTarget();
    if ( m_cameraShake.bActive )
    {
        m_vCameraLookAt.x += m_cameraShake.fOffsetX;
        m_vCameraLookAt.y += m_cameraShake.fOffsetY;
    }
    g_pCGInterface->SetCameraDistanceBoth(m_fCameraDistance);
    SGFXCamera& camera = g_pMainFrame->m_Camera;
    camera.vLookAt = m_vCameraLookAt;
    camera.fPitch = m_fCameraPitch;
    camera.fYaw = m_fCameraYaw;
    camera.fRoll = m_fCameraRoll;
    camera.fDistance = m_fCameraDistance;
}

// slot 13 (0x520560)
int CGScript::DispatchEnabledPhases()
{
    RenderLighting();
    RenderLetterbox();
    SScriptLetterbox_Draw(&m_letterbox);
    return 0;
}

// slot 17 (0x503E30)
char CGScript::DispatchInputTree(MSG* /*pMsg*/)
{
    return 0;
}

// 0x51CD10
void CGScript::ClearAll(int bImmediate)
{
    for ( LList<DWORD>::Type::iterator it = m_lstScriptObjKeys.begin(); it != m_lstScriptObjKeys.end(); ++it )
        g_ICScriptObjManager.RemoveObjectByKey(*it, bImmediate);
    m_lstScriptObjKeys.clear();

    for ( LList<CScriptCommandBase*>::Type::iterator it = m_lstQueue.begin(); it != m_lstQueue.end(); ++it )
        delete *it;
    m_lstQueue.clear();

    for ( LMap<DWORD, DWORD>::Type::iterator it = m_mapStopEffects.begin(); it != m_mapStopEffects.end(); ++it )
    {
        if ( it->second == STOP_EFFECT_NONE )
            continue;
        CIEntity* pStopObj = g_pEntityManager->FindEntity(it->second);
        if ( pStopObj )
        {
            reinterpret_cast<SDecoStopObjView*>(pStopObj)->pEffect->Stop(0);
            CIDecoStopObj_FinishEffect(pStopObj);
        }
    }
    m_mapStopEffects.clear();

    for ( LHashMap<LWString, SAnimation>::Type::iterator it = m_hashAnimations.begin();
          it != m_hashAnimations.end(); ++it )
        g_GlobalObj.GetResourceManager()->ReleasePrimitive(it->second.pPrimitive);
    m_hashAnimations.clear();

    if ( m_bObjectsHidden )
    {
        SetObjectsHiddenFlag(1);
        m_bObjectsHidden = 0;
    }

    m_mapTextBoxes.clear();   // the text boxes are child windows

    if ( !m_lstStaticFades.empty() )
    {
        for ( LList<sIFStaticFade*>::Type::iterator it = m_lstStaticFades.begin(); it != m_lstStaticFades.end(); ++it )
            delete *it;   // the original: ~sIFStaticFade, then free
        m_lstStaticFades.clear();
    }

    for ( LMap<DWORD, CIEntity*>::Type::iterator it = m_mapEffects.begin(); it != m_mapEffects.end(); ++it )
    {
        CIEntity* pEffect = it->second;
        if ( g_pEntityManager->FindEntity(pEffect->m_dwEntityId) )
            g_pEntityManager->DeferEntityRemoval(pEffect);
    }
    m_mapEffects.clear();

    for ( LMap<DWORD, DWORD>::Type::iterator it = m_mapScriptObjects.begin(); it != m_mapScriptObjects.end(); ++it )
        g_ICScriptObjManager.RemoveObjectByKey(it->second, 0);
    m_mapScriptObjects.clear();

    for ( LMap<DWORD, CScriptCommandBase*>::Type::iterator it = m_mapDeferredCommands.begin();
          it != m_mapDeferredCommands.end(); ++it )
        delete it->second;
    m_mapDeferredCommands.clear();
}

// 0x5162A0
void CGScript::RestoreGameState()
{
    g_pLocalPlayer->m_dwRenderFlags &= ~CIObject::RENDER_HIDDEN;
    CGScript_SetPlayerObjectsVisible(this, 1);
    CGScript_EndCinematicMode(this);
}

// 0x518770
void CGScript::ExecuteCommands(DWORD dwPrevMs, DWORD dwNowMs)
{
    if ( m_lstQueue.empty() || dwPrevMs >= dwNowMs )
        return;
    LList<CScriptCommandBase*>::Type::iterator it = m_lstQueue.begin();
    while ( it != m_lstQueue.end() )
    {
        CScriptCommandBase* pCommand = *it;
        if ( pCommand->m_dwTimeMs >= dwNowMs )
        {
            ++it;
            continue;
        }
        if ( g_pScriptLogTextBox )
            g_pScriptLogTextBox->AddTextW(FormatScriptCommand(pCommand), 0, (DWORD)-1, (DWORD)-1, (DWORD)-1, 0, 1);

        const int nResult = pCommand->m_pfnProcess(this, pCommand);
        if ( nResult == SCRIPT_STOP )
        {
            CGWnd::ScheduleWindowDelete(this);   // inline 0x5041A0
        }
        else if ( nResult == SCRIPT_YIELD )
        {
            delete pCommand;
            m_lstQueue.erase(it);
            return;
        }
        delete pCommand;
        it = m_lstQueue.erase(it);
    }
}

// 0x503D30
void CGScript::UpdateCameraTarget()
{
    if ( !m_pCameraTarget )
        return;
    m_vCameraLookAt = m_pCameraTarget->m_vLocalPos;
    // the local player's height (inline 0x9C7730): a quarter while riding
    float fHeight;
    if ( g_pLocalPlayer->GetRideObject() )
        fHeight = g_pLocalPlayer->m_fModelHeight * kRiderHeightScale;
    else
        fHeight = g_pLocalPlayer->m_fModelHeight - kWalkerHeightDrop;
    const float fZoom = g_pCGInterface->m_fCameraZoom;
    const float fLift = (kLiftBase - fHeight) / kLiftZoomRange * (fZoom - kLiftZoomBase) + kLiftBase;
    m_vCameraLookAt.y += fLift;
    m_fCameraDistance = fZoom;
}

// 0x506BC0
void CGScript::UpdateCameraPath()
{
    CGScript* pScript = this;
    CCameraWorking_EvaluateCameraTrack(m_pCameraTrack, g_fElapsedTime, &pScript, &m_vCameraLookAt,
                                       &m_fCameraPitch);
}
