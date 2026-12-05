#include "CNIFWorldMap.h"
#include "CNIFWorldMapGuide.h"
#include "CIFMessageBox.h"
#include "CGInterface.h"                        // g_pCGInterface, GetMessageBoxManager
#include "CMessageBoxManager.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CTextureCache.h"                      // ReleaseCachedTextureByName / ReleaseCachedTextureNow
#include "WorldMap_DungeonMapInfo.h"
#include "WorldMap_MapInfo.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // _snprintf_s
#include <string.h>                             // memset
#include <math.h>                               // fabs
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE933C: "CNIFWorldMap", sizeof 0x229EC, base CNIFMainFrame (registered at 0xD6A120).
SGWndRuntimeClass g_CNIFWorldMapRuntimeClass("CNIFWorldMap", CNIFWorldMap::CreateObject,
                                             CNIFWorldMap::DestroyObject, &g_CNIFMainFrameRuntimeClass,
                                             sizeof(CNIFWorldMap), 0);

// 0xD99074: the CNIFWorldMap message map, walked by the unported dispatcher.
extern BYTE g_CNIFWorldMapMessageMap_D99074;

// --- unported callees ---
// CGlobalDataManager 0x937550 / 0x9375B0: the world map info dwMapId (its map +0x1CC) / the instance
// info of the region wRegion (its map +0x1E4), NULL when unknown.
extern CWorldMap_MapInfo*      (__thiscall* CGlobalDataManager_FindWorldMapInfo)(CGlobalDataManager* pManager, DWORD dwMapId);    // 0x937550
extern CWorldMap_InstanceInfo* (__thiscall* CGlobalDataManager_FindInstanceInfo)(CGlobalDataManager* pManager, WORD wRegion);     // 0x9375B0
// CGlobalDataManager 0x927940 / 0x93AD50: the number of dungeon map infos / the dungeon map info nMapId
// (its map +0x224), NULL when unknown.
extern int                       (__thiscall* CGlobalDataManager_GetDungeonMapCount)(CGlobalDataManager* pManager);              // 0x927940
extern CWorldMap_DungeonMapInfo* (__thiscall* CGlobalDataManager_FindDungeonMapInfo)(CGlobalDataManager* pManager, int nMapId);  // 0x93AD50

namespace
{
    // The textures the window loads by name (released by the destructor).
    const char* const s_apszFixedTextures[] =
    {
        "interface\\worldmap\\wmap_window_edge_1.ddj",
        "interface\\worldmap\\wmap_window_edge_2.ddj",
        "interface\\worldmap\\wmap_window_edge_3.ddj",
        "interface\\worldmap\\wmap_window_edge_4.ddj",
        "interface\\minimap\\mm_sign_character.ddj",
        "interface\\worldmap\\wmap_sign_party.ddj",
        "interface\\worldmap\\wmap_sign_apprenticeship.ddj",
        "interface\\worldmap\\wmap_sign_questnpc.ddj",
        "interface\\worldmap\\wmap_sign_huntingpoint.ddj",
    };

    // The world overview tiles: map_world_<x>x<z>.ddj for x 46 .. 174 and z 113 .. 73 (step 4).
    const int kWorldTileFirstX = 46;
    const int kWorldTileEndX   = 178;
    const int kWorldTileFirstZ = 113;
    const int kWorldTileEndZ   = 69;
    const int kWorldTileStep   = 4;

    const char s_szSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\NIFWorldMap.cpp";

    const int kBorderSize      = 4;     // the window edge corner quads
    const int kRegionCellSize  = 192;   // world units per region
    const int kRegionOriginX   = 135;   // the region the world X / Z coordinates count from
    const int kRegionOriginZ   = 92;
    const WORD kInstanceRegionBit = 0x8000;
    const DWORD kFortressMapIdFirst = 1001;   // the fortress maps 1001 ..
    const int   kDungeonMapIdFirst  = 2001;   // the dungeon maps 2001 ..
    enum
    {
        CONTROL_SIZE_BUTTON = 26,
        CONTROL_30          = 30,
    };
    const int kViewportLeft    = 6;
    const int kViewportTop     = 34;

