#include "CGame.h"
#include "client.h"                             // TopLevelExceptionFilter, g_bDebugMode
#include "BSLib/BSDebug.h"                      // BSAssertDialog (0x49E490)
#include "BSLib/Util/StringCheck.h"             // CStringCheck (m_pStringCheck)
#include "GFXFileManager/FileManager.h"         // IFileManager
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime
#include "SGWndRuntimeClass.h"
#include "CD3DApplication.h"                    // g_nBackBuffer* / g_fBackBuffer* / g_fScreenScale*, g_d3dCaps
#include "CGFXVideo3d.h"                        // g_pCamera, g_pd3dDevice
#include "CProcess.h"
#include "CPSilkroad.h"                         // ShowQuitDialog (slot 40)
#include "CGWnd.h"
#include "CGEffSoundBody.h"
#include "CGFontTexture.h"
#include "CEntityManager.h"
#include "CMsgHooker.h"                         // g_pMsgHooker
#include "CNGFontCharManager.h"                 // g_NGFontCharManager, CreateEngineDC / ReleaseEngineDC
#include "CBufRender.h"                         // g_pGfxDevice_1112428 (the render-state cache)
#include "ISNGDynVB.h"
#include "SRenderContextView.h"
#include "SResourceManagerView.h"
#include "SAudioDeviceView.h"
#include "SWorldView.h"
#include "SClientNetView.h"
#include "SSoundManagerView.h"
#include "SCharDependentDataView.h"
#include "Data/RefShopLookups.h"                // g_GlobalDataManager
#include "StringConvert.h"                      // WideToLString
#include <imm.h>                                // ImmAssociateContext
#include <stdio.h>                              // sprintf_s
#include <string.h>                             // strlen
#include <new>                                  // placement new
#include <intrin.h>                             // __debugbreak

// --- the request / acknowledge opcode table (0x00EC2474) and its three maps -------------------------
// Every request opcode the client may send only once until the server acknowledges it: the request
// opcode maps to its key, the key to its pending flag, and the acknowledge opcode back to the key.
// The constructor fills the maps; the packet code (CheckPacketOpcodeFirstSeen 0x841780,
// ClearRelatedOpcodeState 0x841840, Game.cpp, part B) reads them.
struct SRequestAckEntry
{
    DWORD dwRequestOpcode;   // +0x00 0 ends the table
    DWORD dwRequestKey;      // +0x04
    DWORD dwFlag;            // +0x08 1 (not read by the constructor)
    DWORD dwAckOpcode;       // +0x0C
};
C_ASSERT(sizeof(SRequestAckEntry) == 0x10);

static const SRequestAckEntry s_aRequestAckTable[] =
{
    { 0x7046, 0x7046, 1, 0xB046 },
    { 0x70B5, 0x70B5, 1, 0xB0B5 },
    { 0, 0, 0, 0 }
};

LHashMap<DWORD, DWORD>::Type g_mapRequestOpcodes;   // 0x00EECDEC request opcode -> key
LHashMap<DWORD, DWORD>::Type g_mapRequestPending;   // 0x00EECE14 key -> 1 while the request is pending
LHashMap<DWORD, DWORD>::Type g_mapAckOpcodes;       // 0x00EECE3C acknowledge opcode -> key

// --- other globals of Game.cpp ------------------------------------------------------------------------
HIMC        g_hSavedImc = NULL;              // 0x00EED800 the window's input context before Initialize detached it
ISNGDynVB*  g_pFontDynVB_EECD74 = NULL;      // 0x00EECD74 the interface vertex ring (device restore / invalidate)

// The per-second message statistics of the debug mode (g_bDebugMode; DispatchNetMessage 0x841590 counts
// the messages of the current second).
static int   s_nStatElapsed = 0;             // 0x00EECD58 ms into the current second
static DWORD s_dwStatMessages = 0;           // 0x00EECD54 messages this second
static DWORD s_dwStatMessageTotal = 0;       // 0x00EECD5C
static DWORD s_dwStatSeconds = 0;            // 0x00EECD60 seconds with messages
static DWORD s_dwStatMessagePeak = 0;        // 0x00EECD64

// --- runtime-class record and the game object -------------------------------------------------------
// 0x00EED7E0 (registered at 0xD74570): "CGame", sizeof 0x960, base CGFXMainFrame.
SGWndRuntimeClass g_CGameRuntimeClass("CGame", CGame::CreateObject, CGame::DestroyObject,
                                      &g_CGFXMainFrameRuntimeClass, sizeof(CGame), 0);

