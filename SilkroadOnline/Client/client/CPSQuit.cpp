#include "NavMesh_new/RegionManagerBody.h"   // IRegionManager / g_pRegionManager (winsock2.h before windows.h)
#include "CPSQuit.h"
#include <new>                                  // placement new
#include "BSLib/BSDebug.h"                      // BSDebugOutput (0x49D640)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "SGWndRuntimeClass.h"
#include "CGFXMainFrame.h"                      // the main frame / CGame: Shutdown, the game window
#include "CMsgHooker.h"                         // g_pMsgHooker
#include "CEntityManager.h"                     // g_pEntityManager
#include "SClientNetView.h"                     // g_pClientNet
#include "SPerFrameObjectView.h"                // the world loader (CGWorld)
#include "SSoundManagerView.h"                  // g_pSoundManager: the music
#include "SWorldView.h"                         // g_World: the caches

// 0x00EED894 (registered at 0xD74630): "CPSQuit", sizeof 0xE4, base CPSilkroad.
SGWndRuntimeClass g_CPSQuitRuntimeClass("CPSQuit", CPSQuit::CreateObject, CPSQuit::DestroyObject,
                                        &g_CPSilkroadRuntimeClass, sizeof(CPSQuit), 0);

extern SPerFrameObjectView* g_pTerrainManagerFrameView;  // 0x0110F810 CGWorld
extern SWorldView           g_worldView;                 // 0x01101950 (accessor 0x9EDD60 inlined)

// 0xBB6260 (free): destroy the global audio stream (0x011114A8) when it exists.
extern void DestroyGlobalAudioStream();

// 0x84CBA0
CPSQuit::CPSQuit()   // : CPSilkroad()
{
    m_bQuitIssued = 0;
}

// 0x84CD10
CPSQuit* CPSQuit::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CPSQuit));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CPSQuit();
}

// 0x84CB80
void CPSQuit::DestroyObject(CPSQuit* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CPSQuit();
        MemCacheFree(pObject);
    }
}

// slot 2 real destructor body (0x84CBD0): ~CPSilkroad only.
CPSQuit::~CPSQuit()
{
}

// slot 0 (0x84CBC0)
void* CPSQuit::GetClassMetadataAddress()
{
    return &g_CPSQuitRuntimeClass;
}

// slot 1 (0x84CD00): the dword at record+0x0C (0x00EED8A0).
int CPSQuit::GetClassMetadataValue()
{
    return (int)g_CPSQuitRuntimeClass.pParent;
}

// slot 10 (0x84CBE0)
char CPSQuit::OnCreate(int nParam)
{
    BSDebugOutput("CPSQuit::OnCreate (%d)", nParam);
    if ( g_pMsgHooker )
        g_pMsgHooker->Slot6();
    if ( g_pEntityManager )
        g_pEntityManager->Clear();   // 0xBA3A30: release every entity and reset the manager
    if ( g_pTerrainManagerFrameView )
    {
        g_pTerrainManagerFrameView->vfptr->UnloadRegions(g_pTerrainManagerFrameView);
        // The global is re-read but not cleared here (the CGWorld destructor owns it).
        if ( g_pTerrainManagerFrameView )
            g_pTerrainManagerFrameView->vfptr->DeletingDestructor(g_pTerrainManagerFrameView, 1);
    }
    g_pSoundManager->vfptr->StopMusic(g_pSoundManager);
    DestroyGlobalAudioStream();
    g_pRegionManager->Clear();
    // The original ends with a stripped trace call (nullsub "CPSQuit(OnCreate)").
    return 1;
}

// slot 11 (0x84CC70)
char CPSQuit::OnDestroy()
{
    return 1;
}

// slot 12 (0x84CC80)
void CPSQuit::UpdateChildrenAndOrder()
{
    if ( m_bQuitIssued )
        return;
    m_bQuitIssued = 1;

    if ( g_pClientNet )
    {
        g_pClientNet->vfptr->Shutdown(g_pClientNet);
        g_pClientNet = NULL;
    }
    g_worldView.vfptr->ResetWorldCaches(&g_worldView);
    g_pRegionManager->Clear();
    g_pMainFrame->Shutdown();
    PostMessageA(g_pMainFrame->GetHWnd(), WM_DESTROY, 0, 0);
}

// slot 13 (0x84CCF0)
int CPSQuit::DispatchEnabledPhases()
{
    return 0;   // the original is a single `retn` (EAX untouched)
}