    // The positions of quad pQuad: the rectangle (left, top) .. (right, bottom), clockwise from the top left.
    void SetQuadRect(SMapQuad* pQuad, int left, int top, int right, int bottom)
    {
        pQuad->aVertices[0].x = (float)left;
        pQuad->aVertices[0].y = (float)top;
        pQuad->aVertices[1].x = (float)right;
        pQuad->aVertices[1].y = (float)top;
        pQuad->aVertices[2].x = (float)right;
        pQuad->aVertices[2].y = (float)bottom;
        pQuad->aVertices[3].x = (float)left;
        pQuad->aVertices[3].y = (float)bottom;
    }
}

// 0x620C80
CNIFWorldMap::CNIFWorldMap()   // : CNIFMainFrame() (0x4799C0)
    : m_bMapInitialized(0),
      m_dwMapId(0),
      m_b7B0(0),
      m_bAutoMovePending(0),
      m_b7B2(1),
      m_b7B3(0),
      m_b7B4(0),
      m_b7B5(0),
      m_b7B6(0),
      m_pMapTexture(NULL),
      m_fInstancePlayerX(0.0f),
      m_fInstancePlayerY(0.0f),
      m_nSizeMode(SIZE_LARGE),
      m_nMapMode(0),
      m_dw97D4(0),
      m_dw9800(0),
      m_dw9804(0),
      m_dw9808(0),
      m_pMapInfo(NULL),
      m_b9824(0),
      m_pWnd9984(NULL),
      m_pDestinationBox(NULL),
      m_bDestinationMode(0),
      m_nDestinationBoxType(0),
      m_b9998(0),
      m_b9999(0),
      m_b999A(0),
      m_pFloorSelector(NULL),
      m_pDungeonInfo(NULL),
      m_pWnd229A8(NULL),
      m_bAutoMoveSuspended(0),
      m_bCustomMapActive(0),
      m_nLocalMapCount(0)
{
    m_strMapTexture.assign("");
    for ( int i = 0; i < 4; ++i )
        m_adw7D8[i] = 0;
    memset(m_abGuildMarkTable, 0, sizeof(m_abGuildMarkTable));
    memset(m_aapDungeonTileTex, 0, sizeof(m_aapDungeonTileTex));
}

// 0x621ED0: the custom map picture, the overlays, every texture the window loaded by name, the
// window +0x9984, the dungeon tiles, the custom overlays and the guild marks; the containers free
// themselves; then ~CNIFMainFrame (0x479A30).
CNIFWorldMap::~CNIFWorldMap()
{
    if ( !m_strMapTexture.empty() )
    {
        ReleaseCachedTextureNow(m_strMapTexture);
        m_strMapTexture.assign("");
        m_pMapTexture = NULL;
    }
    ClearMapOverlays();
    const int nFixedTextures = sizeof(s_apszFixedTextures) / sizeof(s_apszFixedTextures[0]);
    for ( int i = 0; i < nFixedTextures; ++i )
        ReleaseCachedTextureByName(LString(s_apszFixedTextures[i]));

    char szName[256];
    for ( int x = kWorldTileFirstX; x < kWorldTileEndX; x += kWorldTileStep )
    {
        for ( int z = kWorldTileFirstZ; z > kWorldTileEndZ; z -= kWorldTileStep )
        {
            _snprintf_s(szName, sizeof(szName), _TRUNCATE, "interface\\worldmap\\map\\map_world_%dx%d.ddj", x, z);
            ReleaseCachedTextureByName(LString(szName));
        }
    }
    CGWnd::ScheduleWindowDelete(m_pWnd9984);

    if ( m_pDungeonInfo )
    {
        // The dungeon tiles: <prefix><x>x<z>.ddj, x from anArea[5] up, z from anArea[6] down.
        const SWorldMapDungeonData* pDungeon = m_pDungeonInfo->GetData();
        for ( int nColumn = 0; nColumn < pDungeon->anArea[1]; ++nColumn )
        {
            for ( int nRow = 0; nRow < pDungeon->anArea[2]; ++nRow )
            {
                _snprintf_s(szName, sizeof(szName), _TRUNCATE, "%s%dx%d.ddj", pDungeon->strTexture.c_str(),
                            pDungeon->anArea[5] + nColumn, pDungeon->anArea[6] - nRow);
                ReleaseCachedTextureByName(LString(szName));
            }
        }
    }
    ClearCustomMapOverlays();
    ClearGuildMarks();
}