// 0x00EECE80: constructed by the static initializer 0xD74530, destroyed at exit (0xD7C9A0).
CGame g_Game;

// --- foreign objects and functions (unported; typed externs) -------------------------------------
extern SGWndRuntimeClass   g_CIFConsoleRuntimeClass;     // 0x00EE78A8 CIFConsole
extern SRenderContextView  g_renderContextView;          // 0x01112FB0 the render context
extern SWorldView          g_worldView;                  // 0x01101950 (inlined accessor 0x9EDD60)
extern SCharDependentDataView g_charDependentDataView;   // 0x00EEEBD8
struct SGlobalIdHashMapView;
extern SGlobalIdHashMapView g_globalIdHashMap;           // 0x0110AF80 the model / animation / visual records
extern char                g_GFontCharManager;           // 0x00EEDD28 the CGFontCharManager instance (unported)
extern char                g_renderCache;                // 0x011131F4 the render cache (unported)
extern char                g_nameTextTable;              // 0x00EEDE90 the text tables
extern void*               g_pTerrainLightInfo;          // 0x0110F810

// The render context's device binding (members of the object at 0x01112FB0, reached through the
// inlined accessors 0xBBDB80 / 0xBBDB90 / 0xBBDAB0) and the render cache shut-down (0xBBDD00).
extern void (__thiscall* RenderContext_BindDevice)(SRenderContextView* pContext, IDirect3D9* pD3D,
                                                    IDirect3DDevice9* pDevice, int nVertexProcessing); // 0xBC1B30
extern void (__thiscall* RenderContext_ReleaseDevice)(SRenderContextView* pContext);                  // 0xBC1E10
extern void (__thiscall* RenderContext_SetDetailOption)(SRenderContextView* pContext, int nValue);    // 0xBC11C0
extern void (__thiscall* RenderCache_Shutdown)(void* pCache);                                         // 0xBC3580

// The cached render / sampler states (the device wrapper at 0x01112428).
extern int  (__thiscall* CachedRenderStateSet)(void* pWrapper, int nState, int nValue);              // 0x471360
extern void (__thiscall* CachedSamplerStateSet)(void* pWrapper, int sampler, int type, int value);   // 0x4784B0

// The effect system (EasyFx).
extern void InitializeEasyFx(SEffectManagerView** ppManager, IFileManager* pFM, int nZero);          // 0xC85030
extern void ShutdownEasyFx(SEffectManagerView* pManager);                                            // 0xC85060

// Text tables.
extern const LWString* (__thiscall* TextTable_GetText)(void* pTable, const wchar_t* pszKey);         // 0x8C9C30
extern char (__thiscall* TextTable_LoadTextStrings)(void* pTable, const char* pszPath, DWORD dwLanguage,
                                                    IFileManager* pFM, int nColumn, int bFlag);      // 0x8CAC30

// Textures and the world callbacks.
extern IDirect3DTexture9* CreateTextureFromFile(IDirect3DDevice9* pDev, IFileManager* pFM, const LString& path,
                                                BOOL bFlag);                                          // 0xB8C740
extern void* AcquireCachedTextureByName(void* pName);                                                 // 0x5008F0
extern void  ReleaseCachedTextureByName(void* pName);                                                 // 0x500460
extern int   BindControl(int nArg0, int nArg1, int nArg2);                                            // 0x4FF8C0

// Audio.
extern void SubmitBufferDesc(void* pDesc);                                                            // 0xA63680
extern void CreateGlobalAudioStream(HWND hWnd, void* pSoundObject, IFileManager* pMusicFM,
                                    void (*pfnSubmit)(void* pDesc));                                  // 0xBB6340
extern void DestroyGlobalAudioStream();                                                               // 0xBB6260
extern void DestroyAudioSingleton();                                                                  // 0xA63540

// Shut-down of the data managers.
extern void (__thiscall* CGlobalDataManager_ReleaseAllData)(CGlobalDataManager* pManager);            // 0x94DC00
extern void (__thiscall* ClearGlobalModelRecords)(SGlobalIdHashMapView* pMap);                        // 0xA95A70
extern void (__thiscall* ClearGlobalAnimationRecords)(SGlobalIdHashMapView* pMap);                    // 0xA95BB0
extern void (__thiscall* ClearGlobalVisualAssets)(SGlobalIdHashMapView* pMap);                        // 0xA991C0
extern void (__thiscall* CCharacterDependentData_ClearTrainingCampMembers)(SCharDependentDataView* pData); // 0x992EC0
extern void (__thiscall* CGFontCharManager_ClearGlyphCache)(void* pManager);                          // 0x8B1F50
extern void ShutdownAsyncObjects();                                                                   // 0x4FFAA0
extern void PrepareOverlayRenderState();                                                              // 0x8408C0

