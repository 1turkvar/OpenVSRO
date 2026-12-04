#include "CGame.h"
#include "client.h"                             // TopLevelExceptionFilter, g_bDebugMode
#include "BSLib/BSDebug.h"                      // BSAssertDialog (0x49E490)
#include "BSLib/Util/StringCheck.h"             // CStringCheck (m_pStringCheck), CStringLineReader, STRING_SEPARATORS
#include "GFXFileManager/FileManager.h"         // IFileManager
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime, g_dwFrameTime
#include "SGWndRuntimeClass.h"
#include "CD3DApplication.h"                    // g_nBackBuffer* / g_fBackBuffer* / g_fScreenScale*, g_d3dCaps
#include "CGFXVideo3d.h"                        // g_pCamera, g_pd3dDevice
#include "D3DAdapterInfo.h"                     // the adapters' display modes / driver name
#include "CControler.h"                         // g_pControler (the mouse position)
#include "CICPlayer.h"                          // g_pLocalPlayer, CICUser::s_nRenderCount
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "SSentOpcode.h"
#include "IFDrawHelpers.h"                      // IFDraw::Device, g_nDrawCalls / g_nTrianglesDrawn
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
#include "StringConvert.h"                      // WideToLString, MultiToLWString
#include <d3dx9math.h>                          // D3DXVec3Normalize
#include <imm.h>                                // ImmAssociateContext
#include <stdio.h>                              // sprintf_s, swprintf_s
#include <stdlib.h>                             // atol, abs, exit, free
#include <string.h>                             // strlen, strcat_s, memset, memcpy
#include <time.h>                               // _mktime32
#include <new>                                  // placement new
#include <intrin.h>                             // __debugbreak
#include <strsafe.h>                            // StringCchPrintfA (last: it deprecates the unsafe CRT names)

// --- the request / acknowledge opcode table (0x00EC2474) and its three maps -------------------------
// Every request opcode the client may send only once until the server acknowledges it: the request
// opcode maps to its key, the key to its pending flag, and the acknowledge opcode back to the key.
// The constructor fills the maps; BeginNetRequest (0x841780) and EndNetRequest (0x841840) read and
// update them.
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

// The outgoing network messages (SendNetMessage / SendNetMessageNow / FlushNetMessageQueue).
BYTE                              g_bQueueNetMessages = 0;     // 0x00EECD50
static LList<CMsgStreamBuffer*>::Type s_listQueuedNetMessages; // 0x00EECE64 copies waiting for the flush
static LList<SSentOpcode>::Type   s_listSentOpcodes;           // 0x00EECD78 the last 500 sent opcodes
static int                        s_bShowSentOpcodes = 0;      // 0x00EECD68 print each sent opcode (no writer)
static DWORD                      s_dwSentOpcodeLine = 0;      // 0x00EECD6C line number of that print (0..999)

// The per-second message statistics of the debug mode (g_bDebugMode; SendNetMessageNow 0x841590 counts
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

// Pack files and text tables.
extern char (__thiscall* TextTable_LoadDefineStrings)(void* pTable, const char* pszPath, IFileManager* pFM); // 0x8CA8F0

// The network interface's outgoing message (BSNet CMsg; its header cannot be included after
// windows.h, so the one member used here is a typed extern).
class CMsg;
extern void (__thiscall* CMsg_WriteBytes)(CMsg* pMsg, const void* pSrc, WORD wLength);              // 0x4ACE70
// 0x2113: the anti-cheat module's answer to the server's challenge (index lib; third-party code).
extern int sub_B78FD0(const BYTE* pChallenge, BYTE* pResponse, int nParam);                          // 0xB78FD0

// The game interface (CGInterface) and the world / player objects.
struct SGInterfaceView;
extern SGInterfaceView* g_pCGInterface;                                                              // 0x0110F80C
extern void (__thiscall* CGInterface_ShowSystemMessageByType)(SGInterfaceView* pInterface, int nType,
                                                              const wchar_t* pszText);              // 0x7781B0
extern DWORD g_dwAutoMobItemRefObjId;          // 0x00EEEB7C the ITEM_ETC_AUTOMOB reference object id

// Display modes (Game.cpp, unported): make *pMode the fullscreen mode of the video object (its
// resolution) and tell the game interface.
extern void SetViewportAndNotifyGlobalWindows(const D3DDISPLAYMODE* pMode);                         // 0x8354C0

// The debug overlay (RenderOverlay).
extern char g_szRenderStats[256];              // 0x01101820 "USER:..,PRIM:..,POLYS:.." of the last overlay
extern int  g_nDebugRefCount;                  // 0x00EC5DC8 the "[Ref:%d]" value (no writer found)
extern BOOL FormatUnsignedNumber(DWORD dwValue, char* pszOut, int nRadix, size_t nSize, char nPadMode,
                                 char bGrouping);                                                  // 0xBAA2A0
extern void DrawScreenLine(int x1, int y1, int x2, int y2, DWORD dwColor, float fZ);               // 0x841F30