// 0x621E60
CNIFWorldMap* CNIFWorldMap::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFWorldMap));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFWorldMap();
}

// 0x60F2E0
void CNIFWorldMap::DestroyObject(CNIFWorldMap* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFWorldMap();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x620F40)
void* CNIFWorldMap::GetClassMetadataAddress()
{
    return &g_CNIFWorldMapRuntimeClass;
}

// slot 1 (0x620F60): the dword at record+0x0C (0xEE9348).
int CNIFWorldMap::GetClassMetadataValue()
{
    return (int)g_CNIFWorldMapRuntimeClass.pParent;
}

// slot 3 (0x60F330)
void* CNIFWorldMap::GetSharedDispatchMetadata()
{
    return &g_CNIFWorldMapMessageMap_D99074;
}

// slot 10 (0x60F340)
char CNIFWorldMap::OnCreate(int nParam)
{
    CNIFMainFrame::OnCreate(nParam);
    return 1;
}

// slot 12 (0x624360)
void CNIFWorldMap::UpdateChildrenAndOrder()
{
    if ( !m_bMapInitialized && g_pLocalPlayer )
        InitializeCurrentMap();
}

// slot 38 (0x620550)
void CNIFWorldMap::MoveTo(int x, int y)
{
    POINT ptOld;
    GetPosition(&ptOld);
    CNIFWnd::MoveTo(x, y);
    UpdateViewport();
    ScrollMap(x - ptOld.x, y - ptOld.y);
    UpdateBorderVertices();
    UpdatePlayerMapPosition(0);
}

// slot 39 (0x621090)
void CNIFWorldMap::MoveToAlias(int x, int y)
{
    CNIFWorldMap::MoveTo(x, y);
}

// slot 51 (0x60F4D0)
void CNIFWorldMap::UpdateViewport()
{
    GetRect(&m_rcViewport);
    if ( m_nSizeMode == SIZE_LARGE )
    {
        m_rcViewport.left += kViewportLeft;
        m_rcViewport.top += kViewportTop;
        m_rcViewport.right = 640;
        m_rcViewport.bottom = 384;
    }
    else if ( m_nSizeMode == SIZE_SMALL )
    {
        m_rcViewport.left += kViewportLeft;
        m_rcViewport.top += kViewportTop;
        m_rcViewport.right = 256;
        m_rcViewport.bottom = 256;
    }
}

// 0x60F350
void CNIFWorldMap::UpdateBorderVertices()
{
    // m_rcViewport is {x, y, cx, cy}.
    const int left = m_rcViewport.left;
    const int top = m_rcViewport.top;
    const int right = left + m_rcViewport.right;
    const int bottom = top + m_rcViewport.bottom;
    SetQuadRect(&m_aBorderQuads[0], left, top, left + kBorderSize, top + kBorderSize);
    SetQuadRect(&m_aBorderQuads[1], right - kBorderSize, top, right, top + kBorderSize);
    SetQuadRect(&m_aBorderQuads[2], right - kBorderSize, bottom - kBorderSize, right, bottom);
    SetQuadRect(&m_aBorderQuads[3], left, bottom - kBorderSize, left + kBorderSize, bottom);
}

// 0x60F530
bool CNIFWorldMap::IsPointInViewport(POINT point) const
{
    return IsPointInRect(&point, &m_rcViewport);
}

// 0x60F5B0
void CNIFWorldMap::SetRefreshTimerEnabled(BYTE bEnabled)
{
    if ( bEnabled )
        AddTimer(TIMER_REFRESH, 60);
    else
        KillTimer(TIMER_REFRESH);
}

// 0x60F5F0
int CNIFWorldMap::OnDestinationConfirmed(DWORD dwDestination, int /*nArg*/)
{
    const int nBoxType = m_nDestinationBoxType;
    m_dwDestinationSelection = dwDestination;
    m_pDestinationBox = g_pCGInterface->GetMessageBoxManager()->FindMessageBox(nBoxType);
    if ( m_pDestinationBox )
        g_pCGInterface->ExecuteActionAndClose(m_pDestinationBox, 1, NULL);
    m_pDestinationBox = NULL;
    SetVisible(0);
    return 0;
}