// Free functions of Game.cpp that are not ported yet (CGame part B).
extern void FlushNetMessageQueue();                                                                   // 0x841700
extern void RefreshVideoModuleTimestamp();                                                            // 0x83B1E0
extern INT_PTR CALLBACK DriverDateDialogProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);     // 0x83B360

namespace
{
    const char kGameSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\Game.cpp";

    // The text tables Startup loads (path format, last LoadTextStrings argument).
    struct STextTableFile
    {
        const char* pszFormat;
        int         bFlag;
    };
    const STextTableFile kTextTables[] =
    {
        { "%stextdata\\textdataname.txt", 1 },
        { "%stextdata\\textuisystem.txt", 0 },
        { "%stextdata\\textzonename.txt", 0 },
        { "%stextdata\\textquest.txt",    1 },
        { "%stextdata\\texthelp.txt",     0 },
        { "%stextdata\\textevent.txt",    0 },
    };

    // The interface fonts Startup creates (face height argument, point size), all with the face name
    // of the text key UIC_STT_FONTNAME.
    struct SFontFace
    {
        int   nHeight;
        short nPointSize;
    };
    const SFontFace kFontFaces[] =
    {
        { 0, 9 }, { 1, 8 }, { 2, 12 }, { 3, 11 }, { 4, 15 },
    };

    // Texture-cache sampler / render states the device messages restore (D3DSAMP_MINFILTER /
    // D3DSAMP_MAGFILTER linear on stages 0..2).
    void RestoreSamplerStates()
    {
        for ( int nStage = 0; nStage < 3; ++nStage )
        {
            CachedSamplerStateSet(&g_pGfxDevice_1112428, nStage, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
            CachedSamplerStateSet(&g_pGfxDevice_1112428, nStage, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        }
    }

    // 0x837220 (Game.cpp): the trace line of one cache entry ("==>%s(%d)", name and reference count).
    // The debug print it calls is compiled out (an empty function) in this client.
    void TraceCacheEntry(const LString& /*strName*/, const STextureCacheEntry& /*entry*/)
    {
    }

    // 0x841090 (std::for_each over the cache map, inlined): trace every entry of a texture cache.
    void TraceCacheEntries(CTextureCache& cache)
    {
        for ( LMap<LString, STextureCacheEntry>::Type::iterator it = cache.m_map.begin(); it != cache.m_map.end(); ++it )
            TraceCacheEntry(it->first, it->second);
    }
}

// 0x835380
int __stdcall ConvertVolumeToAttenuation(int nVolume)
{
    return 4 * (5 * nVolume - 500);
}

// 0x4F9CD0
SDisplayConfig* GetCurrentDisplayConfig()
{
    return &g_Game.m_displaySettings.GetSelectedConfig();
}

// 0x848BE0
CGame::CGame()
    : m_dw530(1)
    , m_nRequestedWidth(1024)
    , m_nRequestedHeight(768)
{
    // Base CGFXMainFrame (0xBA5A50); m_clientMsg (0x8336E0), m_mapOpcodeCounts, m_gameOptions
    // (0x7776C0), m_displaySettings (0x5F7620), m_textureLoading (0xB8BBC0), m_mapMessageNames,
    // m_mapNames660, the two texture caches (0x848AB0), m_settings (0x503360) and m_timer (0x62BE20)
    // are constructed in declaration order. The pointers the constructor does not write
    // (m_pFontTexture, the pack-file managers, m_pConsole, m_pStringCheck) rely on the static storage
    // of g_Game being zero.
    m_abVideoOption[2] = 0;
    m_abVideoOption[0] = 2;
    m_abVideoOption[1] = 2;
    m_abVideoOption[3] = 1;
    m_abVideoOption[4] = 0;
    m_abVideoOption[5] = 2;
    m_abVideoOption[6] = 1;
    m_anVolume[0] = 30;
    m_anVolume[1] = 50;
    m_anVolume[2] = 50;
    m_abMute[0] = 0;
    m_abMute[1] = 0;
    m_abMute[2] = 0;

    m_mediaTextures.m_pfnLoad = &CGame::LoadMediaTexture;
    m_mediaTextures.m_pfnRelease = &CGame::ReleaseMediaTexture;
    m_mediaTextures.m_pOwner = this;
    m_particleTextures.m_pfnLoad = &CGame::LoadParticleTexture;
    m_particleTextures.m_pfnRelease = &CGame::ReleaseParticleTexture;
    m_particleTextures.m_pOwner = this;

    DeleteFileA("c:\\log.txt");
    m_pSoundBody = NULL;

    for ( const SRequestAckEntry* pEntry = s_aRequestAckTable; pEntry->dwRequestOpcode; ++pEntry )
    {
        g_mapRequestOpcodes[pEntry->dwRequestOpcode] = pEntry->dwRequestKey;
        g_mapRequestPending[pEntry->dwRequestKey] = 0;
        g_mapAckOpcodes[pEntry->dwAckOpcode] = pEntry->dwRequestKey;
    }

    for ( int i = 0; i < EXTRA_PACK_COUNT; ++i )
        m_apExtraPackFM[i] = NULL;
    m_settings.dw158 = 1;
    m_settings.dw15C = 62;
    m_settings.dwValue118 = 0;
    m_pAudioDevice = NULL;
    m_byFlag4A = 0;
    for ( int i = 0; i < RESOURCE_SLOT_COUNT; ++i )
        m_apResourceSlot[i] = NULL;
    m_fServerTime = 0.0f;
    m_dwServerWeekTime = (DWORD)-1;
    m_bServerTimeValid = 0;
    m_by931 = 0;
    m_bCorrectionBackward = 0;
    m_nCorrection = 0;
    m_dwCorrectionPending = 0;
    m_dwServerTime = 0;
    m_dwCorrectionStep = 0;
    memset(&m_tmServerBase, 0, sizeof(m_tmServerBase));
}

// slot 2 real destructor body (0x848F20). Then the member destructors in reverse order (m_timer,
// m_settings, the caches, the hash maps, the texture loader, m_clientMsg) and ~CGFXMainFrame.
CGame::~CGame()
{
    if ( m_pStringCheck )
        delete m_pStringCheck;   // scalar deleting destructor (slot 0), flags 1
    // The original reads the window of the static object (g_Game; this is that object).
    ShowWindow(GetHWnd(), SW_HIDE);
    ShutdownAsyncObjects();
}

// 0x8495E0
CGame* CGame::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CGame));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CGame();
}