// The render-state caches of the device wrapper at 0x01112428 (shared with the interface draws).
extern DWORD g_tssColorOp_1112854;             // 0x01112854 stage 0 D3DTSS_COLOROP
extern DWORD g_tssColorArg1_1112858;           // 0x01112858 stage 0 D3DTSS_COLORARG1
extern DWORD g_tssColorArg2_111285C;           // 0x0111285C stage 0 D3DTSS_COLORARG2
extern DWORD g_tssStage1ColorOp_11128D4;       // 0x011128D4 stage 1 D3DTSS_COLOROP
extern DWORD g_sampAddressU_1112C54;           // 0x01112C54 sampler 0 D3DSAMP_ADDRESSU
extern DWORD g_sampAddressV_1112C58;           // 0x01112C58 sampler 0 D3DSAMP_ADDRESSV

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
    // (0x7776C0), m_displaySettings (0x5F7620), m_textureLoading (0xB8BBC0), m_mapRegionNames,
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
    m_audioOptions.anVolume[SAudioOptions::CHANNEL_MUSIC] = 30;
    m_audioOptions.anVolume[SAudioOptions::CHANNEL_SECOND] = 50;
    m_audioOptions.anVolume[SAudioOptions::CHANNEL_THIRD] = 50;
    m_audioOptions.abMute[SAudioOptions::CHANNEL_MUSIC] = 0;
    m_audioOptions.abMute[SAudioOptions::CHANNEL_SECOND] = 0;
    m_audioOptions.abMute[SAudioOptions::CHANNEL_THIRD] = 0;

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

    for ( int i = 0; i < LOADER_PACK_COUNT; ++i )
        m_apLoaderPackFM[i] = NULL;
    m_settings.dw158 = 1;
    m_settings.dw15C = 62;
    m_settings.dwValue118 = 0;
    m_pAudioDevice = NULL;
    m_bShowDebugInfo = 0;
    for ( int i = 0; i < EVENT_REF_COUNT; ++i )
        m_adwEventRefObjId[i] = 0;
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
    if ( m_audioOptions.abMute[SAudioOptions::CHANNEL_MUSIC] )
        g_pSoundManager->vfptr->SetMusicVolume(g_pSoundManager, -10000);
    else
        g_pSoundManager->vfptr->SetMusicVolume(g_pSoundManager,
                                               ConvertVolumeToAttenuation(m_audioOptions.anVolume[SAudioOptions::CHANNEL_MUSIC]));

    // The video object.
    g_pCamera = new CGFXVideo3d;
    g_pCamera->m_d3dEnumeration.m_dwMinDepthBits = 24;
    g_pCamera->m_bManageDisplayMode = 1;
    g_pCamera->InitializeDisplay(GetHWnd(), static_cast<CMsgHandler*>(this), 0);   // slot 17
    ReadGraphicDriverDate();

    // Warn about a graphics driver older than 2004.
    if ( m_settings.bCheckGraphicDriver )
    {
        WORD wYear = m_settings.stGraphicDriverDate.wYear;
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
    ClearRegionNames();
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
    for ( int i = 0; i < LOADER_PACK_COUNT; ++i )
    {
        if ( m_apLoaderPackFM[i] )
        {
            ReleaseGraphicsObject(m_apLoaderPackFM[i]);
            m_apLoaderPackFM[i] = NULL;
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
char CGame::ClearRegionNames()
{
    m_mapRegionNames.clear();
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

// =====================================================================================================
// CGame part B1: pack files, network pump and send queue, display / audio options, server clock,
// region names, rendering hooks
// =====================================================================================================

namespace
{
    // The cached SetTextureStageState / SetSamplerState of the device wrapper (inlined in the original).
    void SetStageStateCached(DWORD& dwCache, DWORD dwStage, D3DTEXTURESTAGESTATETYPE type, DWORD dwValue)
    {
        if ( dwCache != dwValue )
        {
            dwCache = dwValue;
            IFDraw::Device()->SetTextureStageState(dwStage, type, dwValue);
        }
    }

    void SetSamplerStateCached(DWORD& dwCache, DWORD dwSampler, D3DSAMPLERSTATETYPE type, DWORD dwValue)
    {
        if ( dwCache != dwValue )
        {
            dwCache = dwValue;
            IFDraw::Device()->SetSamplerState(dwSampler, type, dwValue);
        }
    }

    // OpenPackFiles: a pack file that does not open ends the client.
    void ExitOnPackFileError()
    {
        MessageBoxA(NULL, "Pack File Open Faile ...", "Error", MB_OK);
        exit(1);
    }

    const char kPackKey[] = "169841";

    // RenderOverlay: the frame of the hover window cycles its colour by 10 per channel and frame.
    BYTE s_byHoverRed   = 0x00;   // 0x00EED804
    BYTE s_byHoverGreen = 0x80;   // 0x00EC25D8
    BYTE s_byHoverBlue  = 0xFF;   // 0x00EC25D7
}

// 0x83A7A0
void CGame::OpenPackFiles()
{
    const LString strProgramDir(m_szProgramDir, strlen(m_szProgramDir));
    const LString strKey(kPackKey);
    m_pMediaFM     = CreatePackFileManager(strProgramDir + "Media.pk2", strKey, 1);
    m_pMapFM       = CreatePackFileManager(strProgramDir + "Map.pk2", strKey, 1);
    m_pDataFM      = CreatePackFileManager(strProgramDir + "Data.pk2", strKey, 1);
    m_pMusicFM     = CreatePackFileManager(strProgramDir + "Music.pk2", strKey, 1);
    m_pParticlesFM = CreatePackFileManager(strProgramDir + "Particles.pk2", strKey, 1);
    m_pDataExtFM   = NULL;
    if ( !m_pMediaFM->IsOpen() || !m_pMapFM->IsOpen() || !m_pDataFM->IsOpen() || !m_pMusicFM->IsOpen()
      || !m_pParticlesFM->IsOpen() )
        ExitOnPackFileError();

    TextTable_LoadDefineStrings(&g_nameTextTable, "resinfo\\stringtext.txt", m_pMediaFM);
    m_pMapFM->SetConfig(1, 500);
    m_pDataFM->SetConfig(1, 500);
    m_pMapFM->SetConfig(2, 1);
    m_pDataFM->SetConfig(2, 1);
    m_pParticlesFM->SetConfig(2, 1);
    m_pMediaFM->SetConfig(2, 1);
    m_pMusicFM->SetConfig(2, 1);

    m_pMediaFM->SetRootDirectory((strProgramDir + "Media\\").c_str());
    m_pMapFM->SetRootDirectory((strProgramDir + "Map\\").c_str());
    m_pDataFM->SetRootDirectory((strProgramDir + "Data\\").c_str());
    m_pMusicFM->SetRootDirectory((strProgramDir + "Music\\").c_str());
    m_pParticlesFM->SetRootDirectory((strProgramDir + "Particles\\").c_str());
    if ( m_pDataExtFM )   // never: cleared above
        m_pDataExtFM->SetRootDirectory((strProgramDir + "Data\\").c_str());

    m_pMapFM->LockDirectory(2);
    m_pDataFM->LockDirectory(2);
    m_pParticlesFM->LockDirectory(2);
    m_pMediaFM->LockDirectory(2);
    m_pMusicFM->LockDirectory(2);

    // The background texture loader reads through its own pack objects (by loader slot; slot 3 has
    // no pack).
    const LString astrLoaderPack[LOADER_PACK_COUNT] =
    {
        LString("Data"), LString("Map"), LString("Media"), LString(""), LString("Particles")
    };
    for ( int i = 0; i < LOADER_PACK_COUNT; ++i )
    {
        if ( astrLoaderPack[i].empty() )
            continue;
        IFileManager* pFileManager = CreatePackFileManager(strProgramDir + astrLoaderPack[i] + ".pk2", strKey, 1);
        if ( !pFileManager->IsOpen() )
            ExitOnPackFileError();
        pFileManager->SetConfig(1, 500);
        pFileManager->SetConfig(2, 1);
        pFileManager->SetRootDirectory((strProgramDir + astrLoaderPack[i] + "\\").c_str());
        pFileManager->LockDirectory(2);
        m_textureLoading.SetFileManagerByIndex(i, pFileManager);
        m_apLoaderPackFM[i] = pFileManager;
    }
}

// 0x842FF0
char CGame::PumpClientMessages()
{
    m_clientMsg.PollNetworkStreams();
    while ( m_bPumpMessages )
    {
        CMsgStreamBuffer* pMsg = m_clientMsg.PopFrontStream();
        if ( !pMsg )
            break;

        WORD wMsgId = pMsg->m_wMsgID;
        EndNetRequest(wMsgId);
        switch ( wMsgId )
        {
        case 0x0FFB:   // the connection is going down: check it again in 5 s (OnTimer) and stop here
            AddTimer(TIMER_CONNECTION, 5000);
            pMsg->m_nRead = pMsg->m_nWritten;
            ReleaseMessageStream(pMsg);
            return 1;

        case 0x2113:   // the anti-cheat challenge: answer it with the module's response
        {
            BYTE byKind = 0;
            BYTE abBlock[1 + 0x400];   // [0] the block kind, then 1024 bytes
            BYTE abResponse[0x80];
            memset(abBlock, 0, sizeof(abBlock));
            memset(abResponse, 0, sizeof(abResponse));
            pMsg->ReadBytes(&byKind, 1);
            if ( byKind != 1 )
                break;
            pMsg->ReadBytes(&abBlock[0], 1);
            pMsg->ReadBytes(&abBlock[1], 0x400);
            if ( abBlock[0] != 1 )
                break;
            sub_B78FD0(&abBlock[1], abResponse, 19);
            abBlock[0] = 2;
            memset(&abBlock[1], 0, 0x400);
            memcpy(&abBlock[1], abResponse, sizeof(abResponse));
            if ( BeginNetRequest(0x2113, FALSE) )
            {
                CMsgStreamBuffer reply(0x2113);
                reply.BeginWrite();
                byKind = 2;
                reply.WriteBytes(&byKind, 1);
                reply.WriteBytes(&abBlock[0], 1);
                reply.WriteBytes(&abBlock[1], 0x400);
                reply.BeginRead();
                SendNetMessage(&reply);
            }
            break;
        }

        case 0x2110:   // ignored
            pMsg->m_nRead = pMsg->m_nWritten;
            break;

        default:
            m_pProcess->DispatchToHandlers(pMsg);
            break;
        }

        if ( pMsg->m_nRead != pMsg->m_nWritten )
        {
            // A handler did not read the whole message ("(not fully read)" in the original's text).
            pMsg->DumpContents();
            const SGWndRuntimeClass* pClass =
                static_cast<const SGWndRuntimeClass*>(g_pMainFrame->m_pProcess->GetClassMetadataAddress());
            if ( !BSAssertDialog(186, "d:\\vss-od\\silkroad\\client\\client\\MsgStreamBuffer.h",
                                 "(%s) MSGID:0x%X,R(%d),W(%d),(\xb4\xfa\xbb\xaf\xc0\xbd)", pClass->pszName,
                                 pMsg->m_wMsgID, pMsg->m_nRead, pMsg->m_nWritten) )
                __debugbreak();
            pMsg->m_nRead = pMsg->m_nWritten;
        }
        ReleaseMessageStream(pMsg);
    }
    return 1;
}

// 0x840760
void CGame::PrepareSceneRendering()
{
    g_nTrianglesDrawn = 0;
    g_nDrawCalls = 0;
    m_Camera.UpdateMatrices(TRUE);
    g_pCamera->ApplyCameraTransforms(&m_Camera);   // slot 23

    D3DXVECTOR3 vDirection = m_Camera.vLookAt - m_Camera.vEye;
    D3DXVec3Normalize(&vDirection, &vDirection);   // 0x410CD0
    g_renderContextView.vViewDirection = vDirection;

    CachedRenderStateSet(&g_pGfxDevice_1112428, D3DRS_DITHERENABLE, TRUE);
    CachedRenderStateSet(&g_pGfxDevice_1112428, D3DRS_ZENABLE, TRUE);
    SetStageStateCached(g_tssColorOp_1112854, 0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    SetStageStateCached(g_tssColorArg1_1112858, 0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    SetStageStateCached(g_tssColorArg2_111285C, 0, D3DTSS_COLORARG2, D3DTA_CURRENT);
    SetSamplerStateCached(g_sampAddressU_1112C54, 0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
    SetSamplerStateCached(g_sampAddressV_1112C58, 0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
}

// 0x8423D0
void CGame::RenderOverlay()
{
    // The debug console is not in the process tree: draw it here (slot 16).
    if ( m_pConsole->IsVisible() )
        m_pConsole->DispatchEnabledPhasesAlias();

    // The dragged window follows the cursor (centred on it).
    if ( CGWnd* pDragWindow = CGWnd::s_pDragWindow )
    {
        SIZE size;
        pDragWindow->GetSize(&size);
        pDragWindow->RedrawAtReferenceOffset(g_pControler->m_nMouseX - size.cx / 2,
                                             g_pControler->m_nMouseY - size.cy / 2);
    }

    D3DMATERIAL9 material;
    memset(&material, 0, sizeof(material));
    material.Emissive.r = 1.0f;
    material.Emissive.g = 1.0f;
    material.Emissive.b = 1.0f;
    IFDraw::Device()->SetMaterial(&material);
    CachedRenderStateSet(&g_pGfxDevice_1112428, D3DRS_LIGHTING, FALSE);
    CachedRenderStateSet(&g_pGfxDevice_1112428, D3DRS_ZENABLE, FALSE);
    CachedRenderStateSet(&g_pGfxDevice_1112428, D3DRS_ALPHABLENDENABLE, TRUE);
    CachedRenderStateSet(&g_pGfxDevice_1112428, D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    CachedRenderStateSet(&g_pGfxDevice_1112428, D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    SetStageStateCached(g_tssColorOp_1112854, 0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
    SetStageStateCached(g_tssColorArg1_1112858, 0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    SetStageStateCached(g_tssColorArg2_111285C, 0, D3DTSS_COLORARG2, D3DTA_TEXTURE);
    SetStageStateCached(g_tssStage1ColorOp_11128D4, 1, D3DTSS_COLOROP, D3DTOP_DISABLE);

    if ( m_bShowDebugInfo )
    {
        // [S:] a statistic that is always 0 in this client (0x8353D0), [V:] the free texture memory.
        char szStatistic[256];
        char szTextureMemory[256];
        FormatUnsignedNumber(0, szStatistic, 10, 20, 0, 1);
        FormatUnsignedNumber(g_pd3dDevice->GetAvailableTextureMem(), szTextureMemory, 10, 20, 0, 1);

        int nEntities = g_pEntityManager ? (int)g_pEntityManager->m_mapActive.size() : 0;
        sprintf_s(g_szRenderStats, sizeof(g_szRenderStats), "USER:%d(%d),PRIM:%d,POLYS:%d", CICUser::s_nRenderCount,
                  nEntities, g_nDrawCalls, g_nTrianglesDrawn);
        if ( g_worldView.vfptr->IsOptionEnabled(&g_worldView, 23) )   // the model LOD switch
            strcat_s(g_szRenderStats, sizeof(g_szRenderStats), "<LOD>");
        g_pd3dDevice->AddRef();
        g_pd3dDevice->Release();

        // The window under the cursor: a colour-cycling frame and "<class>,<control id>".
        char szHover[128];
        if ( CGWnd* pHoverWindow = CGWnd::GetHoverWindow() )
        {
            RECT rcWindow;   // {x, y, cx, cy}
            pHoverWindow->GetRect(&rcWindow);
            int x = rcWindow.left;
            int y = rcWindow.top;
            int cx = rcWindow.right - 1;
            int cy = rcWindow.bottom - 1;
            s_byHoverRed += 10;
            s_byHoverGreen += 10;
            s_byHoverBlue += 10;
            DWORD dwColor = D3DCOLOR_ARGB(0xFF, s_byHoverRed, s_byHoverGreen, s_byHoverBlue);
            DrawScreenLine(x, y, x + cx, y, dwColor, 1.0f);
            DrawScreenLine(x + cx, y, x + cx, y + cy, dwColor, 1.0f);
            DrawScreenLine(x + cx, y + cy, x, y + cy, dwColor, 1.0f);
            DrawScreenLine(x, y + cy, x, y, dwColor, 1.0f);
            const SGWndRuntimeClass* pClass =
                static_cast<const SGWndRuntimeClass*>(pHoverWindow->GetClassMetadataAddress());
            sprintf_s(szHover, sizeof(szHover), "%s,%d", pClass->pszName, pHoverWindow->GetControlId());
        }
        else
        {
            szHover[0] = 0;
        }

        // BUG(CL-1047): the format has one %d more than the arguments; the original prints whatever
        // follows them on the stack.
        const SGWndRuntimeClass* pProcessClass =
            static_cast<const SGWndRuntimeClass*>(m_pProcess->GetClassMetadataAddress());
        char szLine[256];
        sprintf_s(szLine, sizeof(szLine), "<%s> [%s] [%s], D:%d, WH:%d [S:%s][V:%s],[Ref:%d] %d",
                  pProcessClass->pszName, g_szRenderStats, szHover, m_RenderTimer.m_nFps,
                  (int)CGWnd::s_windowMap.size(), szStatistic, szTextureMemory, g_nDebugRefCount);
        LString strLine(szLine, strlen(szLine));
        m_pFontTexture->SetFontHandle(GetFontHandle(0));
        m_pFontTexture->SetTextAnsi(strLine);
        int y = 5;
        m_pFontTexture->DrawTextAt(200, y, 0xFF);

        if ( g_pLocalPlayer )
        {
            // [area][world]: "\xc0\xcf\xb9\xdd" (normal) for area 0x10001 else "\xc0\xce\xbd\xba" (instance);
            // "\xb4\xf8\xc1\xaf" (dungeon) for a dungeon region else "\xbf\xf9\xb5\xe5" (world) (CP949).
            const char* pszArea = g_pLocalPlayer->GetAreaId() == 0x10001 ? "\xc0\xcf\xb9\xdd" : "\xc0\xce\xbd\xba";
            const char* pszWorld = (g_pLocalPlayer->m_wRegionId & 0x8000) ? "\xb4\xf8\xc1\xaf" : "\xbf\xf9\xb5\xe5";
            const D3DXVECTOR3& vPos = g_pLocalPlayer->m_vLocalPos;
            StringCchPrintfA(szLine, sizeof(szLine), "Position : (%d, %d) - (%.3f, %.3f, %.3f)[%s%s]",
                             LOBYTE(g_pLocalPlayer->m_wRegionId), HIBYTE(g_pLocalPlayer->m_wRegionId),
                             vPos.x, vPos.y, vPos.z, pszArea, pszWorld);
            strLine.assign(szLine, strlen(szLine));
            y = 20;
            m_pFontTexture->SetTextAnsi(strLine);
            m_pFontTexture->DrawTextAt(200, y, 0xFF);
        }

        if ( m_settings.bLodDebug && m_settings.bLodDebugTarget )
        {
            y += 15;
            m_pFontTexture->SetTextAnsi(m_settings.strDebugText);
            m_pFontTexture->DrawTextAt(200, y, 0xFF);
        }
    }

    m_Camera.UpdateMatrices(TRUE);
    g_pCamera->ApplyCameraTransforms(&m_Camera);   // slot 23
}

// 0x83F4A0
void CGame::SelectSupportedDisplayMode()
{
    // The candidate modes of every adapter. (The original also walks each adapter's device list
    // without using it.)
    LList<D3DDISPLAYMODE>::Type listModes;
    CArrayList* pAdapterList = g_pCamera->m_d3dEnumeration.m_pAdapterInfoList;
    UINT nAdapterCount = pAdapterList->Count();
    for ( UINT nAdapter = 0; nAdapter < nAdapterCount; ++nAdapter )
    {
        D3DAdapterInfo* pAdapter = static_cast<D3DAdapterInfo*>(pAdapterList->GetPtr(nAdapter));
        for ( UINT nMode = 0; nMode < pAdapter->pDisplayModeList->Count(); ++nMode )
        {
            const D3DDISPLAYMODE& mode = *static_cast<D3DDISPLAYMODE*>(pAdapter->pDisplayModeList->GetPtr(nMode));
            bool bFormat = mode.Format == D3DFMT_X8R8G8B8 || mode.Format == D3DFMT_R8G8B8
                        || mode.Format == D3DFMT_A8R8G8B8;
            if ( bFormat && (!mode.RefreshRate || mode.RefreshRate >= 60) && mode.Width >= 800 && mode.Height >= 600 )
                listModes.push_back(mode);
        }
    }

    // The configuration's resolution when supported, else the nearest supported one.
    SDisplayConfig& config = m_displaySettings.GetSelectedConfig();
    D3DDISPLAYMODE bestMode;
    memset(&bestMode, 0, sizeof(bestMode));
    int nBestDistance = 0x7FFFFFFF;
    for ( LList<D3DDISPLAYMODE>::Type::iterator it = listModes.begin(); it != listModes.end(); ++it )
    {
        D3DDISPLAYMODE mode = *it;
        int nDistance = abs(config.nScreenHeight - (int)mode.Height) + abs(config.nScreenWidth - (int)mode.Width);
        if ( nDistance < nBestDistance )
        {
            bestMode = mode;
            nBestDistance = nDistance;
        }
        if ( (int)mode.Width == config.nScreenWidth && (int)mode.Height == config.nScreenHeight )
        {
            SetViewportAndNotifyGlobalWindows(&mode);
            return;
        }
    }
    if ( bestMode.Width && bestMode.Height )
    {
        config.nScreenWidth = bestMode.Width;
        config.nScreenHeight = bestMode.Height;
        SetViewportAndNotifyGlobalWindows(&bestMode);
    }
}

// 0x835000
void CGame::ApplyVideoOptions(const SDisplaySettings* pSettings)
{
    BYTE byNewUnknown0F = pSettings->GetSelectedConfig().current.byUnknown0F;
    SDisplayQuality& currentQuality = m_displaySettings.GetSelectedConfig().current;
    if ( currentQuality.byUnknown0F != byNewUnknown0F )
    {
        currentQuality.byUnknown0F = byNewUnknown0F;
        if ( g_pLocalPlayer )
            g_pLocalPlayer->RefreshAllUserObjects(1);
    }
    m_displaySettings = *pSettings;

    // The world options (slot 43) of the selected quality levels.
    const SDisplayConfig& config = m_displaySettings.GetSelectedConfig();
    const SDisplayQuality& quality = config.current;
    SWorldView* pWorld = &g_worldView;
    pWorld->vfptr->SetOption(pWorld, 10, quality.abLevel[9] > 1 ? 1 : 0);
    pWorld->vfptr->SetOption(pWorld, 11, quality.abLevel[7]);
    pWorld->vfptr->SetOption(pWorld, 12, quality.abLevel[6]);
    pWorld->vfptr->SetOption(pWorld, 5, quality.abLevel[9]);
    pWorld->vfptr->SetOption(pWorld, 0, config.byOption21);
    pWorld->vfptr->SetOption(pWorld, 6, quality.abLevel[4]);
    pWorld->vfptr->SetOption(pWorld, 7, quality.abLevel[5]);
    pWorld->vfptr->SetOption(pWorld, 8, quality.abLevel[2]);
    pWorld->vfptr->SetOption(pWorld, 9, quality.abLevel[3]);
    pWorld->vfptr->SetOption(pWorld, 2, quality.abLevel[1]);
    pWorld->vfptr->SetOption(pWorld, 1, quality.abLevel[11]);
    pWorld->vfptr->SetOption(pWorld, 13, quality.abLevel[10]);
    pWorld->vfptr->SetOption(pWorld, 14, quality.abLevel[12]);
    pWorld->vfptr->SetOption(pWorld, 15, quality.byEffectDetail);
    pWorld->vfptr->SetOption(pWorld, 16, quality.byLevel0E);
    ResetSelectedVideoFlag();
}

// 0x835280
void CGame::ApplyAudioOptions(const SAudioOptions* pOptions)
{
    m_audioOptions = *pOptions;
    if ( !g_pSoundManager )
        return;
    const SAudioOptions& options = m_audioOptions;
    g_pSoundManager->vfptr->SetMusicVolume(g_pSoundManager, options.abMute[SAudioOptions::CHANNEL_MUSIC]
        ? -10000 : ConvertVolumeToAttenuation(options.anVolume[SAudioOptions::CHANNEL_MUSIC]));
    g_pSoundManager->vfptr->SetSecondChannelVolume(g_pSoundManager, options.abMute[SAudioOptions::CHANNEL_SECOND]
        ? -10000 : ConvertVolumeToAttenuation(options.anVolume[SAudioOptions::CHANNEL_SECOND]));
    g_pSoundManager->vfptr->SetThirdChannelVolume(g_pSoundManager, options.abMute[SAudioOptions::CHANNEL_THIRD]
        ? -10000 : ConvertVolumeToAttenuation(options.anVolume[SAudioOptions::CHANNEL_THIRD]));
}

// 0x83B070
void CGame::InitializeEventRefObjIds()
{
    const LWString astrCodeName[EVENT_REF_COUNT] =
    {
        LWString(L"MOB_CH_MANGNYANG"), LWString(L"NPC_CH_EVENT_KISAENG1"), LWString(L"ITEM_ETC_AUTOMOB"),
        LWString(L"MOB_AUTOMOB")
    };
    for ( int i = 0; i < EVENT_REF_COUNT; ++i )
    {
        SRefObjectView* pRecord = g_GlobalDataManager.sub_9461A0(astrCodeName[i]);
        if ( pRecord )
            m_adwEventRefObjId[i] = pRecord->nID;
    }
    g_dwAutoMobItemRefObjId = m_adwEventRefObjId[EVENT_REF_AUTOMOB_ITEM];
}

// 0x844310
void CGame::LoadRegionCodes()
{
    // (The original reads the settings through the accessor of g_Game 0x4F9CA0; this is that object.)
    LString strPath(m_settings.str164, 0, LString::npos);
    strPath.append("textdata\\regioncode.txt", 23);
    HANDLE hFile = m_pMediaFM->Open(strPath.c_str(), GENERIC_READ, 0);
    if ( hFile == INVALID_HANDLE_VALUE && !BSAssertDialog(2918, kGameSourceFile, "hf != INVALID_HANDLE_VALUE") )
        __debugbreak();
    DWORD dwSize = m_pMediaFM->GetFileSize(hFile, NULL);
    char* pszText = static_cast<char*>(operator new(dwSize + 1));
    pszText[dwSize] = 0;
    DWORD dwRead;
    m_pMediaFM->Read(hFile, pszText, dwSize, &dwRead);
    m_pMediaFM->Close(hFile);

    CStringLineReader reader(TRUE, TRUE);
    reader.Attach(pszText, dwSize);
    STRING_SEPARATORS separators;
    separators.Add('=', 1);
    separators.Add('\t', 0);
    LString strToken;
    LString strName;
    while ( CStringProcess* pLine = reader.NextNonEmptyLine() )
    {
        pLine->ReadToken(&strToken, &separators, true, false);
        if ( !atol(strToken.c_str()) )
            continue;
        pLine->ReadToken(&strToken, &separators, true, false);
        if ( strToken.empty() )
            continue;
        WORD wCode = (WORD)atol(strToken.c_str());
        pLine->ReadToken(&strToken, &separators, true, false);
        strName.assign(strToken, 0, LString::npos);
        if ( strName == "xxx" )
            continue;
        m_mapRegionNames.insert(LHashMap<WORD, LWString>::Type::value_type(wCode, MultiToLWString(strName)));
    }
    free(pszText);   // operator new is malloc in this CRT
}

// 0x842A00
const LWString& CGame::GetRegionName(WORD wCode)
{
    LHashMap<WORD, LWString>::Type::const_iterator it = m_mapRegionNames.find(wCode);
    if ( it == m_mapRegionNames.end() )
    {
        static const LWString s_strNoName;   // 0x00EED808 (built on first use, destroyed at exit)
        return s_strNoName;
    }
    return it->second;
}

// 0x834BF0
void CGame::SetServerTimeBase(const struct tm* pTime)
{
    memset(&m_tmServerBase, 0, sizeof(m_tmServerBase));
    m_tmServerBase.tm_wday = pTime->tm_wday;
    m_tmServerBase.tm_year = pTime->tm_year;
    m_tmServerBase.tm_mon = pTime->tm_mon;
    m_tmServerBase.tm_mday = pTime->tm_mday;
    m_tmServerBase.tm_hour = pTime->tm_hour;
    m_tmServerBase.tm_min = pTime->tm_min;
    m_tmServerBase.tm_sec = pTime->tm_sec;
}

// 0x834C70
__time32_t CGame::GetCurrentServerTime(struct tm* pOut)
{
    DWORD dwSeconds = m_timer.m_dwTotalTime / 1000;
    struct tm tmNow;
    memset(&tmNow, 0, sizeof(tmNow));
    tmNow.tm_year = m_tmServerBase.tm_year;
    tmNow.tm_mon = m_tmServerBase.tm_mon;
    tmNow.tm_mday = m_tmServerBase.tm_mday + dwSeconds / 86400;
    tmNow.tm_hour = m_tmServerBase.tm_hour + dwSeconds % 86400 / 3600;
    tmNow.tm_min = m_tmServerBase.tm_min + dwSeconds % 86400 % 3600 / 60;
    tmNow.tm_sec = m_tmServerBase.tm_sec + dwSeconds % 86400 % 3600 % 60;
    __time32_t tNow = _mktime32(&tmNow);
    *pOut = tmNow;
    return tNow;
}

// 0x834D40
__time32_t CGame::GetCurrentServerTimeT()
{
    struct tm tmNow;
    memset(&tmNow, 0, sizeof(tmNow));
    GetCurrentServerTime(&tmNow);
    return _mktime32(&tmNow);
}

// 0x834DF0
void CGame::ResetServerTimeBase()
{
    int nMinuteOfWeek = m_tmServerBase.tm_min + 60 * (m_tmServerBase.tm_hour + 24 * m_tmServerBase.tm_wday);
    DWORD dwWeekTime = 1000 * (m_tmServerBase.tm_sec + 60 * nMinuteOfWeek);
    m_dwServerWeekTime = dwWeekTime;
    m_dwServerTime = dwWeekTime;
    m_tServerBase = _mktime32(&m_tmServerBase);
    m_timer.Reset();
}

// 0x834E60
void CGame::UpdateServerTimeDrift()
{
    __time32_t tBase = _mktime32(&m_tmServerBase);
    if ( tBase < m_tServerBase )
        ResetServerTimeBase();
    int nElapsedSeconds = tBase - m_tServerBase;
    m_tServerBase = tBase;
    DWORD dwWeekTime = m_dwServerWeekTime + 1000 * nElapsedSeconds;
    int nDrift = (int)(dwWeekTime - m_dwServerTime);
    m_bCorrectionBackward = nDrift > 0;
    int nPending = abs(nDrift);
    m_dwCorrectionPending = nPending;
    if ( nPending > 2000 )
    {
        m_dwCorrectionPending = 0;
        m_nCorrection = 0;
    }
    m_dwServerWeekTime = dwWeekTime;
    m_timer.Reset();
}

// --- free functions of Game.cpp ----------------------------------------------------------------------

// 0x83B1E0
void ReadGraphicDriverDate()
{
    if ( !g_pCamera )
        return;
    char szPath[512];
    GetSystemDirectoryA(szPath, MAX_PATH);
    strcat_s(szPath, sizeof(szPath), "\\");
    strcat_s(szPath, sizeof(szPath), g_pCamera->m_d3dSettings.pFullscreen_AdapterInfo->AdapterIdentifier.Driver);
    HANDLE hFile = CreateFileA(szPath, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING,
                               FILE_ATTRIBUTE_NORMAL, NULL);
    if ( hFile == INVALID_HANDLE_VALUE )
        return;
    FILETIME ftCreation;
    FILETIME ftLastAccess;
    FILETIME ftLastWrite;
    FILETIME ftLocal;
    GetFileTime(hFile, &ftCreation, &ftLastAccess, &ftLastWrite);
    CloseHandle(hFile);
    FileTimeToLocalFileTime(&ftLastWrite, &ftLocal);
    SYSTEMTIME stDate;
    FileTimeToSystemTime(&ftLocal, &stDate);
    char szDate[256];
    sprintf_s(szDate, sizeof(szDate), "%4d-%2d-%2d %02d:%02d", stDate.wYear, stDate.wMonth, stDate.wDay,
              stDate.wHour, stDate.wMinute);
    g_Game.m_settings.stGraphicDriverDate = stDate;
    g_Game.m_settings.strGraphicDriverDate.assign(szDate, strlen(szDate));
}

// 0x83B360
INT_PTR CALLBACK DriverDateDialogProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM /*lParam*/)
{
    if ( uMsg == WM_INITDIALOG )
    {
        RECT rcDesktop;
        GetClientRect(GetDesktopWindow(), &rcDesktop);   // read but not used
        RECT rcDialog;
        GetClientRect(hDlg, &rcDialog);
        AdjustWindowRect(&rcDialog, GetWindowLongA(hDlg, GWL_STYLE), FALSE);
        int cx = rcDialog.right - rcDialog.left;
        int cy = rcDialog.bottom - rcDialog.top;
        MoveWindow(hDlg, (GetSystemMetrics(SM_CXSCREEN) - cx) / 2, (GetSystemMetrics(SM_CYSCREEN) - cy) / 2, cx, cy,
                   TRUE);

        // The message: its first "\n" (backslash, n) becomes a line break. Without one the result is
        // the text, a line break and the text from its second character (npos + 2 wraps to 1).
        LWString strText(TextTable_GetText(&g_nameTextTable, L"UILM_MSG_DRIVER_UPDATE")->c_str());
        size_t nBreak = strText.find(L"\\n", 0, 2);
        LWString strMessage(strText, 0, nBreak);
        strMessage.append(L"\n", 1);
        strMessage.append(LWString(strText, nBreak + 2, strText.size()), 0, LWString::npos);
        SetWindowTextW(GetDlgItem(hDlg, 1002), strMessage.c_str());

        strText.assign(TextTable_GetText(&g_nameTextTable, L"UILM_MSG_DRIVER_UPDATE_2")->c_str());
        SetWindowTextW(GetDlgItem(hDlg, 1000), strText.c_str());
        return TRUE;
    }
    if ( uMsg != WM_COMMAND )
        return FALSE;

    WORD wCommand = LOWORD(wParam);
    if ( wCommand == IDOK )
    {
        // Setting\Exception.dat: version 0x10000, then the check flag.
        char szPath[512];
        sprintf_s(szPath, sizeof(szPath), "%s\\Setting\\Exception.dat", g_Game.m_szProgramDir);
        HANDLE hFile = CreateFileA(szPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if ( hFile != INVALID_HANDLE_VALUE )
        {
            DWORD dwVersion = 0x10000;
            DWORD dwWritten;
            g_Game.m_settings.bCheckGraphicDriver = IsDlgButtonChecked(hDlg, 1000) == BST_UNCHECKED;
            WriteFile(hFile, &dwVersion, sizeof(dwVersion), &dwWritten, NULL);
            WriteFile(hFile, &g_Game.m_settings.bCheckGraphicDriver, 1, &dwWritten, NULL);
            CloseHandle(hFile);
        }
    }
    else if ( wCommand != IDCANCEL )
    {
        return FALSE;
    }
    EndDialog(hDlg, wCommand);
    return TRUE;
}

// 0x8418D0
void SendNetMessage(CMsgStreamBuffer* pMsg)
{
    BeginNetRequest(pMsg->m_wMsgID, TRUE);
    if ( !g_bQueueNetMessages )
    {
        FlushNetMessageQueue();
        SendNetMessageNow(pMsg);
        return;
    }

    // Queue a copy of the message's bytes.
    BYTE abData[0x1000];
    pMsg->ReadBytes(abData, pMsg->m_nWritten);
    CMsgStreamBuffer* pCopy = new CMsgStreamBuffer();
    pCopy->m_wMsgID = pMsg->m_wMsgID;
    pCopy->BeginWrite();
    pCopy->WriteBytes(abData, pMsg->m_nWritten);
    pCopy->BeginRead();
    s_listQueuedNetMessages.push_back(pCopy);
}

// 0x841590
void SendNetMessageNow(CMsgStreamBuffer* pMsg)
{
    SSentOpcode sent;
    sent.wOpcode = pMsg->m_wMsgID;
    sent.wTime = (WORD)(g_dwFrameTime / 100);
    s_listSentOpcodes.push_back(sent);
    if ( s_listSentOpcodes.size() > 500 )
        s_listSentOpcodes.pop_front();

    WORD wOpcode = pMsg->m_wMsgID;
    CMsg* pNetMsg = g_pClientNet->vfptr->NewMessage(g_pClientNet, wOpcode, wOpcode == 0x704C);
    if ( s_bShowSentOpcodes )
    {
        if ( g_pCGInterface )
        {
            wchar_t szLine[100];
            swprintf_s(szLine, 100, L"(%03d) Message : 0x%04x", s_dwSentOpcodeLine, pMsg->m_wMsgID);
            CGInterface_ShowSystemMessageByType(g_pCGInterface, 0, szLine);
        }
        if ( ++s_dwSentOpcodeLine > 999 )
            s_dwSentOpcodeLine = 0;
    }

    BYTE abData[0x1000];
    pMsg->ReadBytes(abData, pMsg->m_nWritten);
    CMsg_WriteBytes(pNetMsg, abData, (WORD)pMsg->m_nWritten);
    g_pClientNet->vfptr->SendMsg(g_pClientNet, pNetMsg);
    if ( g_bDebugMode )
        ++s_dwStatMessages;
}

// 0x841700
void FlushNetMessageQueue()
{
    if ( g_bQueueNetMessages )
        return;
    for ( LList<CMsgStreamBuffer*>::Type::iterator it = s_listQueuedNetMessages.begin();
          it != s_listQueuedNetMessages.end(); ++it )
    {
        CMsgStreamBuffer* pMsg = *it;
        SendNetMessageNow(pMsg);
        if ( pMsg )
            delete pMsg;   // scalar deleting destructor (slot 0), flags 1
    }
    s_listQueuedNetMessages.clear();
}

// 0x841780
BOOL BeginNetRequest(WORD wOpcode, BOOL bMarkPending)
{
    LHashMap<DWORD, DWORD>::Type::iterator itRequest = g_mapRequestOpcodes.find(wOpcode);
    if ( itRequest == g_mapRequestOpcodes.end() )
        return TRUE;
    LHashMap<DWORD, DWORD>::Type::iterator itPending = g_mapRequestPending.find(itRequest->second);
    if ( itPending == g_mapRequestPending.end() )
        return TRUE;
    if ( itPending->second == 1 )
        return FALSE;
    if ( bMarkPending )
        itPending->second = 1;
    return TRUE;
}

// 0x841840
void EndNetRequest(WORD wAckOpcode)
{
    LHashMap<DWORD, DWORD>::Type::iterator itAck = g_mapAckOpcodes.find(wAckOpcode);
    if ( itAck == g_mapAckOpcodes.end() )
        return;
    LHashMap<DWORD, DWORD>::Type::iterator itPending = g_mapRequestPending.find(itAck->second);
    if ( itPending == g_mapRequestPending.end() )
        return;
    itPending->second = 0;
}