// 0x616B80
void CNIFWorldMap::SetAutoMove(BYTE bAutoMove)
{
    m_bAutoMovePending = bAutoMove;
    UpdateAutoMoveControls();
}

// 0x61EE80
void CNIFWorldMap::OnToggleSize(const int* /*pInfo*/, const void* /*pArgument*/)
{
    ToggleMapSize();
    CenterOnPlayer();
    POINT pt;
    GetPosition(&pt);
    if ( pt.x < 0 )
        MoveTo(0, pt.y);
}

// 0x621C60
void CNIFWorldMap::SelectDungeonFloor(int /*nUnused*/, int nFloor)
{
    m_dwMapId = FindDungeonFloorMap(m_dwMapId, nFloor);
    SelectDungeonMap(m_dwMapId);
    UpdatePlayerMapPosition(0);
}

// 0x6231E0
void CNIFWorldMap::OnShowWorldOverview(const int* /*pInfo*/, const void* /*pArgument*/)
{
    if ( m_bAutoMovePending )
    {
        m_bAutoMoveSuspended = 1;
        m_bAutoMovePending = 0;
    }
    SelectMap(0, 0);
    CenterOnPlayer();
    m_pFloorSelector->SetVisible(0);
}

// 0x61CA20
void CNIFWorldMap::ToggleMapSize()
{
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    const int x = rcWindow.left;
    const int y = rcWindow.top;
    if ( m_nSizeMode == SIZE_LARGE || m_nSizeMode == SIZE_SMALL )
    {
        BYTE bLarge;
        if ( m_nSizeMode == SIZE_LARGE )
        {
            m_nSizeMode = SIZE_SMALL;
            SetExtentAlias(268, 296);
            m_pWnd9814->MoveTo(x + 224, y + 10);
            m_pWnd9818->MoveTo(x + 185, y + 39);
            m_pAutoMoveButton->MoveTo(x + 224, y + 39);
            m_pFloorSelector->MoveTo(x + 229, y + 89);
            bLarge = 0;
        }
        else
        {
            m_nSizeMode = SIZE_LARGE;
            SetExtentAlias(650, 422);
            m_pWnd9814->MoveTo(x + 606, y + 10);
            m_pWnd9818->MoveTo(x + 567, y + 39);
            m_pAutoMoveButton->MoveTo(x + 605, y + 39);
            m_pFloorSelector->MoveTo(x + 611, y + 89);
            bLarge = 1;
        }
        m_pWnd229A8->SetVisible(bLarge);
        static_cast<CNIFWnd*>(FindChildById(CONTROL_30))->SetVisible(bLarge);
        static_cast<CNIFWnd*>(FindChildById(CONTROL_SIZE_BUTTON))->SetVisible(bLarge);
    }
    RefreshTitle();
    if ( m_pMapInfo )
        UpdateMapGeometry();
    if ( m_pDungeonInfo )
        UpdateDungeonGeometry();
}

// 0x61CC30
void CNIFWorldMap::CenterOnPlayer()
{
    if ( !g_pLocalPlayer )
        return;
    if ( m_pMapInfo )
        UpdateMapGeometry();
    if ( m_pDungeonInfo )
        UpdateDungeonGeometry();
    UpdatePlayerMapPosition(0);

    // The scroll that puts the player marker at the centre: the top left of the picture minus the
    // player's position on it, plus half the view.
    const WORD wRegion = g_pLocalPlayer->m_wRegionId;
    const SIFVertex* pOrigin = &m_fullMapQuad.aVertices[0];
    bool bInstancePosition;
    if ( !g_GlobalDataManager.m_mapWorldMapInstanceInfo.empty() )
    {
        // 0x8D83E0 (inline): the instance infos exist; an instance region on a dungeon map counts from
        // the dungeon tiles, on other maps from the instance position.
        const bool bInstance = CGlobalDataManager_FindInstanceInfo(&g_GlobalDataManager, wRegion) != NULL;
        if ( bInstance && m_nMapMode == 2 )
            pOrigin = &m_aaDungeonTileQuads[0][0].aVertices[0];
        bInstancePosition = bInstance && m_nMapMode != 2;
    }
    else
    {
        bInstancePosition = (wRegion & kInstanceRegionBit) != 0;
    }
    const double dHalfWidth = (double)(m_rcViewport.right / 2);
    const double dHalfHeight = (double)(m_rcViewport.bottom / 2);
    const float fPlayerX = bInstancePosition ? m_fInstancePlayerX : m_fPlayerX;
    const float fPlayerY = bInstancePosition ? m_fInstancePlayerY : m_fPlayerY;
    const int x = (int)(pOrigin->x - fPlayerX + dHalfWidth);
    const float y = (float)(pOrigin->y - fPlayerY + dHalfHeight);
    ScrollMap(x, (int)y);
    UpdatePlayerMapPosition(0);
}