// 0x834B80
void CGame::DestroyObject(CGame* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CGame();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x848F00)
void* CGame::GetClassMetadataAddress()
{
    return &g_CGameRuntimeClass;
}

// slot 1 (0x848F10): the dword at record+0x0C (0x00EED7EC).
int CGame::GetClassMetadataValue()
{
    return (int)g_CGameRuntimeClass.pParent;
}

// slot 5 (0x836760)
void CGame::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_CONNECTION )
        return;
    KillTimer(TIMER_CONNECTION);
    if ( !g_pClientNet->vfptr->IsConnected(g_pClientNet) )
        static_cast<CPSilkroad*>(m_pProcess)->ShowQuitDialog();   // slot 40
}

// slot 7 (0x841A60)
char CGame::Initialize(int /*nParam*/)
{
    m_bPumpMessages = 1;
    g_hSavedImc = ImmAssociateContext(g_pMainFrame->GetHWnd(), NULL);
    if ( m_settings.bForceWindowed )
        ApplyWindowMode();

    // Make every file of <program dir>Setting\ writable. (The original builds the path from
    // g_pMainFrame, the same object as this.)
    const size_t nProgramDirLength = strlen(g_pMainFrame->m_szProgramDir);
    LString strPath(g_pMainFrame->m_szProgramDir, nProgramDirLength);
    strPath.append("Setting\\*.*", 11);
    WIN32_FIND_DATAA findData;
    BOOL bFound = TRUE;
    HANDLE hFind = FindFirstFileA(strPath.c_str(), &findData);
    if ( hFind != INVALID_HANDLE_VALUE )
    {
        while ( bFound )
        {
            if ( !(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) )
            {
                strPath.assign(g_pMainFrame->m_szProgramDir, strlen(g_pMainFrame->m_szProgramDir));
                strPath.append("Setting\\", 8);
                strPath.append(findData.cFileName, strlen(findData.cFileName));
                SetFileAttributesA(strPath.c_str(), FILE_ATTRIBUTE_NORMAL);
            }
            bFound = FindNextFileA(hFind, &findData);
        }
    }
    FindClose(hFind);   // also on INVALID_HANDLE_VALUE, as in the original

    // Audio: the device of the resource manager (published in the render context when it opened),
    // the global music stream, the music volume.
    SResourceManagerView* pResourceManager = g_renderContextView.pResourceManager;   // 0xBBDA50
    m_pAudioDevice = pResourceManager->vfptr->GetAudioDevice(pResourceManager);
    if ( m_pAudioDevice->vfptr->Initialize(m_pAudioDevice, GetHWnd(), 2, 22, 16, 1, 10.0f) )
        g_renderContextView.pAudioDevice = m_pAudioDevice;                              // 0xBBDB40
    m_pAudioDevice->vfptr->SetDistanceRange(m_pAudioDevice, 100.0f, 300.0f);
    CreateGlobalAudioStream(GetHWnd(), m_pAudioDevice->vfptr->GetSoundObject(m_pAudioDevice), m_pMusicFM,
                            SubmitBufferDesc);
    if ( m_abMute[0] )
        g_pSoundManager->vfptr->SetMusicVolume(g_pSoundManager, -10000);
    else
        g_pSoundManager->vfptr->SetMusicVolume(g_pSoundManager, ConvertVolumeToAttenuation(m_anVolume[0]));

    // The video object.
    g_pCamera = new CGFXVideo3d;
    g_pCamera->m_d3dEnumeration.m_dwMinDepthBits = 24;
    g_pCamera->m_bManageDisplayMode = 1;
    g_pCamera->InitializeDisplay(GetHWnd(), static_cast<CMsgHandler*>(this), 0);   // slot 17
    RefreshVideoModuleTimestamp();

    // Warn about a graphics driver older than 2004.
    if ( m_settings.bCheckGraphicDriver )
    {
        WORD wYear = m_settings.wGraphicDriverYear;
        if ( wYear && wYear < 2004 )
            DialogBoxParamA(GetInstance(), MAKEINTRESOURCEA(0xA4), GetHWnd(), DriverDateDialogProc, 0);
    }

    m_pFontTexture = new CGFontTexture;
    SetNextProcess(m_settings.pStartProcessClass);   // slot 10 (virtual: this class's override)

    // The debug console: 600 x 112, hidden, parked above the top edge.
    RECT rcConsole = { 0, 0, 600, 112 };
    m_pConsole = CGWnd::CreateWnd(reinterpret_cast<CGWnd*>(-1), &g_CIFConsoleRuntimeClass, &rcConsole, 1, 0);
    m_pConsole->SetVisible(0);   // slot 23
    m_pConsole->TranslateSubtree(0, -112);

    if ( g_pMsgHooker )
        g_pMsgHooker->Slot1();
    return 1;
}

// slot 8 (0x844180)
char CGame::Shutdown()
{
    ClearMessageNames();
    CGlobalDataManager_ReleaseAllData(&g_GlobalDataManager);
    ClearGlobalModelRecords(&g_globalIdHashMap);
    ClearGlobalAnimationRecords(&g_globalIdHashMap);
    DestroyAudioSingleton();
    CGWnd::DestroyWnd(m_pConsole);
    m_pConsole = NULL;
    DestroyGlobalAudioStream();
    m_pAudioDevice->vfptr->Release(m_pAudioDevice);

    ReleaseGraphicsObject(m_pMediaFM);
    ReleaseGraphicsObject(m_pMapFM);
    ReleaseGraphicsObject(m_pDataFM);
    ReleaseGraphicsObject(m_pDataExtFM);
    ReleaseGraphicsObject(m_pMusicFM);
    ReleaseGraphicsObject(m_pParticlesFM);
    for ( int i = 0; i < EXTRA_PACK_COUNT; ++i )
    {
        if ( m_apExtraPackFM[i] )
        {
            ReleaseGraphicsObject(m_apExtraPackFM[i]);
            m_apExtraPackFM[i] = NULL;
        }
    }

    // BUG(CL-1046): the entity manager, terrain and font texture pointers are left dangling.
    if ( g_pEntityManager )
        g_pEntityManager->Clear();   // slot 8
    if ( g_pTerrainLightInfo )
        delete static_cast<CObj*>(g_pTerrainLightInfo);   // scalar deleting destructor (slot 2), flags 1
    if ( g_pEntityManager )
        delete g_pEntityManager;                           // the pointer is not cleared (as in the original)
    if ( m_pFontTexture )
        delete m_pFontTexture;                             // slot 0, flags 1; the pointer is not cleared

    ReleaseEngineDC();
    CGFXMainFrame::Shutdown();
    ClearGlobalVisualAssets(&g_globalIdHashMap);
    CCharacterDependentData_ClearTrainingCampMembers(&g_charDependentDataView);
    CGFontCharManager_ClearGlyphCache(&g_GFontCharManager);
    g_NGFontCharManager.m_cache.DrainAll();   // 0x468C40
    RenderCache_Shutdown(&g_renderCache);     // 0xBBDD00
    if ( g_pCamera )
        delete g_pCamera;                     // slot 16, flags 1
    g_pCamera = NULL;
    return 1;
}