// 0x622B60
void CNIFWorldMap::SelectMap(int bLocal, DWORD dwMapId)
{
    m_pMapInfo = CGlobalDataManager_FindWorldMapInfo(&g_GlobalDataManager, dwMapId);
    if ( !m_pMapInfo && !BSAssertDialog(2339, s_szSourceFile, "Illigal Map Index") )
        __debugbreak();
    m_nMapMode = bLocal;
    m_dwMapId = dwMapId;
    UpdateMapTitle(bLocal, dwMapId);

    // The picture of the map (the previous one released at once).
    if ( !m_strMapTexture.empty() )
    {
        ReleaseCachedTextureNow(m_strMapTexture);
        m_strMapTexture.assign("");
        m_pMapTexture = NULL;
    }
    SWorldMapMapData* pMap = &m_pMapInfo->m_Data;   // GetData 0x96F4E0
    m_pMapTexture = AcquireCachedTextureByName(pMap->strTexture);
    if ( m_pMapTexture )
        m_strMapTexture = pMap->strTexture;

    // The world rectangle of the picture and the world units per pixel.
    m_nMapLeft = pMap->nLeftTopX + kRegionCellSize * (pMap->nRegionLeft - kRegionOriginX);
    m_nMapTop = pMap->nLeftTopY + kRegionCellSize * (pMap->nRegionTop - kRegionOriginZ);
    m_nMapRight = pMap->nRightBottomX + kRegionCellSize * (pMap->nRegionRight - kRegionOriginX);
    m_nMapBottom = pMap->nRightBottomY + kRegionCellSize * (pMap->nRegionBottom - kRegionOriginZ);
    m_fScaleX = (float)fabs((double)(m_nMapRight - m_nMapLeft) / (double)pMap->nDrawX);
    m_fScaleY = (float)fabs((double)(m_nMapTop - m_nMapBottom) / (double)pMap->nDrawY);

    UpdateMapGeometry();
    LoadMapOverlays(dwMapId);
    LoadGuildMarks();
    if ( m_dwMapId > 1000 && m_dwMapId < DUNGEON_MAP_ID_FIRST )
        m_pWnd9818->SetVisible(0);
    m_pFloorSelector->SetVisible(0);
}

// 0x623060
void CNIFWorldMap::InitializeCurrentMap()
{
    m_bMapInitialized = 1;
    m_nLocalMapCount = (int)g_GlobalDataManager.m_mapWorldMapInfo.size()
                     - (int)g_GlobalDataManager.GetSiegeFortressMap()->size();

    DWORD dwMapId;
    if ( m_bAutoMovePending )
        dwMapId = FindMapIdAtPosition(g_pLocalPlayer->m_wRegionId, g_pLocalPlayer->m_vLocalPos);
    else
        dwMapId = m_dwMapId;
    if ( !dwMapId )
    {
        FindMapContainingRegion(g_pLocalPlayer->m_wRegionId, g_pLocalPlayer->m_vLocalPos, &dwMapId);
        if ( !dwMapId )
            dwMapId = FindDungeonMapForRegion(g_pLocalPlayer->m_wRegionId);
    }
    if ( !m_bAutoMovePending )
        return;

    if ( dwMapId && dwMapId < DUNGEON_MAP_ID_FIRST )
    {
        SelectMap(1, dwMapId);
    }
    else if ( dwMapId > DUNGEON_MAP_ID_FIRST )
    {
        m_nMapMode = 2;
        SelectDungeonMap(dwMapId);
        if ( m_pDungeonInfo )
            UpdateDungeonGeometry();
    }
    else
    {
        // No map (0) or the map 2000: the world overview.
        SelectMap(0, dwMapId);
    }
    if ( m_pMapInfo )
        UpdateMapGeometry();
}