// slot 10 (0x834FA0)
void CGame::SetNextProcess(SGWndRuntimeClass* pClass)
{
    m_bPumpMessages = 0;
    CGFXMainFrame::SetNextProcess(pClass);
}

// slot 11 (0x8432D0)
char CGame::UpdateProcess()
{
    FlushNetMessageQueue();
    PumpClientMessages();
    if ( m_pConsole->IsVisible() )
        m_pConsole->CGWndBase::UpdateChildrenAndOrder();
    CGFXMainFrame::UpdateProcess();

    if ( g_bDebugMode )
    {
        s_nStatElapsed += g_dwElapsedTime;
        if ( s_nStatElapsed >= 1000 )
        {
            s_nStatElapsed = 0;
            if ( s_dwStatMessages )
            {
                s_dwStatMessageTotal += s_dwStatMessages;
                ++s_dwStatSeconds;
                if ( s_dwStatMessagePeak < s_dwStatMessages )
                    s_dwStatMessagePeak = s_dwStatMessages;
                s_dwStatMessages = 0;
            }
        }
    }

    if ( g_pMsgHooker )
        g_pMsgHooker->Slot7();

    if ( m_bServerTimeValid == 1 )
    {
        m_timer.Update();
        ConsumeTimeCorrection();
        m_dwServerTime = m_dwServerWeekTime + m_nCorrection + m_timer.m_dwTotalTime;
        // The factor is the double of the float 0.001 (dbl_DD3020).
        m_fServerTime = (float)((double)m_dwServerTime * (double)0.001f);
    }
    return 1;
}

// slot 15 (0x842B60)
char CGame::OnGraphicsMessage(SGFXMessage* pMsg)
{
    switch ( pMsg->nMsg )
    {
    case 0x800:   // device created
    {
        g_renderContextView.apFileManager[0] = m_pDataFM;
        g_renderContextView.apFileManager[1] = m_pParticlesFM;
        g_renderContextView.apFileManager[2] = m_pDataExtFM ? m_pDataExtFM : m_pDataFM;
        g_renderContextView.dwBatchLimit = 4096;
        m_textureLoading.SetDevice(g_pd3dDevice);
        if ( !g_pd3dDevice && !BSAssertDialog(3814, kGameSourceFile, "CObjChild::m_pGfxDevice") )
            __debugbreak();
        int nVertexProcessing = g_pCamera->m_d3dSettings.GetVertexProcessingType() ? -1 : 1;
        RenderContext_BindDevice(&g_renderContextView, g_pCamera->m_pD3D, g_pd3dDevice, nVertexProcessing);
        g_worldView.vfptr->OnDeviceCreated(&g_worldView);

        // The texture path of the particle pack is built but not used.
        char szRoot[200];
        char szTexturePath[200];
        IFileManager* pParticlesFM = g_renderContextView.apFileManager[1];
        pParticlesFM->GetCurrentDirectory(200, szRoot);
        sprintf_s(szTexturePath, 200, "%sTextures\\", szRoot);

        SEffectManagerView* pEffectManager = NULL;
        InitializeEasyFx(&pEffectManager, m_pParticlesFM, 0);
        g_renderContextView.pEffectManager = pEffectManager;
        RestoreSamplerStates();
        CachedRenderStateSet(&g_pGfxDevice_1112428, D3DRS_DITHERENABLE, 1);
        CachedRenderStateSet(&g_pGfxDevice_1112428, D3DRS_ZENABLE, 1);
        CachedRenderStateSet(&g_pGfxDevice_1112428, D3DRS_DITHERENABLE, 1);
        CachedRenderStateSet(&g_pGfxDevice_1112428, D3DRS_ZENABLE, 1);
        break;
    }
    case 0x801:   // device lost: drop the device objects
    {
        SResourceManagerView* pResourceManager = g_renderContextView.pResourceManager;
        pResourceManager->vfptr->ReleaseDynamicVB(pResourceManager, g_pFontDynVB_EECD74);
        g_pFontDynVB_EECD74 = NULL;
        g_worldView.vfptr->OnDeviceInvalidated(&g_worldView);
        SModelRendererView* pRenderer = g_renderContextView.pRenderer;   // 0xBBDA90
        pRenderer->vfptr->InvalidateDeviceObjects(pRenderer);
        m_textureLoading.ClearQueuedTextures();
        break;
    }
    case 0x802:   // device reset (wParam x lParam): rebuild the device objects, publish the size
    {
        SResourceManagerView* pResourceManager = g_renderContextView.pResourceManager;
        g_pFontDynVB_EECD74 = pResourceManager->vfptr->CreateDynamicVB(pResourceManager, D3DFVF_XYZRHW | D3DFVF_TEX1,
                                                                       24, 1000);
        int nWidth = pMsg->wParam;
        int nHeight = pMsg->lParam;
        g_nBackBufferWidth = nWidth;
        g_nBackBufferHeight = nHeight;
        g_fBackBufferWidth = (float)nWidth;
        g_fBackBufferHeight = (float)nHeight;
        g_fScreenScaleX = g_fBackBufferWidth / g_fReferenceWidth;
        g_fScreenScaleY = g_fBackBufferHeight / g_fReferenceHeight;
        g_worldView.vfptr->OnDeviceRestored(&g_worldView);
        SModelRendererView* pRenderer = g_renderContextView.pRenderer;
        pRenderer->vfptr->RestoreDeviceObjects(pRenderer);
        RestoreSamplerStates();
        CachedRenderStateSet(&g_pGfxDevice_1112428, D3DRS_DITHERENABLE, 1);
        CachedRenderStateSet(&g_pGfxDevice_1112428, D3DRS_ZENABLE, 1);
        ResetSelectedVideoFlag();
        break;
    }
    case 0x803:   // device deleted
        g_worldView.vfptr->OnDeviceDeleted(&g_worldView);
        if ( g_renderContextView.pEffectManager )
            ShutdownEasyFx(g_renderContextView.pEffectManager);
        g_renderContextView.pEffectManager = NULL;
        m_mediaTextures.DrainParked();
        m_particleTextures.DrainParked();
        TraceCacheEntries(m_mediaTextures);
        TraceCacheEntries(m_particleTextures);
        break;
    case GFXMSG_RENDER_3D:
        PrepareSceneRendering();
        break;
    case GFXMSG_RENDER_2D:
        PrepareOverlayRenderState();
        break;
    case GFXMSG_POST_RENDER:
        RenderOverlay();
        break;
    default:
        break;
    }

    if ( m_pProcess )
    {
        // The process gets the graphics message through its input hook (slot 17); the 16-byte
        // message record has the layout of the MSG fields the hooks read (message, wParam, lParam).
        m_pProcess->DispatchInputTree(reinterpret_cast<MSG*>(pMsg));
        if ( pMsg->nMsg == 0x803 )
        {
            RenderContext_ReleaseDevice(&g_renderContextView);
            m_textureLoading.ClearQueuedTextures();
        }
    }
    return 1;
}

// slot 16 (0x835480)
int CGame::OnInputEvent(MSG* pMsg)
{
    if ( pMsg->message == CMD_ADVANCE_MUSIC )
    {
        pMsg->message = 0;
        m_pSoundBody->AdvanceMusic((int)pMsg->lParam);   // slot 25
    }
    return 1;
}

// slot 17 (0x840730)
char CGame::ReapplyDisplayOptions(int /*nParam*/)
{
    SelectSupportedDisplayMode();
    g_pCamera->ToggleFullscreen();   // slot 0
    ApplyVideoOptions(&m_displaySettings);
    return 1;
}

// 0x849110
char CGame::Startup()
{
    m_pSoundBody = new CGEffSoundBody;   // 0xA76AE0: operator new(0x170) + the constructor 0xA76540
    m_settings.timeCheck.Start(30);
    ParseExecutablePath();
    LoadGfxFileManagerDll();
    SetUnhandledExceptionFilter(TopLevelExceptionFilter);
    OpenPackFiles();

    g_worldView.vfptr->SetFileManagers(&g_worldView, m_pMapFM, m_pDataFM);
    g_worldView.vfptr->SetTextureCacheCallbacks(&g_worldView, AcquireCachedTextureByName, ReleaseCachedTextureByName);
    g_worldView.vfptr->SetControlBinder(&g_worldView, BindControl);
    CreateEngineDC();
    LoadStartupOptions();

    char szPath[512];
    for ( size_t i = 0; i < sizeof(kTextTables) / sizeof(kTextTables[0]); ++i )
    {
        sprintf_s(szPath, sizeof(szPath), kTextTables[i].pszFormat, m_settings.strMediaPath.c_str());
        TextTable_LoadTextStrings(&g_nameTextTable, szPath, m_settings.dwLanguage, m_pMediaFM, -1,
                                  kTextTables[i].bFlag);
    }

    for ( size_t i = 0; i < sizeof(kFontFaces) / sizeof(kFontFaces[0]); ++i )
    {
        LString strFaceName = WideToLString(*TextTable_GetText(&g_nameTextTable, L"UIC_STT_FONTNAME"));
        CreateFontFace(kFontFaces[i].nHeight, kFontFaces[i].nPointSize, strFaceName.c_str(), 0, 1, 0);
    }
    return 1;
}