// 0x60FBD0
CWorldMap_InstanceInfo* CNIFWorldMap::FindDungeonRegion(WORD wRegion)
{
    // 0x8D83E0 (inline): the instance infos exist.
    if ( g_GlobalDataManager.m_mapWorldMapInstanceInfo.empty() )
        return NULL;
    return CGlobalDataManager_FindInstanceInfo(&g_GlobalDataManager, wRegion);
}

// 0x614170
LWString CNIFWorldMap::FindMapContainingRegion(WORD wRegion, D3DXVECTOR3 /*vPos*/, DWORD* pMapId)
{
    // The fortress maps 1001 .. 1000 + their count: the first one whose region rectangle holds wRegion
    // (low byte X, high byte Z).
    const int nX = wRegion & 0xFF;
    const int nZ = wRegion >> 8;
    const DWORD dwEnd = kFortressMapIdFirst + (BYTE)g_GlobalDataManager.GetSiegeFortressMap()->size();
    for ( DWORD dwMapId = kFortressMapIdFirst; dwMapId < dwEnd; ++dwMapId )
    {
        CWorldMap_MapInfo* pInfo = CGlobalDataManager_FindWorldMapInfo(&g_GlobalDataManager, dwMapId);
        if ( !pInfo )
            break;
        const SWorldMapMapData& map = pInfo->m_Data;   // GetData 0x96F4E0
        if ( map.nRegionLeft <= nX && map.nRegionRight >= nX && map.nRegionTop >= nZ && map.nRegionBottom <= nZ )
        {
            if ( pMapId )
                *pMapId = map.nID;
            return LWString(map.strOption1);
        }
    }
    return LWString(L"");
}

// 0x614280
DWORD CNIFWorldMap::FindDungeonMapForRegion(WORD wRegion)
{
    const int nEnd = CGlobalDataManager_GetDungeonMapCount(&g_GlobalDataManager) + kDungeonMapIdFirst;
    for ( int nMapId = kDungeonMapIdFirst; nMapId < nEnd; ++nMapId )
    {
        CWorldMap_DungeonMapInfo* pInfo = CGlobalDataManager_FindDungeonMapInfo(&g_GlobalDataManager, nMapId);
        if ( !pInfo )
            break;
        const SWorldMapDungeonData* pDungeon = pInfo->GetData();
        if ( wRegion != (DWORD)pDungeon->anArea[0] )
            continue;
        // byType: the floor of this dungeon map.
        if ( !CompareDungeonInstance(pDungeon->byType, LWString(pDungeon->strName.c_str())) )
            return pInfo->GetData()->nID;
    }
    return 0;
}

// 0x6143B0
DWORD CNIFWorldMap::FindDungeonFloorMap(DWORD dwMapId, int nFloor)
{
    // The code name of the dungeon map dwMapId (the last match) ...
    LWString strCodeName;
    const int nEnd = CGlobalDataManager_GetDungeonMapCount(&g_GlobalDataManager) + kDungeonMapIdFirst;
    for ( int nMapId = kDungeonMapIdFirst; nMapId < nEnd; ++nMapId )
    {
        CWorldMap_DungeonMapInfo* pInfo = CGlobalDataManager_FindDungeonMapInfo(&g_GlobalDataManager, nMapId);
        if ( !pInfo )
            return 0;
        if ( (DWORD)pInfo->GetData()->nID == dwMapId )
            strCodeName = pInfo->GetData()->strNameCode;
    }
    // ... then the map of the same code name on floor nFloor (byType: the floor of a dungeon map).
    for ( int nMapId = kDungeonMapIdFirst;
          nMapId < CGlobalDataManager_GetDungeonMapCount(&g_GlobalDataManager) + kDungeonMapIdFirst; ++nMapId )
    {
        CWorldMap_DungeonMapInfo* pInfo = CGlobalDataManager_FindDungeonMapInfo(&g_GlobalDataManager, nMapId);
        if ( !pInfo )
            return 0;
        const SWorldMapDungeonData* pDungeon = pInfo->GetData();
        if ( strCodeName == pDungeon->strNameCode && nFloor == pDungeon->byType )
            return pDungeon->nID;
    }
    return 0;
}