// 0x840E90
void CGame::ApplyWindowMode()
{
    // (The original reads the window of the static object g_Game; this is that object.)
    HWND hWnd = GetHWnd();
    if ( m_settings.bForceWindowed || g_Game.m_gameOptions.bWindowed )   // 0x4F9D00
    {
        const SDisplayConfig& config = m_displaySettings.GetSelectedConfig();
        int nWidth = config.nScreenWidth;
        int nHeight = config.nScreenHeight;
        RECT rcDesktop;
        GetClientRect(GetDesktopWindow(), &rcDesktop);   // read but not used
        SetWindowLongA(hWnd, GWL_STYLE, GetWindowLongA(hWnd, GWL_STYLE) | WS_CAPTION | WS_SYSMENU);
        RECT rcWindow = { 0, 0, nWidth, nHeight };
        AdjustWindowRect(&rcWindow, GetWindowLongA(hWnd, GWL_STYLE), FALSE);
        int cx = rcWindow.right - rcWindow.left;
        int cy = rcWindow.bottom - rcWindow.top;
        MoveWindow(hWnd, (GetSystemMetrics(SM_CXSCREEN) - cx) / 2, (GetSystemMetrics(SM_CYSCREEN) - cy) / 2, cx, cy,
                   TRUE);
        if ( g_pCamera )
            g_pCamera->SetResolution(nWidth, nHeight);   // slot 20
    }
    else
    {
        CGame::ReapplyDisplayOptions(1);
        SetWindowLongA(hWnd, GWL_STYLE, GetWindowLongA(hWnd, GWL_STYLE) & ~(WS_CAPTION | WS_SYSMENU));
    }
}

// 0x842AF0
char CGame::ClearMessageNames()
{
    m_mapMessageNames.clear();
    return 1;
}

// 0x834FB0
void CGame::ResetSelectedVideoFlag()
{
    if ( !g_pCamera || g_d3dCaps.MaxSimultaneousTextures > 2 )
        return;
    SDisplayConfig& config = m_displaySettings.GetSelectedConfig();
    config.current.abLevel[6] = 0;
    RenderContext_SetDetailOption(&g_renderContextView, config.current.abLevel[6]);   // 0xBBDAB0
}

// 0x834EF0: the pending offset shrinks by 0.8 of the last game-clock step per frame; m_nCorrection
// is the signed offset that is still applied (0 once the step overtakes it).
void CGame::ConsumeTimeCorrection()
{
    int nPending = (int)m_dwCorrectionPending;
    m_nCorrection = 0;
    if ( !nPending )
        return;
    // The factor is the double of the float 0.8 (dbl_D99A88).
    int nStep = (int)((double)m_timer.m_dwStep * (double)0.8f);
    m_dwCorrectionStep = nStep;
    if ( nPending >= nStep )
    {
        int nRemaining = nPending - nStep;
        m_dwCorrectionPending = nRemaining;
        m_nCorrection = m_bCorrectionBackward == 1 ? -nRemaining : nRemaining;
    }
    else
    {
        m_dwCorrectionStep = nPending;
        m_dwCorrectionPending = 0;
    }
}

// 0x8353E0. (The original reads the media pack of the static object, 0x00EED344.)
bool CGame::LoadMediaTexture(const LString& strName, IDirect3DTexture9** ppTexture)
{
    *ppTexture = CreateTextureFromFile(g_pd3dDevice, m_pMediaFM, strName, FALSE);
    return *ppTexture != NULL;
}

// 0x835430. (The original reads the particle pack of the static object, 0x00EED358.)
bool CGame::LoadParticleTexture(const LString& strName, IDirect3DTexture9** ppTexture)
{
    *ppTexture = CreateTextureFromFile(g_pd3dDevice, m_pParticlesFM, strName, FALSE);
    return *ppTexture != NULL;
}

// 0x835410
void CGame::ReleaseMediaTexture(IDirect3DTexture9* pTexture)
{
    if ( pTexture )
        pTexture->Release();
}

// 0x835460
void CGame::ReleaseParticleTexture(IDirect3DTexture9* pTexture)
{
    if ( pTexture )
        pTexture->Release();
}
